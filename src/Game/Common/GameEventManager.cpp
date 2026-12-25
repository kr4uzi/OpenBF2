/* RECON: partial 33:644 */ #line 1 "Game/Common/GameEventManager.cpp"
 

#include "GameEventManager.h"

#include "GameEvent.h"
#include "../../Core/StringUtil.h"            
#include "ClientConnection.h"            
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"
#include "../../Core/Debug.h"              

namespace dice {
namespace hfe {

 
 
 
GameEventManager::GameEventManager(bool isDemoPlayback)
    : m_refCount(1)                          
    , m_error(0)                             
    , m_nextSendBlockIndex(0)                
    , m_nextRecvBlockIndex(0)                
    , m_lastConfirmedBlockIndex(31)          
    , m_dword88(15)                          
    , m_streamManagerId(-1)                  
    , m_sendSequence(0)                      
    , m_dword94(0)                           
    , m_recvEventCount(0)                    
    , m_recvSequence(0)                           
    , m_byteA0(false)                        
    , m_isDemoPlayback(isDemoPlayback)       
/* RECON: different 33:18046 33:56706 */ {
     
     

    for (int i = 0; i <= 31; ++i)            
        m_sentBlocks[i] = 0;
}

 
GameEventManager::~GameEventManager()
/* RECON: different 33:17794 33:40813 33:60733 */ {
    reset();
     
}

 
 
void GameEventManager::reset()
/* RECON: different 33:18621 */ {
    m_recvEvents.clear();

    m_nextSendBlockIndex = 0;                             
    m_nextRecvBlockIndex = 0;                             
    m_sendSequence       = 0;                             
    m_recvEventCount     = 0;                             
     
     

    for (std::map<int, std::list<SmartPtr<GameEvent> >*>::iterator it = m_pendingRecvBlocks.begin();
         it != m_pendingRecvBlocks.end(); ++it)
    {
        if (it->second)
        {
            it->second->clear();
            delete it->second;
        }
        it->second = 0;                                   
    }

    for (int i = 0; i < 32; ++i)
    {
        if (m_sentBlocks[i])
        {
            m_sentBlocks[i]->clear();
            delete m_sentBlocks[i];
        }
        m_sentBlocks[i] = 0;
    }
}

 
 
 
bool GameEventManager::addEvent(GameEvent* event)
{
    if (!m_isDemoPlayback)                                
        return addEventToSendQueue(event);                

    if (event)
        event->release();                                 
    return true;
}

 
 
 
bool GameEventManager::addEventToSendQueue(GameEvent* event)
/* RECON: different 33:37097 */ {
    if (!event)
        return false;

    event->addRef();
    event->m_sendSequence = m_sendSequence;               
    ++m_sendSequence;

    m_sendQueue.insert(m_sendQueue.end(), SmartPtr<GameEvent>(event));      

    event->release();                                     
    event->release();                                     
    return true;
}

 
 
 
unsigned int GameEventManager::transmit(io::BitStream* stream, PacketStatus& status,
                                        unsigned int budget)
/* RECON: different 33:17547 */ {
    unsigned int written  = 0;
    bool         isResend = false;
    std::list<SmartPtr<GameEvent> > pending;

    const unsigned int startBits    = stream->m_highWaterBits;
    const unsigned int savedLimit   = stream->m_bitLimit;           
    if (budget)
    {
        unsigned int cap = budget + stream->m_highWaterBits;
        if (stream->m_bitLimit <= cap)
            cap = stream->m_bitLimit;
        stream->m_bitLimit = cap;
    }

     
    io::BSPosition mark;
    if (stream->m_readWriteSwitch == 1)
    {
        mark.m_readWriteSwitch = 1;                                 
        mark.m_position        = stream->m_readBitPos;
    }
    else
    {
        mark.m_readWriteSwitch = stream->m_readWriteSwitch;
        mark.m_position        = stream->m_bitPos;
    }
    stream->m_byte38        = true;
    stream->m_positionCache = mark.m_position;
    stream->m_rwSwitchCache = stream->m_readWriteSwitch;
    stream->m_lengthCache   = stream->m_highWaterBits;

    if (!stream->skipBits(15))                                      
    {
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
        stream->m_byte38        = false;
        stream->m_errorCode     = 0;
        stream->m_error         = false;
        stream->m_highWaterBits = stream->m_lengthCache;
        if (budget)
            stream->m_bitLimit = savedLimit;
        unsigned int nothing = 0;
        stream->writeBits(&nothing, 1);
        return 1;                                                   
    }
    stream->m_byte38 = false;

    unsigned int blockIndex = 0;

    if (m_resendBlocks.empty())
    {
         
        if (!m_sendQueue.empty() && getNumUnconfirmed() < m_dword88)
        {
            std::list<SmartPtr<GameEvent> > batch;
            while (!m_sendQueue.empty())
            {
                SmartPtr<GameEvent> event = m_sendQueue.front();
                if (!writeGameEvent(stream, event))
                    break;                                          
                m_sendQueue.erase(m_sendQueue.begin());
                batch.insert(batch.end(), event);
                ++m_dword94;
                ++written;
                if (written > 254)                                  
                    break;
            }
            if (written)
            {
                blockIndex          = m_nextSendBlockIndex & 31;
                status.m_eventCount = written;
                status.m_blockIndex = blockIndex;
                pending             = batch;

                EventSaveQueueEntry entry;
                entry.blockIndex = static_cast<int>(blockIndex);
                entry.events     = pending;
                m_inFlightBlocks.push_back(entry);

                ++m_nextSendBlockIndex;                             
            }
        }
    }
    else
    {
         
        blockIndex = static_cast<unsigned int>(m_resendBlocks.front().blockIndex);
        pending    = m_resendBlocks.front().events;
        m_resendBlocks.pop_front();

        std::list<SmartPtr<GameEvent> > batch;
        while (!pending.empty())
        {
            SmartPtr<GameEvent> event = pending.front();
            if (!writeGameEvent(stream, event))
            {
                m_error = 1;                                        
                return 0;
            }
            pending.erase(pending.begin());
            batch.insert(batch.end(), event);
            ++written;
            isResend = true;
        }
        if (written)
        {
            status.m_eventCount = written;
            status.m_blockIndex = blockIndex;
            pending             = batch;

            EventSaveQueueEntry entry;
            entry.blockIndex = static_cast<int>(blockIndex);
            entry.events     = pending;
            m_inFlightBlocks.push_back(entry);
        }
    }

    if (written)
    {
        status.m_streamManagerMask |= 1u << getStreamManagerId();

        stream->setWritePosition(mark);                             
        unsigned int one = 1;
        stream->writeBits(&one, 1);
        unsigned int count = status.m_eventCount;
        stream->writeBits(&count, 8);
        unsigned int block = status.m_blockIndex;
        stream->writeBits(&block, 5);
        unsigned int resendBit = isResend ? 1u : 0u;
        stream->writeBits(&resendBit, 1);

        if (stream->m_canResetWritePosition)                        
        {
            stream->m_canResetWritePosition = false;
            stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword24));
        }
        else
        {
            Debug(DEBUGTYPE_6, "IO/BitStream.inl", 341)
                << formatString("Call to resetWritePosition without prior call to setPosition");
        }

        m_sentBlocks[status.m_blockIndex] = 0;                      
    }
    else
    {
        stream->setPosition(mark);
        stream->setBitSize(startBits);
        unsigned int nothing = 0;
        stream->writeBits(&nothing, 1);
    }

    if (budget)
        stream->m_bitLimit = savedLimit;

    const unsigned int used = stream->m_highWaterBits - startBits;
    m_writeBits = used;                                          
    return used;
}

 
 
 
 
void GameEventManager::handlePacketStatus(PacketStatus&  , bool& delivered)
/* RECON: different 33:27383 */ {
    std::list<SmartPtr<GameEvent> > events;              

    if (m_inFlightBlocks.empty())
        return;

    const int blockIndex = m_inFlightBlocks.front().blockIndex;
    events = m_inFlightBlocks.front().events;

    if (delivered)
    {
        std::list<SmartPtr<GameEvent> >* const confirmed =
            new std::list<SmartPtr<GameEvent> >();       

        for (std::list<SmartPtr<GameEvent> >::iterator it = events.begin();
             it != events.end(); ++it)
            confirmed->insert(confirmed->end(), *it);

        m_sentBlocks[blockIndex] = confirmed;            

        while (advanceLastConfirmedBlockIndex())
            ;                                            
    }
    else if (!events.empty())                            
    {
        EventSaveQueueEntry entry;
        entry.blockIndex = blockIndex;
        entry.events     = events;
        m_resendBlocks.push_back(entry);
    }

    m_inFlightBlocks.pop_front();
}

GameEvent* GameEventManager::getNextRcvdEvent()
/* RECON: different 33:24575 */ {
    if (m_recvEvents.size() == 0)                         
        return 0;

    GameEvent* const event = m_recvEvents.front();
    if (event)
        event->addRef();                                  
    m_recvEvents.erase(m_recvEvents.begin());
    return event;
}
bool GameEventManager::processReceivedPacket(io::BitStream* stream)
/* RECON: different 33:23217 */ {
    const unsigned int bitsBefore = stream->getBitPosition();

    unsigned int present = 0;
    stream->readBits(&present, 1);
    if (present != 1)
        return true;                                      

    unsigned int count = 0;
    stream->readBits(&count, 8);                          

    unsigned int blockIndex = 0;
    stream->readBits(&blockIndex, 5);                     

    unsigned int unused = 0;
    stream->readBits(&unused, 1);                         

    if (stream->hasError())                               
    {
        stream->clearError();                             
        m_error = 2;
        return false;
    }

    if (count > 0)
    {
        std::list<SmartPtr<GameEvent> >* block = new std::list<SmartPtr<GameEvent> >();

        for (unsigned int i = 0; i < count; ++i)
        {
            GameEvent* const event = readGameEvent(stream);
            if (!event)
            {
                m_error = 2;
                delete block;
                return false;
            }
            block->insert(block->end(), SmartPtr<GameEvent>(event));      
            ++m_recvEventCount;
            event->release();
        }

         
        if (m_pendingRecvBlocks.find(static_cast<int>(blockIndex)) != m_pendingRecvBlocks.end())
        {
            m_error = 2;
            delete block;
            return false;
        }
        m_pendingRecvBlocks[static_cast<int>(blockIndex)] = block;

         
        for (;;)
        {
            std::map<int, std::list<SmartPtr<GameEvent> >*>::iterator it =
                m_pendingRecvBlocks.find(m_nextRecvBlockIndex & 31);
            if (it == m_pendingRecvBlocks.end())
                break;

            std::list<SmartPtr<GameEvent> >* const ready = it->second;
            insertEvents(ready);
            m_pendingRecvBlocks.erase(it);
            delete ready;
            ++m_nextRecvBlockIndex;
        }
    }

    m_readBits = stream->getBitPosition() - bitsBefore;     
    return true;
}

bool GameEventManager::writeGameEvent(io::BitStream* stream, const SmartPtr<GameEvent>& event)
/* RECON: different 33:39799 */ {
    const unsigned int startBits = stream->m_highWaterBits;

     
    stream->m_byte38 = true;
    stream->m_positionCache = (stream->m_readWriteSwitch == 1) ? stream->m_readBitPos
                                                               : stream->m_bitPos;
    stream->m_rwSwitchCache = stream->m_readWriteSwitch;
    stream->m_lengthCache   = stream->m_highWaterBits;

    if (!event->serialize(stream))
    {
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
        stream->m_byte38        = false;
        stream->m_errorCode     = 0;
        stream->m_error         = false;
        stream->m_highWaterBits = stream->m_lengthCache;
        return false;
    }
    stream->m_byte38 = false;

    event->logInfo(true, m_connectionId);

    const unsigned int bitSize = stream->m_highWaterBits - startBits;
    if (bitSize > 1024)                                  
    {
        Debug(DEBUGTYPE_7, "Game/Common/GameEventManager.cpp", 539)
            << "bitSize > (uint)MaximumGameEventSize"
            << "Event of type " << event->getType() << " size is too big" << bitSize;
        return false;                                    
    }
    return true;
}

GameEvent* GameEventManager::readGameEvent(io::BitStream* stream)
/* RECON: different 33:42167 */ {
    unsigned int bits = 0;
    const unsigned int highest = gameEventRegistry->getHighestEventId();
    if (highest)
    {
        do
            ++bits;
        while (highest > (1u << bits) - 1u);
    }

    unsigned int id = 0;
    stream->readBits(&id, bits);

    GameEvent* event = 0;
    IGameEventMaker* const maker = gameEventRegistry->getEventMaker(id);
    if (maker)
        event = maker->createEvent();           
    if (!event)
        return 0;

    GameEvent* result = 0;
    if (event->deSerialize(stream))
    {
        result = event;
        event->addRef();                                 
    }
    event->release();
    return result;
}

 
 
 
bool GameEventManager::insertEvents(std::list<SmartPtr<GameEvent> >* block)
/* RECON: different 33:66106 */ {
    while (!block->empty())                              
    {
        SmartPtr<GameEvent> event = block->front();
        block->erase(block->begin());

        event->m_sendSequence = m_recvSequence;               
        ++m_recvSequence;

        m_recvEvents.insert(m_recvEvents.end(), event);
    }
    return true;
}
int GameEventManager::getNumUnconfirmed()
{
    return ((m_nextSendBlockIndex & 31) - m_lastConfirmedBlockIndex) & 31;
}
void GameEventManager::addRef() { ++m_refCount; }
int  GameEventManager::getRef() { return m_refCount; }

int GameEventManager::release()
/* RECON: different 33:15828 */ {
    if (--m_refCount == 0)
    {
        delete this;
        return 0;
    }
    return m_refCount;
}

 
 
void* GameEventManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<GameEventManager*>(this);
    if (iid == IID_IStreamManager)
        return const_cast<GameEventManager*>(this);
    return 0;
}

 
 
void GameEventManager::setConnectionId(int id)    { m_connectionId = id; }         

 
 
int  GameEventManager::getError()                 { return m_error; }              

 
 
int  GameEventManager::getConnectionId()          { return m_connectionId; }       

 
 
 
int  GameEventManager::getStreamManagerId() const { return m_streamManagerId; }    

 
 
 
void GameEventManager::setStreamManagerId(int id)
{
    if (m_streamManagerId == -1)                          
        m_streamManagerId = id;
}

 
 
 
 
bool GameEventManager::advanceLastConfirmedBlockIndex()
/* RECON: different 33:65304 */ {
    const int next = (m_lastConfirmedBlockIndex + 1) & 31;
    if (next == (m_nextSendBlockIndex & 31))              
        return false;

    std::list<SmartPtr<GameEvent> >* const block = m_sentBlocks[next];
    if (!block)
        return false;

    while (!block->empty())
    {
        GameEvent* const event = block->front();
        if (event)
            event->addRef();
        event->eventReceivedByRemote(&m_connectionId);    
        block->erase(block->begin());
        if (event)
            event->release();
    }

    delete block;
    m_sentBlocks[next] = 0;
    m_lastConfirmedBlockIndex = next;
    return true;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:650 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:61316 _ZSt24__uninitialized_copy_auxISt15_Deque_iteratorIN4dice3hfe19EventSaveQueueEntryERKS3_PS4_ES0_IS3_RS3_PS3_EET0_T_SC_SB_12__false_type */
