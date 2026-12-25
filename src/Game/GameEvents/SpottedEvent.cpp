/* RECON: partial 33:472 */ #line 1 "Game/GameEvents/SpottedEvent.cpp"
#include "SpottedEvent.h"

 
 
#include "../Objects/IObject.h"                   
#include "../Objects/ObjectLayoutAccess.h"
#include "../Python/PyRef.h"
#include "../Python/PythonHost.h"                 
#include "../../AI/AIInterface/AIInstance.h"      
#include "../../Core/EventManager.h"              
#include "../../IO/BitStream.h"                   
#include "../Main/Game.h"                         

namespace dice {
namespace hfe {

extern const int GESpotted;

namespace {

 
 
 
const int SCRIPT_EVENT_SPOTTED = 41;              

 
const unsigned int NOTIFY_AI_SPOTTED = 0x16u;

 
 
 
struct AiSpottedNotification
{
    void*         aiObject;       
    unsigned char team;           
};
}  

 
SpottedEvent::SpottedEvent()
    : GameEvent()
/* RECON: unverified */ {
    m_position.x = 0.0f;                          
    m_position.y = 0.0f;                          
}

int SpottedEvent::getType() const
{
    return GESpotted;
}

 
void SpottedEvent::executeClient()
/* RECON: different 33:26875 */ {
}

 
 
 
bool SpottedEvent::executeServer(int connectionId)
/* RECON: different 33:56730 */ {
    {
        python::PyRef args = python::buildArgs(connectionId);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(SCRIPT_EVENT_SPOTTED),
                                          args.get());
    }

    if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())                        
    {
        world::IObject* target = game->getObjectFromNetworkableId(m_targetNetId);  
        if (target)
        {
            void* aiObject = world::object_detail::LayoutAccess::aiObject(target);    
            if (aiObject)
            {
                AiSpottedNotification note;
                note.aiObject = aiObject;
                note.team     = m_team;
                eventManager->postEvent(ECAI, NOTIFY_AI_SPOTTED, &note, 0.0f);    
            }
        }
    }

    PostRemoteEvent* broadcast = new PostRemoteEvent(
        ECHud,                                    
        static_cast<unsigned int>(m_hudEventId),
        false,
        &m_spotterVehicleNetId,                   
        24,                                       
        0.0f);
    game->sendGameEventToAllPlaying(broadcast);                                   

#if !DEDICATED
     
     
     
     
     
    if (!isDedicated())
        eventManager->postEvent(ECHud, static_cast<unsigned int>(m_hudEventId),
                                &m_spotterVehicleNetId, 0.0f);                     
#endif

    return true;
}

 
bool SpottedEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:60325 */ {
    int spotterVehicleNetId = 0;
    stream->readBits(&spotterVehicleNetId, 16);
    m_spotterVehicleNetId = static_cast<unsigned short>(spotterVehicleNetId);

    int targetNetId = 0;
    stream->readBits(&targetNetId, 16);
    m_targetNetId = static_cast<unsigned short>(targetNetId);

    stream->readBits(&m_position.x, 32);
    stream->readBits(&m_position.y, 32);

    stream->readBits(&m_team, 8);                 

    int vehicleType = 0;
    stream->readBits(&vehicleType, 32);
    m_vehicleType = static_cast<world::VehicleType>(vehicleType);

    int hudEventId = 0;
    stream->readBits(&hudEventId, 32);
    m_hudEventId = hudEventId;

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

 
bool SpottedEvent::serialize(io::BitStream* stream)
/* RECON: different 33:11713 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int spotterVehicleNetId = m_spotterVehicleNetId;
    stream->writeBits(&spotterVehicleNetId, 16);

    int targetNetId = m_targetNetId;
    stream->writeBits(&targetNetId, 16);

    stream->writeBits(&m_position.x, 32);
    stream->writeBits(&m_position.y, 32);

    stream->writeBits(&m_team, 8);                

    int vehicleType = static_cast<int>(m_vehicleType);
    stream->writeBits(&vehicleType, 32);

    int hudEventId = m_hudEventId;
    stream->writeBits(&hudEventId, 32);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}


}  
}  
/* RECON: missing 33:57597 dice::hfe::python::buildArgs */
