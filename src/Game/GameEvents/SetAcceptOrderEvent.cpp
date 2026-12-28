/* RECON: partial 33:442 */ #line 1 "Game/GameEvents/SetAcceptOrderEvent.cpp"
#include <iostream>
#include <string>
#line 1
#include "SetAcceptOrderEvent.h"

#include "../../Core/IBase.h"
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

extern int GESetAcceptOrder;

 
 
 
SetAcceptOrderEvent::SetAcceptOrderEvent(int team, int squadId, bool isAccepted,
                                         OrderType orderType, SquadOrderType squadOrderType)
    : GameEvent()
{
    m_squadId = static_cast<unsigned char>(squadId);
    m_team = static_cast<unsigned char>(team);
    m_isAccepted = isAccepted;
    m_orderType = static_cast<unsigned char>(orderType);
    m_squadOrderType = static_cast<unsigned char>(squadOrderType);
}

int  SetAcceptOrderEvent::getType() const { return GESetAcceptOrder; }
void SetAcceptOrderEvent::logInfo(bool, int) {}

 
void SetAcceptOrderEvent::executeClient()
/* RECON: different 33:53455 */ {
    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->setIsAccepted(
            m_team, m_squadId, m_isAccepted,
            static_cast<OrderType>(m_orderType),
            static_cast<SquadOrderType>(m_squadOrderType), true);                  
}

 
 
 
bool SetAcceptOrderEvent::executeServer(int connectionId)
/* RECON: different 33:56037 */ {
    if (!squadManager)
        return true;

    const int squadLeader =
        static_cast<ISquadManager*>(squadManager)->getSquadLeader(m_team, m_squadId);
    const int sender = static_cast<unsigned char>(connectionId);

    const bool isSquadLeader = (squadLeader == sender);
    const bool isCommander =
        (static_cast<ISquadManager*>(squadManager)->getCommander(m_team) == sender);

    if (isSquadLeader || isCommander)
        static_cast<ISquadManager*>(squadManager)->setIsAccepted(
            m_team, m_squadId, m_isAccepted,
            static_cast<OrderType>(m_orderType),
            static_cast<SquadOrderType>(m_squadOrderType), false);                 

    return true;
}

 
bool SetAcceptOrderEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:17295 */ {
    m_squadId = stream->readUnsigned(8);
    m_team = stream->readUnsigned(8);
    m_isAccepted = stream->readBool();
    m_orderType = stream->readUnsigned(8);
    m_squadOrderType = stream->readUnsigned(8);

    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;
}

 
bool SetAcceptOrderEvent::serialize(io::BitStream* stream)
/* RECON: different 33:45667 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int team = m_team;
    stream->writeBits(&team, 8);

    int isAccepted = m_isAccepted ? 1 : 0;
    stream->writeBits(&isAccepted, 1);

    int orderType = m_orderType;
    stream->writeBits(&orderType, 8);

    int squadOrderType = m_squadOrderType;
    stream->writeBits(&squadOrderType, 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
