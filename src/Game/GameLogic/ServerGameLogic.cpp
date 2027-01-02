/* RECON: partial 33:866 */ #line 1 "Game/GameLogic/ServerGameLogic.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../Platform/NumericPolicyCheck.h"
#endif

 
 
 

#include "ServerGameLogic.h"
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
#include "../../Platform/X87Compat.h"  
#endif

#include <list>
#include <map>
#include <vector>
#include <cstring>
#include <cfloat>

#include "../IGame.h"                              
#include "../Main/Game.h"
#include "../IGameServer.h"                        
#include "../../Core/EventManager.h"               
#include "../../Core/Ids.h"                        
#include "../../Core/System.h"                     
#include "../../AI/AIInterface/AIInstance.h"           
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "GameLogicCollision.h"                    
#include "GameLogicDamage.h"                       
#include "../Objects/IObjectTemplate.h"
#include "../Objects/ObjectLayoutAccess.h"         
#include "../GameEvents/HandlePickupEvent.h"       
#include "../GameEvents/HandleDropEvent.h"         
#include "../Objects/IItemContainerObject.h"        
#include "../../Core/StringUtil.h"                  
#include "../GameEvents/BeginRoundEvent.h"           
#include "SpawnSystem/SpawnManager.h"                 
#include <cmath>                                     
#include "SpawnSystem/SpawnGroup.h"                   
#include "GameLogicExplosion.h"                       
#include "../Python/py/PyArg.h"                       
#include "../IGameLogic.h"                            
#include "CombatAreaManager.h"                        
#include "../../Scene/Object/PlayerManager.h"      
#include "../../Scene/Object/PlayerScoreData.h"    
#include "../Objects/Projectiles/GenericProjectile.h"   
#include "../Objects/IPlayer.h"                    
#include "../Objects/ICameraObject.h"
#include "../Objects/ISoldier.h"                   
#include "../../AI/AIInterface/IAIPlayerCourier.h"  
#include "../../AI/AIInterface/BFKnowledge/IAIObjectPlugIn.h"
#include "../../AI/AIInterface/SingletonServer.h"  
#include "Player.h"                               
#include "../Objects/Game/ControlPoint.h"          
#include "../Objects/Game/ObjectSpawner.h"         
#include "../Objects/Game/SupplyDepot.h"           
#include "../GameServer/ServerVoteManager.h"       
#include "../GameServer/ServerSettings.h"          
#include "../MapList.h"                            
#include "../GameServer/AutoRecorder.h"            
#include "../GameEvents/EndOfRoundEvent.h"         
#include "../GameServer/BanList.h"                 
#include "../GameLogic/ScoreSystem/ScoreManager.h"    
#include "../Objects/SpawnPoint.h"                    
#include "../../Physics/IPhysicsNode.h"               
#include "../Objects/GameLogicComp/IArmorGLComp.h"    
#include "../../Core/SettingsRepostitory.h"           
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "ScoreSystem/TeamScore.h"                    
#include "../../Core/Debug.h"                      
#include "../../Math/Mat4.h"                          
#include "../../Geom/ParticleSystem/ParticleSystemManager.h"  
#include "../Common/GameEvent.h"                   
#include "../GameEvents/PythonCommandEvent.h"       
#include "../GameEvents/MedalEvent.h"               
#include "../GameEvents/RankEvent.h"                
#include "../GameEvents/UnlockEvent.h"              
#include "../GameEvents/RadioMessageEvent.h"        
#include "../Python/PythonHost.h"                  
#include "../Python/PyRef.h"
#include "../../Core/ClassManager.h"
#include "../../IO/Network/NetworkManager.h"       
#include "../../IO/Input/PlayerInput.h"             
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "SquadManager/ISquadManager.h"            
#include "../Objects/IObject.h"                     
#include "../Objects/IWeaponObject.h"               
#include "SquadManager/ISquadInfo.h"               
#include "../Objects/IVehicleHudComp.h"            
#include "../Objects/VehicleHudCompTemplate.h"     
#include "../../Scene/Object/ObjectPredicator.h"    
#include "../Objects/Game/KitTemplate.h"           
#include "../Objects/IItemObject.h"                
#include "../../Scene/Object/ObjectManager.h"      
#include "../Objects/ICameraObject.h"               
#include "../Objects/ObjectTemplate.h"              
#include "../Objects/Game/Soldier.h"                 
#include "../GameServer/ServerInfo.h"               
#include "VoiceMessages.h"                          
#include "../../Physics/MaterialManager.h"          
#include <algorithm>                                
#include "../Objects/ObjectLayoutAccess.h"          
 
#include "../Objects/PlayerControlObjectTemplate.h"   
#include "../Objects/TemplateLeaves.h"                
#include "../Objects/Game/GrapplingHookRope.h"        
#include "../Objects/Game/Zipline.h"                  
#include "../Objects/Game/RopeLink.h"                 
#include "../Objects/Weapons/GenericFireArm.h"        
#include "../Objects/Game/EntryPoint.h"               
#include "../Objects/Game/ArtilleryHandler.h"          
#include "../Objects/Game/CommanderToolsManager.h"     
#include "../Objects/Game/UAVVehicleManager.h"         
#include "../Objects/Game/SupplyDropManager.h"         

namespace dice {
namespace hfe {
extern ClassManager* classManager;

extern IBase* squadManager;                        
extern IBase* spawnManager;                        

namespace world {
extern IBase* scoreManager;                        
extern IBase* materialManager;                     
 
 
 
}  

namespace {

 
 
 
 
struct AiPlayerExitPayload
{
    int playerId;
    void* aiObject;
};
struct AiPlayerVehiclePayload
{
    int team;
    int playerId;
    void* aiObject;
};
#if !defined(_WIN64) && !defined(__LP64__)


#endif


}  

 
 
ServerGameLogic::ServerGameLogic()
    : m_refCount(1),
      m_roundStartTick(-1),
      m_tickCount(0),
      m_startDelay(0.0f),
      m_dword204(0.0f),
      m_defaultTimeToNextAIWave(8.0f),
      m_timeToNextAIWave(0.0f),
      m_roundsPlayed(0),
      m_roundGoing(false),
      m_ticketLossAtEndPerMin(1000.0f),
      m_hitIndicationThreshold(0.02f),
      m_byte268(true),
      m_byte269(false),
      m_unlockAll(false),
      m_byte26B(false),
      m_outputPlayerStats(false),
      m_spawnObjectSpeed(0.0f),
      m_currentLevel(0),
      m_nextLevel(-1),
      m_shouldUpdateTicketSystem(false),
      m_byte28D(true)
{
    *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x3a) = true;

    reset();

    new world::ArtilleryManager();
    new world::CommanderToolsManager();
    new world::UAVVehicleManager();
}



bool ServerGameLogic::init()
{
    io::networkManager->clear();
    GameLogic::init();
    return true;
}

 
bool ServerGameLogic::close()
{
    return false;
}

 
 
void ServerGameLogic::suicide()
/* RECON: different 33:38637 */ {
    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
    if (!player)
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 2376, "")
            << "No local player found.";
        return;
    }
    player->setSuicide(true);
    if (player->getIsAlive())
    {
        world::IObject* object = 0;
        python::PyRef args = python::buildArgs(player, player, object, object, object);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(1), args.get());
    }
    if (player)                                      
        killPlayer(player, true, true);
}

 
 
void ServerGameLogic::printCameraCoordToConsole() const
/* RECON: different 33:24808 */ {
    Vec3 position(0.0f, 0.0f, 0.0f);
    Vec3 rotation(0.0f, 0.0f, 0.0f);
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    if (player)
    {
        world::IObject* const camera = player->getFreeCamera();
        if (camera)
        {
            Mat4 transform;
            transform = camera->getAbsoluteTransformation();
            float z, x, y;
            getRotationZXY(transform, z, x, y);
            rotation = Vec3(-y, -x, -z);
            position.x = transform.m[12];
            position.y = transform.m[13];
            position.z = transform.m[14];
        }
    }
}

 
 
void ServerGameLogic::toggleLocalFreeCamera()
{
    do_toggleFreeCamera(world::playerManager->getLocalHumanPlayer());
}

 
static int stub_5(int*) /* RECON: stub 33:52714 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }  
void ServerGameLogic::moveLocalHumanPlayerToCamera()
{
    char debugText[336];
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    if (!player)
        return;
    world::ICameraObject* const camera = player->getCamera();
    if (!camera)
        return;
    world::IObject* const cameraObject = static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject));
    world::IObject* const vehicle = player->getVehicle();
    if (vehicle)
    {
        vehicle->setAbsoluteTransformation(cameraObject->getAbsoluteTransformation());
        world::IPhysicsNode* const physics = static_cast<world::IPhysicsNode*>(
            world::object_detail::LayoutAccess::physicsNode(vehicle));
        if (physics)
            physics->reset(true);
    }
}

 
 
void ServerGameLogic::moveLocalHumanPlayerToPoint(const Vec3& position)
{
    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
    if (!player)
        return;
    world::IObject* vehicle = player->getVehicle();
    if (!vehicle)
        return;
    vehicle->setAbsolutePosition(position);
    world::IPhysicsNode* physics = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(vehicle));
    if (physics)
        physics->reset(true);
}

 
void ServerGameLogic::moveLocalHumanCameraToPoint(const Vec3& position)
/* RECON: different 33:51317 */ {
    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
    if (!player)
        return;
    world::ICameraObject* camera = player->getCamera();
    if (camera)
        static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject))
            ->setAbsolutePosition(position);
}

 
void ServerGameLogic::do_toggleFreeCamera(world::IPlayer* player)
{
    if (!player)
        return;
    world::IObject* vehicle = player->getVehicle();
     
     
#if defined(_WIN32)
    world::IObject* camera = player->getFreeCamera();
    const Mat4& transformation = vehicle->getAbsoluteTransformation();
#else
    const Mat4& transformation = vehicle->getAbsoluteTransformation();
    world::IObject* camera = player->getFreeCamera();
#endif
    camera->setAbsoluteTransformation(transformation);
    player->toggleFreeCameraEnabled();
}

 
 
int ServerGameLogic::handleGameEventManagerEvent(world::IPlayer*, GameEvent*)
{
    return 0;
}

bool ServerGameLogic::unload()
{
    if (!GameLogic::unload())
        return false;

    eventManager->postEvent(ECGameLogic, 6, 0, 0.0f);
    return true;
}

 
void ServerGameLogic::reset()
/* RECON: different 33:52654 */ {
    m_defaultNumberOfTickets[0] = 50;                 
    m_ticketLossPerMin[0]       = 10.0f;              
    m_ticketLossPerMin[1]       = 10.0f;              
    m_defaultNumberOfTickets[1] = 50;                 
    m_byte240 = false;                                
    m_byte241 = false;                                
    m_ticketChangePerSecond[0]  = 0.0f;               
    m_ticketChangePerSecond[1]  = 0.0f;               
    m_ticketChangeRemainder[0] = 0.0f;                
    m_ticketChangeRemainder[1] = 0.0f;                
    if (!m_ticketLimits[0].empty())                   
        m_ticketLimits[0].clear();
    if (!m_ticketLimits[1].empty())                   
        m_ticketLimits[1].clear();
    m_previousTicketCount[0] = static_cast<int>(m_defaultNumberOfTickets[0]);  
    m_previousTicketCount[1] = static_cast<int>(m_defaultNumberOfTickets[1]);  

    game->sendGameEventToAllPlaying(new PostRemoteEvent(ECGameLogic, 6, true, 0, 0, 0.0f));    
    setGameStatus(GameStatus_PreGame, false, 0.0f);
    GameLogic::reset();
    if (world::artilleryManager)
        world::artilleryManager->reset();
    if (world::CommanderToolsManager::m_instance)
        world::CommanderToolsManager::m_instance->reset();
    if (world::uavVehicleManager)
        world::uavVehicleManager->reset();

    {
        const int zero = 0;
        python::PyRef args = python::buildArgs(zero);                           
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(0), args.get());    
    }

    io::networkManager->regressNetworkableIds();
    int highestUsedNetId = io::networkManager->getHighestUsedNetID();
    game->sendGameEventToAllPlaying(new PostRemoteEvent(ECNetwork, 5, false, &highestUsedNetId, 4, 0.0f));    

    IGameServer* gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (gameServer)
        gameServer->resetConnections();                                         

    m_preGame      = true;                            
    m_firstPlaying = true;                            
    m_firstEndGame = true;                            
    m_byte229 = false;                                
    m_byte228 = false;                                
     
     
     
    reinterpret_cast<world::ScoreManager*>(world::scoreManager)->reset();
}

void ServerGameLogic::update(float deltaTime)
/* RECON: different 33:15405 */ {
    if (!m_isLevelLoaded)                                                       
        return;
    GameLogic::update(deltaTime);
    if (world::artilleryManager)
        world::artilleryManager->update(deltaTime);
    if (world::CommanderToolsManager::m_instance)
        world::CommanderToolsManager::m_instance->update(deltaTime);
    if (world::uavVehicleManager)
        world::uavVehicleManager->update(deltaTime);
    world::supplyDropManager->update();

    int status = m_gameStatus;                                                  
    if (status == GameStatus_EndGame || status == GameStatus_Restart)           
    {
        uEndGame(deltaTime);
        status = m_gameStatus;
    }
    else if (status == GameStatus_Playing)                                      
    {
        uPlaying(deltaTime);                                                    
        status = m_gameStatus;
    }
    if (status == GameStatus_PreGame)                                           
        uPreGame(deltaTime);
    ServerVoteManager::getInstance()->updateKickPlayers();                      
}

static inline world::IScoreManager* scoreBoard()
/* RECON: unverified */ {
    return static_cast<world::IScoreManager*>(world::scoreManager);
}

static inline int compareTickets(int first, int second)
/* RECON: unverified */ {
    if (first > second)
        return 1;
    if (first < second)
        return 2;
    return 0;
}

void ServerGameLogic::uPlayingWinner()
/* RECON: different 33:18618 */ {
    if ((scoreBoard()->getTeamScore(1)->m_tickets > 0
         || scoreBoard()->getTeamScore(2)->m_tickets > 0)
        && scoreBoard()->getTeamScore(1)->m_tickets > 0)
    {
        scoreBoard()->getTeamScore(2);
    }
    const int first = scoreBoard()->getTeamScore(1)->m_tickets;
    const int second = scoreBoard()->getTeamScore(2)->m_tickets;
    const int winner = compareTickets(first, second);
    scoreBoard()->setWinner(static_cast<unsigned char>(winner));
    setGameStatus(static_cast<GameStatus>(2), false, 0.0f);
    if (static_cast<unsigned char>(scoreBoard()->getWinner()))
        scoreBoard()->setVictoryType(3);
    else
        scoreBoard()->setVictoryType(0);
}

 
 
static int stub_16(int*) /* RECON: stub 33:36191 */ { int a[40]; stub_16(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_16(a); } return x+y+z; }  
void ServerGameLogic::setGameStatus(GameStatus status, bool, float delay)
{
    char debugText[320];
    *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x34) = static_cast<int>(status);
    PostRemoteEvent* event = new PostRemoteEvent(ECGameLogic, 1, false, reinterpret_cast<int*>(&status), 4, delay);
    game->sendGameEventToAllConnected(event);                                   
    eventManager->postEvent(ECGameLogic, 1, reinterpret_cast<int*>(&status), delay);
}

 
 
void ServerGameLogic::togglePause()
/* RECON: different 33:60474 */ {
    int status;
    if (m_gameStatus == 4)
        status = m_statusBeforePause;
    else
    {
        m_statusBeforePause = m_gameStatus;
        status = 4;
    }
    setGameStatus(static_cast<GameStatus>(status), true, 0.0f);
    geom::IParticleSystemManager* const particles = geom::asParticleSystemManager(
        classManager->getSingleton(std::string("ParticleSystemManager")));
    if (particles)
        particles->togglePause();
}

 
 
 
void ServerGameLogic::setPause(bool pause)
/* RECON: different 33:63059 */ {
    if (pause != (m_gameStatus == 4))
        togglePause();
}

 
 
 
bool ServerGameLogic::getPause() const
/* RECON: different 33:65166 */ {
    return m_gameStatus == 4;
}


 
 
void ServerGameLogic::setOutputPlayerStats(bool output)
{
    m_outputPlayerStats = output;
}

 
bool ServerGameLogic::getOutputPlayerStats()
{
    return m_outputPlayerStats;
}

 
 
 
void ServerGameLogic::uPlaying(float deltaTime)
/* RECON: different 33:33736 */ {
    if (m_firstPlaying)                                                               
        uFirstPlaying();
    WorldPref::incTickCount(1);

    const BeginRoundState state = getBeginRoundState();                               
    if (state == 0)
    {
        m_roundGoing = true;                                                          
        setBeginRoundState(static_cast<BeginRoundState>(1));                          
        setNextStateChangeAtTick(0);                                                  

        BeginRoundEvent* event = new BeginRoundEvent(getBeginRoundState(),
                                                     getNextStateChangeAtTick(),
                                                     serverSettings->getNoVehicles(), true);
        game->sendGameEventToAllConnected(event);                            

         
         
        std::string mode;
        if (game)
            mode = game->getCurrentMapGameMode();
        if (compareIgnoreCase(mode.c_str(), "gpm_coop") == 0)
            reset();
    }
    else if (state == 1)
    {
        std::string mode;
        if (game)
            mode = game->getCurrentMapGameMode();
        const bool coop = (compareIgnoreCase(mode.c_str(), "gpm_coop") == 0);
        const bool haveAI = (ai::g_aiInstance != 0);                                      

        int needed = serverSettings->getNumPlayersNeededToStart();
        if (coop && needed > serverSettings->getMaxPlayers())
            needed = serverSettings->getMaxPlayers();

        if (world::playerManager->getNumberOfAliveHumanPlayers() >= needed || (haveAI && !coop))
        {
            reset();
            m_startDelay = haveAI ? 0.0f                                              
                                  : static_cast<float>(serverSettings->m_startDelay);
            m_roundGoing = false;
            setBeginRoundState(static_cast<BeginRoundState>(2));
            setNextStateChangeAtTick(static_cast<unsigned int>(30.0f * m_startDelay)
                                     + WorldPref::getTickCount());

            BeginRoundEvent* event = new BeginRoundEvent(getBeginRoundState(),
                                                         getNextStateChangeAtTick(),
                                                         serverSettings->getNoVehicles(), true);
            game->sendGameEventToAllConnected(event);                            
        }
    }
    else if (state == 2)
    {
        m_startDelay -= deltaTime;
        if (m_startDelay < 0.0f)
        {
            m_startDelay = 0.0f;
            m_roundGoing = true;
            m_roundStartTick = WorldPref::getTickCount();                             
            setBeginRoundState(static_cast<BeginRoundState>(3));

            if (serverSettings->m_timeLimit <= 0)
                setNextStateChangeAtTick(0);
            else
                setNextStateChangeAtTick(WorldPref::getTickCount()
                                         + 30 * serverSettings->m_timeLimit);

        BeginRoundEvent* event = new BeginRoundEvent(getBeginRoundState(),
                                                     getNextStateChangeAtTick(),
                                                     serverSettings->getNoVehicles(), true);
        game->sendGameEventToAllConnected(event);                            

             
             
            {
                IGameServer* gameServer = 0;
                if (game)
                    gameServer = static_cast<IGameServer*>(
                        game->queryInterface(IID_IGameServer));                   
                if (gameServer && gameServer->getAutoRecorder())                  
                    gameServer->getAutoRecorder()->roundStarted();
            }
        }
    }
    else if (state == 3)
    {
         
        if (ai::g_aiInstance
            || world::playerManager->getNumberOfPlayers() >= serverSettings->getNumPlayersNeededToStart())
        {
            if (m_tickCount)                                                          
                m_tickCount = 0;
        }
        else
        {
            if (!m_tickCount)
                m_tickCount = WorldPref::getTickCount();                              

            const unsigned int restartTicks =
                static_cast<unsigned int>(30.0f * serverSettings->m_notEnoughPlayersRestartDelay);
            if (restartTicks
                && restartTicks + m_tickCount < static_cast<unsigned int>(WorldPref::getTickCount()))
            {
                const int arg = 0;
                python::PyRef args = python::buildArgs(arg);
                python::pythonHost()->handleEvent(static_cast<ScriptEvent>(27), args.get());
            }
        }

         
        const unsigned int limitTicks = 30 * serverSettings->m_timeLimit;
        if (limitTicks)
        {
            if (m_roundStartTick != -1
                && limitTicks + m_roundStartTick < static_cast<unsigned int>(WorldPref::getTickCount()))
            {
                const int arg = 0;
                python::PyRef args = python::buildArgs(arg);
                python::pythonHost()->handleEvent(static_cast<ScriptEvent>(27), args.get());
            }
        }
    }

     
    world::playerManager->updatePlayers(deltaTime);                                   
    uPlayingSpawning(deltaTime);
    world::GameLogicExplosion::serverUpdateExplosionDamage();
    uPlayingInsideGameArea(deltaTime);

#if !DEDICATED
     
     
    if (!isLightmapRenderingNode())
#endif
    if (getBeginRoundState() == 3 && m_shouldUpdateTicketSystem)                      
        uPlayingTicketSystem(deltaTime);

#if !defined(_WIN32)
     
     
     
     
    static const bool roundTrace = std::getenv("BF2_ROUND_TRACE") != 0;
    if (roundTrace)
    {
        static int lastState = -1;
        static unsigned int lastTick = 0;
        const int now = static_cast<int>(getBeginRoundState());
        const unsigned int tick = static_cast<unsigned int>(WorldPref::getTickCount());
        if (now != lastState || (now == 3 && tick - lastTick >= 900))
        {
            std::fprintf(stderr,
                         "[round] state %d -> %d tick %u aliveHumans %d players %d needed %d "
                         "tickets %u/%u ai %d\n",
                         lastState, now, tick, world::playerManager->getNumberOfAliveHumanPlayers(),
                         world::playerManager->getNumberOfPlayers(),
                         serverSettings->getNumPlayersNeededToStart(), getNumberOfTickets(1),
                         getNumberOfTickets(2), ai::g_aiInstance != 0 ? 1 : 0);
            lastState = now;
            lastTick = tick;
        }
    }
#endif
}


 
 
 
void ServerGameLogic::playEffect(Vec3, const world::IObjectTemplate*, Vec3)
/* RECON: different 33:54080 */ {
}

 
 
 
static std::map<unsigned int, unsigned int> m_startTicketsPerSetup[2];

world::IObject* ServerGameLogic::spawnObject(const std::string&, Vec3, Vec3, int)
{
    return 0;
}


 
 
 
world::IObject* ServerGameLogic::spawnObject(const world::IObjectTemplate* objectTemplate, Vec3 position,
                                             Vec3 rotation, int team)
{
    return game->createObjectOnAllClients(objectTemplate, position, rotation, true, 0, team);    
}

const std::vector<world::IObject*>& ServerGameLogic::spawnMultipleObjects(const world::IObjectTemplate* objectTemplate, int count) // [CHOSEN, not recovered] placed after spawnObject to keep matches
/* RECON: different 33:13625 */ {
    static std::vector<world::IObject*> dummy;       
    dummy.resize(count);
    for (int i = 0; i < count; ++i)
    {
        dummy[i] = game->createObjectOnAllClients(objectTemplate, Vec3(), Vec3(), true, 0, 0);








    }
    return dummy;
}


 
 
 

 
 
 
 
void ServerGameLogic::uFirstPreGame()
/* RECON: different 33:58934 */ {
    m_preGame = false;                                                          
    std::map<unsigned int, world::IObject*>::iterator it;
    for (it = m_controlPointMap.begin(); it != m_controlPointMap.end(); ++it)
        static_cast<world::ControlPoint*>(it->second)->reset();
    for (it = m_supplyDepotMap.begin(); it != m_supplyDepotMap.end(); ++it)
        static_cast<world::SupplyDepot*>(it->second)->reset();
    for (it = m_objectSpawnerMap.begin(); it != m_objectSpawnerMap.end(); ++it)
        static_cast<world::ObjectSpawner*>(it->second)->reset();
}

void ServerGameLogic::uPreGame(float)
/* RECON: different 33:20361 */ {
    int spawnDelayTicks;

    if (m_preGame)                                                              
        uFirstPreGame();
    setGameStatus(GameStatus_Playing, false, 0.0f);
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    
    std::list<world::IPlayer*>::const_iterator it;
    spawnDelayTicks = static_cast<int>(m_startDelay * 30.0f);
    for (it = players.begin(); it != players.end(); ++it)
    {
        resetPlayerFreeCameraPosition(*it);                                  
        (*it)->setSpawnAtTick(WorldPref::getTickCount() + spawnDelayTicks);
    }
}

void ServerGameLogic::uFirstPlaying()
{
    m_firstPlaying = false;                                                     
}

 
 
void ServerGameLogic::restartMap()
{
    IGameServer* gameServer = game
        ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer))
        : 0;
    if (gameServer && gameServer->getAutoRecorder())                                      
        gameServer->getAutoRecorder()->roundFinished();                                   
    m_roundStartTick = static_cast<unsigned int>(-1);                                     
    setBeginRoundState(static_cast<BeginRoundState>(0));                                  
    reset();                                                                              
}

int ServerGameLogic::getTicketLimitReachedId(unsigned int teamIndex, int tickets)
/* RECON: different 33:34633 */ {
    if (teamIndex > 1)
        return 0;

    std::map<int, int>::iterator it;
    for (it = m_ticketLimits[teamIndex].begin(); it != m_ticketLimits[teamIndex].end(); ++it)
    {
        if (tickets <= it->second && it->second < m_previousTicketCount[teamIndex])
            return -it->first;

        if (tickets <= it->second && it->second < m_previousTicketCount[teamIndex])
            return it->first;
    }
    return 0;
}

 
 
 
 
void ServerGameLogic::uPlayingTicketSystem(float deltaTime)
/* RECON: different 33:30944 */ {
    for (unsigned int teamIndex = 0; teamIndex < 2; ++teamIndex)
    {
        const int team = static_cast<int>(teamIndex + 1);
        const float rate = m_ticketChangePerSecond[teamIndex];
        if (std::fabs(rate) > 0.0f)
        {
            float pending = rate * deltaTime + m_ticketChangeRemainder[teamIndex];

            if (-pending > static_cast<float>(
                    reinterpret_cast<world::ScoreManager*>(world::scoreManager)
                        ->getTeamScore(team)->m_tickets))
            {
                pending = -static_cast<float>(
                    reinterpret_cast<world::ScoreManager*>(world::scoreManager)
                        ->getTeamScore(team)->m_tickets);
            }

            const float rounded = static_cast<float>(
                std::ceil(static_cast<double>(pending)));
            const int whole = static_cast<int>(rounded);
            if (whole < 0)
            {
                reinterpret_cast<world::ScoreManager*>(world::scoreManager)
                    ->getTeamScore(team)->subTicket(-whole);
            }

            m_ticketChangeRemainder[teamIndex] = pending - static_cast<float>(whole);
        }

        const int tickets = reinterpret_cast<world::ScoreManager*>(world::scoreManager)
            ->getTeamScore(team)->m_tickets;
        if (tickets != m_previousTicketCount[teamIndex])
        {
            const int limitReachedId = getTicketLimitReachedId(teamIndex, tickets);
            if (limitReachedId != 0)
            {
                const int oneBasedTeam = team;
                python::PyRef args = python::buildArgs(oneBasedTeam, limitReachedId);
                python::pythonHost()->handleEvent(static_cast<ScriptEvent>(26), args.get());
            }
        }
        m_previousTicketCount[teamIndex] = tickets;
    }
}

void ServerGameLogic::endGame(unsigned int winnerTeam, int victoryType)
/* RECON: different 33:21863 */ {
    if (getGameStatus() == GameStatus_EndGame)                                            
        return;

    world::ScoreManager* const scores = reinterpret_cast<world::ScoreManager*>(world::scoreManager);
    scores->setWinner(static_cast<unsigned char>(winnerTeam));                            
    scores->setVictoryType(static_cast<unsigned char>(victoryType));                      

    EndOfRoundEvent* event = new EndOfRoundEvent(serverSettings->m_roundsPerMap - m_roundsPlayed - 1,
                                                 TicketHistory(m_ticketHistory),        
                                                 static_cast<int>(winnerTeam), victoryType);
    game->sendGameEventToAllConnected(event);                                             

    setGameStatus(GameStatus_EndGame, false, 0.0f);
    killAllPlayers();                                                                     

    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();       
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
        resetPlayerFreeCameraPosition(*it);                                               

    BanList::getInstance()->endOfRound();
}

void ServerGameLogic::uPlayingSpawning(float)
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();

    std::list<world::IPlayer*>::const_iterator it;
    for (it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* player = getPlayer(*it);
        if (player->getIsAlive() || player->getSpawnGroup() <= 0)
            continue;

        ISpawnGroup* group = static_cast<SpawnManager*>(spawnManager)
                                 ->getSpawnGroup(player->getSpawnGroup());
        const bool stale = !group
                        || !group->getActive(player->getIsAIPlayer())
                        || group->getTeam() != player->getTeam()
                        || !group->getSpawnPoint(player->getIsAIPlayer());
        if (stale)
        {
            player->setSpawnGroup(0);

            PostRemoteEvent* event = new PostRemoteEvent(static_cast<EventCategory>(6), 6u,
                                                         false, 0, 0, 0.0f);
            game->sendGameEventIfPlaying(player->getId(), event);
        }
    }

    static int spawnDelay = 2;
    if (spawnDelay == 0)
    {
        for (it = players.begin(); it != players.end(); ++it)
        {
            world::IPlayer* player = getPlayer(*it);

            if (player->getIsAlive() && !player->getIsManDown())
                continue;
            if (player->getSpawnAtTick() > static_cast<unsigned int>(WorldPref::getTickCount()))
                continue;

            if (player->getIsAlive())
            {
                killPlayer(player, true, false);
                if (player->getSpawnAtTick()
                        > static_cast<unsigned int>(WorldPref::getTickCount()) + 1)
                    continue;
            }
            if (player->getSpawnGroup())
                spawnPlayer(player, 0);
        }
        spawnDelay = 2;
    }
    else
        --spawnDelay;
}

void ServerGameLogic::uPlayingInsideGameArea(float deltaTime)
/* RECON: different 33:59688 */ {
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();   

    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* player = *it;

        if (!player->getIsAlive()                                                     
            || CombatAreaManager::getInstance()->isPlayerInside(player))
        {
            static_cast<Player*>(player)->m_timeOutSideWorld = 0.0f;                  
            continue;
        }

        const float outside = player->getTimeOutSideWorld() + deltaTime;              
        const float allowed =
            CombatAreaManager::getInstance()->getTimeAllowedOutside(player->getVehicle());    
        if (outside > allowed)
        {
             
            const float again =
                CombatAreaManager::getInstance()->getTimeAllowedOutside(player->getVehicle());
            const float mult = std::floor(static_cast<double>(outside / again));

            Vec3 direction; direction.x = 0.0f; direction.y = 1.0f; direction.z = 0.0f;
            Vec3 position; position.x = 0.0f; position.y = 0.0f; position.z = 0.0f;

            const float damage =
                CombatAreaManager::getInstance()->getDamage(player->getVehicle()) * deltaTime
                               * mult * mult;

            giveDamage(player->getDefaultVehicle(), damage, 0, 0, 0, -1, 0, 0,        
                       position, direction, -1, false, true, false);                  
        }
        static_cast<Player*>(player)->m_timeOutSideWorld = outside;
    }
}

void ServerGameLogic::uFirstEndGame()
{
    m_firstEndGame = false;                                                     
    m_endOfRoundDelay = static_cast<float>(serverSettings->m_endOfRoundDelay);
        if (m_roundsPlayed == serverSettings->m_roundsPerMap - 1)                   
        m_endOfRoundDelay += static_cast<float>(serverSettings->m_endDelay);
}

 
 
void ServerGameLogic::uEndGame(float deltaTime)
{
    char debugText[336];
    if (m_firstEndGame)                                                         
        uFirstEndGame();
    m_shouldUpdateTicketSystem = false;                                         
    m_endOfRoundDelay -= deltaTime;                                             
    if (m_endOfRoundDelay <= 0.0f)
    {
        m_endOfRoundDelay = 9999.0f;
        const int roundsPerMap = serverSettings->m_roundsPerMap;                
        if (roundsPerMap == -1 || roundsPerMap > ++m_roundsPlayed)
            restartMap();
        else
            loadNextLevel();
    }
}

 
 
 
static inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] helper groups four matrix loads
/* RECON: unverified */ { // [CHOSEN, not recovered] start of chosen row helper
    row[0] = x; // [CHOSEN, not recovered] row helper writes first component
    row[1] = y; // [CHOSEN, not recovered] row helper writes second component
    row[2] = z; // [CHOSEN, not recovered] row helper writes third component
    row[3] = w; // [CHOSEN, not recovered] row helper writes fourth component
} // [CHOSEN, not recovered] end of chosen row helper

static inline bool queryProjectile(world::IObject* object, world::IProjectileObject*& projectile) // [CHOSEN, not recovered] helper returns query success separately
/* RECON: unverified */ { // [CHOSEN, not recovered] start of chosen query helper
    projectile = static_cast<world::IProjectileObject*>(object->queryInterface(world::IID_IProjectileObject)); // [CHOSEN, not recovered] typed output for query helper
    return projectile != 0; // [CHOSEN, not recovered] return success from query helper
} // [CHOSEN, not recovered] end of chosen query helper

void ServerGameLogic::createObject(std::string name)
{
    world::IObjectTemplate* const objectTemplate = world::objectTemplateManager->getTemplate(name); // [CHOSEN, not recovered] local name and const qualifier
    if (!objectTemplate) // [CHOSEN, not recovered] early return for failed lookup
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Unknown object template " << name; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return;
    }

    world::IPlayer* player = world::playerManager->getLocalHumanPlayer(); // [CHOSEN, not recovered] local name retained for player
    if (!player) // [CHOSEN, not recovered] nested fallback for missing player
    {
        if (world::playerManager->getNumberOfPlayers() != 1) // [CHOSEN, not recovered] early return for other counts
            return;
        player = world::playerManager->getPlayers().front(); // [CHOSEN, not recovered] front chosen for first node
    }

    if (player && !player->getVehicle()) // [CHOSEN, not recovered] combined test for vehicle requirement
        return;

    Mat4 transform; // [CHOSEN, not recovered] local matrix name retained
    Vec4* rows = reinterpret_cast<Vec4*>(transform.m); // [CHOSEN, not recovered] view matrix as four rows
    Vec4* row = rows; // [CHOSEN, not recovered] pointer advances during identity loop
    for (int i = 4; i-- != 0; ++row) // [CHOSEN, not recovered] count down four matrix rows
        setRow(&row->x, 0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] clear rows with chosen helper
    transform.m[0] = transform.m[5] = transform.m[10] = transform.m[15] = 1.0f; // [CHOSEN, not recovered] chained stores for identity diagonal
    if (player)
    {
        const Mat4& source = player->getFreeCameraEnabled() // [CHOSEN, not recovered] conditional selects the source transform
            ? player->getFreeCamera()->getAbsoluteTransformation() // [CHOSEN, not recovered] fetch transform within camera arm
            : player->getVehicle()->getAbsoluteTransformation(); // [CHOSEN, not recovered] fetch transform within vehicle arm
        const float* m = source.m; // [CHOSEN, not recovered] read rows via matrix data
        setRow(&rows[0].x, m[0], m[1], m[2], m[3]); // [CHOSEN, not recovered] row helper for grouped copy
        setRow(&rows[1].x, m[4], m[5], m[6], m[7]); // [CHOSEN, not recovered] row helper for grouped copy
        setRow(&rows[2].x, m[8], m[9], m[10], m[11]); // [CHOSEN, not recovered] row helper for grouped copy
        setRow(&rows[3].x, m[12], m[13], m[14], m[15]); // [CHOSEN, not recovered] row helper for grouped copy
    }

    float zDegrees, xDegrees, yDegrees; // [CHOSEN, not recovered] angle names and declaration order
    getRotationZXY(transform, zDegrees, xDegrees, yDegrees);
    const Vec3 rotation(-yDegrees, -xDegrees, -zDegrees); // [CHOSEN, not recovered] constructor for negated angles

    float scale = 10.0f; // [CHOSEN, not recovered] non-soldier distance from existing source
    if (objectTemplate->getClassID() == world::CID_SoldierTemplate) // [CHOSEN, not recovered] separate override for soldier template
        scale = 1.0f;
    const Vec3& forward = *reinterpret_cast<const Vec3*>(&transform.m[8]); // [CHOSEN, not recovered] row cast follows spawnPlayer
    const Vec3 position = forward.scaledBy(scale).plus(transform.getTranslation()); // [CHOSEN, not recovered] vector operations for translated position

    world::IObject* const object = game->createObjectOnAllClients(objectTemplate, position, rotation, true, 0, 0); // [CHOSEN, not recovered] local name and const qualifier
    BF_ASSERT(object); // [CHOSEN, not recovered] removed diagnostic, text guessed
    world::objectManager->setActiveObject(object);

    world::IProjectileObject* projectile; // [CHOSEN, not recovered] typed output for interface query
    if (queryProjectile(object, projectile)) // [CHOSEN, not recovered] query helper supplies interface and test
        projectile->activate();

    if (m_spawnObjectSpeed > 0.0f)
    {
        world::IPhysicsNode* const node = static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(object)); // [CHOSEN, not recovered] typed local via existing accessor
        if (!node) // [CHOSEN, not recovered] return when physics node missing
            return;

        const Mat4& objectTransform = object->getAbsoluteTransformation(); // [CHOSEN, not recovered] reference for object transform
        const Vec3& direction = *reinterpret_cast<const Vec3*>(&objectTransform.m[8]); // [CHOSEN, not recovered] row cast follows spawnPlayer
        node->setPositionalSpeed(Vec3(direction.x * m_spawnObjectSpeed, // [CHOSEN, not recovered] grouped products for speed constructor
                                      direction.y * m_spawnObjectSpeed,
                                      direction.z * m_spawnObjectSpeed));
        node->setPositionalAcceleration(Vec3()); // [CHOSEN, not recovered] separate default constructed zero vector
        node->setRotationalSpeed(Vec3()); // [CHOSEN, not recovered] separate default constructed zero vector
    }
}

 
 
int ServerGameLogic::calcNextMapIndex() const
{
    int next = m_currentLevel + 1;
    if (m_nextLevel >= 0)
        next = m_nextLevel;
    return next % mapList->getMapCount();                                                 
}

void ServerGameLogic::loadNextLevel()
/* RECON: different 33:28255 */ {
    if (!mapList->getMapCount())
        return;

    m_roundStartTick = static_cast<unsigned int>(-1);                                     
    setBeginRoundState(static_cast<BeginRoundState>(0));                                  
    game->unload();                                                                       

    m_currentLevel = calcNextMapIndex();                                                  
    m_nextLevel    = -1;                                                                  
    mapList->setCurrentMap(m_currentLevel, true);
    {
        char message[320];
    }
    const MapList::Entry* entry = mapList->getEntry(
        *reinterpret_cast<const int*>(reinterpret_cast<const char*>(mapList) + 4));
    if (entry)
    {
        settings->stringSet(std::string("GSLoadLevel"), entry->name);                     
        game->loadPath(entry->name);                                                      
    }
    m_roundsPlayed = 0;                                                                   
}

 
void ServerGameLogic::runNextLevel()
/* RECON: different 33:54721 */ {
    if (getGameStatus() == 2)                                                             
        return;

    m_roundsPlayed = serverSettings->m_roundsPerMap - 1;                                  

    const int arg = 0;
    python::PyRef args = python::buildArgs(arg);
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(27), args.get());

    if (getGameStatus() != 2)                                                             
        endGame(0, 0);
}

 
 
 
 
 
 
 
int ServerGameLogic::getNextLevel() const
{
    return calcNextMapIndex();
}

 
void ServerGameLogic::setNextLevel(int index)
/* RECON: different 33:28618 */ {
    m_nextLevel = index;                                                                  
}

 
int ServerGameLogic::getCurrentLevel() const
{
    return m_currentLevel;                                
}

 
 
 
 
 
TicketHistory& ServerGameLogic::getTicketHistory()
{
    return m_ticketHistory;                                                               
}

 
void ServerGameLogic::setTicketHistory(const TicketHistory& history)
{
    m_ticketHistory = history;                                                            
}


namespace {

 
 
 
 
inline unsigned long long inputMask(const io::PlayerInput& input)
/* RECON: unverified */ {
    return input.mappingFlags;
}

inline bool inputPressed(const io::PlayerInput& input, io::PlayerInputMap index)
/* RECON: unverified */ {
    if (!(inputMask(input) & (1ULL << index)))
        return false;
    return input.inputs[index] > 0.5f;
}

 
 
world::IObject* effectiveControlObject(world::IPlayer* player)
/* RECON: unverified */ {
    world::IObject* object = player->getVehicle();                        
    if (object->getTemplate()->getClassID() != world::CID_SoldierTemplate)
    {
        world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        if (pco && pco->isChildSoldierActive())                           
            object = pco->getOccupingObject();                            
    }
    return object;
}

 
 
bool playerHoldsSelectableWeapon(world::IObject* object)
/* RECON: unverified */ {
    if (!object)
        return false;

    world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
        object->queryInterface(world::IID_IPlayerControlObject));
    world::IObject* weapon = pco->getActiveWeapon(0);                     
    if (!weapon)
        return false;

    world::IWeaponObject* weaponObject = static_cast<world::IWeaponObject*>(
        weapon->queryInterface(world::IID_IWeaponObject));
    if (!weaponObject)
        return false;

    return !weaponObject->isUnselectable();                               
}

 
 
world::IPlayerControlObject* controlObjectAtOrAbove(world::IObject* object)
/* RECON: unverified */ {
    for (world::IObject* node = object; node; node = node->getParent())   
    {
        world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
            node->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

}  

namespace world {

 
 
void toggleViewMode(ICameraObject* camera, bool forward)
/* RECON: different 33:35697 */ {
    if (!camera->allowCameraModeCycle())                                  
        return;

    const int start = static_cast<int>(camera->getViewMode());            
    int mode = start;
    bool accepted;
    do
    {
        const int backward = mode - 1;
        ++mode;
        if (!forward)
            mode = backward;
        if (mode >= 8)
            mode = 0;
        if (mode < 0)
            mode = 7;
        accepted = camera->setViewMode(static_cast<CameraViewMode>(mode), 0, false);    
    }
    while (!accepted && mode != start);
}

}  

 
 
 
 
void ServerGameLogic::checkSpecialForcesTriggers(world::IPlayer* player, world::IObject* soldier,
                                                const io::PlayerInput& input)
/* RECON: unverified */ {
    using namespace world;
    std::vector<IObject*> candidates;
    ObjectFlagPredicator gadgetPredicate(0x200);
    std::vector<IObject*>& scratch = objectManager->getObjectTempVector();
    scratch.erase(scratch.begin(), scratch.end());
    Zipline* zipline = 0;
    RopeLink* ropeLink = 0;
    float closestSquared = FLT_MAX;
    const Vec3 soldierPosition = player->getVehicle()->getAbsolutePosition();
    objectManager->getObjectsFromGrid(player->getVehicle()->getAbsolutePosition(),
                                      4.0f, scratch, &gadgetPredicate);
    for (std::size_t i = 0; i < scratch.size(); ++i)
        candidates.push_back(scratch[i]);

    Soldier* currentSoldier = static_cast<Soldier*>(player->getVehicle());
    for (std::vector<IObject*>::iterator it = candidates.begin(); it != candidates.end(); ++it)
    {
        IObject* candidate = *it;
        if (candidate->getTemplate()->getClassID() == CID_ZiplineTemplate)
        {
            float standingHeight = 0.0f;
            if (currentSoldier)
                standingHeight = currentSoldier->getStandingHeight();
            if (std::fabs(candidate->getAbsolutePosition().y - soldierPosition.y) > standingHeight)
                continue;
            const Vec3& position = candidate->getAbsolutePosition();
            const Vec3 delta( position.x - soldierPosition.x, position.y - soldierPosition.y,
                                 position.z - soldierPosition.z );
            const float squared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
            if (closestSquared > squared)
            {
                closestSquared = squared;
                zipline = static_cast<Zipline*>(candidate);
            }
        }
        if ((candidate->getTemplate()->getClassID() == CID_RopeLinkTemplate ||
             candidate->getTemplate()->getClassID() == CID_HookLinkTemplate) &&
            currentSoldier->m_readyToClimbTime <= 0.0f && !inputPressed(input, io::PIAltFire))
        {
            ObjectFlagPredicator obstructionPredicate(0x100);
            IObject* hitObject = 0;
            Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
            Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
            int hitPart;  
            const Vec3& position = candidate->getAbsolutePosition();
            const Vec3 direction( soldierPosition.x - position.x, soldierPosition.y - position.y,
                                     soldierPosition.z - position.z );
            if (!objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                    candidate->getAbsolutePosition(), direction, &obstructionPredicate,
                    true, false, false, false, CID_SoldierTemplate) &&
                static_cast<RopeLink*>(candidate)->m_rope->_float1C0 <= 0.0f)
                ropeLink = static_cast<RopeLink*>(candidate);  
        }
    }

    if (!zipline)
    {
        currentSoldier = static_cast<Soldier*>(player->getVehicle());
        const ZiplineTemplate* ziplineTemplate = static_cast<const ZiplineTemplate*>(
            objectTemplateManager->getTemplate("Zipline"));
        if (currentSoldier && ziplineTemplate)
        {
             
             
            objectManager->getObjectsFromGrid(soldierPosition, ziplineTemplate->m_searchRadius,
                                              scratch, &gadgetPredicate);
            for (std::size_t i = 0; i < scratch.size(); ++i)
                candidates.push_back(scratch[i]);

            float closest = FLT_MAX;
            for (std::vector<IObject*>::iterator it = candidates.begin(); it != candidates.end(); ++it)
            {
                if ((*it)->getTemplate()->getClassID() != CID_ZiplineTemplate)
                    continue;
                Zipline* candidate = static_cast<Zipline*>(*it);
                const Vec3 start = candidate->getAbsolutePosition();
                const Vec3 end = candidate->m_endPoint;
                const Vec3 segment( end.x - start.x, end.y - start.y, end.z - start.z );
                const float lengthSquared = segment.x * segment.x + segment.y * segment.y +
                                            segment.z * segment.z;
                const Vec3 position = currentSoldier->getAbsolutePosition();
                const Vec3 toEnd( end.x - position.x, end.y - position.y, end.z - position.z );
                const float endDistance = std::sqrt(toEnd.x * toEnd.x + toEnd.y * toEnd.y +
                                                    toEnd.z * toEnd.z);
                if (endDistance < 3.0f && closest > endDistance)
                {
                    closest = endDistance;
                    zipline = candidate;
                }
                const float fraction = ((position.x - start.x) * segment.x +
                                        (position.y - start.y) * segment.y +
                                        (position.z - start.z) * segment.z) / lengthSquared;
                 
                 
                if (fraction >= 0.0f && fraction <= 1.0f)
                {
                    const Vec3 projected( start.x + segment.x * fraction,
                                             start.y + segment.y * fraction,
                                             start.z + segment.z * fraction );
                    const Vec3 delta( position.x - projected.x, position.y - projected.y,
                                         position.z - projected.z );
                    const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                                                     delta.z * delta.z);
                    if (distance <= 3.0f && closest > distance)
                    {
                        closest = distance;
                        zipline = candidate;
                    }
                }
            }
        }
    }

    if (zipline)
    {
        currentSoldier = static_cast<Soldier*>(player->getVehicle());
        if (currentSoldier->getKitType() == zipline->_dword180 &&
            !player->getIsManDown() && player->getIsAlive())
        {
            const std::string name = zipline->getTemplate()->getName();
            std::vector<IObject*>& weapons =
                *static_cast<std::vector<IObject*>*>(currentSoldier->getWeapons());
            for (std::vector<IObject*>::iterator it = weapons.begin(); it != weapons.end(); ++it)
            {
                IWeaponObject* weapon = *it ? static_cast<IWeaponObject*>(
                    (*it)->queryInterface(IID_IWeaponObject)) : 0;
                if (!weapon)
                    continue;
                IObjectTemplate* projectile =
                    static_cast<GenericFireArm*>(weapon)->getSecondaryProjectileTemplate();
                if (projectile && projectile->getName() == name)
                {
                    for (int magazine = 0; magazine < weapon->getCurrentNrOfMags(); ++magazine)
                    {
                        const int ammo = weapon->getAmmoInMag(magazine);
                        if (ammo < weapon->getMagSize())
                        {
                            weapon->setAmmoInMag(magazine, ammo + 1);
                            zipline->destroyZipline();
                            break;
                        }
                    }
                }
            }
        }
    }
    if (ropeLink)
    {
        currentSoldier = static_cast<Soldier*>(player->getVehicle());
        if (currentSoldier->getKitType() == ropeLink->_dword14C &&
            !player->getIsManDown() && player->getIsAlive())
        {
            const std::string name = ropeLink->m_rope->getTemplate()->getName();
            std::vector<IObject*>& weapons =
                *static_cast<std::vector<IObject*>*>(currentSoldier->getWeapons());
            for (std::vector<IObject*>::iterator it = weapons.begin(); it != weapons.end(); ++it)
            {
                IWeaponObject* weapon = *it ? static_cast<IWeaponObject*>(
                    (*it)->queryInterface(IID_IWeaponObject)) : 0;
                if (!weapon)
                    continue;
                IObjectTemplate* projectile = weapon->getProjectileTemplate();
                if (projectile && projectile->getName() == name)
                {
                    for (int magazine = 0; magazine < weapon->getCurrentNrOfMags(); ++magazine)
                    {
                        const int ammo = weapon->getAmmoInMag(magazine);
                        if (ammo < weapon->getMagSize())
                        {
                            weapon->setAmmoInMag(magazine, ammo + 1);
                            ropeLink->m_rope->destroyGrapplingHook();
                            break;
                        }
                    }
                }
            }
        }
    }
    if (!zipline && !ropeLink)
        soldier->handleMessage(static_cast<TemplateMessage>(26), player, false);
}

#if !defined(_WIN32)
 
 
static bool entryTraceArmed()
/* RECON: unverified */ {
    static const bool armed = std::getenv("BF2_ENTRY_TRACE") != 0;
    return armed;
}
#define BF2_ENTRY_TRACE(...) do { if (entryTraceArmed()) { std::fprintf(stderr, "[ENTRY] " __VA_ARGS__); \
    std::fputc('\n', stderr); std::fflush(stderr); } } while (0)
#else
#define BF2_ENTRY_TRACE(...) do { } while (0)
#endif

 
 
 
bool ServerGameLogic::reSpawnPlayer(world::IPlayer* player)
/* RECON: different 33:60389 */ {
    if (!player)
        return false;

    const int delayTicks =
        static_cast<int>(serverSettings->getSpawnTime() * 30.0f);    
    player->getVehicle();                                            
    player->setIsManDown(false);                                     
    player->setSpawnAtTick(WorldPref::getTickCount() + delayTicks);  

    if (ai::g_aiInstance && ai::aiInstance()->isInitialized())       
    {
        world::IObject* const vehicle = player->getVehicle();
        AiPlayerVehiclePayload payload;
        payload.team = player->getTeam();                           
        payload.playerId = player->getId();                         
        payload.aiObject = world::object_detail::LayoutAccess::aiObject(vehicle);  
        eventManager->postEvent(ECAI, 0, &payload, 0.0f);
    }

    return GameLogic::killPlayer(player, false, false);              
}

 
 
 
bool ServerGameLogic::selectSpawnGroup(world::IPlayer* player, int group)
{
    if (!player)
        return false;

    player->setSpawnGroup(group);                                    
    return true;
}

bool ServerGameLogic::selectTeam(world::IPlayer* player, int team)
/* RECON: different 33:66591 */ {
    if (!player)
        return false;

     
     
    if (team < 0 || team > 2)
        return false;

     
     
    player->setTeam(team, false);                                   

    {
        python::PyRef args = python::buildArgs(player, m_shouldUpdateTicketSystem);    
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(7), args.get());
    }

    if (team != player->getTeam())                                   
    {
        int payload[2];
        payload[0] = player->getId();                                
        payload[1] = -1;
        PostRemoteEvent* const event = new PostRemoteEvent(
            ECGameLogic, 8, player->getId(), payload, 8, 0.0f);      
        game->sendGameEventIfPlaying(player->getId(), event);        
    }
    return true;
}

 
 
 
 
bool ServerGameLogic::selectKitAndUnlockLevel(world::IPlayer* player, int kit, int unlockLevel)
{
    char scratch[336];

    if (!player)
        return false;


     
     
    
    player->setKit(kit);                                             
    player->setChosenUnlockLevel(kit, player->getTeam(), unlockLevel);
    return true;
}

 
 
 
void ServerGameLogic::handleDrop(world::IObject* item, world::IPlayer* player,
                                 world::IObject* playerVehicle, bool  )
{
    world::IItemContainerObject* container = 0;
    if (playerVehicle)
    {
        container = static_cast<world::IItemContainerObject*>(
            playerVehicle->queryInterface(world::IID_IItemContainerObject));
    }
    container->handleDropOnItem(player, item);              

    HandleDropEvent* const event = new HandleDropEvent(
        static_cast<unsigned char>(player->getId()),
        static_cast<unsigned short>(item->getNetworkable()->m_networkableId),
        static_cast<unsigned short>(playerVehicle->getNetworkable()->m_networkableId),
        item->getAbsolutePosition());
    game->sendGameEventToAllPlaying(event);                 
}

 
 
 
void ServerGameLogic::handlePickup(world::IObject* item, world::IPlayer* player,
                                   world::IObject* playerVehicle, bool  )
/* RECON: different 33:45913 */ {
    world::IItemContainerObject* container = 0;
    if (playerVehicle)
    {
        container = static_cast<world::IItemContainerObject*>(
            playerVehicle->queryInterface(world::IID_IItemContainerObject));
    }
    container->handlePickupOnItem(player, item);           

    HandlePickupEvent* const event = new HandlePickupEvent(
        static_cast<unsigned char>(player->getId()),
        static_cast<unsigned short>(item->getNetworkable()->m_networkableId),
        static_cast<unsigned short>(playerVehicle->getNetworkable()->m_networkableId));
    game->sendGameEventToAllPlaying(event);                

    if (world::object_detail::LayoutAccess::objectTemplate(item)->getClassID()
            == world::CID_KitTemplate)
    {
        python::PyRef args = python::buildArgs(player, item);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(4), args.get());    
    }
}

 
 
 
void ServerGameLogic::checkPlayerTriggers(world::IPlayer* player, world::IObject* vehicle,
                                          io::PlayerInput input, bool flag)
/* RECON: different 33:65573 */ {
     
    if (!player->getIsAlive() &&                                          
        player->getVehicle() != player->getFreeCamera())                  
        return;
    if (player->getOverheadCameraEnabled())                               
        return;

     
    if (inputPressed(input, io::PIUse))
    {
        BF2_ENTRY_TRACE("PIUse p%d holdsSelectable=%d", player->getId(),
                        playerHoldsSelectableWeapon(effectiveControlObject(player)) ? 1 : 0);
        if (!playerHoldsSelectableWeapon(effectiveControlObject(player)))
        {
            toggleEntryPoint(player, true);
            vehicle = player->getVehicle();                               
        }
    }

     
    const bool wasSprinting = player->getSprintState();                   
    const bool wantsSprint  = GameLogic::getIsSprintRequested(input, vehicle);

    player->setSprintStateLastTick(player->getSprintState());             
    player->setSprintState(wantsSprint);                                  
    if (vehicle && player->getSprintState())                              
        vehicle->handleMessage(static_cast<world::TemplateMessage>(wasSprinting ? 41 : 42),
                               player, false);                            

     
    unsigned int fireMask = 0;
    if (inputPressed(input,  io::PIFire)) fireMask |= 1u;
    if (inputPressed(input, io::PIAltFire)) fireMask |= 2u;
    if (inputPressed(input, io::PIFlareFire)) fireMask |= 4u;

    bool firing;
    if (vehicle)
    {
        if (fireMask)
        {
            player->updateFiringState(fireMask, 0);                       
            sendFireMessages(fireMask, player, vehicle, false);
        }
         
         
        if (vehicle->getTemplate()->getClassID() == world::CID_SoldierTemplate &&
            !static_cast<world::Soldier*>(vehicle)->getCanFireWeapon())
            firing = false;
        else
            firing = inputPressed(input, io::PIFire);
    }
    else
    {
        firing = inputPressed(input, io::PIFire);
    }

    player->setFiringState(firing);                                       
    player->setAltFiringState(inputPressed(input, io::PIAltFire));                   
    player->setFlareFiringState(inputPressed(input, io::PIFlareFire));                 

     
    if (!inputPressed(input, io::PIDrop))
    {
         
         
         
         
        m_byte28D = true;                                                 
    }
    else if (vehicle->getTemplate()->getClassID() == world::CID_SoldierTemplate)
    {
         
         
        if (static_cast<world::Soldier*>(vehicle)->isNotFireingOrHaveRecoil())
        {
            if (WorldPref::getWorldTime() - player->getKitTimeStamp() > 2.0)    
            {
                if (vehicle->queryInterface(world::IID_IItemContainerObject))
                    pickUpClosestKit(player, vehicle, 3.0f);
            }
        }

        checkSpecialForcesTriggers(player, vehicle, input);
    }

     
    if (inputPressed(input, io::PIReload) && vehicle)
    {
        vehicle->handleMessage(static_cast<world::TemplateMessage>(10), player, false);
        player->setReloadState();                                         
    }
    if (inputPressed(input, io::PISelectFunc) && player->getVehicle())
    {
        world::IObject* current = player->getVehicle();                   
        current->handleMessage(static_cast<world::TemplateMessage>(12), player, false);
    }

     
     
    selectWeapon(player, vehicle, input, flag);

     
    int seat = 0;
    if      (inputPressed(input, io::PIPositionSelect1)) seat = 1;
    else if (inputPressed(input, io::PIPositionSelect2)) seat = 2;
    else if (inputPressed(input, io::PIPositionSelect3)) seat = 3;
    else if (inputPressed(input, io::PIPositionSelect4)) seat = 4;
    else if (inputPressed(input, io::PIPositionSelect5)) seat = 5;
    else if (inputPressed(input, io::PIPositionSelect6)) seat = 6;
    else if (inputPressed(input, io::PIPositionSelect7)) seat = 7;
    else if (inputPressed(input, io::PIPositionSelect8)) seat = 8;

    if (seat != 0)
    {
        const int requestedPcoId = seat - 1;

         
        world::IPlayerControlObject* rootPco =
            controlObjectAtOrAbove(world::getRootParent(vehicle));
        if (rootPco)
        {
            world::IPlayerControlObject* currentPco = controlObjectAtOrAbove(vehicle);
            const bool blocked = playerHoldsSelectableWeapon(effectiveControlObject(player));

            bool sendSwitchAck = true;
            if (currentPco->getPcoId() != requestedPcoId && !blocked)     
            {
                sendSwitchAck = false;                                    

                std::map<int, world::IPlayerControlObject*>* pcos = rootPco->getPcos();    
                 
                 
                const std::vector<int>* allowed =
                    currentPco->getPcoPosId();                                           

                bool permitted = true;
                if (!allowed->empty())
                    permitted = std::find(allowed->begin(), allowed->end(),
                                          requestedPcoId) != allowed->end();

                std::map<int, world::IPlayerControlObject*>::iterator it =
                    permitted ? pcos->find(requestedPcoId) : pcos->end();

                if (permitted && it != pcos->end())
                {
                    world::IPlayerControlObject* target = it->second;

                    if (!target->isOccupied())                            
                    {
                         
                        static_cast<Player*>(player)->m_worldTime = 0.0f;                   
                        game->exitVehicle(player, true, true);            
                        static_cast<Player*>(player)->m_worldTime = 0.0f;                   
                        game->enterVehicle(player,
                            static_cast<world::IObject*>(
                                target->queryInterface(world::IID_IObject)), false);
                    }
                    else if (!player->getIsAIPlayer())                    
                    {
                         
                         
                        if (player == world::playerManager->getLocalHumanPlayer())
                        {
                            eventManager->postEvent(ECGameLogic, 5, 0, 0.0f);
                        }
                        else
                        {
                            PostRemoteEvent* event =
                                new PostRemoteEvent(ECGameLogic, 5, false, 0, 0, 0.0f);
                            game->sendGameEvent(player->getId(), event);   
                        }

                         
                        world::IPlayer* occupant = target->getOccupingPlayer();    
                        if (occupant && occupant->getIsAIPlayer())
                        {
                            static_cast<Player*>(player)->m_worldTime = 0.0f;
                            game->exitVehicle(player, true, true);

                             
                            ai::IAIObject* aiObject = static_cast<ai::IAIObject*>(
                                world::object_detail::LayoutAccess::aiObject(
                                static_cast<world::IObject*>(
                                    currentPco->queryInterface(world::IID_IObject))));
                            if (aiObject && aiObject->isUnit())
                                aiObject->getUnit()->setLastPlayerPossesionTime(-1000.0);

                            static_cast<Player*>(occupant)->m_worldTime = 0.0f;
                            game->exitVehicle(occupant, true, true);

                            static_cast<Player*>(player)->m_worldTime = 0.0f;
                            game->enterVehicle(player,
                                static_cast<world::IObject*>(
                                    target->queryInterface(world::IID_IObject)), false);

                            static_cast<Player*>(occupant)->m_worldTime = 0.0f;
                            game->enterVehicle(occupant,
                                static_cast<world::IObject*>(
                                    currentPco->queryInterface(world::IID_IObject)), false);
                        }
                        else
                        {
                            sendSwitchAck = true;     
                        }
                    }
                }
            }

             
             
            if (sendSwitchAck)
            {
                PostRemoteEvent* event =
                    new PostRemoteEvent(ECGameLogic, 5, player->getId(), 0, 0, 0.0f);
                game->sendGameEventIfPlaying(player->getId(), event);     
            }
        }
    }

     
    if (player->getVehicle() == player->getDefaultVehicle())              
        return;
    if (!player->getIsAlive())                                            
        return;
    if (player->getIsManDown())                                          
        return;

    if (inputPressed(input, io::PIToggleCameraMode))
    {
         
        if (player->getVehicle() != player->getFreeCamera())
            world::toggleViewMode(player->getCamera(), true);             
    }

    if (inputPressed(input, io::PICameraMode1))
    {
         
        const bool noseCam = player->getCamera()->getViewMode() == 1 &&   
                             serverInfo->m_block.allowNoseCam != 0;
        player->getCamera()->setViewMode(
            static_cast<world::CameraViewMode>(noseCam ? 2 : 1), 0, false);    
    }

    if (inputPressed(input, io::PICameraMode2))
        player->getCamera()->setViewMode(static_cast<world::CameraViewMode>(3), 0, false);
    if (inputPressed(input, io::PICameraMode3))
        player->getCamera()->setViewMode(static_cast<world::CameraViewMode>(4), 0, false);
    if (inputPressed(input, io::PICameraMode4))
        player->getCamera()->setViewMode(static_cast<world::CameraViewMode>(5), 0, false);
}

 
 
 
void ServerGameLogic::toggleEntryPoint(world::IPlayer* playerArg, bool enter)
/* RECON: different 33:49388 */ {
    if (!playerArg)
        return;

    world::IPlayer* const player = getPlayer(playerArg);         

    BF2_ENTRY_TRACE("toggle p%d enter=%d", player->getId(), enter ? 1 : 0);
     
    if (player->getVehicle() == player->getFreeCamera())          
    {
        BF2_ENTRY_TRACE("refused: free camera");
        return;
    }

     
     
    if (player->getVehicle() &&
        world::object_detail::LayoutAccess::objectTemplate(player->getVehicle())->getClassID()
            == world::CID_SoldierTemplate)
    {
        world::IArmorGLComp* const armor = static_cast<world::IArmorGLComp*>(
            world::object_detail::LayoutAccess::armorComponent(player->getVehicle()));    
        if (armor && armor->getStatus())                          
        {
            BF2_ENTRY_TRACE("refused: armor status %d", (int) armor->getStatus());
            return;
        }
    }

     
    if (WorldPref::getWorldTime() - static_cast<Player*>(player)->m_worldTime < 1.0f)      
    {
        BF2_ENTRY_TRACE("refused: cooldown (now %.2f last %.2f)", (double) WorldPref::getWorldTime(),
                        (double) static_cast<Player*>(player)->m_worldTime);
        return;
    }

    world::IObject* vehicle = player->getVehicle();               
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        vehicle->queryInterface(world::IID_IPlayerControlObject));                         
    if (!pco)
    {
        BF2_ENTRY_TRACE("refused: vehicle has no PCO");
        return;
    }

     
     
     
    bool inVehicle = (vehicle != player->getDefaultVehicle());    
    bool proceed   = false;
    if (!inVehicle || pco->allowEnterOtherVehicle())              
        proceed = true;

     
    if (inVehicle)
    {
        if (world::object_detail::LayoutAccess::objectTemplate(vehicle)
                ->queryInterface(world::IID_IPlayerControlObjectTemplate))                 
        {
            if (!pco->isAllowedToExit())                                                   
            {
                game->failedExitVehicle(player->getId());         
            }
            else if (game->exitVehicle(player, true, true))                             
            {
                static_cast<Player*>(player)->m_worldTime = static_cast<float>(WorldPref::getWorldTime());

                 
                if (world::object_detail::LayoutAccess::objectTemplate(player->getVehicle())
                        ->getClassID() == world::CID_SoldierTemplate)
                {
                     
                    world::IPhysicsNode* const from = static_cast<world::IPhysicsNode*>(
                        world::object_detail::LayoutAccess::physicsNode(
                            world::getRootParent(vehicle)));                               
                    if (from)
                    {
                        world::IPhysicsNode* const to = static_cast<world::IPhysicsNode*>(
                            world::object_detail::LayoutAccess::physicsNode(
                                player->getVehicle()));                                    
                        if (to)
                        {
                             
                             
                            const world::IObjectTemplate* const vt =
                                world::object_detail::LayoutAccess::objectTemplate(vehicle);
                            float modifier = 0.7f;                               
                            if (vt->getClassID() == world::CID_PlayerControlObjectTemplate ||
                                vt->getClassID() == world::CID_LadderTemplate)
                            {
                                 
                                 
                                 
                                 
                                modifier = reinterpret_cast<const world::PlayerControlObjectTemplate*>(
                                    vt)->m_positionalSpeedModifier;                        
                            }

                            const Vec3& speed = from->getPositionalSpeed();                
                            Vec3 carried;
                            carried.x = modifier * speed.x;
                            carried.y = modifier * speed.y;
                            carried.z = modifier * speed.z;
                            to->setPositionalSpeed(carried);                               
                        }
                    }
                }

                 
                if (ai::g_aiInstance && ai::aiInstance()->isInitialized())      
                {
                    AiPlayerExitPayload payload;
                    payload.playerId = player->getId();                                   
                    payload.aiObject = world::object_detail::LayoutAccess::aiObject(vehicle);  
                    eventManager->postEvent(ECAI, 3, &payload, 0.0f);
                }

                 
                inVehicle = false;
                vehicle   = player->getVehicle();                                          
            }
        }
    }

    BF2_ENTRY_TRACE("inVehicle=%d proceed=%d", inVehicle ? 1 : 0, proceed ? 1 : 0);
    if (!proceed)
        return;

     
     
    {
        const world::IObjectTemplate* const vt =
            world::object_detail::LayoutAccess::objectTemplate(vehicle);                   
        if (vt && vt->getClassID() == world::CID_SoldierTemplate &&
            !static_cast<world::Soldier*>(vehicle)->isNotFireingOrHaveRecoil())            
        {
            BF2_ENTRY_TRACE("refused: soldier firing or recoiling");
            return;
        }
    }

    const float radius = enter ? 3.0f : 5.0f;       

    Vec3 position;
    {
        const Vec3& from = vehicle->getAbsolutePosition();                                 
        position.x = from.x;
        position.y = from.y;
        position.z = from.z;
    }
    if (inVehicle && pco->getOccupingObject())      
    {
        const Vec3& from = pco->getOccupingObject()->getAbsolutePosition();                
        position.x = from.x;
        position.y = from.y;
        position.z = from.z;
    }

     
    world::IPlayerControlObject* entry = 0;
    if (player->getVehicle() &&
        world::object_detail::LayoutAccess::objectTemplate(player->getVehicle())->getClassID()
            != world::CID_ZiplineContainerTemplate &&
        world::object_detail::LayoutAccess::objectTemplate(player->getVehicle())->getClassID()
            != world::CID_GrapplingHookRopeContainerTemplate)
    {
         
        entry = world::BFfindEntryPoint(position, radius, player->getTeam(),               
                                        player, enter, true, true);
    }
    BF2_ENTRY_TRACE("search at %.1f/%.1f/%.1f r=%.1f team=%d -> entry=%p", (double) position.x,
                    (double) position.y, (double) position.z, (double) radius, player->getTeam(), (void*) entry);

    if (entry)
    {
         
         
        if (inVehicle)
            game->exitVehicle(player, true, true);                                      

        world::IObject* const target = static_cast<world::IObject*>(
            entry->queryInterface(world::IID_IObject));                                    
        const bool entered = game->enterVehicle(player, target, false);                 
        BF2_ENTRY_TRACE("enterVehicle -> %d", entered ? 1 : 0);
        if (entered)
            static_cast<Player*>(player)->m_worldTime = static_cast<float>(WorldPref::getWorldTime());
    }
    else
    {
         
         
         
        if (!world::object_detail::LayoutAccess::parent(player->getDefaultVehicle()))       
        {
            world::IObjectTemplate* const ziplineTemplate =
                world::objectTemplateManager->getTemplate(std::string("Zipline"));          
            if (ziplineTemplate)
                static_cast<const world::ZiplineTemplate*>(ziplineTemplate)
                    ->checkForEntry(player);                        
        }
        if (!world::object_detail::LayoutAccess::parent(player->getDefaultVehicle()))       
        {
            for (std::map<int, world::GrapplingHookRope*>::iterator it =
                     world::grapplingHookRopeMap.begin();
                 it != world::grapplingHookRopeMap.end(); ++it)
            {
                it->second->checkForEntry(player);                  
            }
        }
    }
}

 
 
 
 
 
static inline Vec3 vec3Offset(const Vec3& v, const float* by)  // [CHOSEN, not recovered] file-local helper, name and form chosen
/* RECON: unverified */ {
    return Vec3(by[0] + v.x, by[1] + v.y, by[2] + v.z);
}

static inline Vec3 vec3Difference(Vec3 a, Vec3 b)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    return Vec3(b.x - a.x, b.y - a.y, b.z - a.z);
}

static inline bool vec3NearlyEqual(const Vec3& a, const Vec3& b)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    const Vec3 d = vec3Difference(a, b);
    return d.x * d.x + d.y * d.y + d.z * d.z < 0.001f;  // [CHOSEN, not recovered] value of the constant unconfirmed
}

static inline world::IArmorGLComp* findArmorComponent(world::IObject* object)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    for (world::IObject* node = object; node; node = node->getParent())
    {
        world::IArmorGLComp* armor = static_cast<world::IArmorGLComp*>(
            world::object_detail::LayoutAccess::armorComponent(node));
        if (armor)
            return armor;
    }
    return 0;
}

bool ServerGameLogic::spawnPlayer(world::IPlayer* playerArg, std::pair<Vec3, Vec3>* at)
/* RECON: different 33:45554 */ {
    if (!m_roundGoing)                                                   
        return false;

    world::IPlayer* player = getPlayer(playerArg);
    if (!player)
        return false;
    if (*reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x34) != 1)  // [CHOSEN, not recovered] raw offset, member name unknown
        return false;

     
    if (!m_shouldUpdateTicketSystem &&
        settings->boolGet(std::string("UseAI"), false) == 1 &&
        player->getIsAIPlayer() == 1)
        return false;

    m_shouldUpdateTicketSystem = true;

    if (!player->getSpawnGroup() && !at)                                 
        return false;
    if (!player->getTeam())                                              
        return false;

    world::TeamScore* teamScore =
        reinterpret_cast<world::ScoreManager*>(world::scoreManager)->getTeamScore(player->getTeam());    
    BF_ASSERT(teamScore);  // [CHOSEN, not recovered] compiled-out assertion, condition and place guessed
    if (teamScore->m_tickets <= 0)
        return false;

    player->allocateFreeCamera();

    world::IObject* localCamera = 0;
    world::IObject* body;
    if (m_byte26B)                                                       
    {
        world::IPlayer* local = world::playerManager->getLocalHumanPlayer();
        if (!local)
        {
            player->setSpawnGroup(0);                                    
            return false;
        }
        localCamera = local->getVehicle();                               
    }

     
    std::string objectName;
    std::map<int, std::string>::iterator kt;
    objectName.append(player->getName());                                

      

    const world::IObjectTemplate* soldierTemplate = 0;
    if ((kt = m_soldierSkins.find((player->getTeam() << 8) + player->getKit())) == m_soldierSkins.end())
    {
         
        soldierTemplate = world::objectTemplateManager->getTemplate(std::string("us_light_soldier"));
        objectName.append("US_soldier");
    }
    else
    {
        soldierTemplate = world::objectTemplateManager->getTemplate(kt->second);
        objectName.append(kt->second);
    }
    BF_ASSERT(soldierTemplate);  // [CHOSEN, not recovered] compiled-out assertion, condition and place guessed


    ISpawnGroup* group;
    ISpawnPoint* spawnPoint = 0;
    if (!at)
    {
        group = static_cast<SpawnManager*>(spawnManager)
                                 ->getSpawnGroup(player->getSpawnGroup());
        if (!group)                                    { player->setSpawnGroup(0); return false; }
        if (!group->getActive(player->getIsAIPlayer())) { player->setSpawnGroup(0); return false; }    
        if (group->getTeam() != player->getTeam())      { player->setSpawnGroup(0); return false; }    
        if (group->getSquad() > 0 &&                                                             
            group->getSquad() != player->getSquadId())  { player->setSpawnGroup(0); return false; }    
        spawnPoint = group->getSpawnPoint(player->getIsAIPlayer());                               
        if (!spawnPoint)                               { player->setSpawnGroup(0); return false; }
    }

    Vec3 rotation;
    Vec3 position;
    Vec3 tangentSpeed;

    if (at)
    {
        rotation.set(at->second.x, at->second.y, at->second.z);
        position.set(&at->first.x);  // [CHOSEN, not recovered] pointer form chosen for load order
    }
    else if (m_byte26B)
    {
         
        float zDeg, xDeg, yDeg;
        getRotationZXY(localCamera->getAbsoluteTransformation(), zDeg, xDeg, yDeg);
        {  // [CHOSEN, not recovered] inner block around cameraRot chosen
            const Vec3 cameraRot(-yDeg, -xDeg, -zDeg);
            rotation.set(cameraRot.x, cameraRot.y, cameraRot.z);
        }

        const Vec3& cameraPos = localCamera->getAbsolutePosition();
        const Mat4& cameraXf  = localCamera->getAbsoluteTransformation();
        const Vec3& cameraDir = *reinterpret_cast<const Vec3*>(&cameraXf.m[8]);  // [CHOSEN, not recovered] cast of matrix row guessed
        const Vec3 ahead = vec3Offset(vec3Scaled(cameraDir, 2.0f), &cameraPos.x);  // [CHOSEN, not recovered] pointer form chosen for load order
        position.set(&ahead.x);  // [CHOSEN, not recovered] pointer form chosen for store order
    }
    else
    {
        world::IObject* spawnObject =
            static_cast<world::IObject*>(spawnPoint->queryInterface(world::IID_IObject));
        if (!spawnObject)                                                 { player->setSpawnGroup(0); return false; }  // [CHOSEN, not recovered] original seems to nest if (spawnObject)

        ISpawnPoint* point = getSpawnPoint(spawnObject);
        if (!point->getSpawnPosition(position, player->getIsAIPlayer()))
        { player->setSpawnGroup(0); return false; }

        const Vec3 invalidPosition(-4000.0f, -4000.0f, -4000.0f);  // [CHOSEN, not recovered] local proven by its slot, name guessed
        if (vec3NearlyEqual(position, invalidPosition))                   { player->setSpawnGroup(0); return false; }

        rotation = point->getSpawnRotation();

        world::IObject* root = world::getRootParent(spawnObject);
        if (root)
        {
            world::IPhysicsNode* node = static_cast<world::IPhysicsNode*>(
                world::object_detail::LayoutAccess::physicsNode(root));
            if (node)
            {
                const Vec3& speed = node->getTangentSpeed(spawnObject->getAbsolutePosition());
                tangentSpeed.set(speed.x, speed.y, speed.z);
            }
        }
    }

     
    body = game->createObjectOnAllClients(soldierTemplate, position, rotation,
                                                         true, 0, 0);      
    BF_ASSERT(body);  // [CHOSEN, not recovered] compiled-out assertion, condition and place guessed
    if (!body)                                                            { player->setSpawnGroup(0); return false; }

    body->setName(objectName);
    player->setFreeCameraEnabled(false);                                   
    game->enterVehicle(player, body, true);                                
    player->setIsAlive(true);                                              

     
    std::map<int, std::string>::iterator ki = m_kits.find((player->getTeam() << 8) + player->getKit());
    if (ki == m_kits.end())
    {
         
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 2056)
            << "TBM: Unable to create the requested kit!";
        return false;
    }

    const world::IObjectTemplate* kitOwner = world::objectTemplateManager->getTemplate(ki->second);
     
    void* kitTemplate = const_cast<world::IObjectTemplate*>(kitOwner)
                            ->queryImplementation(world::CID_KitTemplate);
    if (!kitTemplate)
    {
         
         
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 2063)
            << "TBM: Unable to create the requested kit! " << ki->second;
        return false;
    }

    world::IObject* kitObject = game->createObjectOnAllClients(
        static_cast<const world::IObjectTemplate*>(kitTemplate), position, rotation, true, 0, 0);
    if (!kitObject &&
        world::object_detail::LayoutAccess::objectTemplate(kitObject)->getClassID() != world::CID_KitTemplate)
    {
         
         
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 2073)
            << "TBM: Unable to create the requested kit!";
        return false;
    }

    handlePickup(kitObject, player, player->getVehicle(), true);           

     
     
     
    static_cast<Player*>(player)->m_worldTime = -9999.0f;

    if (spawnPoint)
    {
        spawnPoint->queryInterface(world::IID_IObject);    

        if (spawnPoint->getEnterOnSpawn() ||                                           
            (player->getIsAIPlayer() && spawnPoint->getAIEnterOnSpawn()))               
        {
            toggleEntryPoint(player, false);
        }
        else if (spawnPoint->getProneOnSpawn() && !player->getIsAIPlayer())             
        {
             
             
             
            if (body->queryInterface(world::IID_ISoldier))
            {
                world::Soldier* soldier = static_cast<world::Soldier*>(static_cast<world::ISoldier*>(
                    body->queryInterface(world::IID_ISoldier)));
                soldier->setRequestedPose(world::SoldierPose_Prone);
            }
        }
    }

     
    const int spawnedId = player->getId();                                             
    PostRemoteEvent* event = new PostRemoteEvent(static_cast<EventCategory>(6), 9, false,
                                                 const_cast<int*>(&spawnedId), 4, 0.0f);
    game->sendGameEventToAllConnected(event);                                          
    eventManager->postEvent(ECGame, 6, player, 0.0f);                                  

     
    world::IArmorGLComp* armor = findArmorComponent(body);
    if (armor)
        armor->setLastCollisionHeight(position.y);                                      

    if (player->getIsSquadLeader())                                                     
    {
        ISquadInfo* info = static_cast<ISquadManager*>(squadManager)->getSquadInfo(
            player->getTeam(), player->getSquadId());                                   
        if (info)
            info->addSquadLeaderSpawnPoint(player);                                     
    }

    m_shouldUpdateTicketSystem = true;
    return true;
}

 
ServerGameLogic::~ServerGameLogic()
/* RECON: different 33:17457 33:41703 33:59535 */ {
    if (world::CommanderToolsManager::m_instance)
        delete world::CommanderToolsManager::m_instance;
    if (world::uavVehicleManager)
        delete world::uavVehicleManager;
}

void ServerGameLogic::setTicketChangePerSecond(unsigned int team, float rate)
{
    if (team - 1 <= 1)
    {
        m_ticketChangePerSecond[team - 1] = rate;
        reinterpret_cast<world::ScoreManager*>(world::scoreManager)
            ->getTeamScore(team)->setTicketBleed(rate != 0.0f);
    }
}

 
 
float ServerGameLogic::getTicketChangePerSecond(unsigned int team)
{
    if (team - 1 > 1)
        return -1.0f;
    return m_ticketChangePerSecond[team - 1];
}

 
 
void ServerGameLogic::setTicketState(unsigned int team, int state)
{
    if (team - 1 <= 1)
    {
        reinterpret_cast<world::ScoreManager*>(world::scoreManager)
            ->getTeamScore(team)->setTicketState(state);
    }
}

 
 
 
 
int ServerGameLogic::getTicketState(unsigned int team)
{
    if (team - 1 <= 1)
    {
        return reinterpret_cast<world::ScoreManager*>(world::scoreManager)
            ->getTeamScore(team)->m_ticketState;
    }
    return -1;
}

 
 
void ServerGameLogic::setTicketLimit(unsigned int team, int id, int limit)
{
    if (team - 1 <= 1)
        m_ticketLimits[team - 1].insert(std::make_pair(id, limit));
}

 
 
int ServerGameLogic::getTicketLimit(unsigned int team, int key)
{
    if (team - 1 > 1)
        return -1;
    std::map<int, int>::const_iterator it = m_ticketLimits[team - 1].find(key);
    if (it == m_ticketLimits[team - 1].end())
        return 0;
    return it->second;
}

 
void ServerGameLogic::setNumberOfTickets(unsigned int team, unsigned int tickets)
{
    if (team - 1 <= 1)
    {
        reinterpret_cast<world::ScoreManager*>(world::scoreManager)
            ->getTeamScore(team)->setTickets(static_cast<int>(tickets));
    }
}

 
unsigned int ServerGameLogic::getNumberOfTickets(unsigned int team) const
{
    if (team - 1 <= 1)
    {
        return static_cast<unsigned int>(
            reinterpret_cast<world::ScoreManager*>(world::scoreManager)
                ->getTeamScore(team)->m_tickets);
    }
    return 0;
}

 
 
 

 
 
void ServerGameLogic::setDefaultNumberOfTickets(unsigned int team, unsigned int tickets)
{
    if (team - 1 <= 1)
        m_defaultNumberOfTickets[team - 1] = tickets;
}

 
 
unsigned int ServerGameLogic::getDefaultNumberOfTickets(unsigned int team)
/* RECON: different 33:12553 */ {
    std::string mode;
    if (game)
        mode = game->getCurrentMapGameMode();
    if (compareIgnoreCase(mode.c_str(), "gpm_coop") == 0)  
        return getDefaultNumberOfTicketsEx(16, team);
    return getDefaultNumberOfTicketsEx(game->getCurrentMapMaxPlayers(), team);
}

 
 
void ServerGameLogic::setDefaultNumberOfTicketsEx(unsigned int maxPlayers, unsigned int team,
                                                   unsigned int tickets)
/* RECON: different 33:43467 */ {
    if (team - 1 <= 1)
    {
        std::map<unsigned int, unsigned int>::iterator it;
        it = m_startTicketsPerSetup[team - 1].find(maxPlayers);
        if (it != m_startTicketsPerSetup[team - 1].end())
            it->second = tickets;
        else
            m_startTicketsPerSetup[team - 1].insert(std::make_pair(maxPlayers, tickets));
    }
}

 
 
unsigned int ServerGameLogic::getDefaultNumberOfTicketsEx(unsigned int maxPlayers, unsigned int team)
/* RECON: different 33:44107 */ {
    if (team - 1 > 1)
        return 0;

    const std::map<unsigned int, unsigned int>& bySize = m_startTicketsPerSetup[team - 1];
    if (bySize.empty())
        return m_defaultNumberOfTickets[team - 1];
    if (bySize.size() == 1)
        return static_cast<unsigned int>(bySize.begin()->second);

    std::map<unsigned int, unsigned int>::const_iterator it = bySize.begin();
    for (; it != bySize.end(); ++it)
    {
        if (maxPlayers <= it->first)
            return static_cast<unsigned int>(it->second);
    }
    --it;                                                 
    return static_cast<unsigned int>(it->second);
}

 
void ServerGameLogic::setTicketLossPerMin(unsigned int team, float rate)
{
    if (team - 1 <= 1)
        m_ticketLossPerMin[team - 1] = rate;
}

 
 
float ServerGameLogic::getTicketLossPerMin(unsigned int team)
{
    if (team - 1 > 1)
        return -1.0f;
    return m_ticketLossPerMin[team - 1];
}

void ServerGameLogic::addRef()                { ++m_refCount; }           

 
 
 
int ServerGameLogic::getRef()                 { return m_refCount; }

int ServerGameLogic::release()
{
    int r = m_refCount; --r; m_refCount = r;                        
    if (r == 0 && this)                                
        delete this;                                   
    return r;
}

 
void* ServerGameLogic::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ServerGameLogic*>(this);
    if (iid == IID_IGameLogic)                         
        return const_cast<ServerGameLogic*>(this);
    return 0;
}

void ServerGameLogic::setTicketLossAtEndPerMin(float rate)
{
    m_ticketLossAtEndPerMin = rate;
}

 
float ServerGameLogic::getTicketLossAtEndPerMin()
{
    return m_ticketLossAtEndPerMin;
}
static int stub_85(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_85(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_85(a); } return x+y+z; }
IBase* ServerGameLogic::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;                                      

    ServerGameLogic* logic = new ServerGameLogic;      
    IBase* result = static_cast<IBase*>(logic->queryInterface(iid));    
    if (!result)
        logic->release();                              
    return result;
}

namespace {

 
 
void setAllUnlockLevels(std::map<int, int>* unlocks, int level)
/* RECON: unverified */ {
    for (int key = 0; key <= 7; ++key)
    {
        unlocks[0][key] = level;
        unlocks[1][key] = level;
    }
}

}  

 
 
void ServerGameLogic::setUnlockAll(bool enabled)
{
    m_unlockAll = enabled;
    if (enabled)
    {
        const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
        for (std::list<world::IPlayer*>::const_iterator it = players.begin();
             it != players.end(); ++it)
        {
            world::IPlayer* player = *it;
            std::map<int, int> unlocks[2];
            setUnlocks(player, unlocks);
        }
    }
}

 
void ServerGameLogic::setUnlocks(world::IPlayer* player, std::map<int, int>* unlocks)
/* RECON: different 33:48735 */ {
    if (m_unlockAll)
        setAllUnlockLevels(unlocks, 99);

    player->setUnlocks(unlocks);
    game->sendGameEventIfConnected(static_cast<unsigned int>(player->getId()),
        new UnlockEvent(static_cast<UnlockEvent::UnlockEventTypes>(1), player->getId(), unlocks));
}

namespace python {

PyObject* sgl_setParam(PyObject*, PyObject* args)
/* RECON: different 33:14180 */ {
    std::string key;
    if (py_arg<std::string>(args, 0, key))                
        return 0;

    unsigned int team  = 0;
    double       value = 0.0;
    int          id    = 0;

     
    const int failed = py_arg<int>(args, 1, reinterpret_cast<int&>(team))
                     + py_arg<double>(args, 2, value)
                     + py_arg<int>(args, 3, id);
    if (failed)
    {
        PyErr_SetString(PyExc_RuntimeError, "function needs team, value and id parameter");
        return 0;
    }

    ServerGameLogic* const sgl = static_cast<ServerGameLogic*>(gameLogic);       
     
     
    world::ScoreManager* const scores =
        reinterpret_cast<world::ScoreManager*>(world::scoreManager);             

     
     
    if (key.compare("tickets") == 0)
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
         
        sgl->setNumberOfTickets(team, ((unsigned int)(value)));
#else
        sgl->setNumberOfTickets(team, static_cast<unsigned int>(value));
#endif
    else if (key.compare("ticketLimit") == 0)
         
         
        sgl->setTicketLimit(team, static_cast<int>(value), id);
    else if (key.compare("ticketState") == 0)
        sgl->setTicketState(team, static_cast<int>(value));                   
    else if (key.compare("ticketChangePerSecond") == 0)
        sgl->setTicketChangePerSecond(team, static_cast<float>(value));       
    else if (key.compare("healScoreLimit") == 0)
        scores->setHealScoreLimit(static_cast<float>(value));
    else if (key.compare("repairScoreLimit") == 0)
        scores->setRepairScoreLimit(static_cast<float>(value));
    else if (key.compare("giveAmmoScoreLimit") == 0)
        scores->setAmmoScoreLimit(static_cast<float>(value));
    else if (key.compare("teamDamageScoreLimit") == 0)
        scores->setTeamDamageLimit(static_cast<float>(value));
    else if (key.compare("teamVehicleDamageScoreLimit") == 0)
        scores->setTeamVehicleDamageLimit(static_cast<float>(value));
    else
    {
        PyErr_SetString(PyExc_RuntimeError, "bad attribute");
        return 0;
    }

    Py_INCREF(Py_None);                                   
    return Py_None;
}

 
 
 
 
PyObject* sgl_getParam(PyObject*, PyObject* args)
/* RECON: different 33:16916 */ {
    std::string key;
    if (py_arg<std::string>(args, 0, key))
        return 0;

    unsigned int team = 0;
    int          id   = 0;
    const int failed = py_arg<int>(args, 1, reinterpret_cast<int&>(team))
                     + py_arg<int>(args, 2, id);
    if (failed)
    {
        PyErr_SetString(PyExc_RuntimeError, "function needs team an id parameter");    
        return 0;
    }

    ServerGameLogic* const sgl = static_cast<ServerGameLogic*>(gameLogic);       

    if (key.compare("tickets") == 0)
        return PyInt_FromLong(sgl->getNumberOfTickets(team));                 
    if (key.compare("startTickets") == 0)
        return PyInt_FromLong(sgl->getDefaultNumberOfTickets(team));          
    if (key.compare("ticketLimit") == 0)
        return PyInt_FromLong(sgl->getTicketLimit(team, id));                 
    if (key.compare("ticketState") == 0)
        return PyInt_FromLong(sgl->getTicketState(team));                     
    if (key.compare("ticketChangePerSecond") == 0)
        return PyFloat_FromDouble(sgl->getTicketChangePerSecond(team));
    if (key.compare("defaultTicketLossPerMin") == 0)
        return PyFloat_FromDouble(sgl->getTicketLossPerMin(team));            
    if (key.compare("defaultTicketLossAtEndPerMin") == 0)
        return PyFloat_FromDouble(sgl->getTicketLossAtEndPerMin());           
    if (key.compare("teamName") == 0)
        return PyString_FromString(sgl->getTeamName(team).c_str());           
    if (key.compare("winner") == 0)
        return PyInt_FromLong(
            reinterpret_cast<world::ScoreManager*>(world::scoreManager)->getWinner());
    if (key.compare("victoryType") == 0)
        return PyInt_FromLong(
            reinterpret_cast<world::ScoreManager*>(world::scoreManager)->getVictoryType());

    PyErr_SetString(PyExc_RuntimeError, "bad attribute");
    return 0;
}

 
 
 
PyObject* sgl_endGame(PyObject*, PyObject* args)
/* RECON: different 33:52515 */ {
    unsigned int winnerTeam = 0;
    int victoryType = 0;
    const int failed = py_arg<int>(args, 0, reinterpret_cast<int&>(winnerTeam))
                     + py_arg<int>(args, 1, victoryType);
    if (failed)
        return 0;

    static_cast<ServerGameLogic*>(gameLogic)->endGame(winnerTeam, victoryType);
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
 
PyObject* sgl_getIsAIGame(PyObject*, PyObject*)
/* RECON: different 33:34211 */ {
    return PyInt_FromLong(ai::g_aiInstance != 0);         
}

 
 
 
 
PyObject* sgl_getControlPointsInGroup(PyObject*, PyObject* args)
{
    int group;
    if (py_arg<int>(args, 0, group))
        return 0;

    std::vector<world::IObject*> controlPoints;
    gameLogic->getControlPointsInGroup(controlPoints, group);

    PyObject* const result = PyTuple_New(static_cast<int>(controlPoints.size()));
    if (result)
    {
        int i = 0;
        for (std::vector<world::IObject*>::const_iterator it = controlPoints.begin();
             it != controlPoints.end(); ++it, ++i)
            PyTuple_SET_ITEM(result, i, wrapObject(*it));
    }
    return result;
}

 
 
PyObject* sgl_sendGameLogicEvent(PyObject*, PyObject* args)
/* RECON: different 33:39841 */ {
    int playerId = 0;
    unsigned int eventId = 0;
    int payload = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, reinterpret_cast<int&>(eventId))
                     + py_arg<int>(args, 2, payload);
    if (failed)
        return 0;
    if (eventId > 24)
    {
        PyErr_SetString(PyExc_RuntimeError, "only one event ID byte allowed");
        return 0;
    }

    game->sendGameEventIfConnected(static_cast<unsigned int>(playerId),
        new PostRemoteEvent(ECGameLogic, eventId, playerId, &payload, 4, 0.0f));
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
PyObject* sgl_sendPythonEvent(PyObject*, PyObject* args)
/* RECON: different 33:32081 */ {
    int playerId = 0;
    int commandId = 0;
    PyObject* valuesTuple = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, commandId)
                     + py_arg<PyObject*>(args, 2, valuesTuple);
    if (failed)
        return 0;

    int values[PythonCommandEvent::MaxArgs] = { 0, 0, 0, 0 };
    const int count = PyTuple_Size(valuesTuple);
    for (int i = 0; i < count; ++i)
    {
        PyObject* const item = PyTuple_GetItem(valuesTuple, i);
        if (item && PyInt_Check(item))
        {
            values[i] = static_cast<int>(PyInt_AsLong(item));      
            PyErr_Occurred();                                      
        }
        else
            PyErr_SetString(PyExc_RuntimeError, "expected an integer");
    }

    if (playerId == -1)
    {
        game->sendGameEventToAllConnected(new PythonCommandEvent(
            commandId, playerId, true, true, values[0], values[1], values[2], values[3]));
    }
    else
    {
        bool executeLocally = false;
        world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();
        if (local)
            executeLocally = local->getId() == playerId;
        game->sendGameEventIfConnected(static_cast<unsigned int>(playerId),
            new PythonCommandEvent(commandId, playerId, executeLocally, true,
                                   values[0], values[1], values[2], values[3]));
    }

    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
PyObject* sgl_sendMedalEvent(PyObject*, PyObject* args)
/* RECON: different 33:50038 */ {
    int playerId = 0;
    int medal = 0;
    int value = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, medal)
                     + py_arg<int>(args, 2, value);
    if (failed)
        return 0;

    game->sendGameEventToAllPlaying(
        new MedalEvent(static_cast<world::Medal>(medal), playerId, value));
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* sgl_sendRankEvent(PyObject*, PyObject* args)
/* RECON: different 33:61063 */ {
    int playerId = 0;
    unsigned int newRank = 0;
    unsigned int value = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, reinterpret_cast<int&>(newRank))
                     + py_arg<int>(args, 2, reinterpret_cast<int&>(value));
    if (failed)
        return 0;

    game->sendGameEventToAllPlaying(new RankEvent(
        static_cast<RankEvent::RankEventTypes>(1), newRank, value, playerId));
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* sgl_sendHudEvent(PyObject*, PyObject* args)
/* RECON: different 33:53395 */ {
    int playerId = 0;
    unsigned int eventId = 0;
    int payload = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, reinterpret_cast<int&>(eventId))
                     + py_arg<int>(args, 2, payload);
    if (failed)
        return 0;
    if (eventId > 78)
    {
        PyErr_SetString(PyExc_RuntimeError, "only one event ID byte allowed");
        return 0;
    }

    game->sendGameEventIfConnected(static_cast<unsigned int>(playerId),
        new PostRemoteEvent(ECHud, eventId, playerId, &payload, 4, 0.0f));
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* sgl_sendTextMessage(PyObject*, PyObject* args)
/* RECON: different 33:10912 */ {
    int playerId = 0;
    int channel = 0;
    int type = 0;
    std::string message;
    int target = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, channel)
                     + py_arg<int>(args, 2, type)
                     + py_arg<std::string>(args, 3, message)
                     + py_arg<int>(args, 4, target);
    if (failed)
        return 0;

    if (channel == TCPlayer)
        target = playerId;

    IGameServer* gameServer = 0;
    if (game)
        gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    gameServer->say(message, static_cast<TargetChannel>(channel),
                    static_cast<ChannelMessageType>(type),
                    static_cast<unsigned int>(playerId), static_cast<unsigned int>(target));
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
 
PyObject* sgl_getModDirectory(PyObject*, PyObject*)
{
    const std::string value = settings->stringGet(std::string("GSModDirectory"), std::string(""));
    return PyString_FromString(value.c_str());
}

 
PyObject* sgl_getMapName(PyObject*, PyObject*)
{
    std::string value = game->getCurrentMapName();
    if (value.empty())
        value = settings->stringGet(std::string("GSLoadLevel"), std::string(""));
    return PyString_FromString(value.c_str());
}

 
 
static int stub_102(int*) /* RECON: stub 33:63347 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_102(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_102(a); } return x+y+z; }  
PyObject* sgl_getWorldSize(PyObject*, PyObject*)
{
    PyObject* result = PyTuple_New(2);
    PyTuple_SetItem(result, 0, PyInt_FromLong(settings->intGet(std::string("GLSWorldSizeX"), 1024)));
    PyTuple_SetItem(result, 1, PyInt_FromLong(settings->intGet(std::string("GLSWorldSizeZ"), 1024)));
    return result;
}

 
 
 
PyObject* ss_getParam(PyObject*, PyObject* args)
/* RECON: different 33:15729 */ {
    std::string key;
    if (py_arg<std::string>(args, 0, key))
        return 0;

    if (key.compare("ticketRatio") == 0)
        return PyInt_FromLong(serverSettings->getTicketRatio());
    if (key.compare("maxPlayers") == 0)
        return PyInt_FromLong(serverSettings->getMaxPlayers());
    if (key.compare("gameMode") == 0)
        return PyString_FromString(game->getCurrentMapGameMode().c_str());
    if (key.compare("mapName") == 0)
        return PyString_FromString(game->getCurrentMapName().c_str());
    if (key.compare("timeLimit") == 0)
        return PyInt_FromLong(serverSettings->m_timeLimit);
    if (key.compare("scoreLimit") == 0)
        return PyInt_FromLong(serverSettings->m_scoreLimit);
    if (key.compare("autoBalance") == 0)
        return PyInt_FromLong(serverSettings->m_autoBalanceTeam != 0);
    if (key.compare("teamRatioPct") == 0)
        return PyFloat_FromDouble(serverSettings->getTeamRatioPercent());
    if (key.compare("tkpEnabled") == 0)
        return PyInt_FromLong(serverSettings->m_tkPunishEnabled != 0);
    if (key.compare("tkpNeeded") == 0)
        return PyInt_FromLong(serverSettings->m_tkNumPunishToKick);
    if (key.compare("tkpDefault") == 0)
        return PyInt_FromLong(serverSettings->m_tkPunishDefault != 0);
    if (key.compare("globRank") == 0)
        return PyInt_FromLong(serverSettings->getUseGlobalRank() != 0);
    if (key.compare("globUnlocks") == 0
        || key.compare("globUnlocks") == 0)               
        return PyInt_FromLong(serverSettings->getUseGlobalUnlocks() != 0);
    if (key.compare("noVehicles") == 0)
        return PyInt_FromLong(serverSettings->getNoVehicles() != 0);
    if (key.compare("ranked") == 0)
    {
        const bool ranked = serverSettings->getRanked();
        IGameServer* gameServer = 0;
        if (game)
            gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
        gameServer->setPythonValid(0, true);              
        return PyInt_FromLong(ranked != 0);
    }
    if (key.compare("hosted") == 0)
    {
        IGameServer* gameServer = 0;
        if (game)
            gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
        gameServer->setPythonValid(1, true);              
        return PyInt_FromLong(1);                         
    }

    PyErr_SetString(PyExc_RuntimeError, "unknown serversetting");
    return 0;
}

 
 
 
 
PyObject* sh_setEnableCommander(PyObject*, PyObject* args)
/* RECON: different 33:12900 */ {
    int enabled = 0;
    if (py_arg<int>(args, 0, enabled))
        return 0;
    eventManager->postEvent(ECHud, 63, &enabled, 0.0f);
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
PyObject* sgl_getSettingsBool(PyObject*, PyObject* args)
{
    std::string key;
    if (py_arg<std::string>(args, 0, key))
        return 0;
    return PyInt_FromLong(settings->boolGet(key, false) != 0);
}

}  

 
 
bool ServerGameLogic::killPlayer(world::IPlayer* player, bool a, bool b)
/* RECON: different 33:20540 */ {
    typedef world::object_detail::LayoutAccess L;

    if (!player->getIsAlive())                                                
        return false;

    const bool wasManDown = player->getIsManDown();                          
    const int spawnDelayTicks = static_cast<int>(serverSettings->getSpawnTime() * 30.0f);    

    if (player->getVehicle())                                                
    {
        world::IObject* const vehicle = player->getVehicle();
        if (L::objectTemplate(vehicle)->getClassID() == world::CID_ZiplineContainerTemplate)
        {
            world::IPlayerControlObject* pco = 0;
            for (world::IObject* o = player->getVehicle(); o; o = L::parent(o))    
            {
                pco = static_cast<world::IPlayerControlObject*>(
                    o->queryInterface(world::IID_IPlayerControlObject));        
                if (pco)
                    break;
            }
            pco->exit();                                                      
        }
    }

    unsigned int spawnAtTick;
    if (wasManDown)
    {
        const unsigned int downFor = WorldPref::getTickCount() - player->getManDownAtTick();    
        player->setIsManDown(false);                                          
        const unsigned int now = WorldPref::getTickCount();
        int credit = spawnDelayTicks - static_cast<int>(downFor);
        if (credit < 0)
            credit = 0;                                                       
        spawnAtTick = now + static_cast<unsigned int>(credit);
    }
    else
    {
        spawnAtTick = WorldPref::getTickCount() + static_cast<unsigned int>(spawnDelayTicks);
    }
    player->setSpawnAtTick(spawnAtTick);                                      

    world::IObject* const vehicle = player->getVehicle();                     
    if (ai::g_aiInstance && ai::aiInstance()->isInitialized())               
    {
        AiPlayerVehiclePayload payload;
        payload.team = player->getTeam();                                   
        payload.playerId = player->getId();                                 
        payload.aiObject = L::aiObject(vehicle);                            
        eventManager->postEvent(ECAI, 0, &payload, 0.0f);                     
    }

    if (player->getIsSquadLeader())                                           
    {
        const int squadId = player->getSquadId();                             
        const int team    = player->getTeam();                                
        ISquadInfo* const squad =
            static_cast<ISquadManager*>(squadManager)->getSquadInfo(team, squadId);    
        if (squad)
            squad->removeSquadLeaderSpawnPoint(player);                       
    }

    player->setNightVision(false, true);                                      
    player->rechargeNightVision();                                            
    player->setIsGasMaskOn(false, true);                                      
    player->disableFlashBangEffect();                                         
    player->resetOnDeath();                                                   

    const bool result = GameLogic::killPlayer(player, a, b);                  
    player->setGaveAmmoAtTick(0, true);                                       

    {
        std::string gameMode;                                                 
        if (game)
            gameMode = game->getCurrentMapGameMode();                         
    }

    if (a)
    {
        python::PyRef args = python::buildArgs(player, vehicle);              
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(3), args.get());
    }
    return result;
}

 
void ServerGameLogic::triggerSpecialGameEvent(SpecialGameEventType type, void* payload)
{
    if (type == SGE_HitIndicator && payload)
    {
        if (serverSettings->m_hitIndicator)                                    
            static_cast<world::IPlayer*>(payload)->setHitIndicator(true);      
    }
}
world::IObject* findKitObject(const Vec3& position, float radius)
/* RECON: different 33:48918 */ {
    typedef world::object_detail::LayoutAccess L;

    std::vector<world::IObject*>& objects = world::objectManager->getObjectTempVector();    
    float bestDistanceSq = 100000.0f;
    world::IObject* best = 0;
    world::ObjectFlagPredicator predicator(0x200u);
    world::objectManager->getObjectsFromGrid(position, radius, objects, &predicator);    

    for (std::vector<world::IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* const object = *it;
        world::IObject* const parent = L::parent(object);                     
        if (parent && L::objectTemplate(parent)->getClassID() == world::CID_SoldierTemplate)
            continue;
        const world::IObjectTemplate* const templ = L::objectTemplate(object);    
        if (!templ || templ->getClassID() != world::CID_KitTemplate)
            continue;
        const Vec3& p = object->getAbsolutePosition();                        
        Vec3 diff;
        const Vec3 from(position.x, position.y, position.z);
        const Vec3 to(p.x, p.y, p.z);
        diff.x = to.x - from.x;
        diff.y = to.y - from.y;
        diff.z = to.z - from.z;
        const float distanceSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
        if (bestDistanceSq > distanceSq)
        {
            bestDistanceSq = distanceSq;
            best = object;
        }
    }
    return best;
}

 
 
bool ServerGameLogic::pickUpClosestKit(world::IPlayer* player, world::IObject* soldier, float radius)
/* RECON: different 33:15967 */ {
    world::IItemObject* item = 0;
    world::IObject* const kit = findKitObject(soldier->getAbsolutePosition(), radius);    
    if (kit)
        item = static_cast<world::IItemObject*>(kit->queryInterface(world::IID_IItemObject));

    bool found = false;
    if (item)
    {
        world::IItemContainerObject* const container = static_cast<world::IItemContainerObject*>(
            soldier->queryInterface(world::IID_IItemContainerObject));            
        if (container->getItemContainerType() ==
            static_cast<world::IItemObject*>(item->queryInterface(world::IID_IItemObject))->getItemType())
        {
            handlePickup(kit, player, soldier, true);                             
            player->setKitTimeStamp(WorldPref::getWorldTime());                   
        }
        found = true;
    }
    return found;
}

void ServerGameLogic::handleEvent(EventCategory category, unsigned int id,
                                  EventNode* node, void* data)
/* RECON: different 33:27649 */ {
    if (category == ECGameLogic)
    {
        switch (id)
        {
            case 7:
            {
                int* const payload = static_cast<int*>(data);
                static_cast<ISquadManager*>(squadManager)->declineCommander(payload[0], -1);
                delete[] payload;
                return;
            }

            case 8:
            {
                int* const payload = static_cast<int*>(data);
                world::IPlayer* const player = world::playerManager->getPlayerFromId(payload[0]);
                if (player)
                {
                    if (player->getSquadId())
                    {
                        const int playerId = player->getId();
                        const int squadId = player->getSquadId();
                        static_cast<ISquadManager*>(squadManager)->removeFromSquad(
                            payload[1] == 1 ? 2 : 1, squadId, playerId, false);
                    }

                    if (player->getIsCommander())
                        static_cast<ISquadManager*>(squadManager)->resignCommander(
                            payload[1] == 1 ? 2 : 1);

                    player->setSquadInviteMask(0);
                    static_cast<ISquadManager*>(squadManager)->removeCommanderApplicant(
                        1, player->getId());
                    static_cast<ISquadManager*>(squadManager)->removeCommanderApplicant(
                        2, player->getId());
                }
                return;
            }

            case 15:
            {
                GameEvent* const event = static_cast<GameEvent*>(data);
                event->executeServer(-1);
                event->release();
                return;
            }

            default:
                break;
        }
    }

    if (category == ECGame)                           
    {
        switch (id)
        {
            case 1: _destroyObject(static_cast<world::IObject*>(data)); break;
            case 2: _destroyPlayer(static_cast<world::IPlayer*>(data)); break;
            case 3: _createObject(static_cast<world::IObject*>(data)); break;
            case 4: _createPlayer(static_cast<world::IPlayer*>(data)); break;     
            case 5: spawnPlayer(static_cast<world::IPlayer*>(data), 0); break;
            case 6: break;                             
            default:
                GameLogic::handleEvent(category, id, node, data);
                break;
        }
        return;
    }

    GameLogic::handleEvent(category, id, node, data);
}

 
 
 
static int stub_111(int*) /* RECON: stub 33:27649 */ { int a[40]; stub_111(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_111(a); } return x+y+z; }  
int ServerGameLogic::_createPlayer(world::IPlayer* player)
{
    player->setTeam(2, false);                        
    player->setSpawnGroup(0);                         
    player->setIsAlive(false);                        
    player->setKit(2);                                
    return 1;
}

 
 
 
int ServerGameLogic::_destroyPlayer(world::IPlayer* player)
{
    if (squadManager)                                     
    {

        if (player->getIsCommander())                     
            static_cast<ISquadManager*>(squadManager)->resignCommander(player->getTeam());

        if (player->getSquadId())                         
        {
            const int playerId = player->getId();         
            const int squadId  = player->getSquadId();    
            const int team     = player->getTeam();       
            static_cast<ISquadManager*>(squadManager)->removeFromSquad(team, squadId, playerId, false);
        }

        {
            const int playerId = player->getId();
            const int team     = player->getTeam();
            static_cast<ISquadManager*>(squadManager)->removeCommanderApplicant(team, playerId);
        }
    }
    return 1;
}

 
 
int ServerGameLogic::_createObject(world::IObject*  )
{
    return 1;
}

 
 
int ServerGameLogic::_destroyObject(world::IObject* object)
/* RECON: different 33:44370 */ {
    world::IPlayerControlObject* const pco = controlObjectAtOrAbove(object);    
    if (pco)
    {
        std::map<int, world::IPlayerControlObject*>* const pcos = pco->getPcos();    
        for (std::map<int, world::IPlayerControlObject*>::iterator it = pcos->begin();
             it != pcos->end(); ++it)
        {
            world::IPlayer* const occupant = it->second->getOccupingPlayer();        
            if (occupant)
                killPlayer(occupant, true, false);        
        }
    }
    return 1;
}

 
 
 
void ServerGameLogic::handleCollision(world::IObject* other, world::IObject* self,
                                      const Vec3& negatedFirst, const Vec3& second, const Vec3& third,
                                      int materialId, int firstInt,
                                      world::CollisionFaceInfo*  ,
                                      world::CollisionFaceInfo*  )
{
    if (other)
        world::GameLogicCollision::serverHandleCollisionObjectVsObject(other, self, negatedFirst, second,
                                                                        third, materialId, firstInt);
    else
        world::GameLogicCollision::serverHandleCollisionLandOrWater(0, self, negatedFirst, second, third,
                                                                     materialId, firstInt);
}

 
 
bool ServerGameLogic::handleCollisionForProjectile(world::IObject* projectile, world::IObject* hitObject,
                                                   const Vec3& velocity, const Vec3& normal,
                                                   const Vec3& collisionOffset, int materialA,
                                                   int materialB, world::CollisionFaceInfo* faceA,
                                                   world::CollisionFaceInfo* faceB)
/* RECON: different 33:46672 */ {
    if (world::GameLogicCollision::serverHandleCollisionForProjectile(
            projectile, hitObject, velocity, normal, collisionOffset, materialA, materialB,
            faceA, faceB))
    {
        world::IObject* const root = world::getRootParent(projectile);
        if (root)
        {
            world::IProjectileObject* const proj = static_cast<world::IProjectileObject*>(
                root->queryInterface(world::IID_IProjectileObject));
            if (proj)
            {
                world::GenericProjectile* const gp = static_cast<world::GenericProjectile*>(proj);

                 
                 
                 
                triggerSpecialGameEvent(static_cast<SpecialGameEventType>(1),
                                        gp->getPlayer());                      

                world::IObject* const weapon = gp->getLauncherWeapon();            
                if (gp->getPlayer() && weapon)
                {
                    world::PlayerScoreData* const score =
                        gp->getPlayer()->getScoreData();                           
                    if (score)
                    {
                        score->addBulletsGivingDamage(weapon->getTemplate()->getId(), 1,
                                                      projectile);
                    }
                }
            }
        }
    }
    return true;
}

 
static int stub_117(int*) /* RECON: stub 33:46672 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_117(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_117(a); } return x+y+z; }  
bool ServerGameLogic::handleCollisionForReplenisher(bool isHeal, world::IObject* projectile,
                                                     world::IObject* hitObject,
                                                     const Vec3& velocity, const Vec3& normal,
                                                     const Vec3& collisionOffset, int materialA,
                                                     int materialB)
{
    if (!world::GameLogicCollision::serverHandleCollisionForReplenisher(
            isHeal, projectile, hitObject, velocity, normal, collisionOffset, materialA, materialB))
    {
        return false;
    }

    world::IObject* const root = world::getRootParent(projectile);
    if (root)
    {
        world::IProjectileObject* const proj = static_cast<world::IProjectileObject*>(
            root->queryInterface(world::IID_IProjectileObject));
        if (proj)
        {
            triggerSpecialGameEvent(static_cast<SpecialGameEventType>(1), proj->getPlayer());

            world::IObject* const weapon = proj->getLauncherWeapon();
            if (proj->getPlayer() && weapon)
            {
                world::PlayerScoreData* const score = proj->getPlayer()->getScoreData();
                if (score)
                {
                    score->addBulletsGivingDamage(weapon->getTemplate()->getId(), 1,
                                                  projectile);
                }
            }
        }
    }
    return true;
}

 
 
 
 
static inline world::IProjectileObject* queryProjectileObject(world::IObject* object) // [CHOSEN, not recovered] inline projectile lookup from earlier proposal
/* RECON: unverified */ { // [CHOSEN, not recovered] begin chosen projectile helper
    world::IProjectileObject* projectile = 0; // [CHOSEN, not recovered] named result initially null
    if (object) // [CHOSEN, not recovered] check root within lookup helper
        projectile = static_cast<world::IProjectileObject*>( // [CHOSEN, not recovered] cast query result to projectile interface
            object->queryInterface(world::IID_IProjectileObject)); // [CHOSEN, not recovered] query through helper parameter
    return projectile; // [CHOSEN, not recovered] return interface through common exit
} // [CHOSEN, not recovered] end chosen projectile helper

static inline world::IPlayerControlObject* findPlayerControlObject(world::IObject* object) // [CHOSEN, not recovered] inline parent search from earlier proposal
/* RECON: unverified */ { // [CHOSEN, not recovered] begin chosen search helper
    for (; object; object = object->getParent()) // [CHOSEN, not recovered] advance parameter with parent accessor
    { // [CHOSEN, not recovered] begin parent search loop
        world::IPlayerControlObject* const playerControl = // [CHOSEN, not recovered] local name and const qualifier
            static_cast<world::IPlayerControlObject*>( // [CHOSEN, not recovered] cast result to control interface
                object->queryInterface(world::IID_IPlayerControlObject)); // [CHOSEN, not recovered] use parameter for interface query
        if (playerControl) // [CHOSEN, not recovered] positive test for first match
            return playerControl; // [CHOSEN, not recovered] early return from search helper
    } // [CHOSEN, not recovered] end parent search loop
    return 0; // [CHOSEN, not recovered] separate return for exhausted search
} // [CHOSEN, not recovered] end chosen search helper

bool ServerGameLogic::handleCollisionForResurrecter(world::IObject* projectile, // [CHOSEN, not recovered] original parameter names unknown
                                                     world::IObject* hitObject, // [CHOSEN, not recovered] name follows sibling collision handlers
                                                     float resurrectDamage, float restoreHP, // [CHOSEN, not recovered] retained names for forwarded floats
                                                     const Vec3& velocity, const Vec3& normal, // [CHOSEN, not recovered] vector names follow sibling handlers
                                                     const Vec3& collisionOffset, int materialA, // [CHOSEN, not recovered] parameter names follow sibling handlers
                                                     int materialB) // [CHOSEN, not recovered] name for replaceable material
{
    world::IObject* const projectileRoot = world::getRootParent(projectile); // [CHOSEN, not recovered] local name and const qualifier
    (void)world::getRootParent(hitObject); // [CHOSEN, not recovered] explicit cast for unused result
    world::IProjectileObject* const proj = queryProjectileObject(projectileRoot); // [CHOSEN, not recovered] call chosen pointer returning helper

    if (proj) // [CHOSEN, not recovered] nest success under projectile check
    {
        world::IPlayer* const owner = proj->getPlayer(); // [CHOSEN, not recovered] local name and const qualifier
        if (owner) // [CHOSEN, not recovered] share failure return for missing owner
        {
            world::ISoldier* soldier = 0; // [CHOSEN, not recovered] common local for both soldier queries
            if (hitObject) // [CHOSEN, not recovered] guard parent search separately
            {
                world::IPlayerControlObject* const playerControl = findPlayerControlObject(hitObject); // [CHOSEN, not recovered] call chosen inline parent search
                if (playerControl) // [CHOSEN, not recovered] nested check for search result
                    soldier = static_cast<world::ISoldier*>( // [CHOSEN, not recovered] typed interface cast as in siblings
                        playerControl->queryInterface(world::IID_ISoldier)); // [CHOSEN, not recovered] query through named control object
            }

            if (!soldier && owner && owner->getIsAIPlayer()) // [CHOSEN, not recovered] group fallback tests with short circuit
            {
                world::IObject* const aiTarget = static_cast<ai::IAIPlayerCourier*>( // [CHOSEN, not recovered] typed courier cast and named result
                    ai::BFSingletonServer::m_iaiPlayerCourier)->getResurrectTarget(owner->getId()); // [CHOSEN, not recovered] pass owner ID directly
                if (aiTarget) // [CHOSEN, not recovered] missing target rejoins soldier check
                {
                    world::IObject* const aiTargetRoot = world::getRootParent(aiTarget); // [CHOSEN, not recovered] local name and const qualifier
                    soldier = static_cast<world::ISoldier*>(aiTargetRoot->queryInterface(world::IID_ISoldier)); // [CHOSEN, not recovered] typed cast from named root
                    if (soldier) // [CHOSEN, not recovered] only substitute a valid fallback soldier
                    {
                        hitObject = aiTarget; // [CHOSEN, not recovered] reassign parameter for collision call
                        world::IArmorGLComp* const targetArmor = static_cast<world::IArmorGLComp*>( // [CHOSEN, not recovered] separate typed armor local
                            world::object_detail::LayoutAccess::armorComponent(aiTarget)); // [CHOSEN, not recovered] existing accessor for offset 0x3c
                        materialB = targetArmor->getDefaultMaterial(); // [CHOSEN, not recovered] reassign material through armor local
                    }
                }
            }

            if (soldier) // [CHOSEN, not recovered] share failure return after both queries
            {
                world::IPlayer* const victim = soldier->getOccupingPlayer(); // [CHOSEN, not recovered] local name and const qualifier
                if (victim && // [CHOSEN, not recovered] combine occupant and team checks
                    ((victim->getTeam() == owner->getTeam() && victim->getIsManDown()) || // [CHOSEN, not recovered] group same team and down checks
                     (victim->getTeam() != owner->getTeam() && !victim->getIsManDown()))) // [CHOSEN, not recovered] group opposing team and standing checks
                {
                    if (world::GameLogicCollision::serverHandleCollisionForResurrecter( // [CHOSEN, not recovered] nested collision success test
                            projectile, hitObject, resurrectDamage, restoreHP, velocity, normal, // [CHOSEN, not recovered] forward parameters by retained names
                            collisionOffset, materialA, materialB)) // [CHOSEN, not recovered] use updated material parameter directly
                    {
                        triggerSpecialGameEvent(static_cast<SpecialGameEventType>(1), owner); // [CHOSEN, not recovered] event cast follows sibling handlers
                        world::IObject* const weapon = proj->getLauncherWeapon(); // [CHOSEN, not recovered] local name and const qualifier
                        if (proj->getPlayer() && weapon) // [CHOSEN, not recovered] group player and weapon checks
                        {
                            world::PlayerScoreData* const score = proj->getPlayer()->getScoreData(); // [CHOSEN, not recovered] local name and const qualifier
                            if (score) // [CHOSEN, not recovered] guard scoring with positive test
                                score->addBulletsGivingDamage(weapon->getTemplate()->getId(), 1, projectile); // [CHOSEN, not recovered] inline template ID lookup like siblings
                        }
                        return true; // [CHOSEN, not recovered] direct return after optional scoring
                    }
                }
            }
        }
    }
    return false; // [CHOSEN, not recovered] shared failure return after nested checks
}

bool ServerGameLogic::giveDamage(world::IObject* object, float damage, world::IPlayer* player,
                                 std::list<WeakPtr<world::IPlayer> >* assistList,
                                 world::IObject* sourceObject, int team, world::IObject* weapon,
                                 world::IObject* vehicle, Vec3 position, Vec3 direction, int material,
                                 bool a13, bool canTK, bool noFriendlyFireMod)
/* RECON: different 33:39170 */ {
    if (!object)
        return false;
    if (m_gameStatus != 1)                                                             
        return false;

    world::IArmorGLComp* armor = 0;
    for (; object; object = object->getParent())
    {
        armor = static_cast<world::IArmorGLComp*>(
            world::object_detail::LayoutAccess::armorComponent(object));              
        if (armor)
            break;
    }
    if (!armor)
        return false;

    bool teamHit = false;
    if (!(damage >= 0.1f))
        return false;

    world::IPlayerControlObject* sourcePco = 0;
    if (sourceObject)
    {
        sourcePco = static_cast<world::IPlayerControlObject*>(
            sourceObject->queryInterface(world::IID_IPlayerControlObject));
        if (sourcePco)
            team = sourcePco->getTeam();                                               
    }

    bool vehicleKill = false;
    bool resolved = false;             
    bool viaVehicleOnly = false;       
    if (player && weapon)
    {
        if (vehicle)
        {
            if (world::IObject* root = world::getRootParent(object))
            {
                world::IPlayerControlObject* rootPco = 0;
                for (world::IObject* o = root; o; o = o->getParent())
                {
                    rootPco = static_cast<world::IPlayerControlObject*>(
                        o->queryInterface(world::IID_IPlayerControlObject));
                    if (rootPco)
                        break;
                }
                if (rootPco && player && rootPco->getTeam())                           
                    teamHit = true;
            }
            resolved = true;
        }
    }
    else if (vehicle)
        viaVehicleOnly = true;
    if (!resolved)
    {
        if (!viaVehicleOnly)
        {
            if (sourcePco)
            {
                vehicle = sourceObject;
                if (!player)
                    player = sourcePco->getOccupingPlayer();                           
            }
            else
                vehicle = armor->getLastHitVehicle();                                  
        }
         
        if (!player)
            player = armor->getLastHitPlayer();                                        
        bool complete = false;
        if (vehicle)
        {
            if (weapon)
                complete = true;
            else
                vehicleKill = true;
        }
        if (!complete && !weapon)
            weapon = armor->getLastHitWeapon();                                        
    }

     
    if (vehicle && !weapon)
        vehicleKill = true;
    const bool lastDamageType = armor->getLastDamageType() == 1;                       
    damage = world::GameLogicDamage::calcDamage(object, damage, team, false, noFriendlyFireMod);
    world::GameLogicDamage::serverGiveDamage(object, damage, player, assistList, sourceObject, team,
                                             weapon, vehicle, position, direction, material,
                                             lastDamageType, a13, canTK, vehicleKill);

     
    world::IObject* armorObject = armor->getObject();                                  
    if (armorObject && armorObject->getTemplate()->getClassID() == world::CID_SoldierTemplate)
    {
        world::IPlayerControlObject* pco = 0;
        for (world::IObject* o = armorObject; o; o = o->getParent())
        {
            pco = static_cast<world::IPlayerControlObject*>(
                o->queryInterface(world::IID_IPlayerControlObject));
            if (pco)
                break;
        }
        world::IPlayer* victim = pco->getOccupingPlayer();                             
        std::list<WeakPtr<world::IPlayer> >* teamDamage = armor->getTeamDamagePlayers();    
        if (victim && !armor->isDestroyed())                                           
        {
            std::list<WeakPtr<world::IPlayer> >::iterator it = teamDamage->begin();
            for (; it != teamDamage->end(); ++it)
            {
                world::IPlayer* p = it->get();
                if (p && p == player)
                    break;
            }
            if (it == teamDamage->end())
                return teamHit;
            if (player->getTeam() == victim->getTeam())
            {
                {
                    python::PyRef args = python::buildArgs(player, object);
                    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(32), args.get());
                }
                int payload[3] = { 0, victim->getId(), player->getId() };
                PostRemoteEvent* toAttacker = new PostRemoteEvent(static_cast<EventCategory>(0), 11,
                                                                  player->getId(), payload, 12, 0.0f);
                game->sendGameEventIfPlaying(player->getId(), toAttacker);              
                PostRemoteEvent* toVictim = new PostRemoteEvent(static_cast<EventCategory>(0), 11,
                                                                victim->getId(), payload, 12, 0.0f);
                game->sendGameEventIfPlaying(victim->getId(), toVictim);
                teamDamage->erase(it);
                std::list<world::DamageFromPlayer>* ledger = armor->getDamageFromPlayers();    
                for (std::list<world::DamageFromPlayer>::iterator r = ledger->begin(); r != ledger->end();)
                {
                    std::list<world::DamageFromPlayer>::iterator cur = r++;
                    if (cur->player.get() == player)
                        ledger->erase(cur);
                }
            }
        }
    }
    else
    {
        std::list<world::DamageFromPlayer>* ledger = armor->getVehicleDamageFromPlayers();    
        if (!ledger->empty())
        {
            world::IObject* obj = armor->getObject();
            world::IPlayerControlObject* pco = 0;
            for (world::IObject* o = obj; o; o = o->getParent())
            {
                pco = static_cast<world::IPlayerControlObject*>(
                    o->queryInterface(world::IID_IPlayerControlObject));
                if (pco)
                    break;
            }
            if (pco)
            {
                bool found = false;
                int victimId = -1;
                int victimTeam = -1;
                world::IObject* root = world::getRootParent(armor->getObject());
                world::IPlayerControlObject* rootPco = 0;
                for (world::IObject* o = root; o; o = o->getParent())
                {
                    rootPco = static_cast<world::IPlayerControlObject*>(
                        o->queryInterface(world::IID_IPlayerControlObject));
                    if (rootPco)
                        break;
                }
                std::map<int, world::IPlayerControlObject*>* pcos = rootPco->getPcos();    
                for (std::map<int, world::IPlayerControlObject*>::iterator seat = pcos->begin();
                     seat != pcos->end(); ++seat)
                {
                    world::IPlayer* occupant = seat->second->getOccupingPlayer();
                    if (occupant)
                    {
                        found = true;
                        victimId = occupant->getId();
                        victimTeam = occupant->getTeam();
                        break;
                    }
                }
                if (player)
                {
                    const bool sameTeam = found ? victimTeam == player->getTeam()
                                                : rootPco->getDefaultTeam() == player->getTeam();    
                    if (sameTeam)
                    {
                        float sum = 0.0f;
                        for (std::list<world::DamageFromPlayer>::iterator r = ledger->begin();
                             r != ledger->end(); ++r)
                        {
                            if (player == r->player.get())
                                sum = sum + r->amount;
                        }
                        const float limit = reinterpret_cast<world::ScoreManager*>(world::scoreManager)
                                                ->getTeamVehicleDamageLimit();                 
                        if (sum >= armor->getMaxHitPoints() * limit / 100.0f)                 
                        {
                            {
                                python::PyRef args = python::buildArgs(player, object);
                                python::pythonHost()->handleEvent(static_cast<ScriptEvent>(32),
                                                                  args.get());
                            }
                            int payload[3] = { 1, victimId, player->getId() };
                            PostRemoteEvent* toAttacker = new PostRemoteEvent(
                                static_cast<EventCategory>(0), 11, player->getId(), payload, 12, 0.0f);
                            game->sendGameEventIfPlaying(player->getId(), toAttacker);
                            PostRemoteEvent* toVictim = new PostRemoteEvent(
                                static_cast<EventCategory>(0), 11, victimId, payload, 12, 0.0f);
                            game->sendGameEventIfPlaying(victimId, toVictim);
                            for (std::list<world::DamageFromPlayer>::iterator r = ledger->begin();
                                 r != ledger->end();)
                            {
                                std::list<world::DamageFromPlayer>::iterator cur = r++;
                                if (player == cur->player.get())
                                    ledger->erase(cur);
                            }
                        }
                    }
                }
            }
        }
    }
    return teamHit;
}

 
 
bool ServerGameLogic::heal(world::IObject* object, float amount, world::IPlayer* player,
                           int materialA, int materialB, float* outAmount, bool applyIt,
                           bool allowOwnVehicle)
/* RECON: different 33:14676 */ {
    typedef world::object_detail::LayoutAccess L;

    float healAmount = 0.0f;
    const bool ok = GameLogic::heal(object, amount, player, materialA, materialB, &healAmount,
                                    applyIt, allowOwnVehicle);
    if (applyIt || !ok)
        return ok;

    world::getRootParent(object);                                             

    world::IArmorGLComp* armor = 0;
    for (world::IObject* o = object; o; o = L::parent(o))                     
    {
        if (L::armorComponent(o))
        {
            armor = static_cast<world::IArmorGLComp*>(L::armorComponent(o));
            object = o;                                                       
            break;
        }
    }

    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = object; o; o = L::parent(o))
    {
        pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));              
        if (pco)
            break;
    }
    world::IPlayer* const occupant = pco ? pco->getOccupingPlayer() : 0;      

    if (player && occupant && occupant->getIsAIPlayer())                      
    {
        int occupantId = occupant->getId();                                   
        eventManager->postEvent(ECAI, 23, &occupantId, 0.0f);                
    }

    const float before = armor->getHitPoints();                               
    armor->heal(healAmount);                                                  
    const float healed  = armor->getHitPoints() - before;
    const float percent = healed * 100.0f / armor->getMaxHitPoints();        

    if (!(std::fabs(healed) > 0.0f))
        return false;
    if (!player)
        return true;

    if (L::objectTemplate(object)->getClassID() == world::CID_SoldierTemplate)
    {
        if (occupant == player)
            return true;
        if (player->getTeam() != pco->getTeam())                              
            return true;
        if (occupant)
            player->setHealRepairedAtTick(WorldPref::getTickCount(), true, false);    
        player->getScoreData()->addToHealScoreAmount(percent, object);        
        if (!player->getScoreData()->receiveHealScore(
                static_cast<world::IScoreManager*>(world::scoreManager)->getHealScoreLimit()))    
            return true;
        python::PyRef args = python::buildArgs(player, object);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(30), args.get());
        return true;
    }

    const int pcoTeam = pco ? pco->getTeam() : 0;                             
    if (occupant == player || player->getTeam() != pcoTeam)
        return true;
    if (occupant)
        player->setHealRepairedAtTick(WorldPref::getTickCount(), true, true);    
    player->getScoreData()->addToRepairScoreAmount(percent, object);
    if (!player->getScoreData()->receiveRepairScore(
            static_cast<world::IScoreManager*>(world::scoreManager)->getRepairScoreLimit()))    
        return true;
    python::PyRef args = python::buildArgs(player, object);
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(29), args.get());
    return true;
}

 
 
 
bool ServerGameLogic::replenishAmmo(world::IObject* object, float amount, world::IPlayer* player,
                                    int materialA, int materialB, float* outAmount, bool queryOnly)
/* RECON: different 33:22694 */ {
    typedef world::object_detail::LayoutAccess L;

    float given = 0.0f;
    const bool ok = GameLogic::replenishAmmo(object, amount, player, materialA, materialB, &given, queryOnly);
    if (!ok)
    {
        if (player)
            player->setGaveAmmoAtTick(0, true);                               
        return ok;
    }
    if (queryOnly)
        return ok;
    if (!player)
        return true;

    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = object; o; o = L::parent(o))
    {
        pco = static_cast<world::IPlayerControlObject*>(
            o->queryInterface(world::IID_IPlayerControlObject));              
        if (pco)
            break;
    }
    world::IPlayer* const occupant = pco ? pco->getOccupingPlayer() : 0;      

    if (occupant != player && occupant && occupant->getTeam() == player->getTeam())    
    {
        player->setGaveAmmoAtTick(WorldPref::getTickCount(), true);           
        player->getScoreData()->addToAmmoScoreAmount(given, object);          
        if (player->getScoreData()->receiveAmmoScore(
                static_cast<world::IScoreManager*>(world::scoreManager)->getAmmoScoreLimit()))    
        {
            python::PyRef args = python::buildArgs(player, object);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(31), args.get());
        }
    }

    if (pco)
    {
        if (occupant && L::objectTemplate(occupant->getVehicle())->getClassID() == world::CID_SoldierTemplate)    
        {
            occupant->setGaveAmmoAtTick(WorldPref::getTickCount(), false);
        }
        else
        {
            std::map<int, world::IPlayerControlObject*>* const pcos = pco->getPcos();    
            for (std::map<int, world::IPlayerControlObject*>::iterator it = pcos->begin();
                 it != pcos->end(); ++it)
            {
                world::IPlayer* const seated = it->second->getOccupingPlayer();           
                if (!seated)
                    continue;
                world::IObject* const seatObject = static_cast<world::IObject*>(
                    it->second->queryInterface(world::IID_IObject));
                if (!seatObject)
                    continue;
                world::IVehicleHudComp* const hud =
                    static_cast<world::IVehicleHudComp*>(L::vehicleHudComponent(seatObject));    
                if (!hud)
                    continue;
                if (!hud->getHudInfo()->useChildHud)                                      
                    seated->setGaveAmmoAtTick(WorldPref::getTickCount(), false);
            }
        }
    }
    return true;
}

 
 
 
 
void ServerGameLogic::handleExplosion(Vec3 position, float radius, int material, float damage,
                                      world::IPlayer* player,
                                      world::IArmorGLComp* ignoredArmor, int team,
                                      world::IObject* weapon, world::IObject* vehicle,
                                      float force, world::IObject* sourceProjectile,
                                      world::IObject* affectedObject, float yMod,
                                      bool canTK, bool includeSource)
{
    if (world::GameLogicExplosion::serverHandleExplosion(
            position, radius, material, damage, player, ignoredArmor, team, weapon, vehicle,
            force, sourceProjectile, affectedObject, yMod, canTK, includeSource))
    {
        triggerSpecialGameEvent(SGE_HitIndicator, player);
        if (player && weapon)
        {
            world::PlayerScoreData* const score = player->getScoreData();
            if (score)
            {
                score->addBulletsGivingDamage(weapon->getTemplate()->getId(), 1,
                                              sourceProjectile);
            }
        }
    }
}

 
 
 
bool ServerGameLogic::getNewKit(world::IPlayer* player)
/* RECON: different 33:27489 */ {
    typedef world::object_detail::LayoutAccess L;

    std::map<int, std::string>::iterator it =
        m_kits.find((player->getTeam() << 8) + player->getKit());
    if (it == m_kits.end())
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 3757, "")
            << "TBM: Unable to create the requested kit!";
        return false;
    }

    world::IObjectTemplate* const templ = world::objectTemplateManager->getTemplate(it->second);    
    world::KitTemplate* const kitTemplate =
        static_cast<world::KitTemplate*>(templ->queryImplementation(world::CID_KitTemplate));    
    if (!kitTemplate)
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 3764, "")
            << "TBM: Unable to create the requested kit! " << it->second;
        return false;
    }

    world::IObject* const kit = game->createObjectOnAllClients(kitTemplate,
        Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f), true, 0, 0);
    if (kit)
    {
        handlePickup(kit, player, player->getVehicle(), true);
        return true;
    }

    if (L::objectTemplate(kit)->getClassID() != world::CID_KitTemplate)
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/ServerGameLogic.cpp", 3774, "")
            << "TBM: Unable to create the requested kit!";
        return false;
    }
    return false;
}

 
 
void ServerGameLogic::setDefaultTimeToNextAIWave(float value)
{
    m_defaultTimeToNextAIWave = value;
}

 
 
 
float ServerGameLogic::getDefaultTimeToNextAIWave()
{
    return m_defaultTimeToNextAIWave;
}

 
 
 
void  ServerGameLogic::setHitIndicationThreshold(float v) { m_hitIndicationThreshold = v; }

 
 
 
float ServerGameLogic::getHitIndicationThreshold()        { return m_hitIndicationThreshold; }

namespace python {

 
 
 
 
PyObject* to_py(world::IPlayer* player);

PyRef buildArgs(world::IPlayer* const& a0, world::IPlayer* const& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* tuple = PyTuple_New(2);
    PyTuple_SetItem(tuple, 0, to_py(a0));
    PyTuple_SetItem(tuple, 1, to_py(a1));

    PyRef result(tuple);
    Py_DECREF(tuple);
    return result;
}

}  

 
 
 
 
bool ServerGameLogic::resurrect(world::IProjectileObject* projectile, world::IObject* object,
                                float amount, float resurrectDamage, float restoreHitPoints,
                                world::IPlayer* player, int materialA, int materialB)
/* RECON: different 33:18367 */ {
    typedef world::object_detail::LayoutAccess L;

    if (!object || m_gameStatus != GameStatus_Playing)
        return false;

    world::IArmorGLComp* armor = 0;
    for (world::IObject* current = object; current; current = L::parent(current))
    {
        world::IObjectComponent* const component = L::armorComponent(current);
        if (component)
        {
            armor = static_cast<world::IArmorGLComp*>(component);
            break;
        }
    }
    if (!armor || armor->getStatus() == 2)
        return false;

    world::getRootParent(object);                                       

    const world::IObjectTemplate* const objectTemplate = L::objectTemplate(object);
    if (!const_cast<world::IObjectTemplate*>(objectTemplate)->queryImplementation(
            world::CID_SimpleObjectTemplate))
        return false;

    const float damageModifier =
        static_cast<world::MaterialManager*>(world::materialManager)->getDamageMod(
            static_cast<unsigned int>(materialA), static_cast<unsigned int>(materialB));
    if (damageModifier <= 0.0f)                                        
        return false;

    world::IPlayerControlObject* controlObject = 0;
    for (world::IObject* current = object; current; current = L::parent(current))
    {
        controlObject = static_cast<world::IPlayerControlObject*>(
            current->queryInterface(world::IID_IPlayerControlObject));
        if (controlObject)
            break;
    }
    world::IPlayer* const occupant = controlObject ? controlObject->getOccupingPlayer() : 0;

    if (armor->getStatus() != 1)
    {
        world::IObject* activeWeapon = 0;
        if (player->getVehicle())                                      
        {
            world::IPlayerControlObject* playerControlObject = 0;
            for (world::IObject* current = player->getVehicle(); current;
                 current = L::parent(current))                          
            {
                playerControlObject = static_cast<world::IPlayerControlObject*>(
                    current->queryInterface(world::IID_IPlayerControlObject));
                if (playerControlObject)
                    break;
            }
            activeWeapon = playerControlObject->getActiveWeapon(0);     
        }

        std::list<WeakPtr<world::IPlayer> > assistPlayers;
        Vec3 zero( 0.0f, 0.0f, 0.0f );
        Vec3 forward( 0.0f, 0.0f, 1.0f );
        const int team = player->getTeam();
        world::IObject* const projectileObject = static_cast<world::IObject*>(
            static_cast<world::GenericProjectile*>(projectile)->queryInterface(world::IID_IObject));

        const float adjustedAmount = damageModifier * amount;
        const float hitPoints = armor->getHitPoints();
        const float damage = adjustedAmount < hitPoints ? adjustedAmount : hitPoints;
        giveDamage(object, damage, player, &assistPlayers, projectileObject, team,
                   activeWeapon, 0, zero, forward, materialA, true, true, false);
        return true;
    }

    armor->revive(damageModifier * resurrectDamage);
    if (armor->getStatus() != 0)
        return false;

    if (restoreHitPoints > armor->getHitPoints())
        armor->setHitPoints(restoreHitPoints);

    if (player && L::objectTemplate(object)->getClassID() == world::CID_SoldierTemplate)
    {
        char voiceMessage[36];
        std::strcpy(voiceMessage, "get_up");                            
         
        const TargetChannel channel = TCLocal;
        std::memcpy(voiceMessage + 32, &channel, sizeof channel);

        if (player->getIsAIPlayer())
        {
            int messageId = 0;
            const std::string emptyFilter;
            const std::string emptyVoice;
            const std::string message(voiceMessage);
            if (static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->namesToIds(
                    &messageId, 0, 0, message, emptyVoice, emptyFilter))
            {
                EventNode* const node = createRadioMessageReceivedEvent(
                    player->getId(), static_cast<unsigned char>(messageId),
                    static_cast<unsigned char>(player->getId()),
                    static_cast<unsigned char>(player->getTeam()), 0, TCLocal, 3);
                eventManager->postEvent(ECNetwork, node, 0.0f);
            }
        }
        else if (player == world::playerManager->getLocalHumanPlayer())
        {
            game->radioMessage(TCLocal, std::string(voiceMessage), player, 0, true, false);
        }
        else
        {
            PostRemoteEvent* const event = new PostRemoteEvent(
                ECHud, 51, false, voiceMessage, 36, 0.0f);
            game->sendGameEventIfPlaying(static_cast<unsigned int>(player->getId()), event);
        }

        if (occupant)
        {
            occupant->setIsManDown(false);
            occupant->setSpawnAtTick(0);
            python::PyRef args = python::buildArgs(occupant, player);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(2), args.get());
        }
    }

    return true;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:881 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
