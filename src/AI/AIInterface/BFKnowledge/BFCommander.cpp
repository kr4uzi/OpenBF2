/* RECON: partial 33:4230 */ #line 1 "AI/AIInterface/BFKnowledge/BFCommander.cpp"
 

#include "BFCommander.h"

#include "IAIObject.h"
#include "AIPlayer.h"
#include "../../../IO/Network/INetworkable.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/GameLogic/SquadManager/SquadOrder.h"
#include "../../../Game/Objects/Game/ArtilleryHandler.h"    
#include "../../../Game/GameEvents/ArtilleryEvent.h"         
#include "../../../Game/GameEvents/UAVEvent.h"
#include "../../../Game/GameEvents/SupplyDropEvent.h"
#include "../../../Game/GameEvents/DropVehicleEvent.h"
#include "../../../Game/GameLogic/GameLogic.h"
#include "../../../Game/GameLogic/VoiceMessages.h"
#include "../../../Game/GameLogic/SquadManager/ISquadManager.h"
#include "../../../Core/EventManager.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../SingletonServer.h"    

namespace dice {
namespace hfe {

extern ClassManager* classManager;
extern IBase* squadManager;                       

namespace ai {

namespace {
 
void playCommanderMessage(int team, const char* name)
/* RECON: unverified */ {
    int messageId = 0, voiceId = 0, filterId = 0;
    bool found;
    {
        const std::string filter("");
        const std::string voice("commander");
        const std::string message(name);
        found = static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->namesToIds(
            &messageId, &voiceId, &filterId, message, voice, filter);
    }
    if (found)
        static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->playRadioMessage(
            team, messageId, voiceId, filterId);
}
}

 
 
IBFCommander::IBFCommander()
/* RECON: different 33:59500 33:64761 */ {
    if (!CommonSingletonServer::m_iBFCommander)
    {
         
        classManager->registerSimpleSingleton(std::string("IBFCommander"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

 
IBFCommander::~IBFCommander()
/* RECON: unverified 33:17401 33:41305 33:44606 */ {
    if (CommonSingletonServer::m_iBFCommander == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IBFCommander"));
        BFSingletonServer::updateStaticMethods();
    }
}

 
BFCommander::BFCommander()
{
}

BFCommander::~BFCommander()
{
}

 
 
int BFCommander::applyAsCommander(IAIPlayer* player)
/* RECON: different 33:67070 */ {
    const int id = player->getId();
    static_cast<ISquadManager*>(squadManager)->applyForCommander(player->getSide(), id);
    return 0;
}

 
int BFCommander::retireAsCommander(IAIPlayer* player)
/* RECON: different 33:33498 */ {
    static_cast<ISquadManager*>(squadManager)->resignCommander(player->getSide());
    return 0;
}

 
 
int BFCommander::giveAttackOrder(const Vec3& position, int a, int b, IAIObject* target)
/* RECON: different 33:33310 */ {
    giveOrder(position, a, b, target, static_cast<SquadOrderType>(5));
    return 0;
}

int BFCommander::giveMoveOrder(const Vec3& position, int a, int b, IAIObject* target)
/* RECON: different 33:21546 */ {
    giveOrder(position, a, b, target, static_cast<SquadOrderType>(4));
    return 0;
}

int BFCommander::giveDefendOrder(const Vec3& position, int a, int b, IAIObject* target)
/* RECON: different 33:23736 */ {
    giveOrder(position, a, b, target, static_cast<SquadOrderType>(6));
    return 0;
}

 
 
 
 
void BFCommander::giveOrder(const Vec3& position, int squadId, int team, IAIObject* target, SquadOrderType type)
/* RECON: different 33:26460 */ {
    SquadOrder order;
    for (int i = 0; i < 3; ++i)
    {
        order.points[i].x = 0.0f;
        order.points[i].y = 0.0f;
        order.points[i].z = 0.0f;
    }
    order.flag2C = false;
    order.orderId = type;
    order.points[0] = position;
    order.targetNetId = 0;
    if (target)
    {
        io::INetworkable* const networkable = target->getObject()->getNetworkable();
        if (networkable)
            order.targetNetId = static_cast<unsigned short>(networkable->m_networkableId);
    }
    static_cast<ISquadManager*>(squadManager)->issueCommanderOrder(team, squadId, order, false);
}

 
void BFCommander::sendAttackMessage(int team, int  )
/* RECON: different 33:28813 */ {
    playCommanderMessage(team, "attack_position");
}

 
void BFCommander::sendDefendMessage(int team, int  )
/* RECON: different 33:33504 */ {
    playCommanderMessage(team, "defend");
}

 
 
 
 
int BFCommander::fireArtillery(int team, int squadId, Vec2 position)
/* RECON: different 33:12910 */ {
    ArtilleryEvent* const event = new ArtilleryEvent();
    event->m_target = position;
    event->m_artilleryType = ArtilleryEvent::ArtilleryTypeRequestFire;
    event->m_team = static_cast<unsigned char>(team);
    eventManager->postEventNextUpdate(ECGameLogic, 15, static_cast<void*>(event));
    if (squadId != -1)
    {
        static_cast<ISquadManager*>(squadManager)
            ->setIsAccepted(team, squadId, false, static_cast<OrderType>(2),
                            static_cast<SquadOrderType>(0), false);
    }
    return 0;
}

 
void BFCommander::sendUav(int team, int squadId, Vec2 position)
/* RECON: different 33:66175 */ {
    UAVEvent* const event = new UAVEvent(position.x, position.y, team, false);
    eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(1), false);
}

 
void BFCommander::dropSupply(int team, int squadId, Vec2 position)
/* RECON: different 33:12565 */ {
    SupplyDropEvent* const event = new SupplyDropEvent(position.x, position.y, team);
    eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(3), false);
}

 
void BFCommander::dropVehicle(int team, int squadId, Vec2 position)
/* RECON: different 33:19894 */ {
    DropVehicleEvent* const event = new DropVehicleEvent(team, position);
    eventManager->postEventNextUpdate(ECGameLogic, 15, event);
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(2), false);
}

 
void BFCommander::denyArtilleryRequest(int team, int squadId)
/* RECON: different 33:43102 */ {
    playCommanderMessage(team, "artillery_deny");
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(0), false);
}

 
bool BFCommander::gameHasArtillery(int team)
/* RECON: different 33:23535 */ {
    return world::artilleryManager->getHandler(static_cast<unsigned char>(team))->hasArtilleryPieces();
}

 
bool BFCommander::anyArtilleryPiecesLeft(int team)
/* RECON: different 33:51714 */ {
    return world::artilleryManager->getHandler(static_cast<unsigned char>(team))->haveAnyArtillery();
}

 
void BFCommander::ArtilleryUnavailable(int team, int squadId)
/* RECON: different 33:60630 */ {
    playCommanderMessage(team, "artillery_unavailable");
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(0), false);
}

 
void BFCommander::denySupplyRequest(int team, int squadId)
/* RECON: different 33:27764 */ {
    playCommanderMessage(team, "supply_deny");
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(3), false);
}

 
void BFCommander::denyVehicleDropRequest(int team, int squadId)
/* RECON: different 33:21498 */ {
    playCommanderMessage(team, "vehicledrop_deny");
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(2), false);
}

 
void BFCommander::denyUavRequest(int team, int squadId)
/* RECON: different 33:47602 */ {
    playCommanderMessage(team, "uav_deny");
    static_cast<ISquadManager*>(squadManager)->setIsAccepted(
        team, squadId, false, static_cast<OrderType>(2), static_cast<SquadOrderType>(1), false);
}

}  
}  
}  
