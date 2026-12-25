/* RECON: partial 33:637 */ #line 1 "Game/Common/DataBlockManager.cpp"
 
#include "DataBlockManager.h"

#include <cstdio>                                
#include <cstring>                               

#include "GameEventManager.h"                    
#include "../GameEvents/DataBlockEvent.h"        

namespace dice {
namespace hfe {

 
DataBlockReadyEvent::DataBlockReadyEvent(int connectionId, unsigned int blockEventId,
                                         unsigned int size, unsigned char* data)
    : m_connectionId(connectionId)               
    , m_blockEventId(blockEventId)               
    , m_size(size)                               
    , m_data(data)                               
/* RECON: unverified */ {
     
}

 
DataBlockReadyEvent::~DataBlockReadyEvent()
{
    if (m_data)
        operator delete[](m_data);
}

int DataBlockReadyEvent::getType() const
{
    return 1;                                    
}

 
DataBlockManager::DataBlockManager(GameEventManager* gameEvents, bool isRecording)
    : m_sending(0)                               
    , m_receiving(0)                             
    , m_gameEvents(gameEvents)                   
    , m_isRecording(isRecording)                 
/* RECON: different 33:28031 33:39336 */ {
}

 
DataBlockManager::~DataBlockManager()
{
}

 
 
bool DataBlockManager::enqueueDataBlock(unsigned int blockEventId, const void* data, int size)
/* RECON: unverified */ {
    if (!data || !size)
        return false;

    DataBlock* const block = new DataBlock;
    block->m_size         = 0;
    block->m_position     = 0;
    block->m_data         = 0;
    block->m_blockEventId = blockEventId;
    block->m_size         = static_cast<unsigned int>(size);
    block->m_data         = new unsigned char[size];
    block->m_position     = 0;
    std::memcpy(block->m_data, data, size);

    m_pending.push_back(block);

    if (m_isRecording)
        update();                                

    return true;
}

 
 
 
void DataBlockManager::update()
/* RECON: different 33:55122 */ {
    if (!m_sending)
    {
        if (m_pending.empty())
            return;
        m_sending = m_pending.front();
        m_pending.pop_front();
    }
    if (!m_sending)
        return;

    if (m_sending->m_position == 0)
    {
        DataBlockEvent* const announce =
            new DataBlockEvent(m_sending->m_blockEventId, m_sending->m_size);
        m_gameEvents->addEvent(announce);
    }

    int budget = 3;
    while (m_sending->m_position < m_sending->m_size
           && (m_isRecording || --budget != -1))         
    {
        unsigned int chunk = 63;
        if (m_sending->m_size - m_sending->m_position < 63u)
            chunk = m_sending->m_size - m_sending->m_position;

        DataBlockEvent* const payload =
            new DataBlockEvent(m_sending->m_data + m_sending->m_position, chunk);
        m_gameEvents->addEvent(payload);

        m_sending->m_position += chunk;
    }

    if (m_sending->m_position >= m_sending->m_size)
    {
        if (m_sending->m_data)
            operator delete[](m_sending->m_data);
        delete m_sending;                        
        m_sending = 0;
    }
}

 
 
 
 
 
 
 
 
bool DataBlockManager::newDataBlock(unsigned int blockEventId, unsigned int size)
/* RECON: different 33:14185 */ {
    if (m_receiving)
        return false;                            

    if (size > MAX_RECEIVE_SIZE)
    {
        static bool reported = false;
        if (!reported)
        {
            reported = true;
            std::fprintf(stderr, "[CHOSEN, not recovered] DataBlockManager::newDataBlock: refused "
                                 "block %u announcing %u bytes (limit %u); further refusals are "
                                 "not logged\n", blockEventId, size,
                         static_cast<unsigned int>(MAX_RECEIVE_SIZE));
        }
        return false;
    }

    DataBlock* const block = new DataBlock;
    block->m_position     = 0;
    block->m_data         = 0;
    block->m_size         = size;
    block->m_blockEventId = blockEventId;
    block->m_data         = new unsigned char[size];
    block->m_position     = 0;

    m_receiving = block;
    return true;
}

 
 
bool DataBlockManager::addDataChunk(void* chunk, int size)
/* RECON: unverified */ {
    if (!m_receiving)
        return false;

    if (static_cast<unsigned int>(size) + m_receiving->m_position > m_receiving->m_size)
        return false;                            

    std::memcpy(m_receiving->m_data + m_receiving->m_position, chunk, size);
    m_receiving->m_position += size;

    if (m_receiving->m_position == m_receiving->m_size)
    {
        DataBlockReadyEvent* const ready =
            new DataBlockReadyEvent(m_gameEvents->getConnectionId(),
                                    m_receiving->m_blockEventId,
                                    m_receiving->m_size,
                                    m_receiving->m_data);
        eventManager->postEvent(ECNetwork, ready, 0.0f);

        delete m_receiving;                      
        m_receiving = 0;
    }
    return true;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:643 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:14770 _ZSt6__copyISt15_Deque_iteratorIPN4dice3hfe9DataBlockERKS4_PS5_ES0_IS4_RS4_PS4_EET0_T_SD_SC_St26random_access_iterator_tag */
