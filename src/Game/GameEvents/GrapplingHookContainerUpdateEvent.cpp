/* RECON: partial 33:302 */ #line 1 "Game/GameEvents/GrapplingHookContainerUpdateEvent.cpp"
#include "GrapplingHookContainerUpdateEvent.h"

#include "../IGame.h"                             
#include "../Objects/IObject.h"                   
#include "../Objects/IObjectTemplate.h"           
#include "../Objects/IPlayer.h"                   
#include "../Objects/Game/GrapplingHookRope.h"
#include "../Objects/Game/GrapplingHookRopeContainer.h"
#include "../Objects/Game/RopeLink.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../Math/Vec3.h"
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {

namespace {
 
const int GEGrapplingHookContainerUpdateEvent = 61;

 
 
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
}  

 
GrapplingHookContainerUpdateEvent::GrapplingHookContainerUpdateEvent(int playerId, int segmentIndex,
                                                                    float t, float field18)
    : GameEvent()
    , m_playerId(playerId)                                    
    , m_segmentIndex(segmentIndex)                            
    , m_t(t)                                                  
    , m_field18(field18)                                      
{
}

int GrapplingHookContainerUpdateEvent::getType() const
/* RECON: different 33:50210 */ {
    return GEGrapplingHookContainerUpdateEvent;
}

 
void GrapplingHookContainerUpdateEvent::executeClient()
/* RECON: different 33:32592 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return;
    if (player == world::playerManager->getLocalHumanPlayer())                     
        return;

    world::GrapplingHookRopeContainer* container = riddenRopeContainer(player);
    if (!container)
        return;

    world::GrapplingHookRope* rope = container->m_rope;
    world::RopeLink* segment = rope->m_ropeLinks[m_segmentIndex];              
    container->m_segment = segment;
    container->m_segmentIndex = m_segmentIndex;
    container->m_segmentProgress = m_t;
    container->m_eventField18 = m_field18;

    const Vec3* p0 = &segment->m_startParticle->m_position;
    const Vec3* p1 = &segment->m_endParticle->m_position;
    Vec3 scaled;
    scaled.x = (p1->x - p0->x) * m_t;
    scaled.y = (p1->y - p0->y) * m_t;
    scaled.z = (p1->z - p0->z) * m_t;

     
    const Vec3* base = &container->m_segment->m_startParticle->m_position;
    Vec3 position;
    position.x = scaled.x + base->x;
    position.y = scaled.y + base->y;
    position.z = scaled.z + base->z;
    container->setAbsolutePosition(position);                                  
}

 
 
bool GrapplingHookContainerUpdateEvent::executeServer(int  )
/* RECON: different 33:35706 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);
    if (!player)
        return false;

    world::GrapplingHookRopeContainer* container = riddenRopeContainer(player);
    if (!container)
        return false;

    world::GrapplingHookRope* rope = container->m_rope;
    world::RopeLink* segment = rope->m_ropeLinks[m_segmentIndex];              
    container->m_segment = segment;
    container->m_segmentIndex = m_segmentIndex;
    container->m_segmentProgress = m_t;
    container->m_eventField18 = m_field18;

    const Vec3* p0 = &segment->m_startParticle->m_position;
    const Vec3* p1 = &segment->m_endParticle->m_position;
    Vec3 scaled;
    scaled.x = (p1->x - p0->x) * m_t;
    scaled.y = (p1->y - p0->y) * m_t;
    scaled.z = (p1->z - p0->z) * m_t;

    const Vec3* base = &container->m_segment->m_startParticle->m_position;
    Vec3 position;
    position.x = scaled.x + base->x;
    position.y = scaled.y + base->y;
    position.z = scaled.z + base->z;
    container->setAbsolutePosition(position);                                  

    game->sendGameEventToAllPlaying(new GrapplingHookContainerUpdateEvent(
        m_playerId, m_segmentIndex, m_t, m_field18));                              
    return true;
}

 
 
bool GrapplingHookContainerUpdateEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:16908 */ {
    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    int segmentIndex = 0;
    stream->readBits(&segmentIndex, 8);
    m_segmentIndex = segmentIndex;

    stream->readBits(&m_t, 32);
    stream->readBits(&m_field18, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool GrapplingHookContainerUpdateEvent::serialize(io::BitStream* stream)
/* RECON: different 33:24958 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    int segmentIndex = m_segmentIndex;
    stream->writeBits(&segmentIndex, 8);

    stream->writeBits(&m_t, 32);
    stream->writeBits(&m_field18, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
