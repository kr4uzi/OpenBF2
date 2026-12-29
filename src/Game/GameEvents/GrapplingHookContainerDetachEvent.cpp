/* RECON: partial 33:295 */ #line 1 "Game/GameEvents/GrapplingHookContainerDetachEvent.cpp"
#include <iostream>
#line 1
#include "GrapplingHookContainerDetachEvent.h"

#include "../IGame.h"                             
#include "../Objects/IObject.h"                   
#include "../Objects/IObjectTemplate.h"           
#include "../Objects/IPlayer.h"                   
#include "../Objects/Game/GrapplingHookRope.h"
#include "../Objects/Game/GrapplingHookRopeContainer.h"
#include "../Objects/Game/Soldier.h"
#include "../../Core/Ids.h"
#include "../../IO/BitStream.h"                   
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

int GEGrapplingHookContainerDetachEvent = 62;

namespace world {
// Static zero vector; its constructor zeroes the fields, so it is initialised
// in this file's static initialisation block next to the iostream init.
Vec3 zeroVec;
}

namespace {
 

 
 
world::ISoldier* soldierInterfaceOf(world::IObject* defaultVehicle)
/* RECON: unverified */ {
    if (!defaultVehicle)
        return 0;
    return static_cast<world::ISoldier*>(static_cast<world::Soldier*>(defaultVehicle));
}

 
 
 
world::GrapplingHookRopeContainer* riddenRopeContainer(world::IPlayer* player)
/* RECON: unverified */ {
    if (!player->getVehicle())                                                 
        return 0;
    if (player->getVehicle()->getTemplate()->getClassID()                      
            != world::CID_GrapplingHookRopeContainerTemplate)
        return 0;
    return static_cast<world::GrapplingHookRopeContainer*>(
        player->getVehicle());                                                 
}

inline Vec3 readPosition(io::BitStream* stream)
/* RECON: unverified */ {
    Vec3 position;
    stream->readBits(&position.x, 32);
    stream->readBits(&position.y, 32);
    stream->readBits(&position.z, 32);
    return position;
}
}  

 
 
GrapplingHookContainerDetachEvent::GrapplingHookContainerDetachEvent(int playerId,
                                                                    const Vec3& position)
    : GameEvent()
/* RECON: different 33:41491 33:64182 */ {
    m_playerId = playerId;
    float px = position.x;
    float py = position.y;
    float pz = position.z;
    m_position.x = px;
    m_position.y = py;
    m_position.z = pz;
}

 
GrapplingHookContainerDetachEvent::GrapplingHookContainerDetachEvent()
    : GameEvent()
/* RECON: unverified */ {
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
}

int GrapplingHookContainerDetachEvent::getType() const
{
    return GEGrapplingHookContainerDetachEvent;
}

 
void GrapplingHookContainerDetachEvent::executeClient()
/* RECON: different 33:65113 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return;

    world::GrapplingHookRopeContainer* container = riddenRopeContainer(player);
    if (!container)
        return;

    world::GrapplingHookRope* rope = container->m_rope;                            
    if (!rope)
        return;

    container->setAbsolutePosition(m_position);                                   
    rope->detachSoldier(soldierInterfaceOf(player->getDefaultVehicle()));
    container->destroy(true);                                                      
}

 
 
bool GrapplingHookContainerDetachEvent::executeServer(int  )
/* RECON: different 33:65946 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);
    if (!player)
        return false;

    world::GrapplingHookRopeContainer* container = riddenRopeContainer(player);
    if (!container)
        return false;

    world::GrapplingHookRope* rope = container->m_rope;
    if (!rope)
        return true;                              

    rope->detachSoldier(soldierInterfaceOf(player->getDefaultVehicle()));
    container->setAbsolutePosition(m_position);                                   
    container->destroy(true);
    return true;
}

 
bool GrapplingHookContainerDetachEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:28070 */ {
    Vec3& position = m_position;

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    position = readPosition(stream);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

 
bool GrapplingHookContainerDetachEvent::serialize(io::BitStream* stream)
/* RECON: different 33:46205 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);
    stream->writeBits(&m_position.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
