/* RECON: partial 33:193 */ #line 1 "Game/GameEvents/CommanderEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "CommanderEvent.h"

#include "../IGame.h"                             
#include "../../Core/Debug.h"                     
#include "../../Core/IBase.h"
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   
#include "../GameLogic/SquadManager/ISquadManager.h"    

namespace dice {
namespace hfe {

std::string defaultSquadNames[] =
{
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

extern IBase* squadManager;

namespace {
 
const int GECommander = 19;

 
 
 
unsigned int commanderEventIdBits()
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while (((1u << bits) - 1u) < 9u);
    return bits;
}

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);      
}
}  

 
 
CommanderEvent::CommanderEvent(CommanderEventTypes type, int teamId, int playerId)
    : GameEvent()
    , m_commanderEventId(static_cast<int>(type))              
    , m_teamId(static_cast<unsigned char>(teamId))            
    , m_playerId(static_cast<short>(playerId))                
/* RECON: different 33:13026 33:16077 */ {
     
    if (m_commanderEventId == 3 && m_playerId == -1 && squadManager)
        squadManagerIface()->getCommander(m_teamId);                      
}

int CommanderEvent::getType() const
/* RECON: different 33:20511 */ {
    return GECommander;
}

 
 
void CommanderEvent::executeClient()
/* RECON: different 33:42783 */ {
    switch (m_commanderEventId)
    {
    case 0:
    case 1:
    case 2:
    case 4:
        break;                                    

    case 3:
        if (squadManager)
            squadManagerIface()->setCommander(m_teamId, m_playerId);    
        break;

    case CESoldierView:                           
        Debug(DEBUGTYPE_6, "Game/GameEvents/CommanderEvent.cpp", 106, "")
            << "CESoldierView should not be executed on client";
        break;

    case CEOverheadView:                          
        Debug(DEBUGTYPE_6, "Game/GameEvents/CommanderEvent.cpp", 111, "")
            << "CEOverheadView should not be executed on client";
        break;

    default:                                      
        Debug(DEBUGTYPE_6, "Game/GameEvents/CommanderEvent.cpp", 116, "")
            << m_commanderEventId << " is an unknown type.";
        break;
    }
}

 
 
 
bool CommanderEvent::executeServer(int connectionId)
/* RECON: different 33:64999 */ {
    if (!game->queryInterface(IID_IGameServer))
        return false;

    if (!squadManager)
        return false;

    if (connectionId != m_playerId)
        return false;

    const bool isCommander =
        squadManagerIface()->getCommander(m_teamId)                     
            == static_cast<unsigned char>(connectionId);                     

    switch (m_commanderEventId)
    {
    case 4:
        if (squadManager)
            squadManagerIface()->applyForCommander(m_teamId, m_playerId);
        break;

    case 0:
        if (squadManager)
            squadManagerIface()->acceptCommander(m_teamId, m_playerId);             
        break;

    case 1:
        if (squadManager)
            squadManagerIface()->declineCommander(m_teamId, m_playerId);            
        break;

    case 2:
        if (squadManager && isCommander)
            squadManagerIface()->resignCommander(m_teamId);                         
        break;

    case 3:
        break;                                    

    case CESoldierView:                           
        if (squadManager)
            squadManagerIface()->setCommanderToSoldierMode(connectionId);           
        break;

    case CEOverheadView:                          
        if (squadManager && isCommander)
            squadManagerIface()->setCommanderToOverheadCamMode(connectionId);       
        break;

    case 8:
        if (squadManager && isCommander)
        {
            squadManagerIface()->setCommanderOverheadCamZoomMode(connectionId,
                                                        m_teamId != 0);                  
        }
        break;

    default:                                      
    {
        Debug(DEBUGTYPE_6, "Game/GameEvents/CommanderEvent.cpp", 197, "")
            << m_commanderEventId << " is an unknown type.";
        break;
    }
    }

    return true;
}

 
bool CommanderEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:53163 */ {
    int commanderEventId = 0;
    stream->readBits(&commanderEventId, commanderEventIdBits());
    m_commanderEventId = commanderEventId;

    int teamId = 0;
    stream->readBits(&teamId, 8);
    m_teamId = static_cast<unsigned char>(teamId);

    int negative = 0;
    stream->readBits(&negative, 1);

    int magnitude = 0;
    stream->readBits(&magnitude, 15);
    m_playerId = static_cast<short>((negative == 1) ? -magnitude : magnitude);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool CommanderEvent::serialize(io::BitStream* stream)
/* RECON: different 33:49054 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int commanderEventId = m_commanderEventId;
    stream->writeBits(&commanderEventId, commanderEventIdBits());

    int teamId = m_teamId;
    stream->writeBits(&teamId, 8);

    if (m_playerId < 0)
    {
        int negative = 1;
        stream->writeBits(&negative, 1);
        int magnitude = -m_playerId;
        stream->writeBits(&magnitude, 15);
    }
    else
    {
        int negative = 0;
        stream->writeBits(&negative, 1);
        int magnitude = m_playerId;
        stream->writeBits(&magnitude, 15);
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
