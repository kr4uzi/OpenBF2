#line 1 "Game/GameEvents/SetAcceptOrderEvent.cpp"
#include "SetAcceptOrderEvent.h"

#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"                   
#include "../GameLogic/SquadManager/ISquadManager.h"  

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GESetAcceptOrder = 27;

}  

 
 
 
SetAcceptOrderEvent::SetAcceptOrderEvent(int team, int squadId, bool isAccepted,
                                         OrderType orderType, SquadOrderType squadOrderType)
    : GameEvent()
    , m_team(static_cast<unsigned char>(team))                                     
    , m_squadId(static_cast<unsigned char>(squadId))                               
    , m_isAccepted(isAccepted)                                                     
    , m_orderType(static_cast<unsigned char>(static_cast<int>(orderType)))         
    , m_squadOrderType(static_cast<unsigned char>(static_cast<int>(squadOrderType)))   
{
}

int  SetAcceptOrderEvent::getType() const { return GESetAcceptOrder; }
void SetAcceptOrderEvent::logInfo(bool, int) {}

 
void SetAcceptOrderEvent::executeClient()
{
    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->setIsAccepted(
            m_team, m_squadId, m_isAccepted,
            static_cast<OrderType>(m_orderType),
            static_cast<SquadOrderType>(m_squadOrderType), true);                  
}

 
 
 
bool SetAcceptOrderEvent::executeServer(int connectionId)
{
    if (!squadManager)
        return true;

    const int sender = static_cast<unsigned char>(connectionId);    

    const bool isSquadLeader =
        (static_cast<ISquadManager*>(squadManager)->getSquadLeader(m_team, m_squadId) == sender);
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
{
    int squadId = 0;
    stream->readBits(&squadId, 8);
    m_squadId = static_cast<unsigned char>(squadId);

    int team = 0;
    stream->readBits(&team, 8);
    m_team = static_cast<unsigned char>(team);

    int isAccepted = 0;
    stream->readBits(&isAccepted, 1);
    m_isAccepted = (isAccepted == 1);

    int orderType = 0;
    stream->readBits(&orderType, 8);
    m_orderType = static_cast<unsigned char>(orderType);

    int squadOrderType = 0;
    stream->readBits(&squadOrderType, 8);
    m_squadOrderType = static_cast<unsigned char>(squadOrderType);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool SetAcceptOrderEvent::serialize(io::BitStream* stream)
{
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
