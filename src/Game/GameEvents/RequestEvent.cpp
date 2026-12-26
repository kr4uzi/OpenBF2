/* RECON: partial 33:434 */ #line 1 "Game/GameEvents/RequestEvent.cpp"
#include <iostream>
#line 1
#include "RequestEvent.h"

#include <cstring>                                

#include "../IGame.h"                             
#include "../IGameLogic.h"                        
#include "../../AI/AIInterface/AIInstance.h"      
#include "../../Core/EventManager.h"              
#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"                   
#include "../GameLogic/SquadManager/ISquadManager.h"  

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GERequest = 50;

 
const unsigned int NOTIFY_HUD_REQUEST = 25u;
const unsigned int NOTIFY_AI_REQUEST  = 16u;

 
const int REQUEST_TYPE_AI = 1;

 
const int NO_COMMANDER = 255;

 
unsigned int bitsToHold(unsigned int highest)
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while (((1u << bits) - 1u) < highest);
    return bits;
}

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}

 
struct HudRequestBlock                                        
{
    int squadId;                                  
    int hole;                                     
    int requestType;                              
};

 
 
struct AiRequestBlock                                         
{
    int  teamId;                                  
    int  squadId;                                 
    char body[0x28];                              
};
}  

 
RequestEvent::RequestEvent(int teamId, int squadId, RequestTypes type)
    : GameEvent()
    , m_requestType(static_cast<int>(type))                   
    , m_teamId(static_cast<unsigned char>(teamId))            
    , m_squadId(static_cast<unsigned char>(squadId))          
{
}

int RequestEvent::getType() const
/* RECON: different 33:31412 */ {
    return GERequest;
}

 
 
 
bool RequestEvent::executeServer(int connectionId)
/* RECON: different 33:34887 */ {
    HudRequestBlock hud;
    hud.squadId     = m_squadId;                  
    hud.requestType = m_requestType;              

    const int sender = static_cast<int>(static_cast<unsigned char>(connectionId));    

    if (squadManager)
    {
        const bool isSquadLeader =
            squadManagerIface()->getSquadLeader(m_teamId, m_squadId) == sender;         
        const bool isCommander =
            squadManagerIface()->getCommander(m_teamId) == sender;                      

        if (isSquadLeader || isCommander)
        {
            if (squadManagerIface()->getCommander(m_teamId) == NO_COMMANDER)
            {
                eventManager->postEvent(ECHud, NOTIFY_HUD_REQUEST, &hud, 0.0f);         
            }
            else
            {
                PostRemoteEvent* relay = new PostRemoteEvent(ECHud, NOTIFY_HUD_REQUEST,
                                                             false, &hud, 12, 0.0f);
                game->sendGameEventIfConnected(
                    squadManagerIface()->getCommander(m_teamId), relay);                
            }
        }
    }

    if (gameLogic->isServer() && m_requestType == REQUEST_TYPE_AI &&
        ai::g_aiInstance && ai::aiInstance()->isBotsGame())                             
    {
        AiRequestBlock ai;
        memset(ai.body,        0, 0x0C);          
        memset(ai.body + 0x18, 0, 0x0C);          
        ai.teamId  = m_teamId;
        ai.squadId = m_squadId;
        eventManager->postEvent(ECAI, NOTIFY_AI_REQUEST, &ai, 0.0f);                    
    }

    return true;
}

 
 
bool RequestEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:11034 */ {
    int squadId = 0;
    stream->readBits(&squadId, 8);                
    m_squadId = static_cast<unsigned char>(squadId);

    int teamId = 0;
    stream->readBits(&teamId, 8);
    m_teamId = static_cast<unsigned char>(teamId);

    int requestType = 0;
    stream->readBits(&requestType, bitsToHold(4));    
    m_requestType = requestType;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool RequestEvent::serialize(io::BitStream* stream)
/* RECON: different 33:43964 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int teamId = m_teamId;
    stream->writeBits(&teamId, 8);

    int requestType = m_requestType;
    stream->writeBits(&requestType, bitsToHold(4));

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
