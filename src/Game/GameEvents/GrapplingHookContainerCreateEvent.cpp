/* RECON: partial 33:288 */ #line 1 "Game/GameEvents/GrapplingHookContainerCreateEvent.cpp"
#include "GrapplingHookContainerCreateEvent.h"

#include <string>

#include "../IGame.h"                             
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"           
#include "../Objects/IPlayer.h"                   
#include "../Objects/Game/GrapplingHookRope.h"
#include "../Objects/Game/GrapplingHookRopeContainer.h"
#include "../Objects/Game/Soldier.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/NetworkManager.h"      
#include "../../Scene/Object/PlayerManager.h"     
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    

namespace dice {
namespace hfe {
namespace io    { extern NetworkManager* networkManager; }                

namespace {
 
const int GEGrapplingHookContainerCreateEvent = 60;

 
 
const char* const CONTAINER_TEMPLATE_NAME = "GrapplingHookRopeContainer";

}  

 
GrapplingHookContainerCreateEvent::GrapplingHookContainerCreateEvent(int playerId, int ropeNetId,
                                                                    int field14, float field18)
    : GameEvent()
    , m_playerId(playerId)                                    
    , m_ropeNetId(ropeNetId)                                  
    , m_field14(field14)                                      
    , m_field18(field18)                                      
{
}

int GrapplingHookContainerCreateEvent::getType() const
/* RECON: different 33:37141 */ {
    return GEGrapplingHookContainerCreateEvent;
}

 
 
 
void GrapplingHookContainerCreateEvent::executeClient()
/* RECON: different 33:48644 */ {
    if (!io::networkManager->getObject(static_cast<unsigned short>(m_ropeNetId)))
        return;                                               

    if (m_playerId == -1)                                     
        return;

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return;

    world::GrapplingHookRope* rope = static_cast<world::GrapplingHookRope*>(
        io::networkManager->getObject(static_cast<unsigned short>(m_ropeNetId)));  
    if (!rope->m_initialized)                                                      
        return;

    world::IObjectTemplate* containerTemplate =
        world::objectTemplateManager->getTemplate(std::string(CONTAINER_TEMPLATE_NAME));    

    world::GrapplingHookRopeContainer* container =
        static_cast<world::GrapplingHookRopeContainer*>(
            containerTemplate->createObject());                                    
    container->init();                                                             

    world::Soldier* soldier =
        static_cast<world::Soldier*>(player->getDefaultVehicle());                  

    rope->initContainer(container, soldier, m_field14, m_field18);                  
}

 
bool GrapplingHookContainerCreateEvent::executeServer(int  )
/* RECON: unverified 33:44525 */ {
    return game->queryInterface(IID_IGameServer) != 0;
}

 
 
bool GrapplingHookContainerCreateEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:51643 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    int ropeNetId = 0;
    stream->readBits(&ropeNetId, 16);
    m_ropeNetId = ropeNetId;

    int field14 = 0;
    stream->readBits(&field14, 8);
    m_field14 = field14;

    stream->readBits(&m_field18, 32);             

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool GrapplingHookContainerCreateEvent::serialize(io::BitStream* stream)
/* RECON: different 33:13649 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int ropeNetId = m_ropeNetId;
    stream->writeBits(&ropeNetId, 16);

    int field14 = m_field14;
    stream->writeBits(&field14, 8);

    stream->writeBits(&m_field18, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
