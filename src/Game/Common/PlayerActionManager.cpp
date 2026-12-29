/* RECON: partial 33:659 */ #line 1 "Game/Common/PlayerActionManager.cpp"
#include <iostream>
#include "PlayerActionManager.h"
#include "ClientConnection.h"                  

#include "../../Core/Ids.h"                       
#include "../../Core/Debug.h"
#include "../../Core/StringUtil.h"
#include "../../IO/BitStream.h"
#include "../GameLogic/ActionBuffer.h"            
#include "../Objects/IPlayer.h"

#include <cstring>                                

namespace dice {
namespace hfe {

 
 
 
PlayerActionManager::PlayerActionManager()
    : m_refCount(1)                                       
    , m_error(0)                                          
    , m_sendActionCount(0)                                
    , m_dword70(0)                                        
    , m_streamManagerId(-1)                               
    , m_recvActionHighWater(-1)                           
    , m_byte7C(false)                                     
    , m_player(0)                                         
/* RECON: different 33:17890 33:49157 */ {
     
    io::PlayerInput zeroInput;
    std::memset(&zeroInput, 0, sizeof(zeroInput));

    PlayerAction zeroAction;
     
     
    zeroAction.m_inputIndex = 0;
    zeroAction.set(zeroInput);

    for (int i = 0; i < 3; ++i)
        m_sendActions[i] = zeroAction;
}

 
static int stub_1(int*) /* RECON: stub 33:17890 */ { int a[40]; a[0] = 0; a[1] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
PlayerActionManager::~PlayerActionManager()
{
}

 
void PlayerActionManager::setPlayer(world::IPlayer* player)
{
    m_player = player;
}
bool PlayerActionManager::add(dice::hfe::PlayerAction& action)
{
    if (++m_sendActionCount > 3)
        m_sendActionCount = 3;

    const int index = m_sendActionCount - 1;
    std::memmove(&m_sendActions[0], &m_sendActions[1], 2 * sizeof(PlayerAction));    
    m_sendActions[index] = action;
    return true;
}

unsigned int PlayerActionManager::transmit(io::BitStream* stream, PacketStatus& status,
                                         unsigned int budget)
/* RECON: different 33:16966 */ {
    if (!m_player)
    {
        unsigned int nothing = 0;
        stream->writeBits(&nothing, 1);
        return 1;
    }

    const unsigned int startBits = stream->m_highWaterBits;
    const unsigned int savedLimit = stream->m_bitLimit;
    if (budget)
    {
        const unsigned int limit = startBits + budget;
        stream->m_bitLimit = savedLimit <= limit ? savedLimit : limit;
    }

    io::BSPosition mark;
    mark.m_position = stream->m_readWriteSwitch == 1 ? stream->m_readBitPos : stream->m_bitPos;
    mark.m_readWriteSwitch = stream->m_readWriteSwitch;

    stream->m_byte38 = true;
    stream->m_positionCache = stream->m_readWriteSwitch == 1 ? stream->m_readBitPos : stream->m_bitPos;
    stream->m_rwSwitchCache = stream->m_readWriteSwitch;
    stream->m_lengthCache = stream->m_highWaterBits;
    if (!stream->skipBits(14))
    {
        stream->setPosition(*reinterpret_cast<io::BSPosition*>(&stream->m_dword3C));
        stream->m_byte38 = false;
        stream->m_highWaterBits = stream->m_lengthCache;
        stream->m_errorCode = 0;
        stream->m_error = false;
        if (budget)
            stream->m_bitLimit = savedLimit;
        unsigned int nothing = 0;
        stream->writeBits(&nothing, 1);
        return 1;
    }
    stream->m_byte38 = false;

    unsigned int written = 0;
    if (m_sendActionCount > 0)
    {
        const int inputIndex = m_sendActions[0].m_inputIndex;
        unsigned int sign = inputIndex < 0 ? 1u : 0u;
        stream->writeBits(&sign, 1);
        unsigned int magnitude = inputIndex < 0
            ? 0u - static_cast<unsigned int>(inputIndex) : static_cast<unsigned int>(inputIndex);
        stream->writeBits(&magnitude, 31);

        for (int i = 0; i < m_sendActionCount; ++i)
        {
            if (!m_sendActions[i].writeToStream(stream))
            {
                Debug(DebugTypeError, "Game/Common/PlayerActionManager.cpp", 129)
                    << formatString("PlayerActionManager failed to write stream size %d numNewActions %d",
                                    (stream->m_highWaterBits >> 3) + ((stream->m_highWaterBits & 7) != 0),
                                    written);
                m_error = 1;
                return 0;
            }
            ++written;
        }
    }

    if (written)
    {
        status.m_streamManagerMask |= 1u << getStreamManagerId();
        stream->setWritePosition(mark);
        unsigned int present = 1;
        stream->writeBits(&present, 1);
        stream->writeBits(&written, 4);
        unsigned int interpolation = m_playerInterpolationTime;
        stream->writeBits(&interpolation, 9);
        stream->resetWritePosition();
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

void PlayerActionManager::handlePacketStatus(PacketStatus&, bool&)
{
}

 
 
 
 
bool PlayerActionManager::processRcvdPlayerActions(int count)
/* RECON: different 33:43963 */ {
    if (!count)
        return false;

     
     
     
     
     
     
     
    ActionBuffer* const buffer = m_player->getActionBuffer();
    const int highWater = m_recvActionHighWater;

    for (int i = 0; i < count; ++i)
    {
        const int inputIndex = m_recvActions[i].m_inputIndex;
        if (inputIndex > highWater)
        {
            m_recvActionHighWater = inputIndex;
            buffer->pushBack(m_recvActions[i]);
        }
        else if (false)
        {
            Debug(DebugTypeError, "Game/Common/PlayerActionManager.cpp", __LINE__)
                << formatString("PlayerActionManager ignored old action %d highwater %d",
                                inputIndex, highWater);
        }
    }
    return true;
}
bool PlayerActionManager::processReceivedPacket(io::BitStream* stream)
/* RECON: different 33:16328 */ {
    const unsigned int bitsBefore = stream->getBitPosition();

    unsigned int present = 0;
    stream->readBits(&present, 1);
    if (present != 1)
        return true;                                      

    unsigned int count = 0;
    stream->readBits(&count, 4);                          

    unsigned int interpolationTime = 0;
    stream->readBits(&interpolationTime, 9);
    m_playerInterpolationTime = static_cast<int>(interpolationTime);    
    if (m_player)
        m_player->setInterpolationTime(static_cast<int>(interpolationTime));

    int baseIndex = 0;
    if (count > 0)
    {
        unsigned int sign = 0;
        stream->readBits(&sign, 1);
        unsigned int magnitude = 0;
        stream->readBits(&magnitude, 31);                 
        baseIndex = (sign == 1) ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);
    }

    for (unsigned int i = 0; i < count; ++i)              
    {
        if (!m_recvActions[i].readFromStream(stream))
        {
            m_error = 2;
            return false;                                 
        }
        m_recvActions[i].m_inputIndex = static_cast<int>(i) + baseIndex;
    }

    processRcvdPlayerActions(static_cast<int>(count));
    m_readBits = stream->getBitPosition() - bitsBefore;           
    return true;
}
bool PlayerAction::readFromStream(io::BitStream* stream)
/* RECON: different 33:67094 */ {
    for (int i = 0; i < 6; ++i)                           
    {
        if (stream->readUnsigned(1) == 1)
            m_axis[i] = static_cast<short>(-static_cast<int>(stream->readUnsigned(15)));
        else
            m_axis[i] = static_cast<short>(stream->readUnsigned(15));
    }

    unsigned int maskLow = stream->readUnsigned(32);
    m_buttonMaskLow = maskLow;                            

    unsigned int maskHigh = stream->readUnsigned(9);
    m_buttonMaskHigh = maskHigh;                          

    unsigned int flag = stream->readUnsigned(1);
    m_flag = (flag == 1);                                 

    if (stream->hasError())                               
    {
        stream->clearError();                             
        return false;
    }
    return true;
}
bool PlayerAction::writeToStream(io::BitStream* stream)
/* RECON: different 33:27539 */ {
    for (int i = 0; i < 6; ++i)
    {
        const int axis = m_axis[i];                       
        if (axis < 0)
        {
            stream->writeUnsigned(1, 1);
            stream->writeUnsigned(-axis, 15);
        }
        else
        {
            stream->writeUnsigned(0, 1);
            stream->writeUnsigned(axis, 15);
        }
    }

    stream->writeUnsigned(m_buttonMaskLow, 32);

    stream->writeUnsigned(m_buttonMaskHigh, 9);

    stream->writeBool(m_flag != 0);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

void PlayerActionManager::addRef()  { ++m_refCount; }

 
 
int  PlayerActionManager::getRef()  { return m_refCount; }

 
 
int PlayerActionManager::release()
/* RECON: different 33:10670 */ {
    const int count = --m_refCount;
    if (count == 0)
    {
        delete this;
    }
    return count;
}

 
 
 
void* PlayerActionManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<PlayerActionManager*>(this);
    if (iid == IID_IStreamManager)
        return const_cast<PlayerActionManager*>(this);
    return 0;
}

 
 
 
 
void PlayerActionManager::setConnectionId(int id)    { m_connectionId = id; }         

 
 
 
int  PlayerActionManager::getError()                 { return m_error; }              

 
 
 
int  PlayerActionManager::getConnectionId()          { return m_connectionId; }       

 
 
 
 
int  PlayerActionManager::getStreamManagerId() const { return m_streamManagerId; }    

void PlayerActionManager::setStreamManagerId(int id)
{
    if (m_streamManagerId == -1)                          
        m_streamManagerId = id;
}

}  
}  
