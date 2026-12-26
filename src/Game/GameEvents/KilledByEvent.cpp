/* RECON: partial 33:365 */ #line 1 "Game/GameEvents/KilledByEvent.cpp"
#include <iostream>
#line 1
#include "KilledByEvent.h"

#include <cstring>                                

#include "../IGame.h"                             
#include "../GameLogic/Player.h"                  
#include "../Objects/IObject.h"                   
#include "../Objects/IObjectTemplate.h"           
#include "../Objects/IPlayer.h"                   
#include "../Objects/ObjectLayoutAccess.h"         
#include "../Objects/GameLogicComp/IArmorGLComp.h"  
#include "../../Core/EventManager.h"              
#include "../../Core/IBase.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
const int GEKilledBy = 21;

 
const unsigned int NOTIFY_KILLED_BY = 3u;

 
const float LAST_HIT_DIRECTION_SCALE = 1000.0f;

}  

 
 
 
KilledByEvent::KilledByEvent()
    : GameEvent()
/* RECON: unverified */ {
    memset(&m_data, 0, sizeof(m_data));
}

int KilledByEvent::getType() const
/* RECON: different 33:50774 */ {
    return GEKilledBy;
}

 
 
 
void KilledByEvent::executeClient()
/* RECON: different 33:17189 */ {
    eventManager->postEvent(ECGameLogic, NOTIFY_KILLED_BY, &m_data, 0.0f);         

    world::IPlayer* found =
        world::playerManager->getPlayerFromId(m_data.victimPlayerId);              
    world::IPlayer* victim = getPlayer(found);                                     
    if (!victim)
        return;

    world::IObject* vehicle = victim->getVehicle();                                
    if (!vehicle)
        return;

    if (vehicle->getTemplate()->getClassID() != world::CID_SoldierTemplate)
        return;

     
    world::IArmorGLComp* armor = static_cast<world::IArmorGLComp*>(
        world::object_detail::LayoutAccess::armorComponent(vehicle));              

    armor->setLastHitBoneIndex(m_data.lastHitBoneIndex, true);                     
    armor->setLastHitDirection(m_data.lastHitDirection, true);                     
}

 
 
bool KilledByEvent::executeServer(int  )
{
    return game->queryInterface(IID_IGameServer) != 0;
}

 
bool KilledByEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:13031 */ {
    int killerPlayerId = 0;
    stream->readBits(&killerPlayerId, 8);
    m_data.killerPlayerId = static_cast<unsigned char>(killerPlayerId);

    int victimPlayerId = 0;
    stream->readBits(&victimPlayerId, 8);
    m_data.victimPlayerId = static_cast<unsigned char>(victimPlayerId);

    int isKillerPlayerAlive = 0;
    stream->readBits(&isKillerPlayerAlive, 1);
    m_data.isKillerPlayerAlive = (isKillerPlayerAlive == 1);

    int field04 = 0;
    stream->readBits(&field04, 16);
    m_data.field04 = static_cast<unsigned short>(field04);

    int someObjTemplateId = 0;
    stream->readBits(&someObjTemplateId, 32);
    m_data.someObjTemplateId = static_cast<unsigned int>(someObjTemplateId);

    int vehicleTemplateId = 0;
    stream->readBits(&vehicleTemplateId, 32);
    m_data.vehicleTemplateId = static_cast<unsigned int>(vehicleTemplateId);

    int lastHitBoneIndex = 0;
    stream->readBits(&lastHitBoneIndex, 8);
    m_data.lastHitBoneIndex = static_cast<unsigned char>(lastHitBoneIndex);

    m_data.lastHitDirection =
        stream->readCompressedVector(stream->getCompressionVector(),
                                     LAST_HIT_DIRECTION_SCALE);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
bool KilledByEvent::serialize(io::BitStream* stream)
/* RECON: different 33:52666 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int killerPlayerId = m_data.killerPlayerId;
    stream->writeBits(&killerPlayerId, 8);

    int victimPlayerId = m_data.victimPlayerId;
    stream->writeBits(&victimPlayerId, 8);

    int isKillerPlayerAlive = m_data.isKillerPlayerAlive ? 1 : 0;
    stream->writeBits(&isKillerPlayerAlive, 1);

    int field04 = m_data.field04;
    stream->writeBits(&field04, 16);

    int someObjTemplateId = static_cast<int>(m_data.someObjTemplateId);
    stream->writeBits(&someObjTemplateId, 32);

    int vehicleTemplateId = static_cast<int>(m_data.vehicleTemplateId);
    stream->writeBits(&vehicleTemplateId, 32);

    int lastHitBoneIndex = m_data.lastHitBoneIndex;
    stream->writeBits(&lastHitBoneIndex, 8);

    if (stream->hasCompressionVector())
    {
        stream->writeCompressedVector(m_data.lastHitDirection,
                                      stream->getCompressionVector(),
                                      LAST_HIT_DIRECTION_SCALE);
    }
    else
    {
        int selector = 0;                         
        stream->writeBits(&selector, 2);
        stream->writeBits(&m_data.lastHitDirection.x, 32);
        stream->writeBits(&m_data.lastHitDirection.y, 32);
        stream->writeBits(&m_data.lastHitDirection.z, 32);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
