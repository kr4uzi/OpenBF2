/* RECON: partial 33:688 */ #line 1 "Game/GameServer/GameServer.cpp"
 
 
 

#if defined(__APPLE__) && !DEDICATED
#include "../../Platform/macOS/Warmup.h"    
#endif
#include "GameServer.h"
#include "VoipServerConnection.h"
#include "ClientInfo.h"                     
#include "../Persistence/AntiHacks.h"       
#include "../Persistence/GSServerSideNameValidation.h"   
#include "../Common/ClientConnection.h"
#include "../Common/ServerConnection.h"     
#include "../GameLogic/SquadManager/ISquadManager.h"
#if !DEDICATED
#include "../GeneralSettings.h"           
#include "../../Sound/BfSound.h"
#include "../Main/BF2ClientSeams.h"        
#include "../../Menu/BF2HudManager.h"
#endif
#include "ServerInfo.h"                     
#include "../Common/GameEventManager.h"     
#include "../Common/GhostManager.h"         
#include "../../Core/System.h"              
#include "../DemoRecorder/DemoRecorder.h"   
#include "../DemoAvailableInfo.h"

#include <algorithm>                        
#include "../GameEvents/ChallengeEvent.h"   
#include "../Common/GameEvent.h"
#include "../Common/CreateObjectEvent.h"           
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../Objects/IObjectTemplate.h"           
#include "../IGameLogic.h"                      
#include "../Python/PythonHost.h"               
#include "../Python/PyRef.h"                    
#include "../Common/PlayerAction.h"              
#include "../GameLogic/ActionBuffer.h"           
#include "../../Core/System.h"                   
#include "../GameEvents/CreatePlayerEvent.h"    
#include "../GameEvents/ChangePlayerNameEvent.h"
#include "../GameEvents/VoipOnOffEvent.h"        
#include "../GameEvents/VoipSessionEvent.h"     
#include "../GameEvents/RadioMessageEvent.h"    
#include "../GameEvents/EnterVehicleEvent.h"    
#include "../Objects/Game/Soldier.h"            
#include "../Objects/Game/KitTemplate.h"        
#include "../GameEvents/ExitVehicleEvent.h"     
#include "../GameLogic/GameLogic.h"             
#include "../GameLogic/ServerGameLogic.h"       
#include "../GameLogic/VoiceMessages.h"
#include "VoipServerConnection.h"               
#include "../GameLogic/SpawnSystem/SpawnManager.h"    
#include "../GameLogic/SpawnSystem/SpawnGroup.h"      
#include "../../AI/AIInterface/AIInstance.h"    
#include "../../AI/AIInterface/IAIEventCourier.h"  
#include "../../AI/AIInterface/SingletonServer.h"  
#if defined(_WIN32)
#include "../../AI/AIDLL/AI/Main/BF2AI.h"       
#endif
#include "../Main/BF2Engine.h"                  
#include "../PunkBuster/PbGlue.h"             
#include "../Utility/BuildNrUtil.h"             
#include "../../Core/ClassManager.h"            
#include "../../Core/EventManager.h"            
#include "../Objects/ICameraObject.h"           
#include "../Objects/Base/FreeCamera.h"         
#include "../Objects/Base/Camera.h"             
#include "../Objects/Base/SimpleObjectTemplate.h"    
#include "../../Physics/PhysicsUtil.h"         
#include "../Python/PythonHost.h"              
#include "../../Core/Ids.h"                     
#include "../../Core/IProfilerClient.h"         
                                                
#include "../../Core/LoadStat.h"                
#include "../../Core/SettingsRepostitory.h"     
#include "../../Core/StringUtil.h"              
#include "../../Core/System.h"                  
#include "../../IO/BitStream.h"                 
#include "../../IO/Input/Input.h"               
#include "../../IO/ChecksumContext.h"           
#include "../../IO/File/FileManager.h"          
#include "../../IO/Console/Console.h"           
#include "../../IO/Stream/IStream.h"            
#include "../../IO/Network/INetworkable.h"      
#include "../../IO/Network/NetworkManager.h"
#include "../GameEvents/DestroyObjectEvent.h"   
#include "../Common/StringManager.h"            
#include "../Common/DataBlockManager.h"         
#include <cstring>                              
#include <cctype>                               
#include "../../IO/Network/NetworkStats.h"      
#include "../Common/IClientConnection.h"        
#include "../../Scene/Object/ObjectManager.h"   
#include "../Objects/IObject.h"
#include "../GameEvents/DestroyPlayerEvent.h"    
#include "../Objects/ObjectLayoutAccess.h"       
#include "../Objects/GameLogicComp/IAbilityGLComp.h"    
#include "../Objects/ISoldier.h"                 
#include "../Objects/Game/Kit.h"                 
#include "../Objects/PlayerControlObjectTemplate.h"    
#include "../Main/Game.h"                        
#if !DEDICATED
#include "../Common/ClientVoteManager.h"          
#include "../HudInformationLayer.h"
#endif
 
#include "ServerInfo.h"                          
#include "../MatchMaking/Server/MatchMakingServer.h"    
#include "ServerVoteManager.h"                   
#include "BanList.h"                             
#include "../GameEvents/ChallengeResponseEvent.h"   
#include <cstdio>                               
#include "../DemoRecorder/DemoRecorder.h"
#include "AutoRecorder.h"
#include "../Persistence/HTTPRequest.h"          
#include "../Persistence/IStatsManager.h"        
#include "../Persistence/PlayerUnlockInfo.h"
#include "../Objects/IPlayer.h"                  
#include "../Objects/IWeaponObject.h"            
#include "../Objects/Game/StickyProjectileManager.h"  
#include "../Objects/ObjectLayoutAccess.h"       
#include "../Utility/Vars.h"                     
#include "../../Scene/Object/PlayerManager.h"    
#include "../../Physics/PhysicsNodeManager.h"    
#include "../../Physics/ResponsePhysicsManager.h"    
#include "../../IO/Network/ProtocolLayer/NetServer.h"  
                                                       

#include <cstdlib>                              
#include <iostream>                             
#include <sstream>
#include "../../Scene/Object/WorldObjTemplPortal/PortalManager.h"   
#include "../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {

extern ServerSettings* serverSettings;       
extern ReservedSlots*  reservedSlots;        
extern MapList*        mapList;              
extern ClassManager*   classManager;         
extern BF2Engine*      bf2Engine;            
extern IBase*          profiler;             
                                             
extern IBase*          squadManager;         
                                             
                                             
namespace {


void destroyMatchMakingServer(MatchMakingServer* mm) /* RECON: unverified */ { delete mm; }


inline ServerConnection* asServerConnection(IClientConnection* c)
/* RECON: unverified */ {
    return reinterpret_cast<ServerConnection*>(c);
}

 
 
extern "C" char* gcd_getkeyhash(int gameid, int localid);

void cdkey_auth_callback(int localId, AuthResult result, void* context)
/* RECON: unverified */ {
    GameServer* const gs = static_cast<GameServer*>(context);
    switch (result)
    {
    case AR_AUTHORIZED:
        if (!serverSettings->getSvPunkBuster())
        {
            gs->authOk(localId);
        }
        else
        {
            std::string ipAndPort;
            gs->getConnectionIpAndPort(localId, ipAndPort);
            char* hash = gcd_getkeyhash(gamespy::g_gameID, localId);
             
            const char* reason = PbAuthClient(const_cast<char*>(ipAndPort.c_str()), 1, hash);
            if (reason) gs->kickPlayer(localId, static_cast<io::PResult>(34), std::string(reason));
            else gs->authOk(localId);
        }
        break;
    case AR_NO_AUTH:      gs->authOk(localId);          break;
    case AR_FAILURE_19:   gs->authFailed(localId, 19u); break;
    case AR_KEY_REJECTED: gs->authFailed(localId, 20u); break;
    case AR_KEY_DISABLED: gs->authFailed(localId, 37u); break;
    }
}

}  

 
 
bool GameServer::init()
/* RECON: different 33:48860 */ {
    m_numPlayers = 0;
    m_initComplete = false;
    m_initTime = g_system->getWallClockTime();
    serverSettings->load();
    reservedSlots->load();

    m_isInternetServer = serverSettings->m_internet;
    if (m_isInternetServer)
        m_maxConnectionType = serverSettings->m_maxConnectionType;
    else
    {
        m_maxConnectionType = 5;
        serverSettings->m_punkBuster = false;
    }

     
    if (serverSettings->getRanked() && !PB_get_sv_punkbusterInstalled())
        Debug(DEBUGTYPE_7, "Game/GameServer/GameServer.cpp", 617)
            << "Cannot run a ranked server without punkbuster installed and enabled.";
    m_isPunkBusterEnabled = serverSettings->getSvPunkBuster();

     
     
     
     
    m_autoRecorder = new AutoRecorder(this, bf2Engine->demo);
    mapList->clear(false);
    mapList->load(false);
    if (mapList->getMapCount() > 0)
        mapList->setCurrentMap(0, true);
    limitCoopPlayers();

    m_matchMakingServer = new MatchMakingServer(this);
    if (!m_matchMakingServer->initializeServices(m_isInternetServer))
    {
         
         
         
         
         
         
        std::ostringstream message;
        message << "FATAL ERROR: Your server cannot communicate with the required internet backends.\n"
                << "Please read the documentation for the dedicated server to find out what ports you\n"
                << "need to open in your firewall and/or NAT products. Changing server to unranked.\n";
        Debug(DEBUGTYPE_8, "Game/GameServer/GameServer.cpp", 646) << message.str();
        Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 647) << message.str();
        serverSettings->setRanked(false);
    }
     
    m_matchMakingServer->getAuthenticator()->setStatusCallback(&cdkey_auth_callback, this);

    m_statsManager = static_cast<IStatsManager*>(classManager->createInstance(
        std::string("dice.hfe.StatsManager"), IID_IStatsManager, 0));
    const bool ranked = serverSettings->getRanked();
    if (ranked)
        m_statsManager->connect();  

     
     
     
     
    {
        const std::string openBf2Con =
            settings->stringGet(std::string("GSModDirectory"), std::string("mods/bf2")) + "/openbf2.con";
        if (io::fileManager->fileExists(openBf2Con))
        {
            const bool useRelative = io::mainConsole->getUseRelativePaths();
            io::mainConsole->setUseRelativePaths(false);
            std::string out;
            io::mainConsole->runFullAccess(openBf2Con, "", "", "", "", "", "", "", "", out);
            io::mainConsole->setUseRelativePaths(useRelative);
        }
    }

    if (!python::pythonHost()->initialize(false))
        Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 669)
            << "failed to initialize python host";

     
     
     
     
    if (ranked)
    {
        IPlayerUnlockInfo* unlockInfo = getPlayerUnlockInfo();  
        if (unlockInfo)
        {
             
             
            io::fileManager->fileExists(std::string("python/bf2/stats/medals.py"));
            io::fileManager->fileExists(std::string("python/bf2/stats/snapshot.py"));
            const bool providerExists =
                io::fileManager->fileExists(std::string("python/bf2/stats/providerID.sec"));
            const bool authorized = unlockInfo->getRanked();  
            const bool pythonValid = isPythonValid();         
            if (!authorized || !pythonValid || !providerExists)
            {
                 
                 
                 
                Debug(DEBUGTYPE_7, "Game/GameServer/GameServer.cpp", 691)
                    << "Server trying to use unauthorized ranking services";
                return false;
            }
        }
    }

    if (!serverSettings->m_adminScript.empty())
        python::pythonHost()->initializeAdminMod(serverSettings->m_adminScript);

    m_useContentChecking = false;
    const bool standard = loadStdArchiveFingerprints("std_archive.md5", m_stdArchiveMd5);
    const bool standardMod = loadStdArchiveFingerprints("std_archive_mod.md5", m_stdArchiveModMd5);
    const bool booster = loadStdArchiveFingerprints("bst_archive.md5", m_bstArchiveMd5);
    const bool boosterMod = loadStdArchiveFingerprints("bst_archive_mod.md5", m_bstArchiveModMd5);
    m_useContentChecking = standard && standardMod && booster && boosterMod;
    loadMiscFingerprints();
    serverInfo->m_block.useContentChecking = m_useContentChecking;
    m_initComplete = true;
    return true;
}
 
 
 
extern IBase* spawnManager;

 
 
 
 
static const std::string::size_type kMaxPlayerNameLength = 23;  // [CHOSEN, not recovered] existing constant name and storage type

 
 
 
 
world::IPlayer* GameServer::createPlayerWithValidName(const std::string& name, int id)  // [CHOSEN, not recovered] parameter names follow existing declaration
{
    if (m_numPlayers >= settings->intGet("GSMaxNrOfPlayers", 64))  // [CHOSEN, not recovered] member and method follow offset and slot
        return 0;  // [CHOSEN, not recovered] null spelling follows existing return

    const int length = static_cast<int>(name.size());  // [CHOSEN, not recovered] local name and explicit signed conversion
    int keep = kMaxPlayerNameLength;  // [CHOSEN, not recovered] local name and initial assignment
    if (keep > length)  // [CHOSEN, not recovered] signed minimum expressed as conditional
        keep = length;  // [CHOSEN, not recovered] separate assignment to length limit
    const std::string base(name, 0, keep);  // [CHOSEN, not recovered] local name and const qualification
    world::IPlayer* player = world::playerManager->createPlayer(world::CID_Player, base, id);  // [CHOSEN, not recovered] local name and method from slot
    if (!player)  // [CHOSEN, not recovered] nested retry form retained
    {
        player = world::playerManager->createPlayer(world::CID_Player,  // [CHOSEN, not recovered] method name from slot 0x74
                                                    base + formatString("_%d", id), id);  // [CHOSEN, not recovered] inline expression uses existing local names
        if (!player)  // [CHOSEN, not recovered] nested retry form retained
        {
            int n = 0;  // [CHOSEN, not recovered] suffix counter name and signedness
            do  // [CHOSEN, not recovered] loop form follows bottom test
            {
                player = world::playerManager->createPlayer(world::CID_Player,  // [CHOSEN, not recovered] method name from slot 0x74
                                                            base + formatString("_%d", n), id);  // [CHOSEN, not recovered] inline expression uses existing local names
                ++n;  // [CHOSEN, not recovered] prefix increment spelling retained
            }
            while (!player);  // [CHOSEN, not recovered] loop form follows bottom test
        }

        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Player name already taken: " << base;  // [CHOSEN, not recovered] removed diagnostic, text guessed
    }

    io::networkManager->addNetworkable(player->getNetworkable(),  // [CHOSEN, not recovered] accessor name from slot 0x190
                                      static_cast<unsigned short>(player->getId() + 1));  // [CHOSEN, not recovered] accessor from slot 0x54 and cast spelling
    return player;  // [CHOSEN, not recovered] local name follows existing return
}

 
 
 
int GameServer::createPlayer(const std::string& name, bool isAI)
/* RECON: different 33:59114 */ {
    int id = 255;

    if (isAI)
    {
        if (!ai::g_aiInstance)   
        {
            Debug(DEBUGTYPE_1, "Game/GameServer/GameServer.cpp", 3546, __FILE__)
                << "Failed to create ai player, AI not enabled.";
            return -1;
        }

         
         
        for (id = 255 - world::playerManager->getNumberOfPlayers();
             world::playerManager->getPlayerFromId(id);
             --id)
        {
        }
    }

    world::IPlayer* player = createPlayerWithValidName(name, id);
    if (!player)
        return -1;

     
     
    player->setIsAIPlayer(isAI);
    player->setIsRemote(isAI);

    eventManager->postEvent(static_cast<EventCategory>(1), 4, player, 0.0f);    

    sendGameEventToAllConnected(new CreatePlayerEvent(player, true));

    if (!isAI)
    {
        world::playerManager->setLocalHumanPlayer(id);               
        player->setIsConnected(true);
    }

     
     
    {
        python::PyRef args = python::buildArgs(static_cast<world::IPlayer*>(player));
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(14), args.get());
    }

     
    int sessionId = player->getVoipSessionId();
    if (!sessionId)
    {
         
         
         
        sessionId = VoipServerConnection::GetInstance()->CreateClientSessionId(player->getId());
    }
    player->setVoipSessionId(static_cast<unsigned short>(sessionId));

    sendGameEvent(player->getId(), new VoipSessionEvent(sessionId));
    return player->getId();
}

 
 
int GameServer::createAndSpawnAIPlayer(const std::string& name, int teamId, int kitId)
/* RECON: different 33:45454 */ {
     
     
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 0, "")
            << "Creating ai player.";

    const std::list<int>& groups =
        static_cast<SpawnManager*>(spawnManager)->getGroupsForTeam(teamId);

    std::list<int>::const_iterator it = groups.begin();
    for (; it != groups.end(); ++it)
    {
        ISpawnGroup* group = static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(*it);
        if (group && group->getActive(true))                                         
            break;
    }
    if (it == groups.end())
        return -1;

    const int id = createPlayer(name, true);
    world::IPlayer* player = world::playerManager->getPlayerFromId(id);
    if (!player)
        return -1;

    player->setTeam(teamId, false);      
    player->setKit(kitId);               
    player->setSpawnGroup(*it);          

    eventManager->postEvent(static_cast<EventCategory>(1), 5, player, 0.0f);
    return id;
}

 
 
 
void GameServer::sendGameEventIfConnected(unsigned int connectionId, GameEvent* event)  // [CHOSEN, not recovered] function moved here only for register state
{
    _sendGameEvent(connectionId, event, true, false);
}

bool GameServer::startServer(const std::string& a1, int port, int  )
{
    if (m_netServer)
        return false;

    while (false)  // [CHOSEN, not recovered] compiled-out statement, only its stack slots show
    {
        Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 0).getStream()  // [CHOSEN, not recovered] guessed debug statement
            << formatString("Creating server instance");  // [CHOSEN, not recovered] guessed message text
    }

    m_netServer = new io::NetServer();
    m_netServer->setVersion(BuildNrUtil::getNetVersionNumber());    
    if (!m_netServer)
    {
         
        Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 1354).getStream()
            << formatString("Failed to create server instance");
        return false;
    }

    m_netServer->setPassword(serverSettings->getPassword());         
#if !DEDICATED
     
     
     
    if (!isDedicated())
    {
        int connections = serverSettings->getMaxPlayers() - 1;
        if (connections < 0)
            connections = 1;
        m_netServer->setMaxNumberOfConnections(connections);                            
    }
    else
#endif
    m_netServer->setMaxNumberOfConnections(
        serverSettings->getMaxPlayers());                                               

    m_bitStream = new io::BitStream(0, 0);                   
    if (!m_bitStream)
    {
         
        Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 1376).getStream()
            << formatString("failed to create bitstream");
    }

    if (m_netServer)
    {
         
        const int netInit = m_netServer->init(a1, port, true);
#if defined(__APPLE__)
         
        if (std::getenv("BF2_HOST_TRACE"))
            std::fprintf(stderr, "[host] NetServer::init(%s, %d) -> %d\n", a1.c_str(), port, netInit);
#endif
        if (netInit != 0)                                 
        {
            if (m_netServer)
                delete m_netServer;
            m_netServer = 0;
            return false;
        }
    }

    m_connections.clear();

    m_port = port;
    if (m_netServer)
        m_svStartTime = m_netServer->getTime();

    registerStaticNetworkables();

    const std::string& level = settings->stringGet("GSLoadLevel", "");
    if (!level.empty())
    {
        if (settings->boolGet("GSMenu", false) == false)
        {
            if (mapList->getMapCount() > 0)
                mapList->insertEntry(0, level, settings->stringGet("GSGameMode", "gpm_cq"), 0, false);
            else
                mapList->appendEntry(level, settings->stringGet("GSGameMode", "gpm_cq"), 0, false);
            mapList->setCurrentMap(0, false);
        }
    }

    if (mapList->getMapCount() == 0)
    {
         
        std::cout << "No maps in maplist. Please add atleast one map, or use +loadLevel command.";
        Debug(DEBUGTYPE_8, "Game/GameServer/GameServer.cpp", 1423)
            << "No maps in maplist, exiting.";
        bf2Engine->quitNextFrame();
        return false;
    }

     
     
    const MapList::Entry* entry = mapList->getEntry(mapList->getCurrentMap());
    std::string levelName = entry->name;
    settings->stringSet("GSLoadLevel", levelName);                           

     
    bool profilerKeepAlive = false;
    if (profiler && static_cast<IProfilerClient*>(profiler)->getEnable())
        profilerKeepAlive = true;

    if (!levelName.empty())
    {
        const bool loaded = game->loadPath(levelName);
#if defined(__APPLE__)
         
        if (std::getenv("BF2_HOST_TRACE"))
            std::fprintf(stderr, "[host] loadPath(%s) -> %d\n", levelName.c_str(), loaded ? 1 : 0);
#endif
        if (!loaded)                                         
        {
#if !DEDICATED
             
            if (!isDedicated())
            {
                Debug(DEBUGTYPE_8, "Game/GameServer/GameServer.cpp", 1454)
                    << "Couldn't load the first map in the maplist, exiting.";
                static_cast<IProfilerClient*>(profiler)->setEnable(false);
                return false;
            }
#endif
            bf2Engine->quitNextFrame();
            if (!profilerKeepAlive)
                return false;
        }
    }

#if !DEDICATED
     
     
    if (!isDedicated())
    {
        const int localPlayer = createPlayer(settings->stringGet("GSPlayerName", "player"), false);
#if defined(__APPLE__)
         
        if (std::getenv("BF2_HOST_TRACE"))
            std::fprintf(stderr, "[host] createPlayer -> %d\n", localPlayer);
#endif
        if (localPlayer == -1)
            return false;
#if defined(__APPLE__)
        bf2warmup::localPlayerJoined();              
#endif
    }
#endif

     
     
    while (false)  // [CHOSEN, not recovered] compiled-out statement, only its stack slots show
    {
        char text[64];  // [CHOSEN, not recovered] type and size fit the stack slots
        text[0] = 0;  // [CHOSEN, not recovered] guessed use of the guessed buffer
        Debug(DEBUGTYPE_8, "Game/GameServer/GameServer.cpp", 0) << text;  // [CHOSEN, not recovered] guessed debug statement
    }

    VoipServerConnection::GetInstance()->Init();
    const bool voipEnabled =
        reinterpret_cast<const bool&>(VoipServerConnection::GetInstance()->m_infoByte4314);  // [CHOSEN, not recovered] cast of the member guessed
    const int voipInfo4318 = VoipServerConnection::GetInstance()->m_infoDword4318;
    const unsigned short voipInfo4400 =
        static_cast<unsigned short>(VoipServerConnection::GetInstance()->m_infoWord4400);
    const unsigned short voipInfo4408 =
        static_cast<unsigned short>(VoipServerConnection::GetInstance()->m_infoWord4408);
    const int voipInfo4410 = VoipServerConnection::GetInstance()->m_infoDword4410;
    gameLogic->storeVoipServerInfo(voipEnabled, voipInfo4318, voipInfo4400, voipInfo4408,
                                   voipInfo4410);
#if !DEDICATED


    if (voipEnabled && !isDedicated())
        gameLogic->startupVoipClient();
#endif
    return true;
}

 
void GameServer::handleDataBlock(EventNode* node, void*  )
/* RECON: different 33:14420 */ {
    DataBlockReadyEvent* const block = static_cast<DataBlockReadyEvent*>(node);
    const unsigned int blockEventId = block->m_blockEventId;
    const int          connectionId = block->m_connectionId;

    if (blockEventId == 1)                                       
    {
        ClientInfo clientInfo;
        clientInfo.setFromDataBlock(block->m_data, block->m_size);
        handleClientInfo(connectionId, &clientInfo);            
    }
    else if (blockEventId == 6)                                  
    {
        const std::string text(reinterpret_cast<const char*>(block->m_data), block->m_size);
        python::PyRef args = python::buildArgs(connectionId, text);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(38), args.get());
    }
}

 
 
 
 
void GameServer::handleHudEvent(unsigned int id, EventNode* node, void* data)
/* RECON: different 33:11445 */ {
    (void)node;                                              

    switch (id)
    {
    case 18:
        {
            const unsigned int connectionId = *reinterpret_cast<unsigned int*>(data);
            if (connectionId != 255)
                game->sendGameEventIfConnected(connectionId,
                                               new PostRemoteEvent(ECHud, 18, false, 0, 0, 0.0f));
        }
        break;
    case 19:
        {
            const unsigned int connectionId = *reinterpret_cast<unsigned int*>(data);
            if (connectionId != 255)
                game->sendGameEventIfConnected(connectionId,
                                               new PostRemoteEvent(ECHud, 19, false, 0, 0, 0.0f));
        }
        break;
    case 63:
        m_mapInfo.setCommanderEnabled(*reinterpret_cast<int*>(data) != 0);
        break;
    }
     
     
}

 
 

 
 
 
void GameServer::waitForClients()
/* RECON: different 33:26307 */ {
    m_isWaitingForClients = true;                            
    m_clientAckedEndOfRoundGuard = 0;                        

    PostRemoteEvent* ev = new PostRemoteEvent(
        static_cast<EventCategory>(6), 20, 0, 0, 0, 0.0f);   
    sendGameEventToAll(ev);                                  

    unsigned int count = (unsigned int)m_connections.size();     
    double deadline = g_system->getWallClockTime() + 10.0;       
    for (;;)
    {
        double now = g_system->getWallClockTime();
        if (deadline <= now || m_clientAckedEndOfRoundGuard >= count)
            break;
        game->update(0, -1.0f);                              
        if (bf2Engine)
            bf2Engine->updateStatusMonitor(true);            
        g_system->sleep(0);                                  
    }
    m_isWaitingForClients = false;
}

 
bool GameServer::handleUnloadLevel()
{
    unload();                                                
    m_mapInfo.clear();
    loadStat->unregisterLoadCallback();
    loadStat->resetLoadStats();
    return false;
}

bool GameServer::loadPath(const std::string& levelName)
{
    limitCoopPlayers();

     
    bf2crt::srand((unsigned int)(g_system->getWallClockTime() * 1000.0));
    m_mapInfo.setChallengeOrdinal(bf2crt::rand() % 10);              

    if (m_loadState)                                         
        unload();                                            

     
     
    eventManager->postEvent(static_cast<EventCategory>(5), 2, (void*)levelName.c_str(), 0.0f);
    eventManager->postEvent(static_cast<EventCategory>(2), 3, 0, 0.0f);
    m_loadState = 1;                                         

    if (!squadManager)
    {
        BF_ASSERT(classManager);  // [CHOSEN, not recovered] compiled-out check guessed
        squadManager = classManager->createInstance(
            CID_SquadManager, IID_ISquadManager, 0);         
                                                             
        if (!squadManager)
        {
             
            Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 3789)
                << "Failed to init squadManager";
        }
    }
    else if (!settings->boolGet("dropDynamicSpawns", false))
    {
        static_cast<ISquadManager*>(squadManager)->reAddDynamicSpawnGroups();
    }

     
     
    const MapList::Entry* entry = mapList->getEntry(mapList->getCurrentMap());

     
     
    std::string modeSetting = settings->stringGet("GSGameMode", "gpm_cq");
    std::string entryMode   = entry->gameMode;
    if (compareIgnoreCase(modeSetting, "gpm_coop") == 0)
        settings->boolSet("UseAI", true);                    
    else if (compareIgnoreCase(entryMode, "gpm_coop") == 0)
        settings->boolSet("UseAI", true);
    if (settings->boolGet("UseAI", false))
    {
        BF_ASSERT(bf2Engine);  // [CHOSEN, not recovered] compiled-out check guessed
        bf2Engine->loadAI();
    }

     
     
    if (!python::pythonHost()->initializeGameMode(entry->gameMode))
    {
        Debug(DEBUGTYPE_6, "Game/GameServer/GameServer.cpp", 3822)
            << "failed to initialize gamemode";
    }

     
    m_mapInfo.setMaxNumberOfPlayers(entry->mapSize ? entry->mapSize
                                                   : serverSettings->getMaxPlayers());
    m_mapInfo.setGameMode(entry->gameMode);
    m_mapInfo.setLevelPath(settings->stringGet("GSLevelDirectory", ""));
    m_mapInfo.setMapName(entry->name);

     
     
    int resolvedMax = m_mapInfo.getMaxNumberOfPlayers();
    settings->intSet("GSMaxNrOfPlayers", resolvedMax);       
    settings->stringSet("GSGameMode", m_mapInfo.getGameMode());

     
     
    std::string path = settings->stringGet("GSLevelDirectory", "") + levelName + "/";

    clientLoadLevel(-1);                                     
    waitForClients();

     
     
    ai::IAIInstance* aiSingleton = static_cast<ai::IAIInstance*>(
        classManager->getSimpleSingleton("AI"));                          
    if (aiSingleton)
        aiSingleton->init();

    bool loaded = gameLogic->load(path);                     
    if (!loaded)
        return handleUnloadLevel();                          
    eventManager->postEvent(static_cast<EventCategory>(5), 3, 0, 0.0f);
    eventManager->postEvent(static_cast<EventCategory>(5), 7, 0, 0.0f);
    findNetworkableObjects();
    eventManager->postEvent(static_cast<EventCategory>(2), 4, 0, 0.0f);

    if (m_abortLoadingLevel)                                 
        return handleUnloadLevel();

    m_levelFingerprint = LoadLevelFingerprint();
    m_loadState = 2;                                         
    return loaded;                                           
}

 
void GameServer::clientLoadLevel(int connectionId)
{
    sendClientMapInfo(connectionId);
}

 
 
 
void GameServer::sendClientMapInfo(int connectionId)
/* RECON: different 33:50598 */ {
    if (connectionId == -1)
    {
        int         size = m_mapInfo.getNetBufferSize();     
        const void* data = m_mapInfo.getNetBuffer();
        sendDataBlockToAll(2, data, (unsigned int)size, false);
        std::map<unsigned char, IClientConnection*>::iterator it = 0;
        for (it = m_connections.begin(); it != m_connections.end(); it++)
        {
            ClientConnection* conn = (ClientConnection*)it->second;
            ++asServerConnection(it->second)->m_loadUnload;   
            conn->m_connectionState = 1;                       
        }
    }
    else
    {
        int         size = m_mapInfo.getNetBufferSize();
        const void* data = m_mapInfo.getNetBuffer();
        sendDataBlock(connectionId, 2, data, (unsigned int)size, false);
        IClientConnection* const raw = getClient(connectionId);
        ClientConnection* conn = (ClientConnection*)raw;
        ++asServerConnection(raw)->m_loadUnload;             
        conn->m_connectionState = 1;
    }
}

 
 
void GameServer::clientUnloadLevel(int connectionId)
/* RECON: different 33:59969 */ {
    MapInfo empty;
    empty.clear();

    if (connectionId != -1)
    {
        const int size = empty.getNetBufferSize();
        const void* data = empty.getNetBuffer();
        sendDataBlock(connectionId, 2, data, static_cast<unsigned int>(size), false);
        IClientConnection* connection = getClient(connectionId);
        if (connection)
            connection->setContentValid(false);
    }
    else
    {
        const int size = empty.getNetBufferSize();
        const void* data = empty.getNetBuffer();
        sendDataBlockToAll(2, data, static_cast<unsigned int>(size), false);

        std::map<unsigned char, IClientConnection*>::iterator it;
        for (it = m_connections.begin(); it != m_connections.end(); it++)
        {
            reinterpret_cast<ClientConnection*>(it->second)->m_connectionState = 1;
            it->second->setContentValid(false);
        }
    }
}

void GameServer::findNetworkableObjects()
/* RECON: different 33:16594 */ {
    world::objectManager->destroyObjects();                              
    std::map<unsigned int, world::IObject*>::iterator it;
    std::map<unsigned int, world::IObject*>& all =
        world::objectManager->getAllObjectsFromGrid();                   
    for (it = all.begin(); it != all.end(); ++it)
    {
        io::INetworkable* networkable = it->second->getNetworkable();   
        if (networkable && networkable->m_networkableId == 0)            
            io::networkManager->addNetworkable(networkable);
    }
}

 
 
void GameServer::sendDataBlock(int connectionId, unsigned int blockId, const void* data,
                               unsigned int size, bool onlyStarted)
{
    IClientConnection* c = getClient(connectionId);
    if (!c)
        return;
    ClientConnection* conn = (ClientConnection*)c;
    if (!onlyStarted || conn->m_connectionState > 0)
    {
        DataBlockManager* mgr = c->getDataBlockManager();                       
        mgr->enqueueDataBlock(blockId, data, size);                             
    }
}

void GameServer::sendDataBlockToAll(unsigned int blockId, const void* data, unsigned int size,
                                    bool onlyStarted)
{
    std::map<unsigned char, IClientConnection*>::iterator it;
    for (it = m_connections.begin(); it != m_connections.end(); it++)
    {
        if (!onlyStarted || ((ClientConnection*)it->second)->m_connectionState > 0)
        {
            DataBlockManager* mgr = it->second->getDataBlockManager();          
            mgr->enqueueDataBlock(blockId, data, size);                         
        }
    }
}

int GameServer::getNumDroppedFrames() const   { return m_numberOfDroppedFrames; }    

int GameServer::getNumOvershotFrames() const  { return m_numberOvershotFrames; }     
bool GameServer::isPythonValid()
{
    bool valid = false;
    if (m_pythonValid[0] && m_pythonValid[1])
        valid = true;
    return valid;
}

 
void GameServer::setPythonValid(int which, bool valid)
{
    m_pythonValid[which] = valid;
}

void GameServer::handleEvent(EventCategory category, unsigned int id, EventNode* node, void* data)  // [CHOSEN, not recovered] function moved here only for register state
{
    switch (category)
    {
    case ECGameLogic:  // [CHOSEN, not recovered] empty case below 2 proven, value guessed
        break;

    case ECNetwork:
        handleNetworkEvent(id, node, data);
        break;

    case ECCore:
        switch (id)
        {
        case 1:
        {
            if (*static_cast<const int*>(data) == 1007
                && world::playerManager->getLocalHumanPlayer())
            {
                changePlayerName(world::playerManager->getLocalHumanPlayer()->getId(),
                                 settings->stringGet(std::string("GSPlayerName"),
                                                     std::string("Player")));
            }
            break;
        }

        case 9:
        {
            typedef std::vector<std::pair<std::string, std::string> > InfoRows;
            InfoRows& rows = *static_cast<InfoRows*>(data);

            rows.push_back(std::make_pair(std::string("- GameServer -"), std::string("")));
            rows.push_back(std::make_pair(std::string("# Connected Clients"),
                                          formatString("%d", getNumberOfConnectedClients())));
            rows.push_back(std::make_pair(std::string("# Active Ghosts"),
                                          formatString("%d", getTotalActiveGhosts())));
            break;
        }

        case 14:
            m_abortLoadingLevel = true;
            break;

        default:
            break;
        }
        break;

    case ECHud:
        handleHudEvent(id, node, data);
        break;

    default:
        break;
    }
}

 
 
void GameServer::limitCoopPlayers()
/* RECON: different 33:24706 */ {
    const MapList::Entry* entry = mapList->getEntry(mapList->getCurrentMap());
    if (!entry)                                              
        return;
    if (compareIgnoreCase(entry->gameMode, "gpm_coop") != 0)
        return;

    if (serverSettings->getMaxPlayers() > 32)
        serverSettings->setMaxPlayers(32);                   

    int maxPlayers = serverSettings->getMaxPlayers();
    if (maxPlayers + serverSettings->getCoopBotCount() > 64)
    {
        serverSettings->setCoopBotCount(64 - serverSettings->getMaxPlayers());
    }
}

 
 
 
 
const io::BasicNetworkStats* GameServer::getNetworkStats() const { return m_networkableStats; }  

 
 
 
bool GameServer::getInitComplete() const      { return m_initComplete; }             

 
 
 
 
namespace {
 
 
 
int djb2LowerName(const char* s)
/* RECON: unverified */ {
    unsigned int h = 5381;
    for (int c = static_cast<unsigned char>(*s); c; c = static_cast<unsigned char>(*++s))
    {
        if (isupper(c))
            c = tolower(c);
        h = static_cast<unsigned int>(c) ^ (33u * h);
    }
    return static_cast<int>(h);
}
}  

void GameServer::handleClientInfo(int id, ClientInfo* clientInfo)
/* RECON: different 33:64611 */ {
    ServerConnection* const conn = reinterpret_cast<ServerConnection*>(getClient(id));
    if (!conn)
        return;

    if (!conn->getIsRecordingConnection())
    {
         
        bool validated;
        if (!serverSettings->getRanked())
        {
            validated = true;                                             
        }
        else
        {
            AntiHacks::instance();
            if (djb2LowerName(clientInfo->m_playerName.c_str())
                == static_cast<int>(clientInfo->m_playerNameHash))
            {
                GSServerSideNameValidation* const validator = new GSServerSideNameValidation();
                addPersistenceConnection(static_cast<HTTPRequest*>(validator));
                validated = validator->validateSoldierName(
                    clientInfo->m_playerName, clientInfo->m_clanTag, clientInfo->m_profileId,
                    clientInfo->m_gameSpyAuthString, id, this);
            }
            else
            {
                validated = false;
            }
        }

        if (!validated)
        {
            kickPlayer(id, static_cast<io::PResult>(36), std::string());
            return;
        }

         
        clientInfo->m_playerName = clientInfo->m_clanTag + " " + clientInfo->m_playerName;
        clientInfo->m_shouldUpdateNetBuffer = true;

         
        if (serverSettings->getRanked() && !clientInfo->m_profileId)
        {
            m_disconnectTypes[id] = DisconnectType(id, 13, std::string());
            return;
        }

         
        const int maxPlayers   = settings->intGet("GSMaxNrOfPlayers", 64);
        const int humanPlayers = world::playerManager->getNumberOfHumanPlayers();
        const int reserved     = serverSettings->getNumReservedSlots();
        if (reserved && humanPlayers >= maxPlayers - reserved
            && !reservedSlots->isNickReserved(clientInfo->m_playerName))
        {
            kickPlayer(id, static_cast<io::PResult>(35), std::string());
            return;
        }

         
        if (clientInfo->m_profileId > 0
            && world::playerManager->getPlayerFromProfileId(clientInfo->m_profileId))
        {
            kickPlayer(id, static_cast<io::PResult>(32), std::string());
        }

        if (world::playerManager->getPlayerFromId(id))
        {
            kickPlayer(id, static_cast<io::PResult>(13), std::string());
            return;
        }

         
        world::IPlayer* const player = createPlayerWithValidName(clientInfo->m_playerName, id);
        if (player)
        {
            player->setIsRemote(true);
            player->setProfileId(clientInfo->m_profileId);
            player->setVoipEnabled(clientInfo->m_usesVoip);
            conn->setPlayer(player);

            eventManager->postEvent(static_cast<EventCategory>(1), 4, player, 0.0f);

            sendGameEventToAllConnected(new CreatePlayerEvent(player, true));
            conn->m_gameEventManager->addEvent(new CreatePlayerEvent(player, false));

            std::string ip;
            if (getPlayerConnectionIp(player, ip))
                player->setPeerAddress(ip);

            python::PyRef args = python::buildArgs(player);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(14), args.get());

            int sessionId = player->getVoipSessionId();
            if (!sessionId)
                sessionId = VoipServerConnection::GetInstance()->CreateClientSessionId(player->getId());
            player->setVoipSessionId(static_cast<unsigned short>(sessionId));

            conn->m_gameEventManager->addEvent(new VoipSessionEvent(sessionId));
        }
    }

     
    clientSendPlayerDatabase(id);                                        
                                                                         
    if (m_loadState)                                                      
        clientLoadLevel(id);                                             
}                                                                        

 
 
 
 
 
GameServer::GameServer()  // [CHOSEN, not recovered] placed here only for register and template order
    : m_refCount(1),
      m_frameCount(0),
      m_netServer(0),
      m_numPlayers(0),
      m_maxConnectionType(5),
      m_bandwidthChoke(0),
      m_svStartTime(0),
      m_loadState(0),
      m_bitStream(0),
      m_messageDistanceSqA(10000.0f),
      m_messageDistanceSqB(225.0f),
      m_messageDistanceSqC(10000.0f),
      m_messageDistanceSqD(10000.0f),
      m_sampleStreamManagerReadStats(false),
      m_networkableStats(0),
      m_mapListSendInterval(900),
      m_mapListSendCounter(0),
      m_serverInfoSendInterval(30),
      m_serverInfoSendCounter(0),
      m_demoRecorder(0),
      m_matchMakingServer(0),
      m_statsManager(0),
      m_currentPersistenceObject(0),
      m_httpUpdateCounter(0),
      m_httpUpdateInterval(30),
      m_shutdownComplete(false),
      m_autoRecorder(0),
      m_numberOfDroppedFrames(0),
      m_numberOvershotFrames(0),
      m_isInternetServer(false),
      m_initComplete(false),
      m_useContentChecking(false),
      m_levelFingerprint(0),
      m_radioMessagesPerTick(2),
      m_isWaitingForClients(false),
      m_clientAckedEndOfRoundGuard(0),
      m_playerUnlockInfo(0)
{
    eventManager->registerEventHandler(ECNetwork, this, 0);
    eventManager->registerEventHandler(ECCore, this, 0);
    eventManager->registerEventHandler(ECHud, this, 0);
    eventManager->registerEventHandler(ECGameLogic, this, 0);

    (void)new world::StickyProjectileManager;
    m_networkableStats = new io::BasicNetworkStats;
    if (!m_networkableStats)
        Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 552).getStream()
            << "Failed to create networkableStats";
    m_statsMonitor = new StatsMonitor;
    m_pythonValid[0] = false;
    m_pythonValid[1] = false;
}

void GameServer::handleNetworkEvent(unsigned int id, EventNode* node, void* data)
/* RECON: different 33:40763 */ {
    RemoteEvent* const remote = static_cast<RemoteEvent*>(node);     

    switch (id)
    {
    case 1:
        handleDataBlock(node, data);
        break;

    case 2:
        clientLoadComplete(remote->m_connectionId);
        break;

    case 4:
        clientSendDatabaseComplete(remote->m_connectionId);
        break;

    case 5:
        confirmReset(remote->m_connectionId);                                     
        break;

    case 6:
    {
        const int spawnGroup = *static_cast<const int*>(remote->m_data);
        IClientConnection* c = getClient(remote->m_connectionId);
        if (c && c->getPlayer())
            gameLogic->selectSpawnGroup(c->getPlayer(), spawnGroup);              
        break;
    }

    case 7:
    {
        const int team = *static_cast<const int*>(remote->m_data);
        IClientConnection* c = getClient(remote->m_connectionId);
        if (c && c->getPlayer())
            gameLogic->selectTeam(c->getPlayer(), team);                          
        break;
    }

    case 8:
    {
        const int packed = *static_cast<const int*>(data);
        IClientConnection* c = getClient(remote->m_connectionId);
        if (c && c->getPlayer())
            gameLogic->selectKitAndUnlockLevel(c->getPlayer(), packed & 0xF, (packed & 0xF0) >> 4);    
        break;
    }

    case 11:
        handleStringReceivedEvent(static_cast<StringReceivedEvent*>(node), data);
        break;

    case 12:
    {
        IClientConnection* c = getClient(remote->m_connectionId);
        if (c && c->getPlayer())
        {
            world::IPlayer* player = c->getPlayer();
            if (player->getIsAlive())                                             
            {
                world::IObject* const none = 0;
                python::PyRef args = python::buildArgs(player, player, none, none, none);
                python::pythonHost()->handleEvent(static_cast<ScriptEvent>(1), args.get());
            }
            gameLogic->killPlayer(player, true, true);                            
        }
        break;
    }

    case 13:
        handleRadioMessageReceivedEvent(static_cast<RadioMessageReceivedEvent*>(node), data);
        break;

    case 17:
    {
        world::IObject* const object = static_cast<world::IObject*>(data);
        eventManager->postEvent(ECGame, 1, object, 0.0f);                         
        io::INetworkable* const networkable = object->getNetworkable();           
        if (networkable)
        {
            const unsigned short netId = networkable->m_networkableId;            
            if (netId)
            {
                io::NetworkableDescriptor* const desc = io::networkManager->getDescriptor(netId);
                for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
                     it != m_connections.end(); ++it)
                    asServerConnection(it->second)->updateGhostable(object, false);
                removeGhost(desc);                                                    
                DestroyObjectEvent* event =
                    new DestroyObjectEvent(object->getNetworkable()->m_networkableId);    
                sendGameEventToAllPlaying(event);                                     
                if (!object->getObjectCacheID())                                      
                    io::networkManager->removeNetworkable(networkable->m_networkableId);
            }
        }
        break;
    }

    case 18:
    {
        const int minusOne = -1;
        const char* const text = static_cast<const char*>(data);
        python::PyRef args = python::buildArgs(minusOne, text);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(38), args.get());
        break;
    }

    case 19:
    {
        struct SendDataBlockRequest { int connectionId; std::string text; };       
        SendDataBlockRequest* const request = static_cast<SendDataBlockRequest*>(data);
        if (request->connectionId == -1)
        {
            std::string line(request->text);
            line.append("\n", std::strlen("\n"));
            io::mainConsole->output(line);                                        
        }
        else
        {
            sendDataBlock(request->connectionId, 7u, request->text.c_str(),
                          static_cast<unsigned int>(request->text.size()), true);
        }
         
    }
    case 20:
        clientAckedEndOfRoundGuard(remote->m_connectionId);
        break;

    default:
        break;
    }
}

 
 
void GameServer::clientAckedEndOfRoundGuard(int  )
/* RECON: different 33:38306 */ {
    if (m_isWaitingForClients)                                                    
        ++m_clientAckedEndOfRoundGuard;                                           
}

 
 
IClientConnection* GameServer::getConnection(int connectionId) const
/* RECON: different 33:29409 */ {
    const unsigned char key = (unsigned char)connectionId;    

    std::map<unsigned char, IClientConnection*>::const_iterator it = m_connections.find(key);
    if (it == m_connections.end())
        return 0;
    return it->second;
}

 
IClientConnection* GameServer::getClient(int connectionId) const
{
    return getConnection(connectionId);                      
}

int GameServer::getConnectionState(int connectionId) const
{
    IClientConnection* const connection = getClient(connectionId);
    if (!connection)
        return 0;
    return static_cast<ClientConnection*>(connection)->m_connectionState;
}


 
 
 
 
int GameServer::getNumberOfConnectingClients() const
{
    int count = 0;
    std::map<unsigned char, IClientConnection*>::const_iterator it(0);
    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        IClientConnection* connection = it->second;
        if (reinterpret_cast<ClientConnection*>(connection)->m_connectionState != 4 &&
            !connection->getIsRecordingConnection())
            ++count;
    }
    return count;
}

 
int GameServer::getNumberOfConnectedClients() const
{
    int count = 0;
    std::map<unsigned char, IClientConnection*>::const_iterator it(0);
    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        IClientConnection* connection = it->second;
        if (reinterpret_cast<ClientConnection*>(connection)->m_connectionState == 4 &&
            !connection->getIsRecordingConnection())
            ++count;
    }
    return count;
}

 
 
 
 
io::NetServer* GameServer::getNetServer()     { return m_netServer; }                

 
 
 
bool GameServer::load()
{
    return false;
}

bool GameServer::unload()
/* RECON: different 33:11051 */ {
    eventManager->postEvent(ECHud, 3, 0, 0.0f);

    const std::list<world::IPlayer*> players(world::playerManager->getPlayers());
    std::list<world::IPlayer*> aiPlayers;
    for (std::list<world::IPlayer*>::const_iterator it = players.begin();
         it != players.end(); ++it)
    {
        if ((*it)->getIsAIPlayer())
            aiPlayers.push_back(*it);
    }
    for (std::list<world::IPlayer*>::iterator it = aiPlayers.begin();
         it != aiPlayers.end(); ++it)
    {
        destroyPlayer(*it);
    }

    const bool unloaded = gameLogic->unload();
    if (unloaded)
        m_loadState = 0;

    clientUnloadLevel(-1);
#if defined(_WIN32)
     
     
    ai::IAI* aiInstance = static_cast<ai::IAI*>(
        classManager->getSimpleSingleton(std::string("AI")));
    if (aiInstance && aiInstance->isInitialized())
        aiInstance->clear();
#endif
    python::pythonHost()->uninitializeGameMode();
    return unloaded;
}

bool GameServer::destroyObject(int networkId)
{
    world::IObject* object = io::networkManager->getObject(static_cast<unsigned short>(networkId));
    return destroyObject(object);
}

bool GameServer::destroyObject(world::IObject* object)
{
    return Game::destroyObject(object);
}

void GameServer::authDrm(int connectionId)
{
    if (connectionId == -1)
    {
        std::map<unsigned char, IClientConnection*>::iterator it(0);
        for (it = m_connections.begin(); it != m_connections.end(); it++)
        {
        }
    }
    else
        getClient(connectionId);
}

 
void GameServer::authXPack(int connectionId)
{
    if (connectionId == -1)
    {
        std::map<unsigned char, IClientConnection*>::iterator it(0);
        for (it = m_connections.begin(); it != m_connections.end(); it++)
        {
        }
    }
    else
        getClient(connectionId);
}

 
StatsMonitor* GameServer::getStatsMonitor() const
{
    return m_statsMonitor;
}

int GameServer::getCurrentInputIndex()
{
    return m_currentInputIndex;
}

namespace {
 
 
 
 
 
void showRadioSpamNotice(Game* game, world::IPlayer* player)
/* RECON: unverified */ {
#if !DEDICATED
    game->localGameInfoMessage(static_cast<TargetChannel>(14), std::string("spam"));    
    if (!hudManager)
        return;
    const int blockedDuration = serverInfo->m_block.radioBlockedDuration;
    const int seconds = static_cast<int>(
        player->getRadioSpamFilterFlagTimer()                          
        + blockedDuration + 1.0f
        - WorldPref::getWorldTime());
    const std::wstring text = hudManager->replaceWideTokenFromInt(     
        hudManager->getLocalizedString(                                
            std::string("HUD_HUD_MENU_CHAT_SPAM_MESSAGE")),
        std::string("#SEC#"), seconds);
    hudManager->addServerChat(text, player->getTeam());                
#else
    (void)game;
    (void)player;
#endif
}
}  

 
 
 
 
 
GameServer::~GameServer()
{
    BF_ASSERT(m_shutdownComplete);  // [CHOSEN, not recovered] removed diagnostic, text guessed

    if (m_autoRecorder)  // [CHOSEN, not recovered] field name from offset 0xfc
        delete m_autoRecorder;  // [CHOSEN, not recovered] field name follows recorder declaration
    if (m_networkableStats)  // [CHOSEN, not recovered] field name from offset 0xbc
    {
        delete m_networkableStats;  // [CHOSEN, not recovered] field name follows stats declaration
        m_networkableStats = 0;  // [CHOSEN, not recovered] null spelling follows existing source
    }
    std::map<unsigned char, IClientConnection*>::const_iterator it(0);  // [CHOSEN, not recovered] const iterator and name follow client counts
    for (it = m_connections.begin(); it != m_connections.end(); ++it)  // [CHOSEN, not recovered] map name follows offset 0x74
    {
        IClientConnection* connection = it->second;  // [CHOSEN, not recovered] local name and statement split inferred
        if (connection)  // [CHOSEN, not recovered] explicit test retained from existing loop
            delete connection;  // [CHOSEN, not recovered] local name follows connection type
    }
    if (m_statsMonitor)  // [CHOSEN, not recovered] field name from offset 0x10c
        delete m_statsMonitor;  // [CHOSEN, not recovered] field name follows monitor declaration
}


void GameServer::shutdown()
/* RECON: different 33:56149 */ {
    if (m_shutdownComplete)
        return;

    unload();
    Game::destroyAllPlayers();
    Game::unregisterStaticNetworkables();
    VoipServerConnection::ReleaseInstance();

    if (python::pythonHost()->isInitialized())
        python::pythonHost()->shutdown();

    io::networkManager->clear();

    delete m_bitStream;
    m_bitStream = 0;

    if (m_netServer)
    {
        m_netServer->shutDown();                              
        delete m_netServer;                                   
        m_netServer = 0;
    }

    if (m_matchMakingServer)
        destroyMatchMakingServer(m_matchMakingServer);
    if (world::stickyProjectileManager)
        delete world::stickyProjectileManager;

    if (squadManager)
    {
        if (squadManager->release() != 0)
            std::abort();
        squadManager = 0;
    }
    if (m_statsManager)
        m_statsManager->release();

    m_shutdownComplete = true;
    eventManager->unregisterEventHandler(ECGameLogic, this);
    eventManager->unregisterEventHandler(ECNetwork, this);
    eventManager->unregisterEventHandler(ECCore, this);
    eventManager->unregisterEventHandler(ECHud, this);
}

void GameServer::clientSendDatabase(int connectionId)
/* RECON: different 33:61196 */ {
    ServerConnection* const conn = asServerConnection(getClient(connectionId));
    conn->clientSendDatabase();
    static_cast<ISquadManager*>(squadManager)->sendSquadManagerState(connectionId);
    conn->m_connectionState = 3;
    conn->m_bReset          = true;
    if (conn->getPlayer())
        conn->getPlayer()->setIsConnected(true);
}

void GameServer::clientSendDatabaseComplete(int connectionId)
/* RECON: different 33:11129 */ {
    IClientConnection* const client = getClient(connectionId);
    BF_ASSERT(client);
    if (!client)
        return;

    if (connectionId == 129
        || !serverInfo->m_block.useContentChecking
        || client->getContentValid())
    {
        asServerConnection(client)->m_connectionState = 4;

        sendGameEvent(connectionId,
                      new PostRemoteEvent(ECNetwork, 3, false, 0, 0, 0.0f));

        int gameStatus = gameLogic->getGameStatus();
        sendGameEvent(connectionId,
                      new PostRemoteEvent(ECGameLogic, 1, false, &gameStatus, 4, 0.0f));
    }
    else
    {
        m_disconnectTypes[connectionId] = DisconnectType(connectionId, 27, "");
    }
}


 
 
void GameServer::onContentCheckEvent(int connectionId, const unsigned char* miscHash,
                                   const unsigned char* archiveHash, const unsigned char* levelHash)
/* RECON: different 33:64490 */ {
    IClientConnection* const client = getClient(connectionId);
    BF_ASSERT(client);
    if (client && static_cast<ClientConnection*>(client)->m_connectionState <= 1)
        return;
    if (!serverInfo->m_block.useContentChecking)
        return;

    const std::string misc = io::hash_to_string(miscHash);
    const std::string archive = io::hash_to_string(archiveHash);
    const std::string level = io::hash_to_string(levelHash);
    const int ordinal = m_mapInfo.getChallengeOrdinal();
    bool valid = false;
    std::map<int, std::string>::const_iterator standard = m_stdArchiveMd5.find(ordinal);
    std::map<int, std::string>::const_iterator standardMod = m_stdArchiveModMd5.find(ordinal);
    std::map<int, std::string>::const_iterator alternate = m_bstArchiveMd5.find(ordinal);
    std::map<int, std::string>::const_iterator alternateMod = m_bstArchiveModMd5.find(ordinal);
    const bool known = standard != m_stdArchiveMd5.end() || standardMod != m_stdArchiveModMd5.end() ||
                       alternate != m_bstArchiveMd5.end() || alternateMod != m_bstArchiveModMd5.end();
    if (known && m_miscHashMd5 == misc)
    {
        if (m_levelFingerprint)
        {
            std::map<int, std::string>::const_iterator fingerprint = m_levelFingerprintStrings.find(ordinal);


            if (fingerprint != m_levelFingerprintStrings.end() &&
                (standard->second == archive || standardMod->second == archive ||
                 alternate->second == archive || alternateMod->second == archive) &&
                fingerprint->second == level)
                valid = true;
        }
        else
        {
            IClientConnection* const connection = getConnection(connectionId);  // [CHOSEN, not recovered] duplicated block, listing disproves it
            if (connection)
                connection->setContentValid(true);
            return;  // [CHOSEN, not recovered] early return, listing disproves it
        }
    }


    world::IPlayer* const player = world::playerManager->getPlayerFromId(connectionId);
    if (!valid)
    {
        std::stringstream message;
        std::string playerName;
        if (assertionsEnabled)  // [CHOSEN, not recovered] invented debug statement and text
            Debug(DebugTypeInfo, "Game/GameServer/GameServer.cpp", 0, "")
                << "content check failed," << std::string(" archive ") << archive
                << std::string(" level ") << level;
        if (player)
            playerName = std::string(" (") + player->getName() + std::string(")");
        message << "dep: kicking client " << connectionId << playerName << " for using modified data";
        io::mainConsole->output(message.str());
        m_disconnectTypes[connectionId] = DisconnectType(connectionId, 27, "");
    }
    else
    {
        IClientConnection* const connection = getConnection(connectionId);
        if (connection)
            connection->setContentValid(true);
    }
}

 
 
 
bool GameServer::radioMessageFromPlayer(TargetChannel channel, const std::string& message,
                                        unsigned int playerId, unsigned int extra,
                                        bool localPlayback, bool bypassSpamCheck)
/* RECON: different 33:31739 */ {
    world::IPlayer* player = world::playerManager->getPlayerFromId(static_cast<int>(playerId));
    if (!player)
        return true;

    int messageId;
    const std::string empty1;
    const std::string empty2;
    if (!static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->namesToIds(
            &messageId, 0, 0, message, empty1, empty2))
        return true;

     
     
    if (!bypassSpamCheck && player->getIsThisASpam(!player->getIsAIPlayer()))
    {
        if (!isDedicated() && localPlayback && !player->getIsAIPlayer())
            showRadioSpamNotice(this, player);
        return true;
    }

    const int connectionId = player->getIsAIPlayer()
                               ? static_cast<unsigned char>(playerId)
                               : 0xFF;
    EventNode* node = createRadioMessageReceivedEvent(
        connectionId,
        static_cast<unsigned char>(messageId),
        static_cast<unsigned char>(playerId),
        static_cast<unsigned char>(player->getTeam()),
        static_cast<unsigned char>(extra),
        static_cast<int>(channel), 3);
    eventManager->postEvent(ECNetwork, node, 0.0f);

    if (!isDedicated() && localPlayback)                               
    {
         
        const int id   = player->getId();
        const int team = player->getTeam();
        playbackRadioMessage(channel, static_cast<ChannelMessageType>(3), team, id, messageId);
    }
    return true;
}

 
 
 
 
bool GameServer::radioMessage(TargetChannel channel, const std::string& message,
                              world::IPlayer* player, unsigned int extra,
                              bool localPlayback, bool bypassSpamCheck)
/* RECON: different 33:11328 */ {
    if (!player)
        return true;

    if (player != world::playerManager->getLocalHumanPlayer())          
        localPlayback = false;

    int messageId;
    const std::string empty1;
    const std::string empty2;
    if (!static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->namesToIds(
            &messageId, 0, 0, message, empty1, empty2))
        return true;

    if (!bypassSpamCheck && player->getIsThisASpam(true))               
    {
        if (!isDedicated() && localPlayback && !player->getIsAIPlayer())    
            showRadioSpamNotice(this, player);
        return true;
    }

    EventNode* node = createRadioMessageReceivedEvent(
        -1,
        static_cast<unsigned char>(messageId),
        static_cast<unsigned char>(player->getId()),
        static_cast<unsigned char>(player->getTeam()),
        static_cast<unsigned char>(extra),
        static_cast<int>(channel), 3);
    eventManager->postEvent(ECNetwork, node, 0.0f);

    if (!isDedicated() && localPlayback)                               
    {
        const int id   = player->getId();                              
        const int team = player->getTeam();
        playbackRadioMessage(channel, static_cast<ChannelMessageType>(3), team, id, messageId);
    }
    return true;
}

 
 
bool GameServer::loadStdArchiveFingerprints(const std::string& name,  // [CHOSEN, not recovered] function moved here only for register state
                                           std::map<int, std::string>& fingerprints)
{
    const std::string mod = settings->stringGet("GSModDirectory", "mods/bf2");
    io::IStream* stream = io::fileManager->open(mod + '/' + name,
        static_cast<io::IFileSystem::FileMode>(2), static_cast<io::IFileSystem::FileAccess>(0), 0);
    BF_ASSERT(stream);  // [CHOSEN, not recovered] compiled-out assert, frame shows one Debug slot
    if (!stream)
    {
        return false;
    }
    else  // [CHOSEN, not recovered] frame shows an inner scope, its form is guessed
    {
        std::vector<char> bytes(static_cast<unsigned int>(stream->getAvailableBytes()), 0);
        stream->read(&bytes[0], static_cast<unsigned int>(bytes.size()));
        stream->release();
        bytes.push_back(0);
        std::istringstream in(&bytes[0]);
        while (in)
        {
            int ordinal;
            std::string hash;
            in >> ordinal >> hash;
            if (in.good())
            {
                while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Fingerprint " << ordinal << " " << hash; // [CHOSEN, not recovered] removed diagnostic, text guessed
                fingerprints[ordinal] = hash;
            }
        }
        return true;
    }
}

bool GameServer::gameInfoMessage(TargetChannel channel, const std::string& message,
                                 unsigned int a, unsigned int b, bool localPlayback)
/* RECON: different 33:28081 */ {
    int messageId;
    const std::string empty1;
    const std::string empty2;
    if (!static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->namesToIds(
            &messageId, 0, 0, message, empty1, empty2))
        return true;

    EventNode* node = createRadioMessageReceivedEvent(
        -1,
        static_cast<unsigned char>(messageId),
        static_cast<unsigned char>(a),
        static_cast<unsigned char>(b),
        static_cast<unsigned char>(b),
        static_cast<int>(channel), 0);
    eventManager->postEvent(ECNetwork, node, 0.0f);

    if (!isDedicated() && localPlayback)                               
        playbackRadioMessage(channel, static_cast<ChannelMessageType>(0),
                             static_cast<int>(a), static_cast<int>(b), messageId);
    return true;
}

 
 
 
void GameServer::confirmReset(int connectionId)
/* RECON: different 33:12939 */ {
    IClientConnection* connection = getClient(connectionId);
    if (connection)
        static_cast<ClientConnection*>(connection)->m_bReset = true;
}



void GameServer::clientLoadComplete(int connectionId)
/* RECON: different 33:66977 */ {
    ServerConnection* const conn = asServerConnection(getClient(connectionId));
    if (!conn)
        return;

    if (conn->m_loadUnload == 0)
        Debug(DEBUGTYPE_6, "Game/Common/ServerConnection.h", 54) << "Mismatching load/unload";

    conn->m_loadUnload = conn->m_loadUnload - 1;
    if (conn->m_loadUnload != 0)
        return;

    conn->m_connectionState = 2;

    if (conn->getPlayer())
        updatePlayersVoipStatusOnAllClients(conn->getPlayer()->getId(),
                                            conn->getPlayer()->getVoipEnabled());
}
static int stub_57(int*) /* RECON: stub 33:50656 */ { int a[40]; a[0] = 0; a[1] = 0; stub_57(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_57(a); } return x+y+z; }
void GameServer::recordDemo(DemoRecorder* recorder)
{
    io::mainConsole->output(std::string("recording demo...\n"));
    m_demoRecorder = recorder;

    const int demoConnectionId = 129;
    onNewConnection(demoConnectionId);
    ServerConnection* connection =
        reinterpret_cast<ServerConnection*>(getClient(demoConnectionId));
    handleClientInfo(demoConnectionId, 0);
    flushDemoPackets(connection, -1);
    clientLoadComplete(demoConnectionId);
    flushDemoPackets(connection, -1);
    clientSendDatabase(demoConnectionId);
    flushDemoPackets(connection, WorldPref::getTickCount());
    clientSendDatabaseComplete(demoConnectionId);
    flushDemoPackets(connection, WorldPref::getTickCount());
    m_demoRecorder->writeSpecialPacket(DemoRecorderSpecialPacket_InitialState);

    bool status = true;
    while (connection->handlePacketStatusNotification(status))
    {
    }
}

 
 
void GameServer::stopRecording()
{
    io::mainConsole->output(std::string("stopping recording"));
    m_disconnectTypes[129] = DisconnectType(129, 13, "");
    m_demoRecorder = 0;
}

 
 
bool GameServer::isPlayingDemo()
{
    return false;
}

void GameServer::setSimulationRate(int)
{
}

int GameServer::getSimulationRate()
{
    return g_system->getSimulationRate();
}

void GameServer::flushDemoPackets(ServerConnection* conn, int tick)
{
    while (conn->transmitMsgs())
    {
        const unsigned int bits = conn->m_bitStream->m_highWaterBits;
        unsigned int bytes = bits >> 3;
        if ((bits & 7) != 0)
            ++bytes;
        if (!bytes)                                           
            break;

        m_demoRecorder->writeFakePacketData(conn->m_bitStream, tick);

         
         
        bool delivered = true;
        while (conn->handlePacketStatusNotification(delivered))
        {
        }
    }
}

void GameServer::onAutoRecordingAvailable(const std::string& fileName,
                                          const std::string& mapName)
/* RECON: different 33:61353 */ {
    const std::string token("{file}");
    std::string url(serverSettings->m_demoDownloadURL);
    const std::string::size_type position = url.find(token);
    if (position != std::string::npos)
        url.replace(position, token.size(), fileName);
    else
        url.append(fileName);

    DemoAvailableInfo info;
    info.setUrl(url);
    info.setMapName(mapName);
    const unsigned int size = info.getNetBufferSize();
    const void* const data = info.getNetBuffer();
    static_cast<GameServer*>(game)->sendDataBlockToAll(9, data, size, true);
}

void GameServer::updatePlayersVoipStatusOnAllClients(int playerId, bool status)
/* RECON: different 33:68273 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (player)
    {
        player->setVoipEnabled(status);                  
        game->sendGameEventToAllConnected(new VoipOnOffEvent(playerId, status));
    }
}

void GameServer::addTextToChatWindow(const char* text)
{
    io::mainConsole->output(std::string(text));
}

 
 
 
void GameServer::addRef()  { ++m_refCount; }

int  GameServer::getRef()  { return m_refCount; }

int  GameServer::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

void* GameServer::queryInterface(unsigned int iid) const
/* RECON: different 33:22424 */ {
    void* result = const_cast<GameServer*>(this);
    if (iid == IID_IBase || iid == IID_IGame)
        return static_cast<IGame*>(result);
    return iid == IID_IGameServer
        ? static_cast<IGameServer*>(const_cast<GameServer*>(this)) : 0;
}

void GameServer::sendGameEventIfPlaying(unsigned int connectionId, GameEvent* event)
{
    _sendGameEvent(connectionId, event, true, true);
}

AutoRecorder* GameServer::getAutoRecorder()                   
{
    return m_autoRecorder;                                    
}
bool GameServer::isPunkBusterEnabled() const
{
    return m_isPunkBusterEnabled;
}
IBase* GameServer::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;

    GameServer* server = new GameServer;
    IBase* result = static_cast<IBase*>(server->queryInterface(iid));
    if (!result)
        server->release();
    return result;
}

 
 
namespace {
void serverConnectionAddScopableGhost(IClientConnection* connection, io::NetworkableDescriptor* descriptor, float range)
/* RECON: unverified */ {
    reinterpret_cast<ServerConnection*>(connection)->addScopableGhost(descriptor, range);
}
void ghostManagerRemoveGhostObject(IClientConnection* connection, io::NetworkableDescriptor* descriptor)
/* RECON: unverified */ {
    reinterpret_cast<ServerConnection*>(connection)->m_ghostManager->removeGhostObject(descriptor);
}
void ghostManagerGhostObject(IClientConnection* connection, io::NetworkableDescriptor* descriptor, float priority, int flag)
/* RECON: unverified */ {
    reinterpret_cast<ServerConnection*>(connection)->m_ghostManager
        ->ghostObject(descriptor, priority, flag != 0);
}

 
int clientConnectionState(IClientConnection* connection)
/* RECON: unverified */ {
    return reinterpret_cast<ClientConnection*>(connection)->m_connectionState;
}
}  

void GameServer::addScopableGhost(io::NetworkableDescriptor* descriptor)
/* RECON: different 33:20037 */ {
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        if (clientConnectionState(it->second) > 3)
            serverConnectionAddScopableGhost(it->second, descriptor, 500.0f);
    }
}
void GameServer::removeGhost(io::NetworkableDescriptor* descriptor)
/* RECON: different 33:31762 */ {
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
        ghostManagerRemoveGhostObject(it->second, descriptor);
}

 
void GameServer::removeGhostRecursive(world::IObject* object)
/* RECON: different 33:21190 */ {
    if (object)
    {
        io::INetworkable* networkable = object->getNetworkable();
        if (networkable && networkable->m_networkableId != 0)
        {
            io::NetworkableDescriptor* descriptor =
                io::networkManager->getDescriptor(networkable->m_networkableId);
            for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
                 it != m_connections.end(); ++it)
                ghostManagerRemoveGhostObject(it->second, descriptor);
        }
        removeGhostRecursive(object->getChild());
        removeGhostRecursive(object->getSibling());
    }
}
void GameServer::addStaticGhost(io::NetworkableDescriptor* descriptor)
/* RECON: different 33:25110 */ {
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        if (clientConnectionState(it->second) > 2)
            ghostManagerGhostObject(it->second, descriptor, -1.0f, 0);
    }
}

 
 
 
namespace {
void ghostManagerResetGhost(IClientConnection* connection, io::NetworkableDescriptor* descriptor)
/* RECON: unverified */ {
    reinterpret_cast<ServerConnection*>(connection)->m_ghostManager->resetGhost(descriptor);
}
 
void serverConnectionReset(IClientConnection* connection)
/* RECON: unverified */ {
    ClientConnection* const c = static_cast<ClientConnection*>(connection);
    c->m_bReset = false;                                                   
    c->m_ghostManager->reset();                                            
}

 
 
class RadioMessageEW : public GameServer::IEventWrapper
{
public:
    explicit RadioMessageEW(RadioMessageReceivedEvent* event) : m_event(event) /* RECON: unverified */ {}
     
    virtual ~RadioMessageEW() {}
    virtual int getSenderId() { return m_event->m_connectionId; }              
    virtual int getChannel()  { return m_event->m_channel; }                   
    virtual int getFlags()    { return m_event->m_field0F; }                   
    virtual void sendMessage(ServerConnection* connection)
    {
        if (!connection)
            return;
        world::IPlayer* const player = connection->getPlayer();
        if (!player)
            return;

        RadioMessageEvent* const event = new RadioMessageEvent(
            m_event->m_channel, m_event->m_type, m_event->m_messageId,
            m_event->m_connectionId, m_event->m_team, m_event->m_field0F);
         
         
         
        static_cast<IGame*>(game ? game->queryInterface(IID_IGame) : 0)
            ->sendGameEventIfPlaying(player->getId(), event);                  
    }
protected:
    RadioMessageReceivedEvent* m_event;
};

class ServerRadioMessageEW : public RadioMessageEW
{
public:
    explicit ServerRadioMessageEW(RadioMessageReceivedEvent* event) : RadioMessageEW(event) /* RECON: unverified */ {}
     
    virtual ~ServerRadioMessageEW() {}
    virtual void sendMessage(ServerConnection*)
    {
        RadioMessageReceivedEvent* const event = m_event;
        IGameServer* const serverInterface = game
            ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer))
            : 0;
        GameServer* const server = serverInterface
            ? static_cast<GameServer*>(serverInterface)
            : 0;
         
        server->playbackRadioMessage(static_cast<TargetChannel>(event->m_channel),
                                     static_cast<ChannelMessageType>(event->m_type),
                                     event->m_team, event->m_senderId,
                                     event->m_messageId);
    }
};

class StringMessageEW : public GameServer::IEventWrapper
{
public:
    explicit StringMessageEW(StringReceivedEvent* event) : m_event(event) /* RECON: unverified */ {}
     
    virtual ~StringMessageEW() {}
    virtual int  getSenderId() { return m_event->m_senderId; }               
    virtual int  getTargetId() { return m_event->m_targetId; }               
    virtual int  getChannel()  { return m_event->m_channel; }                
    virtual int  getFlags()    { return m_event->m_flags; }                  
    virtual void sendMessage(ServerConnection* connection)
    /* RECON: different 33:34667 */ {
        const std::string text(reinterpret_cast<const char*>(m_event->m_message),
                               m_event->m_messageLength);
        connection->getStringManager()->enqueueString(                        
            static_cast<TargetChannel>(m_event->m_channel),
            static_cast<ChannelMessageType>(m_event->m_type),
            m_event->m_senderId, text, m_event->m_flags, 0);
    }
protected:
    StringReceivedEvent* m_event;                                            
};

class ServerStringMessageEW : public StringMessageEW
{
public:
    explicit ServerStringMessageEW(StringReceivedEvent* event) : StringMessageEW(event) /* RECON: unverified */ {}
     
    virtual ~ServerStringMessageEW() {}
    virtual void sendMessage(ServerConnection*)
    /* RECON: different 33:65799 */ {
        StringReceivedEvent* const event = m_event;
        const std::string text(reinterpret_cast<const char*>(event->m_message));
        GameServer* const server = static_cast<GameServer*>(
            game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0);
        server->outputChatString(static_cast<TargetChannel>(event->m_channel),
                                 static_cast<ChannelMessageType>(event->m_type),
                                 event->m_senderId, event->m_targetId, text);
    }
};

const int GEDestroyObject = 7;      
const int GEEnterVehicle  = 9;      
const int GEExitVehicle   = 10;     

inline bool eventSuppressedAtRoundEnd(GameEvent* event)
/* RECON: unverified */ {
    if (!gameLogic || gameLogic->getGameStatus() != 3)
        return false;
    const int type = event->getType();
    return type == GEDestroyObject || type == GEEnterVehicle || type == GEExitVehicle;
}
}  

bool GameServer::loadMiscFingerprints()
{
    io::ChecksumContext context;
    context.runMiscChecksum();
    m_miscHashMd5 = io::hash_to_string(context.getMiscHash());
    return true;
}

bool GameServer::LoadLevelFingerprint()
/* RECON: different 33:66202 */ {
    io::IStream* f = io::fileManager->open(
        m_mapInfo.getLevelPath() + "\\" + m_mapInfo.getMapName() + "\\" + "archive.md5",
        static_cast<io::IFileSystem::FileMode>(2), static_cast<io::IFileSystem::FileAccess>(0), 0);
    if (!f)
        return false;

    unsigned int size = static_cast<unsigned int>(f->getAvailableBytes());  // [CHOSEN, not recovered] separate local, listing shows constructor argument
    std::vector<char> buf;  // [CHOSEN, not recovered] listing shows one sized constructor here
    buf.resize(size);  // [CHOSEN, not recovered] resize disproved, keeps matched vector helpers
    f->read(&buf[0], static_cast<unsigned int>(buf.size()));
    f->release();
    buf.push_back(0);

    std::istringstream in(&buf[0]);
    while (in)
    {
        std::string name;
        std::string md5;
        int id;
        in >> name >> id >> md5;
        if (in.good())
            m_levelFingerprintStrings[id] = md5;
    }
    return true;
}

world::IObject* GameServer::createObjectOnAllClients(const world::IObjectTemplate* objectTemplate,
                                                     Vec3 position, Vec3 rotation, bool playingOnly,
                                                     int  , int defaultTeam)
/* RECON: different 33:64877 */ {
    if (!objectTemplate)
        return 0;
    Mat4 transform = Mat4::getIdentity();
    if (objectTemplate->getClassID() == world::CID_ZiplineTemplate)
    {
        transform.m[4] = rotation.x;                        
        transform.m[5] = rotation.y;
        transform.m[6] = rotation.z;
    }
    else
        setRotationZXY(transform, -rotation.z, -rotation.y, -rotation.x);
    transform.m[12] = position.x;
    transform.m[13] = position.y;
    transform.m[14] = position.z;

    world::IObject* object = world::objectManager->createObject(objectTemplate, 0, &transform);    
    if (!object)
        return 0;
    object->updateFlags(0x20000u, 0);                                                     
    for (world::IObject* o = object; o; o = o->getParent())
    {
        if (world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(
                o->queryInterface(world::IID_IPlayerControlObject)))
        {
            pco->setDefaultTeam(defaultTeam);                                              
            break;
        }
    }
    eventManager->postEvent(ECGame, 3, object, 0.0f);                                     

    io::INetworkable* networkable = object->getNetworkable();                             
    if (!networkable)
        return object;
    if (networkable->m_networkableId)
    {
        resetGhost(io::networkManager->getDescriptor(networkable->m_networkableId));
    }
    else
    {
        networkable->m_isInNetwork = true;                                                 
        io::networkManager->addNetworkable(networkable);
    }
    const bool isKit = object->getTemplate()->getClassID() == world::CID_KitTemplate;
    GameEvent* event;
    if (isKit)
        event = new CreateKitEvent(objectTemplate->getId(), networkable->m_networkableId,
                                   world::kitCreationIndex(object), world::kitChosenUnlockLevel(object),
                                   position);
    else
        event = new CreateObjectEvent(objectTemplate->getId(), networkable->m_networkableId,
                                      defaultTeam, position, rotation);
    if (playingOnly)
        sendGameEventToAllPlaying(event);                                                  
    else
        sendGameEventToAllConnected(event);                                                
    return object;
}
void GameServer::resetGhost(io::NetworkableDescriptor* descriptor)
/* RECON: different 33:19351 */ {
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        if (clientConnectionState(it->second) > 2)
        {
            ghostManagerResetGhost(it->second, descriptor);
            io::INetworkable* networkable = descriptor->properties[0].networkables[0];
            if (networkable->m_basePriority >= 0.0f)
                addScopableGhost(descriptor);                         
            else
                addStaticGhost(descriptor);                           
        }
    }
}

void GameServer::resetConnections()
/* RECON: different 33:34516 */ {
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
        serverConnectionReset(it->second);
}

 
void GameServer::_sendGameEventToAll(GameEvent* event, bool connectedOnly, bool playingOnly)
/* RECON: different 33:28788 */ {

    if (!eventSuppressedAtRoundEnd(event))
    {
        for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
             it != m_connections.end(); ++it)
        {
            const int state = clientConnectionState(it->second);
            const bool send = playingOnly ? (state > 2) : (!connectedOnly || state > 0);
            if (send)
            {
                event->addRef();
                reinterpret_cast<ClientConnection*>(it->second)->m_gameEventManager->addEvent(event);   
            }
        }
    }
    if (event)
        event->release();
}

void GameServer::_sendGameEvent(unsigned int connectionId, GameEvent* event, bool connectedOnly, bool playingOnly)
/* RECON: different 33:33015 */ {
    IClientConnection* connection = getClient(static_cast<int>(connectionId));
    if (connection && !eventSuppressedAtRoundEnd(event))
    {
        const int state = clientConnectionState(connection);
        const bool send = playingOnly ? (state > 2) : (!connectedOnly || state > 0);
        if (send)
        {
            event->addRef();
            reinterpret_cast<ClientConnection*>(connection)->m_gameEventManager->addEvent(event);   
        }
    }
    if (event)
        event->release();
}

 
 
 
static int stub_94(int*) /* RECON: stub 33:43738 */ { int a[40]; a[0] = 0; stub_94(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_94(a); } return x+y+z; }  
void GameServer::sendGameEventToAllPlaying(GameEvent* event)   { _sendGameEventToAll(event, true, true); }

 
 
static int stub_95(int*) /* RECON: stub 33:54785 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_95(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_95(a); } return x+y+z; }  
void GameServer::sendGameEventToAll(GameEvent* event)          { _sendGameEventToAll(event, false, false); }

 
void GameServer::sendGameEvent(unsigned int connectionId, GameEvent* event) { _sendGameEvent(connectionId, event, false, false); }

 
 
 
void GameServer::sendGameEventToAllConnected(GameEvent* event) { _sendGameEventToAll(event, true, false); }

namespace world {
extern PlayerManager*          playerManager;           
extern PhysicsNodeManager*     physicsNodeManager;      
extern ResponsePhysicsManager* responsePhysicsManager;  
extern IBase*                  portalManager;           
}  

namespace {
 
inline bool clientConnectionProcessReceivedPacket(IClientConnection* c, io::BitStream* stream)
/* RECON: unverified */ {
    return reinterpret_cast<ClientConnection*>(c)->processReceivedPacket(stream);
}
inline bool clientConnectionHandlePacketStatusNotification(IClientConnection* c, bool& delivered)
/* RECON: unverified */ {
    return reinterpret_cast<ClientConnection*>(c)->handlePacketStatusNotification(delivered);
}
void clearPlayerActionsPerConnection(IClientConnection* connection);             
}  

 
 
 
bool GameServer::update(int steps, float dt)  // [CHOSEN, not recovered] parameter names follow existing declaration
/* RECON: different 33:53299 */ {
    if (dt < 0.0f)                                               
    {
        processReceivedPackets();
        const float elapsed = getDeltaTime();  // [CHOSEN, not recovered] local name and const qualification
        updateConnections(elapsed);
        processGameStateAndSendPackets(elapsed);
        return true;
    }

    if (world::playerManager)
        world::playerManager->getNumberOfPlayers();  // [CHOSEN, not recovered] method name from slot 0x88
    if (steps > 10)
    {
        steps = 1;                                               
        ++m_numberOfDroppedFrames;  // [CHOSEN, not recovered] field name from offset 0x100
    }
    if (steps > 1)
        m_numberOvershotFrames += steps - 1;  // [CHOSEN, not recovered] field name from offset 0x104

    processLocalPlayersInputs(steps);
    processReceivedPackets();
    if (steps > 0)
        processEnqueuedRadioMessages();

    int i = 0;  // [CHOSEN, not recovered] index name from existing loop
    bool moreFrames = i < steps;  // [CHOSEN, not recovered] named result of initial frame comparison
    while (moreFrames)  // [CHOSEN, not recovered] loop controlled by comparison result
    {
        ++bf2Engine->dword54;  // [CHOSEN, not recovered] field name follows offset 0x54
        world::responsePhysicsManager->startFrame();  // [CHOSEN, not recovered] method name from slot 0x2c
        simulateFrame(dt);
        world::responsePhysicsManager->stopFrame();  // [CHOSEN, not recovered] method name from slot 0x30
        if (isRecordingDemo())
        {
            updateStateMasks();
            const float elapsed = getDeltaTime();  // [CHOSEN, not recovered] local name and const qualification
            updateConnections(elapsed);
            processGameStateAndSendPackets(elapsed);
        }
#if !DEDICATED
        if (!isDedicated() && i == steps - 1)  // [CHOSEN, not recovered] existing client condition excluded from build
            g_bfSound->update(steps);  // [CHOSEN, not recovered] existing client sound call excluded
#endif
        ++i; // [CHOSEN, not recovered] loop form chosen
        moreFrames = i < steps;  // [CHOSEN, not recovered] named result of repeated comparison
    }
     
     
     
    if (!isRecordingDemo())
    {
        updateStateMasks();
        const float elapsed = getDeltaTime();  // [CHOSEN, not recovered] local name and const qualification
        updateConnections(elapsed);
        processGameStateAndSendPackets(elapsed);
    }

#if !DEDICATED
     
    if (!isDedicated())  // [CHOSEN, not recovered] existing client condition excluded from build
        ClientVoteManager::getInstance()->update(dt);  // [CHOSEN, not recovered] existing client vote call excluded
#endif

    VoipServerConnection::GetInstance()->Update(dt);
    clearPlayerActions();
    destroyPlayers();

    if (m_matchMakingServer)  // [CHOSEN, not recovered] field name from offset 0xd4
    {
        m_matchMakingServer->update();
        if (m_matchMakingServer->getAuthenticator())             
        {
            GameSpyCDKeyAuthenticator* authenticator = m_matchMakingServer->getAuthenticator();  // [CHOSEN, not recovered] local name follows returned type
            authenticator->update();  // [CHOSEN, not recovered] method name from slot 0x18
        }
    }
    if (m_statsManager)  // [CHOSEN, not recovered] field name from offset 0xd8
        m_statsManager->think();  // [CHOSEN, not recovered] method name from slot 0x2c

    m_mapListSendCounter += steps;  // [CHOSEN, not recovered] field name from offset 0xc4
    if (m_mapListSendCounter >= m_mapListSendInterval)  // [CHOSEN, not recovered] interval name from offset 0xc0
    {
        m_mapListSendCounter = 0;
        if (mapList->isDirty())
        {
            const int size = mapList->getDataBlockSize();  // [CHOSEN, not recovered] local name and const qualification
            const unsigned char* block = mapList->getDataBlock();  // [CHOSEN, not recovered] local name follows accessor
            sendDataBlockToAll(5, block, static_cast<unsigned int>(size), false);  // [CHOSEN, not recovered] explicit conversion follows parameter type
            mapList->setDirty(false);
        }
    }
    m_serverInfoSendCounter += steps;  // [CHOSEN, not recovered] field name from offset 0xcc
    if (m_serverInfoSendCounter >= m_serverInfoSendInterval)  // [CHOSEN, not recovered] interval name from offset 0xc8
    {
        m_serverInfoSendCounter = 0;
        if (serverInfo->isDirty())
        {
            const void* data = "";  // [CHOSEN, not recovered] local name and ambiguous empty literal
            unsigned int size = 0;  // [CHOSEN, not recovered] local name follows block size
            serverInfo->getDataBlock(&data, &size, false);
            sendDataBlockToAll(0, data, size, false);
            serverInfo->setDirty(false);
        }
    }

    ServerVoteManager::getInstance()->update(dt);
    BanList::getInstance()->update(dt);

    m_httpUpdateCounter += steps;  // [CHOSEN, not recovered] field name from offset 0xf0
    if (m_httpUpdateCounter >= m_httpUpdateInterval)  // [CHOSEN, not recovered] interval name from offset 0xf4
    {
        m_httpUpdateCounter = 0;
        if (m_httpRequestsToRemove.size() > 0)  // [CHOSEN, not recovered] list name from offset 0xe8
        {
            std::list<HTTPRequest*>::iterator it = 0;  // [CHOSEN, not recovered] iterator name follows nearby loops
            for (it = m_httpRequestsToRemove.begin(); it != m_httpRequestsToRemove.end(); it++) // [CHOSEN, not recovered] loop form with postincrement chosen
            {
                HTTPRequest* request = *it;  // [CHOSEN, not recovered] local name from request type
                std::set<HTTPRequest*>::iterator found = m_httpRequests.find(request);  // [CHOSEN, not recovered] iterator and set names inferred
                BF_ASSERT(found != m_httpRequests.end()); // [CHOSEN, not recovered] removed diagnostic, text guessed
                if (found != m_httpRequests.end())
                {
                    delete request;
                    m_httpRequests.erase(found);
                }
            }
            m_httpRequestsToRemove.clear();
        }
        std::set<HTTPRequest*>::iterator it = 0;  // [CHOSEN, not recovered] iterator name follows nearby loops
        for (it = m_httpRequests.begin(); it != m_httpRequests.end(); it++)  // [CHOSEN, not recovered] postincrement follows nearby iterator loops
        {
            (*it)->update();
            if (!(*it)->isUpdating())
                removePersistenceConnection(*it);  // [CHOSEN, not recovered] method name from slot 0x1b8
        }
    }

    if (m_sampleStreamManagerReadStats)  // [CHOSEN, not recovered] field name from offset 0xb8
        m_networkableStats->update();  // [CHOSEN, not recovered] field and virtual method names inferred
    if (m_autoRecorder)  // [CHOSEN, not recovered] field name from offset 0xfc
        m_autoRecorder->update();
    return true;
}

 
 
 
namespace {
int* const g_collDumpAllTests = Vars::getInt("coll-dump-all-tests", 0);    
int* const g_connPacketSizeOverride = Vars::getInt("conn-packetsize-override", 0);    
                                                         
                                                         
                                                         
                                                         
namespace memory { inline void nextPhysicFrame() /* RECON: unverified */ {} }    
                                                         
#if !DEDICATED || defined(_MSC_VER)
int g_collisionDumpFlag = 0;                             
                                                         
#endif
}  
#if DEDICATED && !defined(_MSC_VER)
namespace world {
 
int vtxSum=0;
}
#endif

bool GameServer::simulateFrame(float dt)
/* RECON: different 33:48601 */ {
    gameLogic->update(dt);                                       
    if (gameLogic->getGameStatus() == 1)                         
    {
#if DEDICATED && !defined(_MSC_VER)
        ai::IAIInstance* const instance=ai::aiInstance();
        if (instance && instance->isBotsGame())
            instance->update(static_cast<double>(dt));
#else
        if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())
            ai::aiInstance()->update(static_cast<double>(dt));
#endif
    }
#if !DEDICATED
     
    if (!isDedicated())
        static_cast<HudInformationLayer*>(g_hudInformationLayer)->update(dt);
#endif
    eventManager->processEvents(dt);                             
    simulatePlayersUpdate(dt);
    if (gameLogic->getGameStatus() != 4)
    {
        updateTriggerManager(dt);
        updateTriggerableManager(dt);
        world::objectManager->updateObjects(dt, static_cast<world::UpdateFreqencyType>(0), 3);
        simulatePlayersPhysics(dt);
        world::physicsNodeManager->update(dt, 0, 0);
        world::responsePhysicsManager->resetCachedCollisionObjects();
        updateWorldCollision(dt);
        world::responsePhysicsManager->resetCachedCollisionObjects();
        simulatePlayersCollisions(dt);
        world::physicsNodeManager->postFrameUpdate();
        world::responsePhysicsManager->postFrameUpdate();
        updatePortals(dt);
    }
    ++m_frameCount;                                              
    memory::nextPhysicFrame();
    if (*g_collDumpAllTests == 1)
    {
#if DEDICATED && !defined(_MSC_VER)
        Vars::set(std::string("coll-dump-all-tests"), std::string("0"));
        world::vtxSum=0;
#else
        Vars::set(std::string("coll-dump-all-tests"), std::string(""));
        g_collisionDumpFlag = 0;
#endif
    }
    return true;
}

 
 
 
void GameServer::processReceivedPackets()
/* RECON: different 33:44348 */ {
    if (!m_netServer)
        return;

     
    m_sampleStreamManagerReadStats =
        settings->boolGet(std::string("GSShowNetGraph"), false);

     
    if (m_demoRecorder)
    {
        IClientConnection* const demo = getClient(129);
        if (demo)
            clientConnectionProcessReceivedPacket(demo, 0);
    }

     
    {
        std::list<io::StoredPacket> filtered;
        m_netServer->m_packetFilter.getPackets(io::FILTEREDPACKETTYPE_0, &filtered);
        for (std::list<io::StoredPacket>::iterator it = filtered.begin();
             it != filtered.end(); ++it)
        {
             
            if (m_isPunkBusterEnabled)
                PB_handlePacket(static_cast<char*>(it->data), static_cast<int>(it->size), it->name);
            std::free(it->data);
        }
    }

     
    int result;
    do
    {
        int connectionId = 0;
        result = m_netServer->receive(&connectionId, m_bitStream);

        switch (result)
        {
        case 0:                                                            
        {
            IClientConnection* const conn = getClient(connectionId);
            if (conn)
            {
                if (!clientConnectionProcessReceivedPacket(conn, m_bitStream))
                    m_disconnectTypes[connectionId] =
                        DisconnectType(connectionId, 29, std::string());    
                if (m_sampleStreamManagerReadStats)
                    m_networkableStats->sampleStreamManagerReadStats(conn, true);
            }
            break;
        }

        case 1:                                                            
            if (!onNewConnection(connectionId))
                m_disconnectTypes[connectionId] = DisconnectType(connectionId, 13, std::string());
            break;

        case 10:                                                           
            m_disconnectTypes[connectionId] =
                DisconnectType(connectionId, 10, std::string());
            break;

        case 13:                                                           
            m_disconnectTypes[connectionId] =
                DisconnectType(connectionId, 13, std::string());
            break;

        default:                                                           
            break;
        }
    }
    while (result != 8);

     
    if (!m_disconnectTypes.empty())
    {
        for (std::map<int, DisconnectType>::iterator it = m_disconnectTypes.begin();
             it != m_disconnectTypes.end(); ++it)
        {
            const int          id     = it->second.connectionId;
            const unsigned int reason = it->second.reason;
            const std::string  text   = it->second.text;                

             
            world::IPlayer* const player = getPlayer(id);
            if (player)
                destroyPlayer(player);                                  
            else
                world::playerManager->removePlayerId(id);               

            closeClientConnection(id, reason, text);
        }
        m_disconnectTypes.clear();
    }

     
    if (m_sampleStreamManagerReadStats)
        m_networkableStats->sampleNetworkableReadStats();
}

 
 
 
 
void GameServer::updateStateMasks()
/* RECON: different 33:34984 */ {
    if (m_connections.empty())
        return;
     
    const std::vector<std::pair<const io::NetworkableDescriptor*, io::NetworkableStateMask> >* updated =
        io::networkManager->updateStateMasks();
    std::map<unsigned char, IClientConnection*>::iterator it;
    for (it = m_connections.begin(); it != m_connections.end(); ++it)
        asServerConnection(it->second)->m_ghostManager->updateStateMasks(*updated);
}

 
 
 
void GameServer::enqueueRadioMessage(EventNode* node)
{
    if (!node)
        return;
    if (node->getType() != 13)                                     
        return;
    m_radioMessages.insert(m_radioMessages.end(), node);            
}

 
 
 
void GameServer::authFailed(int connectionId, unsigned int reason)
/* RECON: unverified */ {
    if (getClient(connectionId))
        m_disconnectTypes[connectionId] = DisconnectType(connectionId, reason, std::string());
}

 
 
 
 
void GameServer::removeAllEnquedRadioMessages()
{
    std::list<EventNode*>::iterator it(0);
    for (it = m_radioMessages.begin(); it != m_radioMessages.end(); ++it)
        (*it)->release();
    m_radioMessages.clear();
}

void GameServer::processEnqueuedRadioMessages()
/* RECON: different 33:38608 */ {
    if (gameLogic && gameLogic->getGameStatus() != 1)
    {
        removeAllEnquedRadioMessages();
        return;
    }
    int budget = m_radioMessagesPerTick;
    while (!m_radioMessages.empty() && budget)
    {
        --budget;
        EventNode* node = m_radioMessages.front();
        eventManager->postEvent(ECNetwork, node, 0.0f);
        m_radioMessages.erase(m_radioMessages.begin());
    }
}

 
 
 

 
 
 
world::IPlayer* GameServer::getPlayer(int id) const
{
    return world::playerManager->getPlayerFromId(id);                   
}

 
 
 
void GameServer::authOk(int connectionId)
/* RECON: different 33:14071 */ {
    ClientConnection* conn = static_cast<ClientConnection*>(getClient(connectionId));
    if (conn)
    {
        ++conn->m_nbConnections;

        if (!isExpansionPack() || conn->m_nbConnections > 1)
        {
            const void*  serverInfoData = 0;
            unsigned int serverInfoSize = 0;
            serverInfo->getDataBlock(&serverInfoData, &serverInfoSize, true);
            sendDataBlock(connectionId, 0, serverInfoData, serverInfoSize, false);

            unsigned int mapSize = mapList->getDataBlockSize();
            sendDataBlock(connectionId, 5, mapList->getDataBlock(), mapSize, false);
        }
    }
}

 
 
 
 
 
void GameServer::kickPlayer(int connectionId, io::PResult reason, const std::string& text)
/* RECON: different 33:43697 */ {
    BanList::_instance->alertOnKicked(connectionId);
    if (getClient(connectionId))
    {
        m_disconnectTypes[connectionId] =
            DisconnectType(connectionId, static_cast<unsigned int>(reason), text);
    }
}

 
std::string GameServer::consoleKickPlayer(const std::string& idText)
{
    world::IPlayer* const player = world::playerManager->getPlayerFromIdString(idText);
    if (!player)
        return std::string("Player not found.");

    kickPlayer(player->getId(), static_cast<io::PResult>(21), std::string(""));
    return std::string("");
}

 
 
 
std::string GameServer::listPlayers() const
{
    std::string result;
    std::string ip;
    std::list<world::IPlayer*>::const_iterator it;
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* const player = *it;
        result += formatString("Id:%3d - ", player->getId());
        result += player->getName();

        if (player->getIsRemote())
        {
            result += " is remote ";
            if (m_netServer && m_netServer->getConnectionIp(player->getId(), ip))
                result += formatString("ip: %s", ip.c_str());

            const std::string keyHash(gcd_getkeyhash(gamespy::g_gameID, player->getId()));
            if (!keyHash.empty())
                result += formatString(" ->\n         CD-key hash: %s ", keyHash.c_str());
        }
        else
        {
            result += " is local.";
        }

        if (player->getIsAIPlayer())
            result += " is an AI bot.";
        result += "\n";
    }
    return result;
}

 
void GameServer::processLocalPlayersInputs(int steps)
/* RECON: different 33:52646 */ {
    if (!world::playerManager->getLocalHumanPlayer())             
        return;
    world::IPlayer* localPlayer = world::playerManager->getLocalHumanPlayer();    

    io::PlayerInput input;
    input.mappingFlags = 0;
    input.dword0 = 0;
    input.dword1 = 0;
    input.flag     = 0;
    for (unsigned int i = 0; i < 64; ++i)
        input.inputs[i] = 0.0f;

    std::list<io::PlayerInput>::const_iterator node = m_playerInputs.begin();

    for (int pushed = 0; pushed < steps; ++pushed)
    {
        if (node == m_playerInputs.end())
        {
             
            for (unsigned int j = 0; j < 64; ++j)
                input.inputs[j] = 0.0f;
        }
        else
        {
            input = *node;
            if (node == m_playerInputs.begin())
                localPlayer->getAutoInput(input, false);          
            node++;
        }

        PlayerAction action;
        action.set(input);
        action.m_inputIndex = WorldPref::getTickCount();
        localPlayer->getActionBuffer()->pushBack(action);
    }
}

 
 
void GameServer::challengeResponse(int connectionId, GameEvent* ev)  // [CHOSEN, not recovered] function moved here only for register state
{
    ChallengeResponseEvent* const event = static_cast<ChallengeResponseEvent*>(ev);
    IClientConnection* const conn = getClient(connectionId);
    const unsigned int netVersion = BuildNrUtil::getNetVersionNumber();
    const unsigned int clientVersion = event->m_netVersion;  // [CHOSEN, not recovered] local name guessed, value kept

    if (clientVersion != netVersion)
    {
        while (false)  // [CHOSEN, not recovered] removed diagnostic, text guessed
            Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 0).getStream()  // [CHOSEN, not recovered] removed diagnostic, text guessed
                << "Client has wrong net version " << clientVersion;  // [CHOSEN, not recovered] removed diagnostic, text guessed
        m_disconnectTypes[connectionId] =
            DisconnectType(connectionId, clientVersion < netVersion ? 23 : 24, "");
        return;
    }

    if (conn)
    {
        const unsigned int challengeIp = m_netServer->getChallengeIp(connectionId);  // [CHOSEN, not recovered] method name from slot 0x88
        if (m_matchMakingServer->getAuthenticator() && challengeIp)
        {
            ServerConnection* const sc = asServerConnection(conn);
            if (event->m_gameId != gamespy::g_gameID)
                sc->m_gameId = event->m_gameId;
            const char* const challenge = sc->m_challengeString;  // [CHOSEN, not recovered] local name guessed, early address proven
            m_matchMakingServer->getAuthenticator()->connectPlayer(
                event->m_gameId, connectionId, challengeIp, challenge,
                reinterpret_cast<const char*>(event->m_response));
        }
        if (BanList::getInstance()->isKeyBanned(gcd_getkeyhash(gamespy::g_gameID, connectionId)))
            m_disconnectTypes[connectionId] = DisconnectType(connectionId, 22, "");
    }
}

bool GameServer::onNewConnection(int connectionId)
/* RECON: different 33:61290 */ {
     
    const bool isDemo = connectionId == 129;
    ServerConnection* const conn = new ServerConnection(
        isDemo ? CONNECTIONDEMOMODE_1 : CONNECTIONDEMOMODE_0);
    if (!conn)
    {
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 0, "")
                << "Failed to create server connection.";
        return false;
    }

    conn->setConnectionId(connectionId);
    m_connections.insert(std::make_pair(connectionId, conn));

    const std::string modName = getModName();             

    if (!isDemo)
    {
        ChallengeEvent* const event =
            new ChallengeEvent(conn->initChallengeString(0), modName);
        conn->m_gameEventManager->addEvent(event);
    }
    else
    {
        conn->initChallengeString("DEMORECORD");
        conn->m_lastPingMs = 0;
        authOk(connectionId);
    }

    setConnectionType(connectionId, static_cast<ConnectionType>(0));
    chokeBandwidth();
    return true;
}

 
 
 

 
 
 
namespace { float g_chokeCountdown = 10.0f; }
void GameServer::updateConnections(float dt)
/* RECON: different 33:20437 */ {
    if (!m_netServer)
        return;

    g_chokeCountdown -= dt;
    if (g_chokeCountdown <= 0.0f)
    {
        g_chokeCountdown = 10.0f;
        chokeBandwidth();
    }

    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        ClientConnection* const conn = reinterpret_cast<ClientConnection*>(it->second);
        const int connId = it->first;


        if (m_loadState == 2 && conn->m_connectionState == 2)
            clientSendDatabase(connId);

        conn->m_timer1C -= dt;
        conn->m_timer20 -= dt;

        int ping = 0;
        if (m_netServer->getPing(connId, &ping))
            conn->m_lastPingMs = ping;


        bool delivered = false;
        while (m_netServer->getPacketDeliveryStatus(connId, delivered))
        {
            if (!clientConnectionHandlePacketStatusNotification(it->second, delivered))
                m_disconnectTypes[connId] = DisconnectType(connId, 28, std::string());
        }
    }
}

void GameServer::destroyPlayers()
/* RECON: different 33:12222 */ {
    for (std::list<world::IPlayer*>::iterator it = m_playersToDestroy.begin(); it != m_playersToDestroy.end(); )
    {
        if ((*it)->getIsAlive())                                 
        {
            ++it;
            continue;
        }
        destroyPlayer(*it);
        it = m_playersToDestroy.erase(it);
    }
}

 
 
 
 
 
void GameServer::setConnectionType(int connectionId, ConnectionType type)
/* RECON: different 33:66632 */ {
    IClientConnection* const conn = getClient(connectionId);

    if (static_cast<int>(type) == 6 || !conn)
        return;                                       

    if (static_cast<int>(type) > m_maxConnectionType)
    {
        setConnectionType(connectionId,
                          static_cast<ConnectionType>(m_maxConnectionType));   
        return;
    }

    ClientConnection* const cc = reinterpret_cast<ClientConnection*>(conn);
    cc->setConnectionType(type);

    if (connectionId != 129)                          
    {
        const int* const row = g_connectionTypes[static_cast<int>(type)];
        cc->m_packetSizeOverride = row[3];            
        cc->m_dword14            = row[1];            
    }

    chokeBandwidth();
}

void GameServer::chokeBandwidth()
/* RECON: different 33:54172 */ {
    typedef std::map<unsigned char, IClientConnection*>::iterator ConnIt;

    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 0, "")
            << "Choking bandwidth.";

    ConnIt it = 0;
     
    if (*g_connPacketSizeOverride)
    {
        for (it = m_connections.begin(); it != m_connections.end(); ++it)
            reinterpret_cast<ClientConnection*>(it->second)->m_packetSizeOverride =
                *g_connPacketSizeOverride;
    }

     
    m_bandwidthChoke = serverSettings->m_bandwidthChoke << 7;         
    if (!m_bandwidthChoke)
        return;

     
    int demand = 0;
    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        const ClientConnection* const conn = reinterpret_cast<const ClientConnection*>(it->second);
        demand += conn->m_dword14 * conn->m_packetSizeOverride;
    }

    if (!m_bandwidthChoke || demand <= m_bandwidthChoke)
        return;

     
    const int share = m_bandwidthChoke / static_cast<int>(m_connections.size());
    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        ClientConnection* const conn = reinterpret_cast<ClientConnection*>(it->second);
        const int rate = conn->m_dword14;
        if (conn->m_packetSizeOverride * rate > share)
        {
            const int size = share / rate;
            conn->m_packetSizeOverride = size > 319 ? size : 320;     
        }
    }
}

 
 
 
 
 
 
 
 
 
void GameServer::clearPlayerActions()
/* RECON: different 33:30859 */ {
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it) {
        world::IPlayer* const player = it->second->getPlayer();       
        if (!player)
            continue;

        if (player->getActionBuffer()->size() > 4)                    
        {
            while (player->getActionBuffer()->size() > 4)             
            {
                ActionBuffer* const buffer = player->getActionBuffer();
                if (!buffer->m_entries.empty())
                {
                    const PlayerAction& front = buffer->m_entries.front().m_action;
                    buffer->m_currentInputIndex = front.m_inputIndex;
                    buffer->m_current = front;                        
                }
                if (!buffer->m_entries.empty())
                    buffer->m_entries.pop_front();
            }
            player->resetTickCounter();                               
        }
    }
    m_playerInputs.clear();
}

 
 
bool GameServer::isRecordingDemo() const
{
    return m_demoRecorder && m_demoRecorder->isOpenForRecord();
}

 
 
namespace io { extern IBase* inputManager; }

namespace {

 
GameEvent* createEnterVehicleEvent(int playerId, unsigned short netId, bool setAsDefaultVehicle)
/* RECON: unverified */ {
    return new EnterVehicleEvent(playerId, netId, setAsDefaultVehicle);
}

 
 
void soldierSetLookUpDownAngle(world::IObject* soldier, float angle)
/* RECON: unverified */ {
    if (!soldier)
        return;
     
     
     
    if (soldier->getTemplate()->getClassID() != world::CID_SoldierTemplate)
        return;
    static_cast<world::Soldier*>(soldier)->setLookUpDownAngle(angle);
}

 
 
void inputManagerSetControlMap(IBase* inputManager, const std::string& mapName)
/* RECON: unverified */ {
    static_cast<io::IInputManager*>(inputManager)->setPlayerControlMap(mapName);
}

 
 
 

world::IPlayer* weaponObjectGetPlayer(void* weapon)
/* RECON: unverified */ {
    return static_cast<world::IWeaponObject*>(weapon)->getPlayer();
}

int weaponObjectGetTargetSystemType(const void* weapon)
/* RECON: unverified */ {
    return static_cast<const world::IWeaponObject*>(weapon)->getTargetSystemType();
}

 
void freeCameraHandlePlayerInput(world::IObject* camera, world::IPlayer* player,
                                 const io::PlayerInput& input, float dt, int flags)
/* RECON: unverified */ {
    static_cast<world::FreeCamera*>(camera)->handlePlayerInput(
        player, input, dt, static_cast<unsigned int>(flags));
}

}  

 
 
 
void GameServer::sendMissileMessageToOccupyingPlayers(
    world::IObject* object, world::MissileLockMessage message)
/* RECON: different 33:37474 */ {
    typedef world::object_detail::LayoutAccess L;

    world::IObject* node = world::getRootParent(object);
    if (!node)
        return;

    world::IPlayerControlObject* rootPco = 0;
    for (; node && !rootPco; node = L::parent(node))
    {
        rootPco = static_cast<world::IPlayerControlObject*>(
            node->queryInterface(world::IID_IPlayerControlObject));
    }
    if (!rootPco)
        return;

    const std::map<int, world::IPlayerControlObject*> pcos(*rootPco->getPcos());
    for (std::map<int, world::IPlayerControlObject*>::const_iterator it = pcos.begin();
         it != pcos.end(); ++it)
    {
        world::IPlayer* player = it->second->getOccupingPlayer();
        if (!player)
            continue;

        if (!player->getIsAIPlayer() || message.field04 == -1)
        {
            if (player->getIsRemote())
            {
                PostRemoteEvent* event =
                    new PostRemoteEvent(ECHud, 44, false, &message, 16, 0.0f);
                game->sendGameEventIfConnected(static_cast<unsigned int>(player->getId()), event);
            }
            else
            {
                eventManager->postEvent(ECHud, 44, &message, 0.0f);
            }
            continue;
        }

        world::IObject* weaponObject =
            world::objectManager->getObjectFromGrid(message.field08);
        if (!weaponObject)
            continue;

        void* weapon = weaponObject->queryInterface(world::IID_IWeaponObject);
        if (!weapon)
            continue;

        world::IPlayer* weaponPlayer = weaponObjectGetPlayer(weapon);
        if (!weaponPlayer || weaponPlayer->getTeam() == player->getTeam())
            continue;

        world::IObject* vehicle = player->getVehicle();
        world::IPlayerControlObjectTemplate* pcoTemplate =
            static_cast<world::IPlayerControlObjectTemplate*>(
                vehicle->getTemplate()->queryInterface(
                    world::IID_IPlayerControlObjectTemplate));
        if (!pcoTemplate)
            continue;

        const int vehicleCategory = pcoTemplate->getVehicleCategory();
        const int targetSystemType = weaponObjectGetTargetSystemType(weapon);
        if ((targetSystemType == 3 &&
             static_cast<unsigned int>(vehicleCategory - 2) <= 1u) ||
            (targetSystemType == 1 && vehicleCategory == 0))
        {
            continue;
        }

        ai::BFSingletonServer::m_iaiEventCourier->eventMissileLock(
            static_cast<ai::IAIObject*>(L::aiObject(vehicle)), &message);
    }
}

 
 
 
 
bool GameServer::simulatePlayerUpdate(world::IPlayer* player, float dt)
/* RECON: different 33:28941 */ {
    io::PlayerInput input;
    input.mappingFlags = 0;
    input.dword0 = 0;
    input.dword1 = 0;
    input.flag     = 0;
    for (int i = 0; i <= 63; ++i)
        input.inputs[i] = 0.0f;

    player->setHasSimulatedFrame(false);
    player->updateGhostFiringState();

    io::PlayerInput* chosen;
    if (player->getIsAIPlayer())
    {
         
        chosen = static_cast<io::PlayerInput*>(player->getAIPlayerInput());
    }
    else
    {
        ActionBuffer* buffer = player->getActionBuffer();

        if (buffer->m_entries.empty())
        {
             
            const int replays = buffer->m_replayCount;
            buffer->m_current.get(input);

            const int current = buffer->m_currentInputIndex;
            m_currentInputIndex = (current == -1) ? 0 : current + 1;

            if (replays <= 29)
                buffer->m_replayCount = replays + 1;
            else
                for (int i = 0; i <= 63; ++i)            
                    input.inputs[i] = 0.0f;
        }
        else
        {
             
            PlayerAction& front = buffer->m_entries.front().m_action;
            front.get(input);

            m_currentInputIndex         = front.m_inputIndex;
            buffer->m_currentInputIndex = front.m_inputIndex;
            buffer->m_current           = front;

            buffer->m_entries.erase(buffer->m_entries.begin());
            buffer->m_replayCount = 0;                   
        }
        chosen = &input;
    }

#if DEDICATED && !defined(_MSC_VER)
    if (gameLogic->getGameStatus() == 1 || (gameLogic->getGameStatus() == 3 && player->getIsAIPlayer()))
#else
    const int status = gameLogic->getGameStatus();       
    if (status == 1 || (status == 3 && player->getIsAIPlayer()))
#endif
    {
        world::IObject* vehicle = player->getVehicle();      

         
        gameLogic->checkPlayerTriggers(player, vehicle, *chosen, false);

        player->handleInput(*chosen, dt, 0);

        if (player->getVehicle())                            
            performHandleUpdate(dt, player->getVehicle(), 0, false);
    }
#if DEDICATED && !defined(_MSC_VER)
    else if (gameLogic->getGameStatus() == 4 && player->getFreeCameraEnabled())
#else
    else if (status == 4 && player->getFreeCameraEnabled())
#endif
    {
        world::IObject* freeCamera = player->getFreeCamera();
        freeCameraHandlePlayerInput(freeCamera, player, *chosen, dt, 0);
    }

    player->setHasSimulatedFrame(true);

    if (m_netServer)
        m_svStartTime = m_netServer->getTime();              

    return true;
}

 
 
bool GameServer::simulatePlayersUpdate(float dt)
/* RECON: different 33:65652 */ {
    typedef world::object_detail::LayoutAccess L;
    bool result = false;
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* player = *it;
        IClientConnection* connection = getClient(player->getId());
        if (connection && clientConnectionState(connection) != 4)
            continue;
        world::IObject* vehicle = player->getVehicle();
#if DEDICATED && !defined(_MSC_VER)
        if (vehicle && L::parent(player->getVehicle()))
#else
        if (vehicle && L::parent(vehicle))
#endif
            continue;                                            
        if (simulatePlayerUpdate(player, dt))
            result = true;
        else
            player->addTick();
    }
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* player = *it;
        IClientConnection* connection = getClient(player->getId());
        if (connection && clientConnectionState(connection) != 4)
            continue;
        world::IObject* vehicle = player->getVehicle();
#if DEDICATED && !defined(_MSC_VER)
        if (!vehicle || !L::parent(player->getVehicle()))
#else
        if (!vehicle || !L::parent(vehicle))
#endif
            continue;
        if (simulatePlayerUpdate(player, dt))
            result = true;
        else
            player->addTick();
    }
    return m_numPlayers ? result : false;                     
}

 
 
 
namespace {


}  

void GameServer::updatePortals(float dt)
/* RECON: different 33:65967 */ {
    if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())
        reinterpret_cast<world::IPortalManager*>(world::portalManager)->update(dt);    
}

void GameServer::handleRadioMessageReceivedEvent(RadioMessageReceivedEvent* event, void*)
/* RECON: different 33:59484 */ {
    RadioMessageEW wrapper(event);
    const unsigned char connectionId = event->m_connectionId;
    if (static_cast<unsigned int>(event->m_channel - 12) <= 1u)    
        event->m_connectionId = static_cast<unsigned char>(-1);

    playerMessageEvent(wrapper);

    ServerRadioMessageEW serverWrapper(event);
    serverPlayerMessageEvent(serverWrapper);

    if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())
        sendRadioMessageToAI(wrapper, event->m_messageId);

    event->m_connectionId = connectionId;
}

 
bool GameServer::enterVehicle(world::IPlayer* player, world::IObject* object, bool setAsDefaultVehicle)
/* RECON: different 33:50626 */ {
    typedef world::object_detail::LayoutAccess L;

     
    if (object->getTemplate()->getClassID() == world::CID_LadderContainerTemplate)
        abort();

     
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* node = object; node; node = node->getChild())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  node->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }

    world::IPlayerControlObjectTemplate* pcoTemplate =
        static_cast<world::IPlayerControlObjectTemplate*>(
            object->getTemplate()->queryInterface(
                world::IID_IPlayerControlObjectTemplate));

     
    world::ICameraObject* oldCamera = 0;
    world::IObject* defaultVehicle = player->getDefaultVehicle();           
    if (defaultVehicle)
    {
        world::IPlayerControlObject* defaultPco =
            static_cast<world::IPlayerControlObject*>(
                defaultVehicle->queryInterface(world::IID_IPlayerControlObject));
        oldCamera = defaultPco->getActiveCamera();                          
    }

    float rotZ = 0.0f, rotX = 0.0f, rotY = 0.0f;
    if (oldCamera)
    {
        world::IObject* cameraObject = static_cast<world::IObject*>(
            oldCamera->queryInterface(world::IID_IObject));
        getRotationZXY(cameraObject->getRelativeTransformation(), rotZ, rotX, rotY);
         
        rotZ = -rotZ;
        rotX = -rotX;
        rotY = -rotY;
    }

    int viewMode = 8;                                                       
    if (oldCamera)
        viewMode = static_cast<int>(oldCamera->getViewMode());              

     
    if (!pco->getOccupingPlayer() && pco->getOccupingObject())
        game->destroyObject(pco->getOccupingObject());

     
    world::IPlayerControlObject* oldPco = 0;
    for (world::IObject* node = player->getVehicle(); node; node = node->getChild())
    {
        oldPco = static_cast<world::IPlayerControlObject*>(
                     node->queryInterface(world::IID_IPlayerControlObject));
        if (oldPco)
            break;
    }
    if (oldPco)
        oldPco->onEnter(object);                                            

    pco->enter(player);                                                     

     
     
     
    world::ICameraObject* newCamera = pco->getActiveCamera();
    if (newCamera && pcoTemplate && pcoTemplate->getMaintainCameraOnEnter())
    {
        bool forceViewMode = false;
        if (settings->boolGet(std::string("GSDeveloper"), false))           
            forceViewMode = (object != player->getFreeCamera());
        if (forceViewMode)
            newCamera->setViewMode(static_cast<world::CameraViewMode>(viewMode), 0, false);

        world::IObject* cameraObject = static_cast<world::IObject*>(
            newCamera->queryInterface(world::IID_IObject));

        const Vec3 rotation(0.0f, rotX, 0.0f);
        Mat4 transform = L::parent(cameraObject)
                             ? cameraObject->getRelativeTransformation()
                             : cameraObject->getAbsoluteTransformation();
        setRotationZXY(transform, -rotation.z, -rotation.y, -rotation.x);
        if (L::parent(cameraObject))
            cameraObject->setRelativeTransformation(transform);
        else
            cameraObject->setAbsoluteTransformation(transform);

         
         
        static_cast<world::Camera*>(cameraObject)->setCurrentRotation(rotation);

        if (pco->getOccupingObject())
            soldierSetLookUpDownAngle(pco->getOccupingObject(), rotX);      
    }

     
    disablePhysics(player->getVehicle(), false);

    if (setAsDefaultVehicle)
        player->setDefaultVehicle(player->getVehicle());                    
    eventManager->postEvent(ECGame, 9, player, 0.0f);                       

     
    if (!player->getVehicle()->getNetworkable())                            
        return true;

    if (player->getVehicle()->getTemplate()->getClassID() != world::CID_FreeCameraTemplate)
    {
        const int playerId = player->getId();
        const unsigned short netId = static_cast<unsigned short>(
            player->getVehicle()->getNetworkable()->m_networkableId);

        GameEvent* event = createEnterVehicleEvent(playerId, netId, setAsDefaultVehicle);
        game->sendGameEventToAllPlaying(event);                             

         
        if (player->getVehicle()->getTemplate()->getClassID() == world::CID_SoldierTemplate)
        {
            world::IObject* vehicle = player->getVehicle();
            python::PyRef args = python::buildArgs(player, vehicle);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(23), args.get());
        }
        else
        {
            const bool childSoldierActive = pco->isChildSoldierActive();    
            world::IObject* vehicle = player->getVehicle();
            python::PyRef args = python::buildArgs(player, vehicle, childSoldierActive);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(21), args.get());
        }
    }

     
    if (player != world::playerManager->getLocalHumanPlayer())              
        return true;

    world::IPlayerControlObjectTemplate* enteredTemplate =
        static_cast<world::IPlayerControlObjectTemplate*>(
            object->getTemplate()->queryInterface(
                world::IID_IPlayerControlObjectTemplate));
    if (!enteredTemplate)
        return true;

    int controlsCategory;
    if (enteredTemplate->getControlsCategory() == 4)                        
        controlsCategory = enteredTemplate->getVehicleCategory();
    else
        controlsCategory = enteredTemplate->getControlsCategory();          

    std::string controlMap;
    if (pco->isChildSoldierActive())
    {
        controlMap = "InfantryPlayerInputControlMap";                       
    }
    else
    {
        switch (controlsCategory)
        {
        case 1:  controlMap = "SeaPlayerInputControlMap";        break;
        case 2:  controlMap = "AirPlayerInputControlMap";        break;
        case 3:  controlMap = "HelicopterPlayerInputControlMap"; break;
        default: controlMap = "LandPlayerInputControlMap";       break;
        }
    }
    inputManagerSetControlMap(io::inputManager, controlMap);
    return true;
}

bool GameServer::exitVehicle(world::IPlayer* player, bool sendReplication, bool fireScript)
/* RECON: different 33:45212 */ {
    world::IObject* oldVehicle = player->getVehicle();

     
    for (world::IObject* node = oldVehicle; node; node = node->getParent())
    {
        if (node->queryInterface(world::IID_IPlayerControlObject))
            break;
    }

    if (player == world::playerManager->getLocalHumanPlayer())
        inputManagerSetControlMap(io::inputManager,
                                 std::string("InfantryPlayerInputControlMap"));

    reenablePhysics(oldVehicle, false);
    if (player->getIsAlive())
    {
        Game::internal_exitPco(oldVehicle);
        world::IObject* currentVehicle = player->getVehicle();
        if (currentVehicle)
        {
            disablePhysics(currentVehicle, false);
            resetPhysics(currentVehicle, false);
        }
    }
    else
    {
        Game::internal_exitPlayerPco(oldVehicle);
    }

    const unsigned int classId = oldVehicle->getTemplate()->getClassID();
    if (classId != world::CID_FreeCameraTemplate &&
        classId != world::CID_LadderContainerTemplate)
    {
        eventManager->postEvent(ECGame, 11, player, 0.0f);

        if (sendReplication)
        {
            GameEvent* event = new ExitVehicleEvent(player->getId(), !player->getIsAlive());
            sendGameEventToAllPlaying(event);
        }

        if (fireScript && classId != world::CID_SoldierTemplate)
        {
            python::pythonHost()->updateTriggersFromObject(player->getVehicle());
            python::PyRef args = python::buildArgs(player, oldVehicle);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(22), args.get());
        }
    }

    return true;
}

 
void GameServer::destroyPlayer(world::IPlayer* player)
/* RECON: different 33:23824 */ {
    typedef world::object_detail::LayoutAccess L;

    if (!player)
        return;

    if (world::IObject* vehicle = player->getVehicle())                       
    {
        if (vehicle != player->getFreeCamera() || player->getIsAlive())       
            gameLogic->killPlayer(player, true, false);                       
        vehicle = player->getVehicle();
        if (vehicle)
        {
            if (vehicle != player->getFreeCamera())
                std::abort();                                                 
            game->destroyObject(vehicle);                                     
            game->exitVehicle(player, true, true);                            
        }
    }
    if (world::IObject* const left = player->getVehicle())
    {
        if (L::objectTemplate(left)->getClassID() != world::CID_FreeCameraTemplate)
            std::abort();                                                     
    }

    if (squadManager)                                                         
    {
        ISquadManager* const squads = static_cast<ISquadManager*>(squadManager);
        if (player->getSquadId())                                             
        {
            const int playerId = player->getId();                             
            const int squadId  = player->getSquadId();                        
            const int team     = player->getTeam();                           
            squads->removeFromSquad(team, squadId, playerId, false);          
        }
        if (player->getIsCommander())                                         
            squads->resignCommander(player->getTeam());                       
    }

    {
        python::PyRef args = python::buildArgs(player);                       
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(15), args.get());
    }

    if (player->getFreeCamera())
        destroyObject(player->getFreeCamera());                               

    eventManager->postEvent(ECGame, 2, player, 0.0f);                        
    if (!player->getIsAlive())                                                
        --m_numPlayers;                                                       

    sendGameEventToAllConnected(new DestroyPlayerEvent(player->getId()));    
    io::networkManager->removeNetworkable(player->getNetworkable()->m_networkableId);    
    world::playerManager->removePlayer(player);                               

     

    delete player;                                                            
}

 
 
void GameServer::confirmGhost(int connectionId, unsigned int objectId)
{
    IClientConnection* connection = getClient(connectionId);
    if (!connection)
        return;

    world::IObject* object =
        io::networkManager->getObject(static_cast<unsigned short>(objectId));
    if (!object)
        return;

    asServerConnection(connection)->updateGhostable(object, true);       
}

 
 
void GameServer::clientSendPlayerDatabase(int connectionId)
{
    ServerConnection* const conn = asServerConnection(getClient(connectionId));
    conn->clientSendPlayerDatabase();
    conn->m_connectionState = 1;
}

 
void GameServer::closeClientConnection(int connectionId, unsigned int reason, const std::string& text)
/* RECON: different 33:61703 */ {
    IClientConnection* const connection = getClient(connectionId);
    if (!connection)
    {
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 0, "")
                << "Failed to close client connection.";
        return;
    }

    const int gameId = static_cast<ServerConnection*>(connection)->m_gameId;    
    m_connections.erase(static_cast<unsigned char>(connectionId));             
    delete connection;

    m_netServer->closeConnection(connectionId, reason, text);                  
    m_matchMakingServer->getAuthenticator()->disconnectPlayer(gamespy::g_gameID, connectionId);    
    if (gameId != -1)
        m_matchMakingServer->getAuthenticator()->disconnectPlayer(gameId, connectionId);
}


 
 
 
 
bool GameServer::simulatePlayersPhysics(float dt)
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    std::list<world::IPlayer*>::const_iterator it(0);
    for (it = players.begin(); it != players.end(); ++it)
        simulatePlayerPhysics(*it, dt);
    return true;
}

 
 
void GameServer::simulatePlayersCollisions(float dt)
/* RECON: different 33:35396 */ {
    std::list<world::IPlayer*>::const_iterator it(0);
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();

    it = players.begin();
    while (it != players.end())
    {
        simulatePlayerCollisions(*it, dt);
        ++it;
    }
}

 
static int stub_143(int*) /* RECON: stub 33:28941 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_143(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_143(a); } return x+y+z; }  
bool GameServer::simulatePlayerPhysics(world::IPlayer* player, float dt)
{
    if (player && player->getHasSimulatedFrame())
    {
        if (world::IObject* vehicle = player->getVehicle())
            performMobilePhysicsUpdate(dt, vehicle, false);
    }
    return true;                                     
}

 
 
 
 
void GameServer::simulatePlayerCollisions(world::IPlayer* player, float dt)
{
    if (!player || !player->getHasSimulatedFrame())
        return;

    player->setHasSimulatedFrame(false);             

    if (world::IObject* vehicle = player->getVehicle())
        performMobileCollisionUpdate(dt, vehicle, false);    
}

 
 
 
struct AIRadioMessage
{
    AIRadioMessage(int message, int sender, int receiver)
        : messageId(message), senderId(sender), receiverId(receiver) /* RECON: unverified */ {}

    int messageId;
    int senderId;
    int receiverId;
};

void GameServer::sendRadioMessageToAI(IEventWrapper& wrapper, int messageId)
/* RECON: different 33:43871 */ {
    world::IPlayer* sender = wrapper.getSenderId() == -1                           
        ? world::playerManager->getLocalHumanPlayer()                              
        : world::playerManager->getPlayerFromId(wrapper.getSenderId());            
    if (!sender || !sender->getIsAlive())                                          
        return;
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* const receiver = *it;
        if (!receiver || !receiver->getIsAlive() || !receiver->getIsAIPlayer())   
            continue;
        if (!filterMessage(wrapper, sender, receiver))                             
            continue;
        AIRadioMessage payload(messageId, sender->getId(), receiver->getId());
        eventManager->postEvent(ECAI, 10, &payload, 0.0f);                         
    }
}

 
 
bool GameServer::getPlayerConnectionIp(world::IPlayer* player, std::string& out)
/* RECON: different 33:60598 */ {
    const int playerId = player->getId();
    IClientConnection* const conn = getClient(playerId);
    if (!conn || !m_netServer->getConnectionIp(asServerConnection(conn)->m_connectionId, out))
        return false;

    const std::string::size_type colon = out.find(":");
    if (colon != 0)
        out = out.substr(0, colon);
    return true;
}

 
 
 
 
int GameServer::IEventWrapper::getTargetId()
{
    return -1;
}

 
 
 
void GameServer::handleStringReceivedEvent(StringReceivedEvent* event, void*)
/* RECON: different 33:36821 */ {
    const int senderId = event->m_senderId;                                   
    if (static_cast<unsigned int>(event->m_channel - 12) <= 1u)               
        event->m_senderId = -1;

    StringMessageEW wrapper(event);
     
    if (
#if !DEDICATED
        isDedicated() &&
#endif
        event->m_channel == 14)
        adminToPlayerEvent(wrapper);
    else
        playerMessageEvent(wrapper);

    ServerStringMessageEW serverWrapper(event);
    serverPlayerMessageEvent(serverWrapper);

    event->m_senderId = senderId;

    std::string channelName("(unknown)");
    switch (event->m_channel)                                                 
    {
    case 0:  channelName = "Global";               break;
    case 1:  channelName = "Team";                 break;
    case 2:  channelName = "Commander";            break;
    case 3:  channelName = "Squad";                break;
    case 4:  channelName = "SquadLeader";          break;
    case 5:  channelName = "SquadId";              break;
    case 6:  channelName = "LocalTeamMedic";       break;
    case 7:  channelName = "LocalGroundVehicle";   break;
    case 8:  channelName = "LocalAirVehicle";      break;
    case 9:  channelName = "Local";                break;
    case 10: channelName = "LocalTeam";            break;
    case 11: channelName = "Vehicle";              break;
    case 12: channelName = "ServerMessage";        break;
    case 13: channelName = "ServerTeamMessage";    break;
    case 14: channelName = "Player";               break;
    case 15:
    case 16: channelName = "LocalRevive";          break;
    case 17: channelName = "TeamAndLocalEnemies";  break;
    case 18: channelName = "SquadAndLocalEnemies"; break;
    case 19: channelName = "Invalid";              break;
    default: break;
    }

    const std::string message(reinterpret_cast<const char*>(event->m_message), event->m_messageLength);    
    python::PyRef args = python::buildArgs(event->m_senderId, message, channelName, event->m_flags);    
    python::pythonHost()->handleEvent(static_cast<ScriptEvent>(39), args.get());
}

 
 
 
 
void GameServer::adminToPlayerEvent(IEventWrapper& wrapper)
/* RECON: different 33:26132 */ {
    if (wrapper.getSenderId() != -1)
    {
        world::IPlayer* const sender = world::playerManager->getPlayerFromId(wrapper.getSenderId());    
        if (!sender)
            return;
        if (sender->getIsThisASpam(true))                                     
            return;
    }
    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        IClientConnection* const connection = it->second;
        if (clientConnectionState(connection) <= 0)                           
            continue;
        world::IPlayer* const player = connection->getPlayer();               
        if (!player)
            continue;
        if (player->getId() == wrapper.getFlags())                            
            wrapper.sendMessage(static_cast<ServerConnection*>(connection));
    }
}

namespace {
 
 
 
inline bool chatSenderIsDown(GameServer::IEventWrapper& wrapper, world::IPlayer* sender)
/* RECON: unverified */ {
    if (!sender->getIsAlive())                                                
        return true;
    return sender->getIsManDown() && wrapper.getChannel() != 15 && wrapper.getChannel() != 16;    
}
inline bool chatReceiverIsDown(world::IPlayer* receiver)
/* RECON: unverified */ {
    return !receiver->getIsAlive() || receiver->getIsManDown();
}
 
inline bool chatSenderIsDownNoRevive(world::IPlayer* sender)
/* RECON: unverified */ {
    return !sender->getIsAlive() || sender->getIsManDown();
}
}  

 
 
 
void GameServer::playerMessageEvent(IEventWrapper& wrapper)
/* RECON: different 33:41087 */ {
    world::IPlayer* const sender = wrapper.getSenderId() == -1
        ? world::playerManager->getLocalHumanPlayer()                         
        : world::playerManager->getPlayerFromId(wrapper.getSenderId());       

    const bool serverChannel = wrapper.getChannel() == 12 || wrapper.getChannel() == 13;
    if (!serverChannel)
    {
        if (!sender)
            return;
         
         
         
        const bool count = static_cast<unsigned char>(sender->getId()) != 0xFF;
        if (sender->getIsThisASpam(count))
            return;
    }

    for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        IClientConnection* const connection = it->second;
        if (clientConnectionState(connection) <= 0)                           
            continue;
        world::IPlayer* const player = connection->getPlayer();               
        if (!player)
            continue;
        if (wrapper.getChannel() != 12 && wrapper.getChannel() != 13)
        {
            const bool senderDown   = chatSenderIsDown(wrapper, sender);
            const bool receiverDown = chatReceiverIsDown(player);
            if (senderDown && receiverDown != senderDown)
                continue;
        }
        if (filterMessage(wrapper, sender, player))
            wrapper.sendMessage(static_cast<ServerConnection*>(connection));
    }
}

 
 
 
 
static int stub_154(int*) /* RECON: stub 33:41087 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_154(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_154(a); } return x+y+z; }  
void GameServer::serverPlayerMessageEvent(IEventWrapper& wrapper)
{
    world::IPlayer* const sender = wrapper.getSenderId() == -1
        ? world::playerManager->getLocalHumanPlayer()
        : world::playerManager->getPlayerFromId(wrapper.getSenderId());
    if (!sender)
        return;
    if (wrapper.getChannel() != 12 && wrapper.getChannel() != 13 && sender->getIsThisASpam(false))
        return;

    world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();    
    if (!local)
        return;
    bool senderDown = false;
    if (!sender->getIsAlive()
        || (sender->getIsManDown() && wrapper.getChannel() != 15 && wrapper.getChannel() != 16))
        senderDown = true;
    bool localDown = false;
    if (!local->getIsAlive() || local->getIsManDown())
        localDown = true;
    if (senderDown && senderDown != localDown)
        return;
    if (filterMessage(wrapper, sender, local))
        wrapper.sendMessage(0);
}

namespace {
inline float chatDistanceSq(world::IObject* a, world::IObject* b)
/* RECON: unverified */ {
     
    const Vec3& pa = a->getAbsolutePosition();                                
    const Vec3& pb = b->getAbsolutePosition();
    const float dz = pb.z - pa.z;
    const float dx = pb.x - pa.x;
    const float dy = pb.y - pa.y;
    return dz * dz + dy * dy + dx * dx;
}
}  

 
 
 
bool GameServer::filterMessage(IEventWrapper& wrapper, world::IPlayer* sender, world::IPlayer* receiver)
/* RECON: different 33:56768 */ {
    typedef world::object_detail::LayoutAccess L;

    const int channel = wrapper.getChannel();                                 
    switch (channel)
    {
    case 0:
        return sender != receiver;

    case 1:
    case 17:
        return filterTeamTail(wrapper, sender, receiver);

    case 2:
    {
        if (sender == receiver)
            return false;
        if (!receiver->getIsCommander() && !receiver->getIsSquadLeader())    
            return false;
        if (!sender)
            return true;
        return receiver->getTeam() == sender->getTeam();                      
    }

    case 3:
    case 18:
    {
        if (!sender || sender == receiver)
            return false;
        world::IObject* const sv = sender->getVehicle();                      
        world::IObject* const rv = receiver->getVehicle();
        if (!sv || !rv)
            return false;
        const float distanceSq = chatDistanceSq(sv, rv);
        if (wrapper.getChannel() == 18 && m_messageDistanceSqB >= distanceSq)    
            return true;
        if (receiver->getIsCommander())
            return false;
        if (sender->getSquadId() != receiver->getSquadId())                   
            return false;
        return filterTeamTail(wrapper, sender, receiver);
    }

    case 4:
    {
        const bool senderDown   = chatSenderIsDownNoRevive(sender);
        const bool receiverDown = chatReceiverIsDown(receiver);
        if (sender == receiver || (senderDown && receiverDown != senderDown))
            return false;
        if (wrapper.getFlags() == receiver->getSquadId() && receiver->getIsSquadLeader())
            return receiver->getTeam() == sender->getTeam();
        return false;
    }

    case 5:
    {
        const bool senderDown   = chatSenderIsDownNoRevive(sender);
        const bool receiverDown = chatReceiverIsDown(receiver);
        if (sender == receiver || (senderDown && receiverDown != senderDown))
            return false;
        if (wrapper.getFlags() == receiver->getSquadId())
            return receiver->getTeam() == sender->getTeam();
        return false;
    }

    case 6:
    case 15:
    {
        if (!sender || !receiver)
            return false;
        if (sender == receiver)
            return false;
        if (receiver->getDefaultVehicle()                                     
            && sender->getTeam() == receiver->getTeam())
        {
            world::ISoldier* const soldier = static_cast<world::ISoldier*>(
                receiver->getDefaultVehicle()->queryInterface(world::IID_ISoldier));
            if (soldier)
            {
                world::Kit* const kit = soldier->getKit();                    
                if (kit)
                {
                    world::IObjectComponent* const ability = L::abilityGLComponent(kit);    
                    if (ability)
                    {
                        world::IObject* const sv = sender->getVehicle();
                        world::IObject* const rv = receiver->getVehicle();
                        if (!sv || !rv)
                            return false;
                        const world::AbilityGLInfo* const info =
                            static_cast<world::IAbilityGLComp*>(ability)->getGLInfo();    
                        if (info->hasHealingAbility)
                        {
                            if (m_messageDistanceSqA >= chatDistanceSq(sv, rv))    
                                return true;
                        }
                    }
                }
            }
        }
        return filterLocalTail(wrapper, sender, receiver);
    }

    case 7:
    case 8:
    {
        if (!sender)
            return false;
        if (sender == receiver)
            return false;
        world::IObject* const sv = sender->getVehicle();
        world::IObject* const rv = receiver->getVehicle();
        if (!sv || !rv)
            return false;
        const float distanceSq = chatDistanceSq(sv, rv);
        if (wrapper.getChannel() == 7 && m_messageDistanceSqB >= distanceSq)    
            return true;
        if (sender->getTeam() != receiver->getTeam())
            return false;
        if (sender->getSquadId() && sender->getSquadId() == receiver->getSquadId())
            return true;
        if (rv == receiver->getDefaultVehicle())                              
            return false;
        world::PlayerControlObjectTemplate* const templ = static_cast<world::PlayerControlObjectTemplate*>(
            const_cast<world::IObjectTemplate*>(L::objectTemplate(rv))
                ->queryImplementation(world::CID_PlayerControlObjectTemplate));    
        if (templ && templ->getVehicleCategory() == 0)                        
            return m_messageDistanceSqD >= chatDistanceSq(sv, rv);            
        if (!templ || (templ->getVehicleCategory() != 2 && templ->getVehicleCategory() != 3))
            return false;
        return m_messageDistanceSqC >= chatDistanceSq(sv, rv);                
    }

    case 9:
    case 10:
    case 16:
        return filterLocalTail(wrapper, sender, receiver);

    case 11:
    {
        if (sender == receiver || !sender)
            return false;
        world::IObject* const sv = sender->getVehicle();
        world::IObject* const rv = receiver->getVehicle();
        if (!sv || !rv)
            return false;
        return world::getRootParent(sv) == world::getRootParent(rv);
    }

    case 12:
        return true;

    case 13:
        return wrapper.getFlags() == receiver->getTeam();                     

    case 14:
    {
        const bool senderDown   = chatSenderIsDownNoRevive(sender);
        const bool receiverDown = chatReceiverIsDown(receiver);
        if (sender == receiver || (senderDown && receiverDown != senderDown))
            return false;
        return wrapper.getFlags() == receiver->getId();                       
    }

    default:
        return false;
    }
}

 
bool GameServer::filterTeamTail(IEventWrapper& wrapper, world::IPlayer* sender, world::IPlayer* receiver)
/* RECON: unverified */ {
    if (!sender || sender == receiver)
        return false;
    world::IObject* const sv = sender->getVehicle();                          
    world::IObject* const rv = receiver->getVehicle();
    if (!sv || !rv)
        return false;
    const float distanceSq = chatDistanceSq(sv, rv);
    if (wrapper.getChannel() == 17 && m_messageDistanceSqB >= distanceSq)    
        return true;
    if (sender->getTeam() != receiver->getTeam())                             
        return false;
    if ((wrapper.getFlags() & 1) == 0)                                        
        return true;
    if (playerControlsLaserGuidedWeapon(receiver))                            
    {
        sendGameEventIfPlaying(receiver->getId(),                             
            new PostRemoteEvent(ECHud, 66, 58, 0, 0, 0.0f));
        return true;
    }
    return false;
}

 
bool GameServer::filterLocalTail(IEventWrapper& wrapper, world::IPlayer* sender, world::IPlayer* receiver)
/* RECON: unverified */ {
    if (!sender || sender == receiver)
        return false;
    world::IObject* const sv = sender->getVehicle();
    world::IObject* const rv = receiver->getVehicle();
    if (!sv || !rv)
        return false;
    const Vec3& sp = sv->getAbsolutePosition();                               
    const Vec3& rp = rv->getAbsolutePosition();
    bool sameTeam = true;
    if (wrapper.getChannel() == 10)
        sameTeam = sender->getTeam() == receiver->getTeam();
    const float limit = (wrapper.getChannel() == 6 || wrapper.getChannel() == 15 || wrapper.getChannel() == 16)
        ? m_messageDistanceSqB : m_messageDistanceSqA;                        
    const float dz = rp.z - sp.z;
    const float dx = rp.x - sp.x;
    const float dy = rp.y - sp.y;
    const float distanceSq = dz * dz + dy * dy + dx * dx;
    if (wrapper.getChannel() == 10 && !sameTeam && m_messageDistanceSqB >= distanceSq)
        return true;                                                          
    if (limit >= distanceSq)
        return sameTeam;
    return false;
}

namespace {
inline int getConnectionId(const ClientConnection* c) /* RECON: unverified */ { return c->m_connectionId; }  // [CHOSEN, not recovered] inline accessor proven, name and place guessed
inline io::BitStream* getBitStream(const ClientConnection* c) /* RECON: unverified */ { return c->m_bitStream; }  // [CHOSEN, not recovered] inline accessor proven, name and place guessed
inline GhostManager* getGhostManager(const ClientConnection* c) /* RECON: unverified */ { return c->m_ghostManager; }  // [CHOSEN, not recovered] inline accessor proven, name and place guessed
}

void GameServer::processGameStateAndSendPackets(float dt)  // [CHOSEN, not recovered] function moved here only for register state
{
    (void)dt;

    if (!m_netServer)
        return;

    ServerConnection* conn = 0;
    std::map<unsigned char, IClientConnection*>::const_iterator it = 0;
    float viewDistance = static_cast<float>(settings->intGet(std::string("GSViewDistance"), 500));
    if (viewDistance < 500.0) // [CHOSEN, not recovered] comparison with a double constant chosen
        viewDistance = 500.0f;

    std::vector<ServerConnection*> ordered;
    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        conn = asServerConnection(it->second);
        ordered.push_back(conn);
    }

    std::sort(ordered.begin(), ordered.end(), ScopeTimeSort());

    int ghostBudget = 20;

    for (std::vector<ServerConnection*>::iterator sorted = ordered.begin(); sorted != ordered.end(); ++sorted)
    {
        conn = *sorted;

        if (conn->getIsRecordingConnection() || conn->m_timer1C <= 0.0f)
        {
            conn->m_timer1C += 1.0f / static_cast<float>(conn->m_dword14);

            if (conn->m_connectionState == 4 && conn->m_bReset)
            {
                conn->updatePlayerControlObject(m_frameCount);

                if (conn->getIsRecordingConnection() || (ghostBudget > 0 && conn->m_timer20 <= 0.0f))
                {
                    --ghostBudget;
                    conn->updateGhostManager(viewDistance);
                    conn->m_timer20 = 0.1f;
                }
                else
                {
                    conn->m_timer20 -= 0.1f;
                }

                getGhostManager(conn)->update(WorldPref::getTickCount());  // [CHOSEN, not recovered] shared by both branches, listing ambiguous
            }

            // 'it' is the end of the map here: the original reads the key through it, not through conn
            if (!conn->transmitMsgs())
                m_disconnectTypes[it->first] = DisconnectType(it->first, 28, "");

            if (!conn->getIsRecordingConnection())
            {
                unsigned int bytes = getBitStream(conn)->m_highWaterBits >> 3;
                if (getBitStream(conn)->m_highWaterBits & 7)
                    ++bytes;
                if (bytes)
                {
                    switch (m_netServer->bufferPacket(getConnectionId(conn), getBitStream(conn), 0)) // [CHOSEN, not recovered] switch form chosen, not proven by listing
                    {
                    case 0:
                        conn->m_sentData = false;
                        break;
                    case 15:
                        conn->m_sentData = true;
                        break;
                    default:
                        m_disconnectTypes[getConnectionId(conn)] =
                            DisconnectType(getConnectionId(conn), 28, "");
                        break;
                    }

                    if (m_sampleStreamManagerReadStats)
                        m_networkableStats->sampleStreamManagerWriteStats(conn, true);

                    m_netServer->send(getConnectionId(conn));
                }
            }
            else
            {
                unsigned int bytes = getBitStream(conn)->m_highWaterBits >> 3;
                if (getBitStream(conn)->m_highWaterBits & 7)
                    ++bytes;
                if (bytes)
                {
                    const int tick = (conn->m_connectionState == 4) ? WorldPref::getTickCount() : -1;
                    if (m_demoRecorder)
                        m_demoRecorder->writeData(tick, getBitStream(conn));
                    bool delivered = true;
                    conn->handlePacketStatusNotification(delivered);
                }
            }
        }
    }

    if (m_sampleStreamManagerReadStats)
        m_networkableStats->sampleNetworkableWriteStats();
}

static int stub_159(int*) /* RECON: stub 33:55770 */ { int a[40]; a[0] = 0; stub_159(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_159(a); } return x+y+z; }  
bool GameServer::say(const std::string& text)
{
    return say(text, m_currentChannel, m_currentType, 0, m_currentFlags);
}

 
bool GameServer::sayAll(const std::string& text)
{
    return say(text, static_cast<TargetChannel>(12), static_cast<ChannelMessageType>(1),
               0, m_currentFlags);
}

 
bool GameServer::sayTeam(int team, const std::string& text)
{
    setCurrentFlags(team);
    return say(text, static_cast<TargetChannel>(13), static_cast<ChannelMessageType>(1),
               0, m_currentFlags);
}

 
std::string GameServer::getServerAddress() const  // [CHOSEN, not recovered] function moved here for register allocation
{
    if (!m_netServer)
        return std::string("");
    return m_netServer->getServerAddress();
}

std::string GameServer::getName() const  // [CHOSEN, not recovered] function moved here for register allocation
{
    if (!m_netServer)
        return std::string("");
    return m_netServer->getName();
}

bool GameServer::say(const std::string& text, TargetChannel channel, ChannelMessageType type,
                     unsigned int targetId, unsigned int flags)
/* RECON: different 33:23770 */ {
    int senderId = -1;
    if (world::playerManager->getLocalHumanPlayer())
        senderId = world::playerManager->getLocalHumanPlayer()->getId();

    const unsigned int length = static_cast<unsigned int>(text.size());
    unsigned char* const message = new unsigned char[length + 1];
    for (unsigned int i = 0; i < length; ++i)
        message[i] = text.c_str()[i];
    message[length] = 0;

    eventManager->postEvent(ECNetwork,
        new StringReceivedEvent(senderId, targetId, flags, channel, type, length, message), 0.0f);
    return true;
}

 
 
bool GameServer::isClientReady(int connectionId)
{
    IClientConnection* const connection = getClient(connectionId);
    if (!connection)
        return false;
    return static_cast<ClientConnection*>(connection)->m_connectionState > 3;
}

 
 
bool GameServer::getConnectionStatus(int connectionId, io::ConnectionStatus& out)
{
    return m_netServer ? m_netServer->getConnectionStatus(connectionId, out) : false;
}

 
void GameServer::toggleFreeCamera(world::IPlayer* player)
{
    static_cast<ServerGameLogic*>(gameLogic)->do_toggleFreeCamera(player);
}

 
void GameServer::debugShowActiveGhosts(int connectionId)
/* RECON: different 33:30441 */ {
    if (connectionId == -1)
    {
        for (std::map<unsigned char, IClientConnection*>::iterator it = m_connections.begin();
             it != m_connections.end(); ++it)
        {
             
        }
    }
    else
    {
        std::map<unsigned char, IClientConnection*>::iterator it =
            m_connections.find(static_cast<unsigned char>(connectionId));
        if (it != m_connections.end() && it->second)
            it->second->debugShowActiveGhosts();
    }
}

 
void GameServer::debugShowStreamManagerSizes()
/* RECON: different 33:31889 */ {
    std::map<unsigned char, IClientConnection*>::iterator it(0);
    char buffer[336];  // [CHOSEN, not recovered] unused buffer for stack size

    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        if (it->second)
            static_cast<ClientConnection*>(it->second)->outputStreamManagerStats();
    }
}


void GameServer::debugShowGhostPriorities(int  )
{
}

 
int GameServer::getTotalActiveGhosts()
{
    std::map<unsigned char, IClientConnection*>::iterator it(0);
    int total = 0;

    for (it = m_connections.begin(); it != m_connections.end(); ++it)
    {
        IClientConnection* const connection = it->second;
        if (connection)
            total += connection->debugGetNumActiveGhosts();
    }
    return total;
}

 
 
bool GameServer::getPlayerConnectionIpAndPort(world::IPlayer* player, std::string& out)
{
    char buffer[336];  // [CHOSEN, not recovered] unused buffer for stack size
    return player ? getConnectionIpAndPort(player->getId(), out) : false;
}

 
 
 
 
bool GameServer::getConnectionIpAndPort(int playerId, std::string& out)
/* RECON: different 33:25162 */ {
    IClientConnection* const connection = getClient(playerId);
    if (connection)
        return m_netServer->getConnectionIp(static_cast<ClientConnection*>(connection)->m_connectionId, out);
    return false;
}

 
 

 
 
 
void GameServer::sendUDPPacket(const char* address, unsigned short port, void* data, int size)
{
    if (m_netServer)
        m_netServer->sendRawPacket(address, port, static_cast<const char*>(data), size);
}

 
bool GameServer::addPersistenceConnection(HTTPRequest* request)
/* RECON: different 33:52839 */ {
    if (m_httpRequests.size() < 256)
    {
        m_httpRequests.insert(request);
        return true;
    }
    Debug(DebugTypeError, "Game/GameServer/GameServer.cpp", 5533, "")
        << "jlo: Too many http connections (only " << 256 << " allowed).";
    return false;
}

 
void* GameServer::getStatsManager()
{
    return m_statsManager;
}

 
 
bool GameServer::getIsInternetServer() const
{
    return m_isInternetServer;
}

namespace {
 
 
HTTPRequest* persistenceHttpView(IBase* object)
/* RECON: unverified */ {
    return dynamic_cast<HTTPRequest*>(object);
}
}

 
 
bool GameServer::removePersistenceConnection(HTTPRequest* request)
/* RECON: different 33:18265 */ {
    if (persistenceHttpView(m_currentPersistenceObject) == request)
        m_currentPersistenceObject = 0;
    if (m_httpRequests.find(request) == m_httpRequests.end())
        return false;
    m_httpRequestsToRemove.push_back(request);
    return true;
}

 
 
bool GameServer::changePlayerName(int playerId, const std::string& name)  // [CHOSEN, not recovered] existing parameter names, moved for register allocation
{
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);  // [CHOSEN, not recovered] local name, const and slot identification
    if (!player)  // [CHOSEN, not recovered] separate null guard spelling
        return false;  // [CHOSEN, not recovered] separate early return form
    if (name == player->getName())  // [CHOSEN, not recovered] equality guard using existing accessor
        return false;  // [CHOSEN, not recovered] separate early return form

    const std::string baseName(name, 0, kMaxPlayerNameLength);  // [CHOSEN, not recovered] local name, const and existing limit symbol
    const std::string oldName(player->getName());  // [CHOSEN, not recovered] local name, const and accessor spelling
    player->setName(baseName);  // [CHOSEN, not recovered] setter identified by virtual slot
    int suffix = 0;  // [CHOSEN, not recovered] counter name and signedness
    while (player->getName() == oldName)  // [CHOSEN, not recovered] top test expressed as while
    {
        player->setName(baseName + formatString("_%d", suffix));  // [CHOSEN, not recovered] inline concatenation with existing local names
        ++suffix;  // [CHOSEN, not recovered] prefix increment spelling retained
    }
    sendGameEventToAllConnected(new ChangePlayerNameEvent(player));  // [CHOSEN, not recovered] inline allocation and broadcast slot identification
    return true;  // [CHOSEN, not recovered] direct success return form
}

IPlayerUnlockInfo* GameServer::getPlayerUnlockInfo()
{
    if (!m_playerUnlockInfo)
    {
        m_playerUnlockInfo = static_cast<IPlayerUnlockInfo*>(classManager->createInstance(
            std::string("dice.hfe.PlayerUnlockInfo"), IID_IPlayerUnlockInfo, 0));
        char errorMessage[288];
        m_playerUnlockInfo->init();
    }
    return m_playerUnlockInfo;
}

 
void GameServer::setCurrentPersistenceObject(IBase* object)
{
    m_currentPersistenceObject = object;
}

 
IBase* GameServer::getCurrentPersistenceObject()
{
    return m_currentPersistenceObject;
}

 
bool GameServer::useContentChecking()
{
    return m_useContentChecking;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:700 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:15675 dice::hfe::python::buildArgs */
/* RECON: missing 33:21665 dice::hfe::python::buildArgs */
/* RECON: missing 33:31577 dice::hfe::python::buildArgs */
/* RECON: missing 33:34237 dice::hfe::python::buildArgs */
/* RECON: missing 33:40524 dice::hfe::python::buildArgs */
/* RECON: missing 33:43931 std::_List_base::__clear */
/* RECON: missing 33:47016 dice::hfe::python::buildArgs */
