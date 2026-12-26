/* RECON: partial 33:316 */ #line 1 "Game/GameEvents/GrapplingHookUpdateEvent.cpp"
#include <iostream>
#line 1
#include "GrapplingHookUpdateEvent.h"

#include "../IGame.h"                             
#include "../Objects/IObject.h"                   
#include "../Objects/IObjectTemplate.h"           
#include "../Objects/Game/GrapplingHookRope.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/NetworkManager.h"      
#include "../../Math/Vec3.h"
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {
namespace io { extern NetworkManager* networkManager; }       

namespace {
 
}

int GEGrapplingHookUpdateEvent = 64;

namespace {

 
 
const float ROPE_VECTOR_SCALE = 1000.0f;

 
 
 
}  

 
 
namespace world {
Vec3 zeroVec(0.0f, 0.0f, 0.0f);
}

GrapplingHookUpdateEvent::GrapplingHookUpdateEvent()
    : GameEvent()
    , m_ropeNetId(0)
    , m_segmentIndex(0)
    , m_flag28(false)
/* RECON: unverified */ {
    m_start.x = m_start.y = m_start.z = 0.0f;
    m_end.x   = m_end.y   = m_end.z   = 0.0f;
}

int GrapplingHookUpdateEvent::getType() const
{
    return GEGrapplingHookUpdateEvent;
}

 
 
void GrapplingHookUpdateEvent::executeClient()
/* RECON: different 33:36260 */ {
    if (!io::networkManager->getObject(m_ropeNetId))
        return;                                               

    world::IObject* probe = io::networkManager->getObject(m_ropeNetId);
    if (probe->getTemplate()->getClassID() != world::CID_GrapplingHookRopeTemplate)
        return;

    world::GrapplingHookRope* rope = static_cast<world::GrapplingHookRope*>(
        io::networkManager->getObject(m_ropeNetId));

    world::IPlayer* owner =
        world::playerManager->getPlayerFromId(rope->m_ownerPlayerId);                   
    if (!owner)
        return;
    if (owner == world::playerManager->getLocalHumanPlayer())                              
        return;

    world::RopeParticle& segment = rope->m_particles[m_segmentIndex];           
    segment.m_previousPosition = m_end;                                         
    segment.m_position = m_start;                                               
    segment.m_eventFlag = m_flag28;                                             
}

 
bool GrapplingHookUpdateEvent::executeServer(int  )
/* RECON: different 33:66076 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    if (!io::networkManager->getObject(m_ropeNetId))
        return false;

    world::IObject* probe = io::networkManager->getObject(m_ropeNetId);
    if (probe->getTemplate()->getClassID() != world::CID_GrapplingHookRopeTemplate)
        return false;

    world::GrapplingHookRope* rope = static_cast<world::GrapplingHookRope*>(
        io::networkManager->getObject(m_ropeNetId));
    world::RopeParticle& segment = rope->m_particles[m_segmentIndex];           
    segment.m_previousPosition = m_end;                                         
    segment.m_position = m_start;                                               
    segment.m_eventFlag = m_flag28;                                             

    GrapplingHookUpdateEvent* relay = new GrapplingHookUpdateEvent;
    relay->m_ropeNetId    = m_ropeNetId;
    relay->m_segmentIndex = m_segmentIndex;
    relay->m_start        = m_start;
    relay->m_end          = m_end;
    relay->m_flag28       = m_flag28;
    game->sendGameEventToAllPlaying(relay);                                     

    return true;
}

 
bool GrapplingHookUpdateEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:20316 */ {
    int ropeNetId = 0;
    stream->readBits(&ropeNetId, 16);
    m_ropeNetId = static_cast<unsigned short>(ropeNetId);

    int segmentIndex = 0;
    stream->readBits(&segmentIndex, 8);
    m_segmentIndex = static_cast<unsigned char>(segmentIndex);

    m_start = stream->readCompressedVector(stream->getCompressionVector(), ROPE_VECTOR_SCALE);
    m_end   = stream->readCompressedVector(stream->getCompressionVector(), ROPE_VECTOR_SCALE);

    int flag = 0;
    stream->readBits(&flag, 1);
    m_flag28 = (flag == 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
 
bool GrapplingHookUpdateEvent::serialize(io::BitStream* stream)
/* RECON: different 33:28422 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int ropeNetId = m_ropeNetId;
    stream->writeBits(&ropeNetId, 16);

    int segmentIndex = m_segmentIndex;
    stream->writeBits(&segmentIndex, 8);

    if (stream->hasCompressionVector())
    {
        stream->writeCompressedVector(m_start, stream->getCompressionVector(), ROPE_VECTOR_SCALE);
    }
    else
    {
        int selector = 0;                         
        stream->writeBits(&selector, 2);
        stream->writeBits(&m_start.x, 32);
        stream->writeBits(&m_start.y, 32);
        stream->writeBits(&m_start.z, 32);
    }

    if (stream->hasCompressionVector())
    {
        stream->writeCompressedVector(m_end, stream->getCompressionVector(), ROPE_VECTOR_SCALE);
    }
    else
    {
        int selector = 0;
        stream->writeBits(&selector, 2);
        stream->writeBits(&m_end.x, 32);
        stream->writeBits(&m_end.y, 32);
        stream->writeBits(&m_end.z, 32);
    }

    int flag = m_flag28 ? 1 : 0;
    stream->writeBits(&flag, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
