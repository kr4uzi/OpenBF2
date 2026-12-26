/* RECON: partial 33:309 */ #line 1 "Game/GameEvents/GrapplingHookCreateEvent.cpp"
#include <iostream>
#line 1
#include "GrapplingHookCreateEvent.h"

#include "../IGame.h"                             
#include "../Objects/IObject.h"                   
#include "../Objects/IObjectTemplate.h"           
#include "../Objects/IPlayer.h"                   
#include "../Objects/Game/GrapplingHookRope.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../../IO/Network/NetworkManager.h"      
#include "../../Scene/Object/PlayerManager.h"     

namespace dice {
namespace hfe {
namespace io { extern NetworkManager* networkManager; }       

namespace {
 
const int GEGrapplingHookCreateEvent = 63;

}  

 
 
GrapplingHookCreateEvent::GrapplingHookCreateEvent(unsigned short ropeNetId, int playerId,
                                                   float field14, Vec3 fieldA, Vec3 fieldB)
    : GameEvent()
    , m_ropeNetId(ropeNetId)                                  
    , m_playerId(playerId)                                    
    , m_field14(field14)                                      
    , m_fieldA(fieldA)                                        
    , m_fieldB(fieldB)                                        
/* RECON: different 33:61857 33:63439 */ {
}

 
GrapplingHookCreateEvent::GrapplingHookCreateEvent()
    : GameEvent()
/* RECON: unverified */ {
    m_fieldA.x = m_fieldA.y = m_fieldA.z = 0.0f;
    m_fieldB.x = m_fieldB.y = m_fieldB.z = 0.0f;
}

int GrapplingHookCreateEvent::getType() const
/* RECON: different 33:33952 */ {
    return GEGrapplingHookCreateEvent;
}

 
 
void GrapplingHookCreateEvent::executeClient()
/* RECON: different 33:56440 */ {
    if (!io::networkManager->getObject(m_ropeNetId))
        return;                                               

    world::IObject* probe = io::networkManager->getObject(m_ropeNetId);         
    if (probe->getTemplate()->getClassID() != world::CID_GrapplingHookRopeTemplate)
        return;

    if (m_playerId == -1)                                     
        return;

    world::GrapplingHookRope* rope = static_cast<world::GrapplingHookRope*>(
        io::networkManager->getObject(m_ropeNetId));                            

    world::IPlayer* player = world::playerManager->getPlayerFromId(m_playerId);    
    if (!player)
        return;

    rope->m_ownerPlayerId = player->getId();
    rope->m_creationScalar = m_field14;
    rope->m_creationPosition = m_fieldA;
    rope->m_creationDirection = m_fieldB;
    rope->initialize();
}

 
bool GrapplingHookCreateEvent::executeServer(int  )
{
    return game->queryInterface(IID_IGameServer) != 0;
}

 
 
 
 
bool GrapplingHookCreateEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:39620 */ {
    int ropeNetId = 0;
    stream->readBits(&ropeNetId, 16);
    m_ropeNetId = static_cast<unsigned short>(ropeNetId);

    int playerId = 0;
    stream->readBits(&playerId, 8);
    m_playerId = playerId;

    stream->readBits(&m_field14, 32);             

    float x = 0.0f, y = 0.0f, z = 0.0f;
    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);
    m_fieldA.x = x;
    m_fieldA.y = y;
    m_fieldA.z = z;

    x = y = z = 0.0f;
    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);
    m_fieldB.x = x;
    m_fieldB.y = y;
    m_fieldB.z = z;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool GrapplingHookCreateEvent::serialize(io::BitStream* stream)
/* RECON: different 33:60303 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int ropeNetId = m_ropeNetId;
    stream->writeBits(&ropeNetId, 16);

    int playerId = m_playerId;
    stream->writeBits(&playerId, 8);

    stream->writeBits(&m_field14, 32);

    stream->writeBits(&m_fieldA.x, 32);
    stream->writeBits(&m_fieldA.y, 32);
    stream->writeBits(&m_fieldA.z, 32);

    stream->writeBits(&m_fieldB.x, 32);
    stream->writeBits(&m_fieldB.y, 32);
    stream->writeBits(&m_fieldB.z, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
