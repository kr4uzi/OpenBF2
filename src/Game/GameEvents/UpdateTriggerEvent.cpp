/* RECON: partial 33:535 */ #line 1 "Game/GameEvents/UpdateTriggerEvent.cpp"
#include <iostream>
#line 1
#include "UpdateTriggerEvent.h"

#include "../IGame.h"                             
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

namespace {
 
const int GEUpdateTrigger = 59;
}  

 
 
 
UpdateTriggerEvent::UpdateTriggerEvent(unsigned int field0C, const Vec3& min, const Vec3& max,
                                       int  , int  )
    : GameEvent()
    , m_field0C(field0C)                                      
    , m_min(min)                                              
    , m_max(max)                                              
    , m_field2C(0)                                            
    , m_field30(0)                                            
/* RECON: different 33:55938 33:64853 */ {
     
     
}

 
UpdateTriggerEvent::UpdateTriggerEvent()
    : GameEvent()
    , m_field0C(0)
    , m_netId(0)
    , m_field2C(0)
    , m_field30(0)
    , m_field34(0)
/* RECON: unverified */ {
    m_min.x = 0.0f; m_min.y = 0.0f; m_min.z = 0.0f;
    m_max.x = 0.0f; m_max.y = 0.0f; m_max.z = 0.0f;
}

int  UpdateTriggerEvent::getType() const /* RECON: different 33:62638 */ { return GEUpdateTrigger; }
void UpdateTriggerEvent::logInfo(bool, int) {}

 
void UpdateTriggerEvent::executeClient()
/* RECON: different 33:50046 */ {
}

 
 
void UpdateTriggerEvent::eventReceivedByRemote(void* node)
/* RECON: different 33:18816 */ {
    game->confirmGhost(*reinterpret_cast<int*>(node), m_netId);    
}

 
bool UpdateTriggerEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:40645 */ {
    int field0C = 0;
    stream->readBits(&field0C, 32);
    m_field0C = static_cast<unsigned int>(field0C);

    int netId = 0;
    stream->readBits(&netId, 16);
    m_netId = static_cast<unsigned short>(netId);

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);
    m_min.x = x; m_min.y = y; m_min.z = z;

    x = 0.0f; y = 0.0f; z = 0.0f;
    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);
    m_max.x = x; m_max.y = y; m_max.z = z;

    int field30 = 0;
    stream->readBits(&field30, 8);
    m_field30 = field30;

    int field2C = 0;
    stream->readBits(&field2C, 8);
    m_field2C = field2C;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
bool UpdateTriggerEvent::serialize(io::BitStream* stream)
/* RECON: different 33:60727 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int field0C = static_cast<int>(m_field0C);
    stream->writeBits(&field0C, 32);

    int netId = m_netId;
    stream->writeBits(&netId, 16);

    stream->writeBits(&m_min.x, 32);
    stream->writeBits(&m_min.y, 32);
    stream->writeBits(&m_min.z, 32);

    stream->writeBits(&m_max.x, 32);
    stream->writeBits(&m_max.y, 32);
    stream->writeBits(&m_max.z, 32);

    int field30 = m_field30;
    stream->writeBits(&field30, 8);

    int field2C = m_field2C;
    stream->writeBits(&field2C, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
