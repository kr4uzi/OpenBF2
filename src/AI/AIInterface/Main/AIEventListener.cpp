/* RECON: partial 33:4471 */ #line 1 "AI/AIInterface/Main/AIEventListener.cpp"
#include <iostream>
#include "AIEventListener.h"
#include "../BFKnowledge/AdapterEventArithmetic.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../../../Core/EventManager.h"
#include "../../../Core/Debug.h"                      
#include "../../../Game/Objects/IPlayer.h"           
#include "../SingletonServer.h"                      
#include "../BFKnowledge/BFGame.h"                   
#include "../BFKnowledge/AIPlayerFactory.h"          
#include "../BFKnowledge/IAIObject.h"                
#include "../BFKnowledge/IAIObjectPlugIn.h"          
#include "../Module/BFConsole.h"                     
#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"   
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../AIDLL/AI/Main/AIEventCourier.h"      
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"   
#include "../../AIDLL/AI/AIKnowledge/AIMineManager.h"       
#include "../../../Game/GameServer/ServerSettings.h"   
#include "../../../Scene/Object/PlayerManager.h"       
#include "../../AIDLL/AI/DrawPrimitives/DPManager.h" 

namespace dice {
namespace hfe {

const std::string defaultSquadNames[] =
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

extern EventManager* eventManager;

namespace world {
const Vec3 zeroVec(0.0f, 0.0f, 0.0f);
}

namespace ai {

 
AIEventListener::AIEventListener()
    : m_initialised(true)
    , m_unknown05(false)
{
}

 
 
AIEventListener::~AIEventListener()
{
    for (int i = 0; i <= 23; ++i)
        eventManager->unregisterEvent(static_cast<EventCategory>(3), i);

    eventManager->unregisterEventHandler(static_cast<EventCategory>(2), this);
    eventManager->unregisterEventHandler(static_cast<EventCategory>(3), this);
    eventManager->unregisterEventHandler(static_cast<EventCategory>(1), this);
    eventManager->unregisterEventHandler(static_cast<EventCategory>(0), this);
    eventManager->unregisterEventHandler(static_cast<EventCategory>(5), this);
}

 
 
void AIEventListener::init()
{
    m_initialised = true;

    eventManager->registerEventHandler(static_cast<EventCategory>(2), this, 0);
    eventManager->registerEventHandler(static_cast<EventCategory>(3), this, 0);
    eventManager->registerEventHandler(static_cast<EventCategory>(1), this, 0);
    eventManager->registerEventHandler(static_cast<EventCategory>(0), this, 0);
    eventManager->registerEventHandler(static_cast<EventCategory>(5), this, 0);

    registerEvents();
}

 
 
void AIEventListener::registerEvents()
{
    for (int i = 0; i <= 23; ++i)
        eventManager->registerEvent(static_cast<EventCategory>(3), i, std::string("ECAIi"));
}

 
 

namespace {

 
 
 
struct SpottedPayload
{
    IAIObject*    aiObject;      
    unsigned char team;          
};
#if defined(_M_IX86)

#endif

 
 
struct SeatPayload
{
    IAIObject* object;    
    IAIObject* other;     
    int        team;      
    int        playerId;  
    int        flag;      
};

 
struct KilledPayload
{
    int        a;         
    int        b;         
    IAIObject* object;    
};

 
struct ObjectPlayerPayload
{
    IAIObject* object;    
    int        playerId;  
};

 
struct IntObjectPayload
{
    int        value;     
    IAIObject* object;    
};

 
struct RadioPayload
{
    int message;          
    int a;                
    int b;                
};

 
 
struct CommanderRequestPayload
{
    int            type;         
    unsigned short unknown04;    
    Vec3           unknown08[3]; 
    unsigned char  unknown2C;    
    int            a;            
    int            b;            
    Vec3           position;     
};


#if defined(_M_IX86)


#endif

IAIInformationCourier* informationCourier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

IAIEventCourier* eventCourier()
/* RECON: unverified */ {
    return BFSingletonServer::m_iaiEventCourier;
}

 
 
void returnArmament(IAIObject* object)
/* RECON: unverified */ {
    object->resetArmament();                                          
#if DEDICATED && !defined(_MSC_VER)
    const unsigned int first=object->getHandle(1);  
    informationCourier()->resetArmament(first);
    const unsigned int second=object->getHandle(2);
    informationCourier()->resetArmament(second);
#else
    informationCourier()->resetArmament(object->getHandle(1));       
    informationCourier()->resetArmament(object->getHandle(2));
#endif
}

}  

void AIEventListener::handleEvent(EventCategory category,
                                  unsigned int  id,
                                  EventNode*     ,
                                  void*         userData)
/* RECON: different 33:28573 */ {
    IAIEventCourier* const courier = BFSingletonServer::m_iaiEventCourier;

    switch ((int)category)
    {
     
    case 0:
        if (id == 1)
        {
             
            const int state = *static_cast<const int*>(userData);
            if (state == 1)
                eventCourier()->eventGameStart();
            else if (state == 2)
                eventCourier()->event_roundEnd();
        }
        else if (id == 6)
        {
             
             
            if (courier)
                eventCourier()->event_worldReset();
        }
        else if (id == 8)
        {
 
            const int* const p = static_cast<const int*>(userData);

            const int playerId = p[0];

#if DEDICATED && !defined(_MSC_VER)
            world::IPlayer* const switched=world::playerManager->getPlayerFromId(playerId);  
            if (switched==world::playerManager->getLocalHumanPlayer()
                && world::playerManager->getNumberOfHumanPlayers()==1)
#else
            if (world::playerManager->getPlayerFromId(playerId)
                    == world::playerManager->getLocalHumanPlayer()
                && world::playerManager->getNumberOfHumanPlayers() == 1)
#endif
            {
#if DEDICATED && !defined(_MSC_VER)
                const float ratio=serverSettings->getTeamRatioPercent();  
                serverSettings->m_teamRatioPercent=adapter_event_arithmetic::switchTeamRatio(ratio);
#else
                serverSettings->m_teamRatioPercent =
                    static_cast<float>(1.0f / (serverSettings->getTeamRatioPercent() * 0.0099999998f)
                                       * 100.0f);
#endif
            }

            eventCourier()->event_playerSwitchSides(p[1], playerId);
            return;
        }
        return;

     
    case 1:
        {
            world::IPlayer* const player = static_cast<world::IPlayer*>(userData);
            if (id == 2)
            {
                 
                if (!m_unknown05 || player->getIsAIPlayer())
#if DEDICATED && !defined(_MSC_VER)
                {
                    const int playerId=player->getId();  
                    eventCourier()->eventPlayerDisconnect(playerId);
                }
#else
                    eventCourier()->eventPlayerDisconnect(player->getId());
#endif
            }
            else if (id == 4)
            {
#if DEDICATED && !defined(_MSC_VER)
                const bool isAI=player->getIsAIPlayer();  
                eventCourier()->eventPlayerCreated(isAI);
#else
                eventCourier()->eventPlayerCreated(player->getIsAIPlayer());
#endif
            }
            else if (id == 6)
            {
#if DEDICATED && !defined(_MSC_VER)
                const int playerId=player->getId();  
                eventCourier()->eventPlayerSpawned(playerId);
#else
                eventCourier()->eventPlayerSpawned(player->getId());
#endif
            }
            else if (id == 10)
            {
#if DEDICATED && !defined(_MSC_VER)
                eventCourier()->event_freeCameraFire(*static_cast<const bool*>(userData));  
#else
                eventCourier()->event_freeCameraFire(*static_cast<const int*>(userData) != 0);
#endif
            }
        }
        return;

     
    case 3:
        switch (id)
        {
        case 4u:
             
            if (static_cast<const IAISettings*>(CommonSingletonServer::m_iaiSettings)->getDraw())
            {
                eventCourier()->eventDrawDebug();
                static_cast<IDPManager*>(CommonSingletonServer::m_iDPManager)->drawAll();
            }
            else
            {
                static_cast<IDPManager*>(CommonSingletonServer::m_iDPManager)->nodrawUpdate();
            }
            return;

        case 8u:
            {
                 
                const int* const p = static_cast<const int*>(userData);
                if (p[1] == 5)
                    eventCourier()->event_recievedAttackCommanderOrder(p[0]);
                else if (p[1] == 6)
                    eventCourier()->event_recievedDefendCommanderOrder(p[0]);
                else if (p[1] == 4)
                    eventCourier()->event_recievedMoveCommanderOrder(p[0]);
            }
            return;

        case 9u:
            {
                 
                const int* const p = static_cast<const int*>(userData);
                if (p[1] == 5)
                    eventCourier()->event_recievedAttackSquadOrder(p[0]);
                else if (p[1] == 6)
                    eventCourier()->event_recievedDefendSquadOrder(p[0]);
                else if (p[1] == 7)
                    eventCourier()->event_receivedRepairSquadOrder(p[0]);
                else if (p[1] == 4)
                    eventCourier()->event_recievedMoveSquadOrder(p[0]);
            }
            return;

        case 0xBu:
            {
                const int* const p = static_cast<const int*>(userData);
                eventCourier()->event_botTeamKilled(p[0], p[1]);
            }
            return;

        case 0xCu:
            static_cast<IAIPlayerFactory*>(CommonSingletonServer::m_iaiPlayerFactory)
                ->create(static_cast<world::IPlayer*>(userData));
            return;

        case 0xDu:
            {
                IAIPlayerFactory* const factory =
                    static_cast<IAIPlayerFactory*>(CommonSingletonServer::m_iaiPlayerFactory);
                IAIPlayer* const aiPlayer = factory->getPlayerFromId(
                    static_cast<world::IPlayer*>(userData)->getId());
                if (aiPlayer)
                    factory->destroy(aiPlayer);
            }
            return;

        case 0x10u:
            {
                 
                 
                const int* const p = static_cast<const int*>(userData);
                eventCourier()->event_requestNewOrders(p[1], p[0]);
            }
            return;

        case 0x15u:
            {
                 
                 
                const unsigned int mineId = *static_cast<const unsigned int*>(userData);
                static_cast<IAIMineManager*>(CommonSingletonServer::m_iAIMineManager)
                    ->mineRemoved(mineId);
                eventCourier()->event_mineRemoved(mineId);
            }
            return;

        case 0x16u:
            {
                 
                const SpottedPayload* const payload = static_cast<const SpottedPayload*>(userData);
                eventCourier()->event_enemySpotted(payload->aiObject, payload->team);
            }
            return;

        case 0x17u:
            eventCourier()->event_isRepaired(*static_cast<const int*>(userData));
            return;

         
         
        case 0u:
            {
                const KilledPayload* const p = static_cast<const KilledPayload*>(userData);
                eventCourier()->eventPlayerKilled(p->b, p->a);
                IAIObject* const object = p->object;
                if (object && object->isUnit()                         
                    && object->getUnit()->mustBorrowArmament(object))
                    returnArmament(object);
            }
            return;

         
         
         
         
         
        case 1u:
            {
                const SeatPayload* const p = static_cast<const SeatPayload*>(userData);
                IAIObject* const object = p->object;
                if (!object)
                {
                    if (static_cast<unsigned char>(p->flag))
                        return;
                     
                    Debug(DebugTypeError, "AI/AIInterface/Main/AIEventListener.cpp", 166, "")
                        << "You have tried to enter a vehicle that is not prepared for use with AI."
                           " Game will crash.";
                }
                IAIObject* const primary = object->getPrimaryObject();
                IAIObject* const lender = p->other;
                object->setSide(p->team);
                if (primary)
                {
                    IAIObjectPhysical* const physical = primary->getPhysical();
                    if (physical)
                        physical->enablePhysics(p->team);
                }
                if (lender && object->getUnit() && object->getUnit()->mustBorrowArmament(object))
                {
#if DEDICATED && !defined(_MSC_VER)
                    object->borrowArmament(p->other);  
#else
                    object->borrowArmament(lender);
#endif
                    {
                        const unsigned int borrower = object->getHandle(1);
#if DEDICATED && !defined(_MSC_VER)
                        const unsigned int lenderHandle=lender->getHandle(1);  
                        informationCourier()->borrowArmament(lenderHandle,borrower);
#else
                        informationCourier()->borrowArmament(lender->getHandle(1), borrower);
#endif
                    }
                    {
                        const unsigned int borrower = object->getHandle(2);
#if DEDICATED && !defined(_MSC_VER)
                        const unsigned int lenderHandle=lender->getHandle(2);  
                        informationCourier()->borrowArmament(lenderHandle,borrower);
#else
                        informationCourier()->borrowArmament(lender->getHandle(2), borrower);
#endif
                    }
                }
                if (p->other)
                    p->other->removeFromGrid();
                eventCourier()->eventPlayerEnterVehicle(p->playerId, p->object, p->other);
            }
            return;

         
         
        case 2u:
            {
                const SeatPayload* const p = static_cast<const SeatPayload*>(userData);
                if (static_cast<unsigned char>(p->flag))
                    return;
                IAIObject* const vehicle = p->other;
                IAIObject* const soldier = p->object;
                if (vehicle)
                {
                    if (vehicle->getUnit() && vehicle->getUnit()->mustBorrowArmament(vehicle))
                        returnArmament(vehicle);
                    if (!isOccupiedObject(vehicle, vehicle))
                        vehicle->setSide(0);
                }
                if (soldier)
                    soldier->reInsertInGrid();                        
            }
            return;

         
        case 3u:
            {
                const IntObjectPayload* const p = static_cast<const IntObjectPayload*>(userData);
                eventCourier()->eventPlayerExitVehicle(p->object, p->value);
            }
            return;

         
        case 5u:
            static_cast<IAIObject*>(userData)->update();
            return;

         
        case 6u:
            {
                const ObjectPlayerPayload* const p = static_cast<const ObjectPlayerPayload*>(userData);
                eventCourier()->eventManDown(p->playerId, p->object);
            }
            return;

         
        case 7u:
            {
                const ObjectPlayerPayload* const p = static_cast<const ObjectPlayerPayload*>(userData);
                p->object->update();
                eventCourier()->eventRevived(p->playerId, p->object);
            }
            return;

         
        case 0xAu:
            {
                const RadioPayload* const p = static_cast<const RadioPayload*>(userData);
                AIRadioMessageSettings settings;
                if (BFConsole::m_instance->getAIMessageSettings(p->message, settings))
                    eventCourier()->eventRadioMessage(settings, p->a, p->b);
            }
            return;

         
        case 0xEu:
            {
                IAIObject* const object = static_cast<IAIObject*>(userData);
                if (object && object->getUnit() && object->getUnit()->mustBorrowArmament(object))
                    returnArmament(object);
            }
            return;

         
        case 0xFu:
            {
                const CommanderRequestPayload request = *static_cast<const CommanderRequestPayload*>(userData);
                switch (request.type)
                {
                case 0: eventCourier()->event_receivedArtilleryRequest(request.a, request.b, request.position); break;
                case 1: eventCourier()->event_receivedUavRequest(request.a, request.b, request.position); break;
                case 2: eventCourier()->event_receivedVehicleDropRequest(request.a, request.b, request.position); break;
                case 3: eventCourier()->event_receivedSupplyRequest(request.a, request.b, request.position); break;
                default:
                    Debug(DebugTypeError, "AI/AIInterface/Main/AIEventListener.cpp", 449, "")
                        << "AI received unknown request type: " << request.type;
                    break;
                }
            }
            return;

         
         
        case 0x11u:
            if (static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->isPlaying())
            {
                const IntObjectPayload* const p = static_cast<const IntObjectPayload*>(userData);
                IAIObject* const bridge = p->object;
#if DEDICATED && !defined(_MSC_VER)
                const unsigned int mapId=bridge->getPhysical()->getMapPosId();  
                eventCourier()->event_pathfindingMapIdDestroyed(mapId,0);
#else
                eventCourier()->event_pathfindingMapIdDestroyed(bridge->getPhysical()->getMapPosId(), 0);
#endif
                eventCourier()->event_bridgeDestroyed(bridge, p->value);
            }
            return;

         
        case 0x12u:
            {
                IAIObject* const bridge = static_cast<IAIObject*>(userData);
#if DEDICATED && !defined(_MSC_VER)
                const unsigned int mapId=bridge->getPhysical()->getMapPosId();  
                eventCourier()->event_pathfindingMapIdRestored(mapId);
#else
                eventCourier()->event_pathfindingMapIdRestored(bridge->getPhysical()->getMapPosId());
#endif
                eventCourier()->event_bridgeRepaired(bridge);
            }
            return;

         
        case 0x13u:
            static_cast<IAIObject*>(userData)->reInsertInGrid();
            return;
        case 0x14u:
            static_cast<IAIObject*>(userData)->removeFromGrid();
            return;

        default:
             
            Debug(DebugTypeError, __FILE__, 494, "") << "Unknown and unhandled AIEvent: " << id;
            return;
        }

     
    case 5:
        if (id == 2)
        {
            if (CommonSingletonServer::m_iaiGame)
                static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->setIsPrecaching(true);
        }
        else if (id == 6)
        {
             
            m_unknown05 = true;
        }
        else if (id == 7)
        {
            if (CommonSingletonServer::m_iaiGame)
                static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->setIsPrecaching(false);
            eventCourier()->event_levelLoaded();
        }
        return;

     
    default:
        return;
    }
}
}  
}  
}  
