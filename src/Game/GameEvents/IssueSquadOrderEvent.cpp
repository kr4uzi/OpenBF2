/* RECON: partial 33:343 */ #line 1 "Game/GameEvents/IssueSquadOrderEvent.cpp"
#include <iostream>
#line 1
#include "IssueSquadOrderEvent.h"

#include "../../Core/IBase.h"
#include "../../IO/BitStream.h"                   
#include "../GameLogic/SquadManager/ISquadManager.h"  

namespace dice {
namespace hfe {

extern IBase* squadManager;                       

namespace {
 
const int GEIssueSquadOrder = 24;

 
 
const int ORDER_TYPE_SQUAD     = 0;
const int ORDER_TYPE_COMMANDER = 1;
const int ORDER_TYPE_REQUEST   = 2;

inline ISquadManager* squadManagerIface()
/* RECON: unverified */ {
    return static_cast<ISquadManager*>(squadManager);
}
}  

 
 
IssueSquadOrderEvent::IssueSquadOrderEvent()
    : GameEvent()
/* RECON: unverified */ {
    for (int i = 0; i < 3; ++i)
        m_points[i].x = m_points[i].y = m_points[i].z = 0.0f;
}

 
 
IssueSquadOrderEvent::IssueSquadOrderEvent(int teamId, int squadId, SquadOrder* order,
                                           OrderType type)
    : GameEvent()
/* RECON: different 33:34670 33:47513 */ {
    m_squadId = static_cast<unsigned char>(squadId);
    m_teamId = static_cast<unsigned char>(teamId);
    m_orderType = static_cast<unsigned char>(static_cast<int>(type));

    if (!order)
        return;                                   

    m_orderId     = static_cast<unsigned char>(order->orderId);       
    m_targetNetId = order->targetNetId;                               
    m_flag37      = order->flag2C;                                    
    for (int i = 0; i < 3; ++i)
    {
        float x = order->points[i].x;
        float y = order->points[i].y;
        float z = order->points[i].z;
        m_points[i].x = x;
        m_points[i].y = y;
        m_points[i].z = z;
    }
}

int IssueSquadOrderEvent::getType() const
/* RECON: different 33:67707 */ {
    return GEIssueSquadOrder;
}

 
void IssueSquadOrderEvent::logInfo(bool, int) {}

namespace {
 
 
SquadOrder rebuildOrder(unsigned char orderId, unsigned short targetNetId,
                        const Vec3* points, bool flag)
/* RECON: unverified */ {
    SquadOrder order;
    order.orderId     = orderId;
    order.targetNetId = targetNetId;
    order.flag2C      = flag;
    for (int i = 0; i < 3; ++i)
        order.points[i] = points[i];
    return order;
}
}  

 
void IssueSquadOrderEvent::executeClient()
/* RECON: different 33:32119 */ {
    if (!squadManager)
        return;

    SquadOrder order = rebuildOrder(m_orderId, m_targetNetId, m_points, m_flag37);

    if (m_orderType == ORDER_TYPE_SQUAD)
        squadManagerIface()->issueSquadOrder(m_teamId, m_squadId, order, true);
    else if (m_orderType == ORDER_TYPE_COMMANDER)
        squadManagerIface()->issueCommanderOrder(m_teamId, m_squadId, order, true);
    else if (m_orderType == ORDER_TYPE_REQUEST)
        squadManagerIface()->issueRequest(m_teamId, m_squadId, order, true);
}

 
 
bool IssueSquadOrderEvent::executeServer(int connectionId)
/* RECON: different 33:64968 */ {
    if (!squadManager)
        return true;

    const int sender = static_cast<int>(static_cast<unsigned char>(connectionId));    

    const bool isSquadLeader =
        squadManagerIface()->getSquadLeader(m_teamId, m_squadId) == sender;           
    const bool isCommander =
        squadManagerIface()->getCommander(m_teamId) == sender;                        

    SquadOrder order = rebuildOrder(m_orderId, m_targetNetId, m_points, m_flag37);

    if (m_orderType == ORDER_TYPE_SQUAD)
    {
        if (isSquadLeader)
            squadManagerIface()->issueSquadOrder(m_teamId, m_squadId, order, false);
    }
    else if (m_orderType == ORDER_TYPE_COMMANDER)
    {
        if (isCommander)
            squadManagerIface()->issueCommanderOrder(m_teamId, m_squadId, order, false);
    }
    else if (m_orderType == ORDER_TYPE_REQUEST)
    {
        if (isSquadLeader || isCommander)
            squadManagerIface()->issueRequest(m_teamId, m_squadId, order, false);
    }

    return true;
}

 
bool IssueSquadOrderEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:15805 */ {
    int squadId = 0;
    stream->readBits(&squadId, 8);                
    m_squadId = static_cast<unsigned char>(squadId);

    int teamId = 0;
    stream->readBits(&teamId, 8);
    m_teamId = static_cast<unsigned char>(teamId);

    int orderId = 0;
    stream->readBits(&orderId, 8);
    m_orderId = static_cast<unsigned char>(orderId);

    int hasTarget = 0;
    stream->readBits(&hasTarget, 1);
    if (hasTarget == 1)
    {
        int targetNetId = 0;
        stream->readBits(&targetNetId, 16);
        m_targetNetId = static_cast<unsigned short>(targetNetId);
    }
    else
    {
        m_targetNetId = 0;
         
        for (int c = 0; c < 3; ++c)
            for (int p = 0; p < 3; ++p)
                stream->readBits(&(&m_points[p].x)[c], 32);
    }

    int orderType = 0;
    stream->readBits(&orderType, 8);
    m_orderType = static_cast<unsigned char>(orderType);

    int flag37 = 0;
    stream->readBits(&flag37, 1);
    m_flag37 = (flag37 == 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
bool IssueSquadOrderEvent::serialize(io::BitStream* stream)
/* RECON: different 33:29768 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int squadId = m_squadId;
    stream->writeBits(&squadId, 8);

    int teamId = m_teamId;
    stream->writeBits(&teamId, 8);

    int orderId = m_orderId;
    stream->writeBits(&orderId, 8);

    int hasTarget = (m_targetNetId != 0) ? 1 : 0;
    stream->writeBits(&hasTarget, 1);

    if (m_targetNetId != 0)
    {
        int targetNetId = m_targetNetId;
        stream->writeBits(&targetNetId, 16);
    }
    else
    {
        for (int c = 0; c < 3; ++c)
            for (int p = 0; p < 3; ++p)
                stream->writeBits(&(&m_points[p].x)[c], 32);
    }

    int orderType = m_orderType;
    stream->writeBits(&orderType, 8);

    int flag37 = m_flag37 ? 1 : 0;
    stream->writeBits(&flag37, 1);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
