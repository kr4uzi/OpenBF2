/* RECON: partial 33:4238 */ #line 1 "AI/AIInterface/BFKnowledge/BFSquad.cpp"
 
#include <iostream>
#include "BFSquad.h"
#include "AIPlayer.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Game/GameLogic/SquadManager/ISquadManager.h"
#include "../../../Game/GameLogic/SquadManager/ISquadInfo.h"
#include "../../../Game/GameLogic/SquadManager/SquadOrder.h"
#include "../../../Game/GameEvents/RequestEvent.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../IO/Network/NetworkManager.h"
#include "../../../IO/Network/INetworkable.h"
#include "IAIObject.h"
#include "../SingletonServer.h"    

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

extern ClassManager* classManager;
extern IBase* squadManager;

namespace ai {

 
BFSquad::BFSquad()
{
}

BFSquad::~BFSquad()
{
}

int BFSquad::getNextEmptySquad(int team) const
{
    return static_cast<ISquadManager*>(squadManager)->getFirstUnusedSquad(team);
}

bool BFSquad::joinSquad(int squad, IAIPlayer* player)
{
    const int playerId = player->getId();
    const int side = player->getSide();
    return static_cast<ISquadManager*>(squadManager)->addToSquad(side, squad, playerId);
}

 
int BFSquad::exitSquad(int squad, IAIPlayer* player)
/* RECON: different 33:37483 */ {
    const int playerId = player->getId();
    const int side = player->getSide();
    static_cast<ISquadManager*>(squadManager)->removeFromSquad(side, squad, playerId, false);
    return 0;
}

 
IBFSquad::IBFSquad()
/* RECON: different 33:18086 33:49382 */ {
    if (!CommonSingletonServer::m_iBFSquad)
    {
         
        classManager->registerSimpleSingleton(std::string("IBFSquad"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

 
 
IBFSquad::~IBFSquad()
{
    if (CommonSingletonServer::m_iBFSquad == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IBFSquad"));
        BFSingletonServer::updateStaticMethods();
    }
}

bool BFSquad::isSquadLeader(int squad, IAIPlayer* player)
{
     
#if defined(_MSC_VER)
    const int side = player->getSide();
    const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(side, squad);
    const int playerId = player->getId();
#else
    const int playerId = player->getId();
    const int side = player->getSide();
    const int leader = static_cast<ISquadManager*>(squadManager)->getSquadLeader(side, squad);
#endif
    return playerId == leader;
}

 
 
int BFSquad::assignAsSquadLeader(int squad, IAIPlayer* player)
{
    const int playerId = player->getId();
    const int side = player->getSide();
    return static_cast<ISquadManager*>(squadManager)->setSquadLeader(side, squad, playerId, false);
}

 
 
int BFSquad::retireAsSquadLeader(int squad, IAIPlayer* player)
{
    const int playerId = player->getId();
    if (playerId != static_cast<ISquadManager*>(squadManager)->getSquadLeader(player->getSide(), squad))
        return 1;
    return static_cast<ISquadManager*>(squadManager)->setSquadLeader(player->getSide(), squad, -1, false);
}

 
int BFSquad::issueSquadAttackOrder(const Vec3& position, int a, int b, IAIObject* target)
{
    return issueOrder(position, a, b, target, static_cast<SquadOrderType>(5));
}

 
int BFSquad::issueSquadMoveOrder(const Vec3& position, int a, int b, IAIObject* target)
{
    return issueOrder(position, a, b, target, static_cast<SquadOrderType>(4));
}

 
int BFSquad::issueSquadDefendOrder(const Vec3& position, int a, int b, IAIObject* target)
{
    return issueOrder(position, a, b, target, static_cast<SquadOrderType>(6));
}

 
 
int BFSquad::issueOrder(const Vec3& position, int a, int b, IAIObject* target, SquadOrderType orderType)
/* RECON: different 33:51310 */ {
    SquadOrder order;
    for (int i = 0; i < 3; ++i)
    {
        order.points[i].x = 0.0f;
        order.points[i].y = 0.0f;
        order.points[i].z = 0.0f;
    }
    order.orderId = orderType;
    order.points[0] = position;
    order.targetNetId = 0;
    if (target)
    {
        io::INetworkable* const networkable = target->getObject()->getNetworkable();
        if (networkable)
            order.targetNetId = networkable->m_networkableId;
    }
    static_cast<ISquadManager*>(squadManager)->issueSquadOrder(b, a, order, false);
    return 0;
}

 
void BFSquad::acceptSquadOrder(int, IAIPlayer*)
{
}

void BFSquad::declineSquadOrder(int, IAIPlayer*)
{
}

int BFSquad::acceptCommanderAttackOrder(int squad, IAIPlayer* player)
{
    return acceptCommanderOrder(squad, player, static_cast<SquadOrderType>(5));
}

int BFSquad::acceptCommanderDefendOrder(int squad, IAIPlayer* player)
{
    return acceptCommanderOrder(squad, player, static_cast<SquadOrderType>(6));
}

int BFSquad::acceptCommanderMoveOrder(int squad, IAIPlayer* player)
{
    return acceptCommanderOrder(squad, player, static_cast<SquadOrderType>(4));
}

int BFSquad::acceptCommanderOrder(int squad, IAIPlayer* player, SquadOrderType orderType)
{
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(player->getSide(), squad, true, static_cast<OrderType>(1),
                      orderType, false);
    if (player->getIsAIPlayer())
    {
        RequestEvent* const event =
            new RequestEvent(player->getSide(), squad, static_cast<RequestEvent::RequestTypes>(2));
        event->executeServer(player->getId());
        event->release();
    }
}

int BFSquad::declineCommanderAttackOrder(int squad, IAIPlayer* player)
{
    return declineCommanderOrder(squad, player, static_cast<SquadOrderType>(5));
}

 
 
 
int BFSquad::declineCommanderDefendOrder(int squad, IAIPlayer* player)
{
    return declineCommanderOrder(squad, player, static_cast<SquadOrderType>(6));
}

 
 
int BFSquad::declineCommanderMoveOrder(int squad, IAIPlayer* player)
{
    return declineCommanderOrder(squad, player, static_cast<SquadOrderType>(4));
}

 
int BFSquad::declineCommanderOrder(int squad, IAIPlayer* player, SquadOrderType orderType)
{
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(player->getSide(), squad, false, static_cast<OrderType>(1),
                      orderType, false);
    if (player->getIsAIPlayer())
    {
        RequestEvent* const event =
            new RequestEvent(player->getSide(), squad, static_cast<RequestEvent::RequestTypes>(3));
        event->executeServer(player->getId());
        event->release();
    }
}

 
 
 
int BFSquad::requestNewCommanderOrder(int squad, IAIPlayer* player)
{
    if (player->getIsAIPlayer())
    {
        RequestEvent* const event =
            new RequestEvent(player->getSide(), squad, static_cast<RequestEvent::RequestTypes>(1));
        event->executeServer(player->getId());
        event->release();
    }
}

 
 
 
world::IObject* BFSquad::getCommanderOrder(int a, int b, Vec3& position, IAIObject*)
/* RECON: different 33:47786 */ {
    ISquadInfo* const info = static_cast<ISquadManager*>(squadManager)->getSquadInfo(a, b);
    SquadOrder* const order = info->getCommanderOrders();
    const Vec3 point = order->points[0];
    position = point;
    world::IObject* const object = io::networkManager->getObject(order->targetNetId);
    return object;
}

world::IObject* BFSquad::getSquadOrder(int a, int b, Vec3& position, IAIObject*)
/* RECON: different 33:67750 */ {
    ISquadInfo* const info = static_cast<ISquadManager*>(squadManager)->getSquadInfo(a, b);
    SquadOrder* const order = info->getSquadOrders();
    const Vec3 point = order->points[0];
    position = point;
    world::IObject* const object = io::networkManager->getObject(order->targetNetId);
    return object;
}

}  
}  
}  
