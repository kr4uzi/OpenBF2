/* RECON: partial 33:777 */ #line 1 "Game/GameLogic/GameLogic.cpp"
 
 
 

#include "GameLogic.h"
#include "../../Platform/X87Compat.h"
#include "../Main/Game.h"         
#if !DEDICATED
#include "../VoipClient/BF2VoipClient.h"    
#include "../AudioSettings.h"               
#include "../Main/BF2ClientSeams.h"         
#include "../Main/BF2.h"                    
#include "../../Menu/IMenuLogic.h"
#include "../../Sound/BfSound/MusicPlayer.h"
#endif
#include "GameLogicCollision.h"                         
#include "GameLogicExplosion.h"                         
#include "../Objects/ObjectLayoutAccess.h"            
#include "../Objects/GameLogicComp/IArmorGLComp.h"     
#include "../Objects/GameLogicComp/ArmorGLCompTemplate.h"    
#include "../Objects/IWeaponObject.h"                  
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../../Physics/MaterialManager.h"              
#include "../../Physics/Material.h"                     
#include "../../Scene/Object/ObjectPredicator.h"        
#include "../Objects/IObjectTemplate.h"                
#include "../Objects/IPlayerControlObjectTemplate.h"   
#include "../Objects/IObject.h"                        
#include "../Objects/IPlayer.h"
#include "../../Core/Debug.h"                          
#include <map>
#include <vector>
#include <cstdio>                 
#include <cstdlib>                
#include "CombatAreaManager.h"    
#include "../Objects/Game/AmbientEffectAreaManager.h"
#include "../Objects/Game/TriggerManager.h"
#include "../Objects/Game/TriggerableManager.h"
#include "../Objects/Game/SupplyDropManager.h"    
#include "../Objects/Game/ArtilleryHandler.h"     
#include "../Objects/Game/UAVVehicleManager.h"    
#include "../Objects/Game/DropVehicle.h"          
#include "../Common/ClientVoteManager.h"    
#include "../../AI/AIInterface/AIInstance.h"    
#include "../../IO/Input/PlayerInput.h"    
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../Objects/IObject.h"                        
#include "../Objects/ISoldier.h"
#include "../Objects/Game/Soldier.h"        
#include "../Objects/IWeaponObject.h"
#include "../Objects/IItemObject.h"
#include "../Objects/ObjectTemplate.h"                 
#include "../Objects/GenericFireArmTemplate.h"         
#include <algorithm>                                   
#include <list>                                        
#include <set>                                         
#include <vector>
#include "../Objects/RemoteControlledObjectTemplate.h"      
#include "../Objects/Game/RemoteControlledObject.h"

#include "../../IO/Console/Console.h"           
#include "../GameServer/ServerSettings.h"   
#include "../../IO/File/FileManager.h"          
#include "VoiceMessages.h"
#include "../Objects/Game/TargetObject.h"    
#include "../../Sound/BfSound.h"                
#include "../../Sound/NullSound.h"               
#include "../../Core/Debug.h"
#include "../../Core/SettingsRepostitory.h"     
#include "../../Core/EventManager.h"            
#include "../../Core/StringUtil.h"              
#include "../../Core/LoadStat.h"                
#include "../SingletonServer.h"                 
#include "../../IO/Network/NetworkManager.h"    
#include "../../IO/Network/NetworkableInfo.h"   
#include "../../Physics/MaterialManager.h"      
#include "SpawnSystem/SpawnManager.h"           
#include "../../Core/System.h"                  
#include "../../Scene/Object/ObjectManager.h"   
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"   
#include "../../Physics/HeightmapCluster.h"     
#include "SquadManager/ISquadManager.h"           
#include "../IGame.h"                           
#include "../Objects/ObjectTemplate.h"          
#include "../Main/BF2Engine.h"                  
#include "../GameServer/VoipServerConnection.h"
#include "../Objects/Game/ControlPoint.h"       
#include "../Objects/ObjectLayoutAccess.h"      
#include "../Objects/IStrategicObjectComp.h"
#include "../Objects/StrategicObjectComp.h"
#include "../GameEvents/PythonCommandEvent.h"
#include "../Objects/ObjectSpawnerTemplate.h"   
#include "../Objects/DestroyableObjectTemplate.h"    
#include "../Objects/TemplateLeaves.h"          
#include "../../Physics/IPhysicsNode.h"         
#include "../../Core/Ids.h"                     
 
#include "../../Scene/Object/PlayerManager.h"   
#include "../Objects/IPlayer.h"                 
#include "../Objects/Game/ObjectSpawner.h"      
#include "../Objects/Game/SupplyDepot.h"        
#include "../Objects/ICameraObject.h"           
#include "../Objects/Base/FreeCamera.h"         
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../GameServer/ServerVoteManager.h"    
#include "../../Math/Vec3.h"
#include "../../Math/Mat4.h"                    
#include "../../Core/ClassManager.h"            
#include "../../Geom/DecalSystem/IDecalManager.h"       
#include "../../Geom/DecalSystem/DecalObjectAccess.h"   
#if !DEDICATED
#include "../../Menu/ISwiffHost.h"              
#include "../../Menu/BF2HudManager.h"           
#include "../../Menu/Bf2MenuMapNode.h"
#endif
#include <cfloat>                               
 
#include "../Common/GameEvent.h"                
#include "../Objects/GameLogicComp/IArmorGLComp.h"    
#include "Player.h"                             
#include <cmath>

#include <list>
#include <map>
#include <string>
#include <sstream>
#include <vector>

namespace dice {
namespace hfe {

extern SettingsRepostitory* settings;           
extern ClassManager*        classManager;       
extern IGame*               game;               
extern BF2Engine*           bf2Engine;          
extern const unsigned int   IID_IGameServer;
namespace world { extern IBase* heightmapCluster; }    
extern IBase* spawnManager;                            
namespace io { extern IBase* networkableInfoManager; }
namespace world {
extern IBase* materialManager;
}
#if !DEDICATED
extern hud::BF2HudManager* hudManager;          
#endif

 
 
 
bool GameLogic::init()
{
    world::objectTemplateManager->setEngineIsInitialized();
    return true;
}

 
 
extern IBase*               squadManager;       

 
 
 
bool GameLogic::unload()
/* RECON: different 33:25210 */ {
    m_isLevelLoadedXP = false;
    destroyAllControlPoints();
    reset();
    world::objectManager->deleteAllRegisteredObjects();
    world::objectTemplateManager->deleteAll(true);

    m_controlPointGroups.clear();
    m_controlPointMap.clear();
    m_flagMap.clear();
    m_objectSpawnerMap.clear();
    m_supplyDepotMap.clear();
    m_projectileMap.clear();
    m_targetObjectMap.clear();
    m_remoteControlledObjectMap.clear();
    m_strategicObjectMap.clear();

    static_cast<world::MaterialManager*>(world::materialManager)->removeAll();
    static_cast<world::IHeightmapCluster*>(world::heightmapCluster)->reset();
     
     
    if (!isDedicated())
        g_bfSound->engine()->removeAllTriggers();
    eventManager->postEvent(ECCore, 13, 0, 0.0f);
    reinterpret_cast<io::INetworkableInfoManager*>(io::networkableInfoManager)->deleteAllInfos();
    io::fileManager->unmountArchive(std::string("*levels"));

    if (ai::g_aiInstance)
        bf2Engine->shutdownAI();

    static_cast<SpawnManager*>(spawnManager)->removeAll();
    if (CombatAreaManager::getInstance())
        CombatAreaManager::getInstance()->reset();
    if (world::ambientEffectAreaManager)
        world::ambientEffectAreaManager->removeAll();
    if (world::TriggerManager::m_instance)
        world::TriggerManager::m_instance->removeAll();
    if (world::artilleryManager)
        world::artilleryManager->removeAll();
    if (world::uavVehicleManager)
        world::uavVehicleManager->removeAll();

    m_targetObjectIdCounter = 0;
    m_kitTemplates.clear();
    m_kits.clear();
    m_isLevelLoaded = false;
    io::networkManager->m_networkedTemplates.clear();
    return true;
}

void GameLogic::destroyAllControlPoints()
/* RECON: different 33:46634 */ {
    std::map<unsigned int, world::IObject*> points(m_controlPointMap);
    for (std::map<unsigned int, world::IObject*>::iterator it = points.begin(),
         end = points.end(); it != end; ++it)
    {
        game->destroyObject(it->second);
    }
}

 
 
 
bool GameLogic::loadAllConFiles(const std::string& path)
/* RECON: different 33:19911 */ {
    const std::string common    = "\\common\\";
    const std::string sortFirst = "\\aaaaaaaaaaaaaaa\\";

    if (m_byte1B0)
        return false;

    std::list<io::FileInfo> files;
    io::fileManager->findFiles(path, true, files);                             

    bool botsGame = false;
    if (ai::g_aiInstance)
        botsGame = ai::aiInstance()->isBotsGame();

    std::map<std::string, int, NoCaseStringCompare> sorted;
    for (std::list<io::FileInfo>::iterator it = files.begin(); it != files.end(); ++it)
    {
        if (it->size == 0)                      
            continue;

        std::string lower = getLowerCase(it->name);
        if (it->name.find(".con") != std::string::npos
            || (botsGame && it->name.find(".ai") != std::string::npos))
        {
            const std::string::size_type p = lower.find(common);
            if (p != std::string::npos)
                lower = lower.substr(0, p) + sortFirst + lower.substr(p + common.size());

            sorted.insert(std::make_pair(path + lower, 0));

            if (m_byte1B0)
                return false;
        }
    }

     
    NextLoadPart payload = { 2 * static_cast<int>(sorted.size()), 1.0f, "Objects" };
    eventManager->postEvent(static_cast<EventCategory>(5), 4, &payload, 0.0f);

    for (std::map<std::string, int, NoCaseStringCompare>::iterator it = sorted.begin();
         it != sorted.end(); ++it)
    {
        std::string file = it->first;
        const std::string::size_type p = file.find(sortFirst);
        if (p != std::string::npos)
            file = file.substr(0, p) + common + file.substr(p + sortFirst.size());

        std::string out;
        io::mainConsole->run(file, "", "", "", "", "", "", "", "", out);       

        if (m_byte1B0)
            return false;
    }
    return true;
}

 
 
 
void loadCallback()
/* RECON: different 33:27485 */ {
#if !DEDICATED
     
     
     
    if (bf2Engine && bf2Engine->getApplication())
    {
        g_system->sleep(0);
        bf2Engine->getApplication()->handleInGameWinMessages();
    }
     
     
     
     
#endif

    if (game != 0 && game->queryInterface(IID_IGameServer) != 0)
        game->update(0, -1.0f);                             

    if (bf2Engine)
        bf2Engine->updateStatusMonitor(true);

    float percent;
    if (loadStat->m_unknown0B)                              
    {
        percent = 100.0f;
    }
    else if (loadStat->m_unknown24 != 0)                    
    {
        if (loadStat->m_loadCounter >= loadStat->m_unknown24)
            loadStat->m_loadCounter = loadStat->m_unknown24;    
        const float frac = static_cast<float>(loadStat->m_loadCounter)
                         / static_cast<float>(loadStat->m_unknown24);
        percent = (loadStat->m_unknown38
                   + frac * (loadStat->m_unknown3C - loadStat->m_unknown38)) * 100.0f;
    }
    else
    {
        percent = 100.0f * loadStat->m_unknown38;
    }

     
     
    if (isDedicated())
    {
         
        static int prevPercent = -1;
        const int whole = static_cast<int>(percent);
        if (whole != prevPercent)
        {
            prevPercent = whole;
            Debug(DEBUGTYPE_1, "Game/GameLogic/GameLogic.cpp", 1541)
                << "Loaded " << whole << "%";               
        }
    }

#if !DEDICATED
     
     
    eventManager->postEvent(static_cast<EventCategory>(10), 4, &percent, 0.0f);
#endif
}

 
 
void GameLogic::beginLoadStats(const std::string& levelPath)
/* RECON: different 33:46659 */ {
    LoadStat* stat = loadStat;                              
    const float now = static_cast<float>(g_system->getExactTime());  
    stat->m_loadCounter = 0;                                
    stat->m_unknown1C = now;                                

#if !DEDICATED
     
     
     
     
    if (!isDedicated())
    {
        ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(
            classManager->getSingleton(std::string("SwiffHost")));
        host->setFlag7B8(true);                              

         
         
        if (menuLogic)
        {
            MusicPlayer* music = bf2Engine->getMusicPlayer();
            if (menuLogic->getClassId() == CID_MainMenuLogic && music)
                music->setState(1, 0);
            else if (menuLogic->getClassId() == CID_BetweenRoundsLogic && music)
                music->setState(3, 0);
            if (menuLogic)
                menuLogic->release();
            menuLogic = 0;
        }
    }
#endif

    eventManager->postEvent(static_cast<EventCategory>(2), 5,
                            const_cast<std::string*>(&levelPath), 0.0f);
    eventManager->postEvent(static_cast<EventCategory>(10), 3,
                            const_cast<std::string*>(&levelPath), 0.0f);

     
    if (isDedicated())
        stat->setSecondsBetweenCallbacks(static_cast<double>(1.0f / 30.0f));
    stat->registerLoadCallback(&loadCallback);
}

bool GameLogic::loadInitFile(const std::string& path)
/* RECON: different 33:40476 */ {
    std::string file = path;
    file.append("Init.con");

    if (!io::fileManager->fileExists(file))
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 1714)
            << "Level init.con file not found:" << file;
        return false;
    }

    io::mainConsole->run(file, "", "", "", "", "", "", "", "", io::Console::ignoredString_);

    const int worldSize =
        reinterpret_cast<world::IHeightmapCluster*>(world::heightmapCluster)
            ->getHeightmapSize();
    world::objectManager->initGrid(Vec2(-worldSize * 0.5f, -worldSize * 0.5f),
                                   Vec2(worldSize * 0.5f, worldSize * 0.5f),
                                   7, Vec3(0.0f, 200.0f, 2000.0f));
    settings->intSet(std::string("GLSWorldSizeX"), worldSize);
    settings->intSet(std::string("GLSWorldSizeZ"), worldSize);
    return true;
}

namespace {

 
 
 
bool runScript(const std::string& file)
/* RECON: unverified */ {
    const std::string none;
    std::string out;
    return io::mainConsole->run(file, none, none, none, none, none, none, none, none, out);
}

bool runScriptArg1(const std::string& file, const std::string& arg1)
/* RECON: unverified */ {
    const std::string none;
    std::string out;
    return io::mainConsole->run(file, arg1, none, none, none, none, none, none, none, out);
}

}  

 
 
bool GameLogic::load(const std::string& levelPath)
/* RECON: different 33:31299 */ {
     
    if (world::TriggerableManager::m_instance)
        world::TriggerableManager::m_instance->reset();
    ClearDropVehicles();                                    
    if (m_isLevelLoaded || m_byte1B0)
        return false;

     
     
    std::string levelName(levelPath);
    levelName.erase(0, levelName.size() <= 7 ? levelName.size() : 7);
    if (!levelName.empty())
        levelName.erase(levelName.size() - 1);

     
    io::fileManager->unmountArchive(std::string("*levels"));
    if (compareIgnoreCase(levelName, "Midnight_Sun") != 0
        && compareIgnoreCase(levelName, "OperationHarvest") != 0
        && compareIgnoreCase(levelName, "OperationRoadRage") != 0)
    {
         
         
        io::fileManager->unmountArchive(std::string("Booster_server.zip"));
        io::fileManager->unmountArchive(std::string("Booster_client.zip"));
    }
    else
    {
        io::fileManager->permitMountArchives(true);
        io::fileManager->mountArchive(std::string("Booster_server.zip"), std::string("Objects"), true);
         
         
        if (!isDedicated())
            io::fileManager->mountArchive(std::string("Booster_client.zip"), std::string("Objects"), true);
        io::fileManager->permitMountArchives(false);
    }

#if !DEDICATED
     
     
     
     
    if (!isDedicated())
    {
        ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(
            classManager->getSingleton(std::string("SwiffHost")));
        host->setIntF4C(999);                                

        IModInfo* modInfo = static_cast<IModInfo*>(host->getModInfo());
        if (!modInfo || !modInfo->getMap(levelName))
        {
            eventManager->postEvent(ECCore, 14, 0, 0.0f);
            host->setMessageId(21);                          
            return false;
        }
    }
#endif

     
     
    m_levelPath = levelPath.substr(0, levelPath.size() - 1);
    io::fileManager->permitMountArchives(true);
    io::fileManager->mountArchive(m_levelPath + "/server.zip", m_levelPath, true);
    {
        const std::string none;
        std::string out;
        io::mainConsole->runFullAccess(m_levelPath + "/ServerArchives.con",
                                       none, none, none, none, none, none, none, none, out);
    }
    if (!isDedicated())
    {
        io::fileManager->mountArchive(m_levelPath + "/client.zip", m_levelPath, true);
        const std::string none;
        std::string out;
        io::mainConsole->runFullAccess(m_levelPath + "/ClientArchives.con",
                                       none, none, none, none, none, none, none, none, out);
    }
    io::fileManager->permitMountArchives(false);

     
     
    const int maxPlayers = game->getCurrentMapMaxPlayers();            
    const std::string gameMode(game->getCurrentMapGameMode());         
    const std::string modeDir = std::string("GameModes/") + gameMode + "/";

    static const short sizes[] = { 16, 32, 64, 128, -1, -1 };   
                                                                
    std::vector<int> found;
    for (int i = 0; i <= 3; ++i)                                
    {
        std::ostringstream path;
        path << levelPath << modeDir << sizes[i] << "/GamePlayObjects.con";
        if (io::fileManager->fileExists(path.str()))
            found.push_back(sizes[i]);
    }
    int chosenSize = maxPlayers;                                
    if (found.empty())
    {
         
         
        Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 1147)
            << "Unable to find GamePlayObjects.con";
    }
    else if (maxPlayers >= found.back())                        
    {
        chosenSize = found.back();
    }
    else
    {
         
        for (unsigned i = 0; i < found.size(); ++i)
        {
            if (found[i] >= maxPlayers)
            {
                chosenSize = found[i];
                break;
            }
        }
    }
    game->setCurrentMapSize(chosenSize);                        
    settings->stringSet(std::string("GLGameLevelPath"), levelPath);

     
    beginLoadStats(levelPath);
    createSunTemplate();                                        
    eventManager->postEvent(static_cast<EventCategory>(10), 6,
                            const_cast<char*>("Loading Templates.."), 0.0f);
    runScript(std::string("Settings/ScoreManagerSetup.con"));

     
     
     
    if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())
    {
        runScript(std::string("AI/AIDefault.ai"));
        ai::aiInstance()->setFlag14(true);                      
        runScript(std::string("AI/AIBehaviours.ai"));
    }

     
    if (!loadAllConFiles(std::string("Objects/")))              
        return false;
    runScript(std::string("Common/Material/MaterialManagerSettings.con"));
    if (m_byte1B0)
        return false;

     
    if (!loadInitFile(levelPath))                               
        return false;
    loadVoiceMessages();                                        
    if (m_byte1B0)
        return false;
    const char* side = isServer() ? "host" : "client";          

     
    if (ai::g_aiInstance && ai::aiInstance()->isBotsGame())
    {
        runScript(std::string("AI/AIRadioMessages.ai"));
        if (chosenSize)
        {
            const std::string aiDir = formatString("GameModes/%s/%d", gameMode.c_str(), chosenSize);
            runScript(levelPath + aiDir + "/AI/StrategicAreas.ai");
             
             
            runScript(levelPath + std::string("AI/AI.ai"));
            const std::string strategies = levelPath + aiDir + "/AI/Strategies.ai";
            if (io::fileManager->fileExists(strategies))            
                runScript(strategies);
            runScript(std::string("AI/AIDefaultStrategies.ai"));
            runScript(std::string("AI/AIDefaultStrategiesAdd.ai"));
        }
        if (m_byte1B0)
            return false;
    }

     
     
    world::objectManager->destroyObjects();                     
    runScript(levelPath + "StaticObjects.con");
    if (m_byte1B0 || !convertDynamicObjects())
        return false;

    const std::string sizeDir = formatString("GameModes/%s/%d/", gameMode.c_str(), chosenSize);
    const bool gpoLoaded = runScriptArg1(levelPath + sizeDir + "GamePlayObjects.con",
                                         std::string(side));    
    if (!gpoLoaded)
    {
         
        Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 1272)
            << "Unable to load " << levelPath << sizeDir << "GamePlayeObjects.con";
    }
    if (m_byte1B0)
        return false;
    runScript(std::string("Common/Score/ScoreManagerSettings.con"));

     
    if (isServer())
        runScriptArg1(levelPath + "Triggerables.con", std::string(side));

     
    world::objectManager->destroyObjects();
    world::objectManager->getAllRegisteredObjects();            
    world::ObjectTemplate::setIsPreCaching(true);               
    m_isPrecaching = true;
    world::objectTemplateManager->preCacheObjects();            
    if (m_byte1B0 || !preCacheSpawnedTemplates()                
                  || !setCreatedOnLoadFlag()                    
                  || !loadUpdateComponents())                   
        return false;
    clearConsole();                                             
    world::objectManager->destroyObjects();
    world::objectManager->getAllRegisteredObjects();
    m_isPrecaching = false;
    world::ObjectTemplate::setIsPreCaching(false);

     
    if (isServer())
        VoipServerConnection::GetInstance()->ResetPlayerRouting();
    if (m_byte1B0)
        return false;

     
     
    const std::list<world::IPlayer*>& players =
        world::playerManager->getPlayersSortedByScore();         
    for (std::list<world::IPlayer*>::const_iterator it = players.begin();
         it != players.end(); ++it)
    {
        (*it)->allocateFreeCamera();                             
    }

    if (world::TriggerManager::m_instance)
        world::TriggerManager::m_instance->setupTriggerLinks();
    if (world::artilleryManager)
        world::artilleryManager->init();
    if (world::uavVehicleManager)
        world::uavVehicleManager->init();

    m_isLevelLoaded   = true;                                   
    m_isLevelLoadedXP = true;                                   
    return true;
}

 
 
bool getIsDynamicObject(world::IObject* object, const world::IObjectTemplate* objectTemplate)
/* RECON: different 33:38318 */ {
    if (objectTemplate->getClassID() == world::CID_DestroyableObjectTemplate
        || objectTemplate->getClassID() == world::CID_DestroyableWindowsBundleTemplate)
        return true;

    world::IPhysicsNode* physicsNode = static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(object));
    return physicsNode && physicsNode->getIsMobile();
}

 
 
 
bool GameLogic::convertDynamicObjects()
/* RECON: different 33:56090 */ {
    const std::map<unsigned int, world::IObject*>& all =
        world::objectManager->getAllRegisteredObjects();                
    SpawnerTemplateMap spawners;                                        

    int destroyableLimit = 100;
    settings->intGet("GSDestroyableObjectsLimit", destroyableLimit);    
    int windowsLimit = 50;                                              
    settings->intGet("GSDestroyableWindowsBundlesLimit", windowsLimit);
    int dynamicLimit = 50;
    settings->intGet("GSDynamicObjectsLimit", dynamicLimit);

    for (std::map<unsigned int, world::IObject*>::const_iterator it = all.begin();
         it != all.end(); ++it)
    {
        if (m_byte1B0)                                                  
            return false;
        convertOneDynamicObject(it->second, spawners);
    }

    world::objectManager->destroyObjects();                             
    return true;
}

 
 
void GameLogic::convertOneDynamicObject(world::IObject* object, SpawnerTemplateMap& spawners)
/* RECON: unverified */ {
    if (object->isObjectDestroyed())                                    
        return;
    const world::IObjectTemplate* objectTemplate =
        world::object_detail::LayoutAccess::objectTemplate(object);     

    const bool isRoot = (world::object_detail::LayoutAccess::flags(object) & 0x01000000u) != 0;
    if (isRoot && getIsDynamicObject(object, objectTemplate))
    {
        world::ObjectSpawnerTemplate* spawner = 0;
        const int templateId = static_cast<int>(objectTemplate->getId());    
        SpawnerTemplateMap::iterator found = spawners.find(templateId);
        if (found == spawners.end())
        {
            std::string name(objectTemplate->getName());                
            name.append("_dynamic_objectSpawner");
            spawner = static_cast<world::ObjectSpawnerTemplate*>(
                world::objectTemplateManager->createTemplate(world::CID_ObjectSpawnerTemplate, name));    
            if (spawner)
            {
                spawner->setObjectTemplate(std::string(objectTemplate->getName()));    
                spawner->setDistance(15.0f);                            
                spawner->setMaxSpawnDelay(0.0f);                        
                spawner->setMinSpawnDelay(0.0f);                        
                spawner->setMaxNrOfObjectSpawned(1);                    
                spawner->setNrOfObjectToSpawn(1);                       
                if (objectTemplate->getClassID() == world::CID_DestroyableObjectTemplate)
                {
                    const world::DestroyableObjectTemplate* t =
                        static_cast<const world::DestroyableObjectTemplate*>(objectTemplate);
                    spawner->m_byte1C2 = false;
                    spawner->setSpawnDelay(t->respawnDelay);            
                    spawner->setNrOfObjectToSpawn(t->nrOfRespawns);     
                }
                if (objectTemplate->getClassID() == world::CID_DynamicBundleTemplate)
                {
                    const world::DynamicBundleTemplate* t =
                        static_cast<const world::DynamicBundleTemplate*>(objectTemplate);
                     
                    spawner->m_byte1C2 = std::fabs(t->respawnDelay + 1.0f) <= FLT_EPSILON;
                    spawner->setSpawnDelay(t->respawnDelay);            
                }
                if (objectTemplate->getClassID() == world::CID_DestroyableWindowsBundleTemplate)
                {
                    const world::DestroyableWindowsBundleTemplate* t =
                        static_cast<const world::DestroyableWindowsBundleTemplate*>(objectTemplate);
                    spawner->m_byte1C2 = false;
                    spawner->setSpawnDelay(t->respawnDelay);            
                }
                spawners.insert(std::make_pair(static_cast<int>(objectTemplate->getId()), spawner));
            }
        }
        else
        {
            spawner = found->second;
        }

        if (isServer())                                                 
        {
             
            world::IObject* spawnerObject = spawner->createObject();    
            if (spawnerObject)
            {
                spawnerObject->setAbsoluteTransformation(object->getAbsoluteTransformation());    
                spawnerObject->init();                                  
            }
        }
        object->destroy(true);                                          
    }
    else if (object->getNetworkable()                                   
             && objectTemplate->getClassID() != world::CID_FreeCameraTemplate)
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 1410)
            << "Networkable objects can't be created at this stage, possible staticObjects.con holds vehicles. Template:"
            << objectTemplate->getName();
    }
}

 
 
void GameLogic::addControlPoint(world::IObject* cp, int group)
/* RECON: different 33:51882 */ {
    const unsigned int id =
        static_cast<world::ControlPoint*>(cp)->world::ControlPoint::getControlerId();

    m_controlPointMap.insert(std::make_pair(id, cp));
    m_controlPointGroups[group].insert(static_cast<int>(id));
}

 
 
 
std::map<unsigned int, world::IObject*>* GameLogic::getControlPointMap() const
{
    return const_cast<std::map<unsigned int, world::IObject*>*>(&m_controlPointMap);
}

 
static int stub_15(int*) /* RECON: stub 33:60649 */ { int a[40]; a[0] = 0; a[1] = 0; stub_15(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_15(a); } return x+y+z; }  
world::IObject* GameLogic::getControlPoint(unsigned int id)
{
    std::map<unsigned int, world::IObject*>::iterator it = m_controlPointMap.find(id);
    return it == m_controlPointMap.end() ? 0 : it->second;
}

 
 
 
 
bool GameLogic::getControlPointsInGroup(std::vector<world::IObject*>& out, int group)
{
    for (std::set<int>::iterator it = m_controlPointGroups[group].begin();
         it != m_controlPointGroups[group].end(); it++)
    {
        if (getControlPoint(static_cast<unsigned int>(*it)))
        {
            out.push_back(getControlPoint(static_cast<unsigned int>(*it)));
        }
        else
        {
            Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 2205)
                << "Control point not found even though its in group " << group;
            return false;
        }
    }
    return true;
}

 
 
 
int GameLogic::getNumberOfControlPointGroups()
{
    return static_cast<int>(m_controlPointGroups.size());
}

 
 
void GameLogic::removeControlPoint(world::IObject* cp)
{
    typedef world::object_detail::LayoutAccess L;

    std::map<unsigned int, world::IObject*>::iterator it = m_controlPointMap.find(
        static_cast<world::ControlPoint*>(cp)->world::ControlPoint::getControlerId());
    std::map<unsigned int, world::IObject*>::iterator end = m_controlPointMap.end();
    if (it == end)
        return;
    m_controlPointMap.erase(it);

     
     
    const world::ControlPointTemplate* t =
        static_cast<const world::ControlPointTemplate*>(L::objectTemplate(cp));
    const int group = const_cast<world::ControlPointTemplate*>(t)->getGroupId();
    m_controlPointGroups[group].erase(static_cast<int>(
        static_cast<world::ControlPoint*>(cp)->world::ControlPoint::getControlerId()));
}

 
static int stub_19(int*) /* RECON: stub 33:26633 */ { int a[40]; stub_19(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_19(a); } return x+y+z; }  
void GameLogic::addFlag(world::IObject* flag)
{
    m_flagMap.insert(std::make_pair(flag->getObjectId(), flag));
}

void* GameLogic::getFlagMap() const
{
    return const_cast<std::map<unsigned int, world::IObject*>*>(&m_flagMap);
}

void GameLogic::removeFlag(world::IObject* flag)
{
    const __typeof__(m_flagMap.find(flag->getObjectId())) it = m_flagMap.find(flag->getObjectId());
    if (it != m_flagMap.end())
        m_flagMap.erase(it);
}
static int stub_22(int*) /* RECON: stub 33:16078 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }
void GameLogic::addPco(world::IObject* pco)
{
    m_playerControlObjectMap.insert(std::make_pair(pco->getObjectId(), pco));
}

 
std::map<unsigned int, world::IObject*>* GameLogic::getPcoMap() const
{
    return reinterpret_cast<std::map<unsigned int, world::IObject*>*>(
        reinterpret_cast<char*>(const_cast<GameLogic*>(this)) + 0x90);
}

void GameLogic::removePco(world::IObject* pco)
{
    std::map<unsigned int, world::IObject*>::iterator it =
        m_playerControlObjectMap.find(pco->getObjectId());
    if (it != m_playerControlObjectMap.end())
        m_playerControlObjectMap.erase(it);
}

 
std::map<std::string, world::StrategicObjectHolder*>*
GameLogic::getStrategicObjectMap()
{
    return reinterpret_cast<std::map<std::string, world::StrategicObjectHolder*>*>(reinterpret_cast<char*>(this) + 0xc0);
}

 
 
 
void GameLogic::addStrategicObject(world::IObject* object)
/* RECON: different 33:64750 */ {
    if (m_isPrecaching)
        return;
    __typeof__(static_cast<world::IStrategicObjectComp*>(
        world::object_detail::LayoutAccess::strategicObjectComponent(object))) component = static_cast<world::IStrategicObjectComp*>(
        world::object_detail::LayoutAccess::strategicObjectComponent(object));
    if (!component)
        return;

    const std::string& name = component->getStrategicObjectName();
    for (unsigned int index = 0; ; ++index)
    {
        const std::string key = name + static_cast<char>(index + '0');
        const __typeof__(m_strategicObjectMap.find(key)) it = m_strategicObjectMap.find(key);
        if (it == m_strategicObjectMap.end())
        {
            __typeof__(new world::StrategicObjectHolder) holder = new world::StrategicObjectHolder;
            holder->addObject(object);
            holder->m_index = static_cast<int>(index);
            m_strategicObjectMap.insert(std::make_pair(key, holder));
            component->setIndex(static_cast<int>(index));
            static_cast<world::StrategicObjectComp*>(component)->m_holder = holder;
            if (component->has3dMapIcon())
                SingletonServer::m_iNametagManager->addTouchItem(object);
            return;
        }
        if (!component->isOnePiece())
        {
            world::IObject* first = it->second->getObjectByIndex(0);
            if (first)
            {
                const float radius = object->getPhysicBoundingRadius();
                const float firstRadius = first->getPhysicBoundingRadius();
                 
                 
#if defined(_WIN32)
                const Vec3& firstPosition = first->getAbsolutePosition();
                const Vec3& position = object->getAbsolutePosition();
#else
                const Vec3& position = object->getAbsolutePosition();
                const Vec3& firstPosition = first->getAbsolutePosition();
#endif
                const float x = position.x - firstPosition.x;
                const float y = position.y - firstPosition.y;
                const float z = position.z - firstPosition.z;
#if defined(_WIN32)
                const float distance = std::sqrt(z*z + x*x + y*y);
#else
                const float distance = std::sqrt(x*x + y*y + z*z);
#endif
                if (!((radius + firstRadius) * 2.0f > distance))
                    continue;
            }
            it->second->addObject(object);
            component->setIndex(static_cast<int>(index));
            static_cast<world::StrategicObjectComp*>(component)->m_holder = it->second;
            if (component->has3dMapIcon())
                SingletonServer::m_iNametagManager->addTouchItem(object);
            return;
        }
    }
}

 
 
void GameLogic::removeStrategicObject(world::IObject* object)
/* RECON: different 33:57828 */ {
    __typeof__(static_cast<world::IStrategicObjectComp*>(
        world::object_detail::LayoutAccess::strategicObjectComponent(object))) component = static_cast<world::IStrategicObjectComp*>(
        world::object_detail::LayoutAccess::strategicObjectComponent(object));
    if (component != 0)
    {
        SingletonServer::m_iNametagManager->removeItem(2, object);
        const std::string name = component->getStrategicObjectName();
        const std::string key = name + static_cast<char>(static_cast<unsigned int>(component->getIndex()) + '0');
        const __typeof__(m_strategicObjectMap.find(key)) it = m_strategicObjectMap.find(key);
        if (it != m_strategicObjectMap.end())
        {
            it->second->removeObject(object);
            if (it->second->m_nrObjects == 0)
            {
                delete it->second;
                m_strategicObjectMap.erase(it);
            }
        }
    }
}

 
 
float GameLogic::getTimeToNextStateChange()
/* RECON: different 33:31848 */ {
    if (m_nextStateChangeAtTick > static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        const unsigned int ticks = m_nextStateChangeAtTick - WorldPref::getTickCount();
#if defined(_WIN32)
        return static_cast<float>(ticks) * 0.033333335f;
#else
        return static_cast<float>(ticks) / 30.0f;
#endif
    }
    return 0.0f;
}

 
void GameLogic::refreshTriggerables()
{
    world::TriggerableManager* manager = world::TriggerableManager::m_instance;
    if (!manager)
        return;
    manager->refresh();
}

 
static int stub_30(int*) /* RECON: stub 33:38227 */ { int a[40]; stub_30(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_30(a); } return x+y+z; }  
bool GameLogic::remoteCommand(int command, int arg0, int arg1, int arg2, int arg3)
{
    int playerId = 255;
    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
    if (player)
        playerId = player->getId();
    game->sendGameEvent(-1, new PythonCommandEvent(command, playerId, true, false,
                                                  arg0, arg1, arg2, arg3));
    return true;
}

 
 
void GameLogic::addObjectSpawner(world::IObject* spawner)
{
    m_objectSpawnerMap.insert(std::make_pair(spawner->getObjectId(), spawner));
}

void* GameLogic::getObjectSpawnerMap() const
{
    return reinterpret_cast<void*>(
        reinterpret_cast<char*>(const_cast<GameLogic*>(this)) + 0x78);
}
static int stub_33(int*) /* RECON: stub 33:14448 */ { int a[40]; a[0] = 0; a[1] = 0; stub_33(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_33(a); } return x+y+z; }
void GameLogic::removeObjectSpawner(world::IObject* spawner)
{
    std::map<unsigned int, world::IObject*>::iterator it =
        m_objectSpawnerMap.find(spawner->getObjectId());
    if (it != m_objectSpawnerMap.end())
        m_objectSpawnerMap.erase(it);
}

world::IObject* GameLogic::getObjectSpawner(unsigned int id) const
{
    std::map<unsigned int, world::IObject*>::const_iterator it = m_objectSpawnerMap.find(id);
    if (it == m_objectSpawnerMap.end())
        return 0;
    return it->second;
}

 
 
bool GameLogic::isPrecaching() const
{
    return *reinterpret_cast<const bool*>(reinterpret_cast<const char*>(this) + 0x14c);
}

 
 
void GameLogic::setEnableVoHelp(bool enable)
{
    *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x14d) = enable;
}

bool GameLogic::getEnableVoHelp()
{
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x14d);
}

 
 
 
void GameLogic::ClearDropVehicles()
/* RECON: different 33:23634 */ {
    std::string* vehicles = reinterpret_cast<std::string*>(
        reinterpret_cast<char*>(this) + 0xf0);
    vehicles[0].clear();
    vehicles[1].erase();
}

 
 
void GameLogic::setTeamDropVehicle(int team, const std::string& name)
/* RECON: different 33:29250 */ {
    if (static_cast<unsigned int>(team - 1) <= 1)
        m_teamDropVehicle[team - 1].assign(name);

     
    if (serverSettings->getNoVehicles() || getNoVehiclesMode())
        m_teamDropVehicle[team - 1].assign("", 0);
}

 
 
std::string emptyString;

const std::string& GameLogic::getTeamDropVehicle(int team) const
/* RECON: different 33:45037 */ {
    if (static_cast<unsigned int>(team - 1) <= 1)
    {
        const std::string* vehicles = reinterpret_cast<const std::string*>(
            reinterpret_cast<const char*>(this) + 0xec);
        return vehicles[team];
    }

    return emptyString;
}

 
void GameLogic::setNumDropVehiclesForTeam(int team, int count)
/* RECON: different 33:28288 */ {
    if (static_cast<unsigned int>(team - 1) <= 1)
        m_numDropVehiclesForTeam[team - 1] = count;
}

int GameLogic::getNumDropVehiclesForTeam(int team)
/* RECON: different 33:13375 */ {
    if (static_cast<unsigned int>(team - 1) <= 1)
        return m_numDropVehiclesForTeam[team - 1];
    return 0;
}

 
void GameLogic::setDropVehicleDeviationRadius(int minRadius, int radius)
{
    char* base = reinterpret_cast<char*>(this);
    *reinterpret_cast<int*>(base + 0x104) = minRadius;
    *reinterpret_cast<int*>(base + 0x100) = radius;
}

int GameLogic::getDropVehicleDeviationRadius()    { return *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x100); }
int GameLogic::getDropVehicleDeviationMinRadius() { return *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x104); }

 
 
void GameLogic::setExtraUAVVehicleFlightHeight(float height)
{
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x1c0) = height;
}

float GameLogic::getExtraUAVVehicleFlightHeight() const
{
    return *reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + 0x1c0);
}

 
 
 
float GameLogic::getMaximumLevelViewDistance() const
{
    return static_cast<float>(settings->intGet(std::string("GSViewDistance"), 850));
}

 
 
 
 
namespace {
 
int maximumLevelViewDistanceSetting(float distance)
/* RECON: unverified */ {
#if defined(_WIN32)
    if (distance >= 3000.0f)
        distance = 3000.0f;
    if (!(distance >= 20.0f))
        distance = 20.0f;
#else
    if (distance < 20.0f)
        distance = 20.0f;
    else if (distance > 3000.0f)
        distance = 3000.0f;
     
     
    if (distance != distance)
        return (-2147483647 - 1);
#endif
    return static_cast<int>(distance);
}
}

void GameLogic::setMaximumLevelViewDistance(float distance)
/* RECON: different 33:33254 */ {
    const int value = maximumLevelViewDistanceSetting(distance);
    settings->intSet(std::string("GSViewDistance"), value);
}

 
 
void GameLogic::setAirMouseInverted(bool inverted)
{
    *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x188) = inverted;
}

bool GameLogic::getAirMouseInverted()
{
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x188);
}

float GameLogic::getAirMouseSensitivity()
{
    return *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x18c);
}

void GameLogic::setAirMouseSensitivity(float value)
{
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x18c) = value;
}

int GameLogic::getFeslEnvironment()
{
    return *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x160);
}

void GameLogic::setFeslEnvironment(int environment)
{
    *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x160) = environment;
}

 
 
world::IObject* GameLogic::getGroundDecalObject()     
{
    return static_cast<world::IObject*>(m_groundDecalObject);
}

const Vec4& GameLogic::getFogStartEndAndBase() const
{
    const Vec4 fallback( 0.0f, 0.0f, 0.0f, 0.0f );

    return settings->Vec4Get(std::string("GSFogStartEndAndBase"), fallback);
}

 
 
 
void GameLogic::setFogStartEndAndBase(const Vec4& value)
{
    settings->Vec4Set(std::string("GSFogStartEndAndBase"), value);

    IBase* const framework = classManager->getSingleton("PostProductionFrameWork");
    if (framework)
    {
        typedef void (*SetStateVec4Fn)(void* self, const Vec4* value);
        void** const vtbl = *reinterpret_cast<void***>(framework);
        ((SetStateVec4Fn)(vtbl[0x28 / 4]))(framework, &value);
    }
}

 
 
 
float GameLogic::getUAVActiveTime() const { return *reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + 0x1b4); }
float GameLogic::getSatelliteScanActiveTime() const { return *reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + 0x1c4); }
float GameLogic::getUAVReloadTime() const /* RECON: different 33:67356 */ { return m_uavReloadTime; }
float GameLogic::getUAVRadius() const { return *reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + 0x1bc); }
float GameLogic::getSatelliteScanReloadTime() const { return *reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + 0x1c8); }
float GameLogic::getSatelliteScanVisibleTime() const { return *reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + 0x1cc); }

 
 
 
void GameLogic::setSupplyDropHeight(float height) { *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x150) = height; }
float GameLogic::getSupplyDropHeight() { return *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x150); }
void GameLogic::setVehicleDropHeight(float height) { *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x158) = height; }
float GameLogic::getVehicleDropHeight() { return *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x158); }
void GameLogic::setSupplyDropNumSecsToLive(float seconds)
{
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x154) = seconds;
}
float GameLogic::getSupplyDropNumSecsToLive() { return *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x154); }

 
 
void GameLogic::AddInvalidDropVehicleObject(std::string name, bool invalid)
/* RECON: different 33:17737 */ {
    m_invalidVehicleDropObjects.insert(
        m_invalidVehicleDropObjects.end(), std::make_pair(name, invalid));
}

 
std::list<std::pair<std::string, bool> >* GameLogic::GetInvalidVehicleDropObjectList()
{
    return reinterpret_cast<std::list<std::pair<std::string, bool> >*>(reinterpret_cast<char*>(this) + 0x15c);
}

 
 
const std::string& GameLogic::getTeamFlag(int team) const
/* RECON: different 33:31713 */ {
    if (static_cast<unsigned int>(team) <= 2)
        return m_teamFlag[team];

    static const std::string s_noTeamFlag;       
    return s_noTeamFlag;
}

 
 
 
 
void GameLogic::setTeamFlag(int team, const std::string& flag)
/* RECON: different 33:59924 */ {
    if (static_cast<unsigned int>(team) <= 2)
        reinterpret_cast<std::string*>(reinterpret_cast<char*>(this) + 0xe4)[team] = flag;
}

 
 
const std::string& GameLogic::getTeamLanguage(int team) const
/* RECON: different 33:25806 */ {
    if (static_cast<unsigned int>(team - 1) <= 1)
        return m_teamLanguage[team - 1];

    static const std::string s_noTeamLanguage;   
    return s_noTeamLanguage;
}

void GameLogic::setTeamLanguage(int team, const std::string& language)
/* RECON: different 33:42753 */ {
    if (static_cast<unsigned int>(team - 1) <= 1)
    {
        std::string* languages = reinterpret_cast<std::string*>(
            reinterpret_cast<char*>(this) + 0xd8);
        languages[team] = language;
    }
}

 
 
VoiceMessages* GameLogic::getVoiceMessages() const
{
    return *reinterpret_cast<VoiceMessages* const*>(reinterpret_cast<const char*>(this) + 0x108);
}

 
 
 
 
void GameLogic::stopPlayingVoMessages()
/* RECON: different 33:48740 */ {
    if (getVoiceMessages())
        getVoiceMessages()->m_helpSound->stop();
}

 
 
 
 
 
void GameLogic::loadVoiceMessages()
/* RECON: different 33:20606 */ {
#if !DEDICATED
     
     
     
    IAudioSettings* audio = static_cast<IAudioSettings*>(g_audioSettings);         
    const bool teamVoices = audio && !audio->getEnglishOnlyVoices();               
#endif
    const std::string base("common/sound/");
    std::string language = settings->stringGet(std::string("GSLanguage"),
                                               std::string("English"));

    {
        std::string probe = base + language;                                       
        probe += "/Help_VO/HUD_HELP_BATTLERECORDER_controlsQ.ogg";                 
        io::FileInfo info;
        if (!io::fileManager->getFileInfo(probe, info))                            
            language = "English";                                                  
    }

     
    std::string team1Root = base;
    std::string team2Root = base;
#if !DEDICATED
     
     
    if (!teamVoices)
    {
        team1Root += language;                                                     
        team2Root += language;                                                     
    }
    else
#endif
    {
        team1Root += getTeamLanguage(1);                                           
        team2Root += getTeamLanguage(2);
    }
    std::string voRoot = base;
    voRoot += language;

     
    VoiceMessages* messages = new VoiceMessages(team1Root, team2Root, voRoot);
    if (messages != m_voiceMessages)
    {
        if (m_voiceMessages)
            delete m_voiceMessages;                                                
        m_voiceMessages = messages;                                                
    }

    runScript(std::string("Common/Sound/VoiceMessages.con"));                      
    m_voiceMessages->finalize(g_bfSound->engine());
}

 
bool GameLogic::getNoVehiclesMode()
{
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x1e8);
}

void GameLogic::setNoVehiclesMode(bool enabled)
{
    *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x1e8) = enabled;
}

 
 
void GameLogic::noVehiclesOmit(std::string name)
{
    name = getLowerCase(name);
    std::list<std::string>& omitList =
        *reinterpret_cast<std::list<std::string>*>(reinterpret_cast<char*>(this) + 0xd8);
    omitList.insert(omitList.end(), name);
}

static inline std::list<std::string>& omitListOf(GameLogic* logic)
/* RECON: unverified */ {
    return *reinterpret_cast<std::list<std::string>*>(reinterpret_cast<char*>(logic) + 0xd8);
}

bool GameLogic::isOmitted(std::string name)
{
    name = getLowerCase(name);
    std::list<std::string>::iterator it;
    for (it = omitListOf(this).begin(); it != omitListOf(this).end(); it++)
    {
        std::string entry = *it;
        if (name.compare(entry) == 0)
            return true;
    }
    return false;
}

 
 
 
static inline std::map<unsigned int, unsigned int>& preStoredObjectsOf(GameLogic* logic)
/* RECON: unverified */ {
    return *reinterpret_cast<std::map<unsigned int, unsigned int>*>(
        reinterpret_cast<char*>(logic) + 0x164);
}

void GameLogic::addPreStoredTemplate(unsigned int templateId, unsigned int count, unsigned int limit)
{
    std::map<unsigned int, unsigned int>::iterator it = preStoredObjectsOf(this).find(templateId);
    if (it == preStoredObjectsOf(this).end())
    {
        preStoredObjectsOf(this).insert(std::make_pair(templateId, 0u));
        it = preStoredObjectsOf(this).find(templateId);
    }
    it->second += count;
    if (limit != 0 && it->second > limit)
        it->second = limit;
}

 
 
 
bool GameLogic::preCacheSpawnedTemplates()
{
    std::set<const world::IObjectTemplate*> templates;

    for (std::map<int, std::string>::const_iterator it = m_kits.begin(); it != m_kits.end(); ++it)
    {
        if (*(reinterpret_cast<const bool*>(this) + 0x1b0)) // [CHOSEN, not recovered] raw offset, header member offset is wrong
            return false;
        const world::IObjectTemplate* t = world::objectTemplateManager->getTemplate(it->second);
        BF_ASSERT(t); // [CHOSEN, not recovered] removed diagnostic, text guessed
        if (t)
        {
            templates.insert(t);
            addPreStoredTemplate(t->getId(), 64, 64);
        }
    }
    for (std::map<int, std::string>::const_iterator it = m_soldierSkins.begin();
         it != m_soldierSkins.end(); ++it)
    {
        if (*(reinterpret_cast<const bool*>(this) + 0x1b0)) // [CHOSEN, not recovered] raw offset, header member offset is wrong
            return false;
        const world::IObjectTemplate* t = world::objectTemplateManager->getTemplate(it->second);
        if (t)
        {
            templates.insert(t);
            addPreStoredTemplate(t->getId(), 64, 64);
        }
    }

    const world::IObjectTemplate* move =
        world::objectTemplateManager->getTemplate(std::string("ordermarker_move"));
    const world::IObjectTemplate* defend =
        world::objectTemplateManager->getTemplate(std::string("ordermarker_defend"));
    const world::IObjectTemplate* attack =
        world::objectTemplateManager->getTemplate(std::string("ordermarker_attack"));
    if (move)
        templates.insert(move);
    if (defend)
        templates.insert(defend);
    if (attack)
        templates.insert(attack);

    for (std::set<const world::IObjectTemplate*>::const_iterator it = templates.begin();
         it != templates.end(); ++it)
    {
        if (*(reinterpret_cast<const bool*>(this) + 0x1b0)) // [CHOSEN, not recovered] raw offset, header member offset is wrong
            return false;
        (*it)->preCache();
    }
    return true;
}

 
 
 
void GameLogic::clearConsole()
{
    const int maxHistory = io::mainConsole->getMaxHistorySize();     
    io::mainConsole->setMaxHistorySize(0);                            
    io::mainConsole->setMaxHistorySize(maxHistory);
    for (int i = 29; i >= 0; --i)
        io::mainConsole->output(std::string(" "));                    
}

 
 
 
const std::string& GameLogic::getDefaultLevel() const
{
    return *reinterpret_cast<const std::string*>(reinterpret_cast<const char*>(this) + 0x1e4);
}

void GameLogic::setDefaultLevel(const std::string& level)
{
    reinterpret_cast<std::string*>(reinterpret_cast<char*>(this) + 0x1e4)->assign(level);
}

 
 
void GameLogic::addTargetObject(world::IObject* target)
/* RECON: different 33:11778 */ {
    const unsigned int id = static_cast<unsigned int>(
        static_cast<world::TargetObject*>(target)->getTargetObjectId());
    GameLogic* const self = this;
    self->m_targetObjectMap.insert(std::make_pair(id, target));
}

void* GameLogic::getTargetObjectMap() const
{
    return const_cast<std::map<unsigned int, world::IObject*>*>(&m_targetObjectMap);
}

world::IObject* GameLogic::getTargetObject(unsigned int id) const
{
    std::map<unsigned int, world::IObject*>::const_iterator it = m_targetObjectMap.find(id);
    if (it == m_targetObjectMap.end())
        return 0;
    return it->second;
}

void GameLogic::removeTargetObject(world::IObject* target)
/* RECON: different 33:39511 */ {
    const unsigned int id = static_cast<unsigned int>(
        static_cast<world::TargetObject*>(target)->getTargetObjectId());
    std::map<unsigned int, world::IObject*>::iterator it = m_targetObjectMap.find(id);
    if (it != m_targetObjectMap.end())
        m_targetObjectMap.erase(it);       
                                           
}

 
 
 
 
 
static inline world::IPlayerControlObject* owningPlayerControlObject(world::IObject* object) // [CHOSEN, not recovered] helper name; inlined twice in original
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

static inline void getVectorTo(Vec3 from, Vec3 to, Vec3& out) // [CHOSEN, not recovered] helper name; listing shows both copies
/* RECON: unverified */ {
    out.x = to.x - from.x;
    out.y = to.y - from.y;
    out.z = to.z - from.z;
}

static inline void normalizeVector(float* v) // [CHOSEN, not recovered] helper name; listing uses a pointer
/* RECON: unverified */ {
    float length = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    if (std::fabs(length - 1.0f) < FLT_EPSILON)
        return;
    if (std::fabs(length) < FLT_EPSILON)
    {
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 0.0f;
        return;
    }
    length = 1.0f / std::sqrt(length);
    v[0] *= length;
    v[1] *= length;
    v[2] *= length;
}

static inline float clampCosine(float value) // [CHOSEN, not recovered] helper name; listing clamps three times
/* RECON: unverified */ {
    if (value < -1.0f)
        return -1.0f;
    if (value > 1.0f)
        return 1.0f;
    return value;
}

world::IObject* GameLogic::findBestTargetObject(
    const Vec3& position, const Vec3& direction, world::TargetType targetType,
    float maxDistance, float maxAngle, world::IObject* launcherRoot,
    world::IObject* launcherWeapon, float directionBonus,
    const world::IObject* ignoredObject, bool testTerrain,
    bool testObjects, bool ignoreFriendly)
{
    typedef std::map<unsigned int, world::IObject*> TargetObjectMap;

    float bestScore = 9999.0f;
    world::IObject* bestTarget = 0;
    const TargetObjectMap* const targets = static_cast<const TargetObjectMap*>(
        gameLogic->getTargetObjectMap());

    TargetObjectMap::const_iterator it(0);
    for (it = targets->begin(); it != targets->end(); ++it)
    {
        world::TargetObject* const target = static_cast<world::TargetObject*>(it->second);
        if (static_cast<int>(targetType) != target->getTargetType())
            continue;
        if (!target->getTargetActive())
            continue;

        if (static_cast<int>(targetType) == 3)
        {
            if (!launcherWeapon)
                continue;
            world::IWeaponObject* const weapon = static_cast<world::IWeaponObject*>(
                launcherWeapon->queryInterface(world::IID_IWeaponObject));
            if (!weapon)
                continue;
            world::IObject* const designatedTarget = weapon->getTargetObject();
            if (!designatedTarget || designatedTarget != target)
                continue;
        }

        world::IObject* const targetRoot = world::getRootParent(target);
        if (launcherRoot == targetRoot)
            continue;

        if (ignoreFriendly)
        {
            world::IPlayerControlObject* const targetPco = owningPlayerControlObject(targetRoot); // [CHOSEN, not recovered] helper name; inlined twice in original
            world::IPlayerControlObject* const launcherPco = owningPlayerControlObject(launcherRoot); // [CHOSEN, not recovered] helper name; inlined twice in original
            if (launcherPco && targetPco
                && launcherPco->getTeam() == targetPco->getTeam())
                continue;
        }

        BF_ASSERT(target != launcherRoot); // [CHOSEN, not recovered] guessed dead statement, unused stack only
        const Vec3& targetPosition = target->getAbsolutePosition();
        Vec3 toTarget;
        getVectorTo(position, targetPosition, toTarget); // [CHOSEN, not recovered] helper name; listing shows both copies
        const float distance = std::sqrt(
            toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z);
        if (distance > maxDistance)
            continue;

        normalizeVector(&toTarget.x); // [CHOSEN, not recovered] helper name; listing uses a pointer
        const float cosine = direction.x * toTarget.x
                           + direction.y * toTarget.y
                           + direction.z * toTarget.z;
        const float angle = std::acos(clampCosine(clampCosine(clampCosine(cosine)))); // [CHOSEN, not recovered] helper name; listing clamps three times
        if (angle > maxAngle)
            continue;
        BF_ASSERT(angle >= 0.0f); // [CHOSEN, not recovered] guessed dead statement, unused stack only

        if (testTerrain)
        {
            Vec3 terrainHit( 0.0f, 0.0f, 0.0f );
            Vec3 terrainNormal( 0.0f, 0.0f, 0.0f );
            float terrainFraction = 0.0f;
            unsigned char terrainMaterial;
            bool blocked = static_cast<world::IHeightmapCluster*>(world::heightmapCluster)
                ->intersectRayInWorldCoords(position, target->getAbsolutePosition(),
                                            terrainHit, terrainFraction, terrainNormal,
                                            terrainMaterial, false);
            if (blocked)
            {
                const Vec3& repeatedTargetPosition = target->getAbsolutePosition();
                const Vec3 hitOffset(
                    terrainHit.x - repeatedTargetPosition.x,
                    terrainHit.y - repeatedTargetPosition.y,
                    terrainHit.z - repeatedTargetPosition.z
                );
                if (std::sqrt(hitOffset.x * hitOffset.x + hitOffset.y * hitOffset.y
                              + hitOffset.z * hitOffset.z) < 0.1)
                    blocked = false;
            }
            BF_ASSERT(terrainFraction >= 0.0f); // [CHOSEN, not recovered] guessed dead statement, unused stack only
            if (blocked)
                continue;
        }

        if (testObjects)
        {
            int hitPart = 0;
            Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
            Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
            world::IObject* hitObject = 0;
            const Vec3& rayTargetPosition = target->getAbsolutePosition();
            Vec3 rayDirection(
                rayTargetPosition.x - position.x,
                rayTargetPosition.y - position.y,
                rayTargetPosition.z - position.z
            );
            world::IObject* const ignoredRoot = world::getRootParent(ignoredObject);
            world::IObject* const repeatedTargetRoot = world::getRootParent(target);
            world::ProjectileVsTargetPredicator predicator(
                0x100u, 8u, ignoredRoot, repeatedTargetRoot);
            BF_ASSERT(repeatedTargetRoot); // [CHOSEN, not recovered] guessed dead statement, unused stack only
            if (world::objectManager->intersectLine(
                    hitObject, hitPoint, hitNormal, hitPart, position, rayDirection,
                    &predicator, true, false, false, true, 0u))
                continue;
        }

        const float score = angle * 500.0f * directionBonus
                          + (1.0f - directionBonus) * distance;
        if (bestScore > score)
        {
            bestScore = score;
            bestTarget = target;
        }
    }
    return bestTarget;
}

const std::vector<world::IObject*>& GameLogic::spawnMultipleObjects(const world::IObjectTemplate*, int) // [CHOSEN, not recovered] place in file chosen for register state
/* RECON: different 33:43356 */ {
    static std::vector<world::IObject*> dummy;
    return dummy;
}

 
 
void GameLogic::storeVoipServerInfo(bool enabled, unsigned long address, unsigned short serverPort,
                                    unsigned short bfClientPort, int quality)
/* RECON: different 33:15245 */ {
    m_voipEnabled       = enabled;                     
    m_voipServerAddress = (unsigned int)address;       
    m_voipServerPort    = serverPort;                  
    m_voipBFClientPort  = bfClientPort;                
    m_voipQuality       = quality;                     
}

void GameLogic::getVoipServerInfo(bool& enabled, unsigned int& address, unsigned short& serverPort,
                                  unsigned short& bfClientPort, int& quality)
{
    const char* self = reinterpret_cast<const char*>(this);
    enabled      = *reinterpret_cast<const bool*>(self + 0x170);
    address      = *reinterpret_cast<const unsigned int*>(self + 0x174);
    serverPort   = *reinterpret_cast<const unsigned short*>(self + 0x178);
    bfClientPort = *reinterpret_cast<const unsigned short*>(self + 0x17a);
    quality      = *reinterpret_cast<const int*>(self + 0x180);
}

 
bool GameLogic::isVoipClientRunning()
{
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x17c);
}

namespace {
}  

 
 
void GameLogic::update(float)
{
#if !DEDICATED
    if (m_voiceMessages)
        g_bfSound->setMuteState(static_cast<MuteState>(3), m_voiceMessages->isHelpVOPlaying());
#endif
}

 
 
 
void GameLogic::setUseActiveCombatArea(bool use)
{
    *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x1d0) = use;
}

bool GameLogic::getUseActiveCombatArea()
{
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x1d0);
}

void GameLogic::setActiveCombatArea(float a, float b, float c, float d)
{
    setUseActiveCombatArea(true);
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x1d4) = a;
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x1d8) = b;
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x1dc) = c;
    *reinterpret_cast<float*>(reinterpret_cast<char*>(this) + 0x1e0) = d;
}

#if 0
void GameLogic::setActiveCombatArea(float a, float b, float c, float d)
/* RECON: unverified */ {
    setUseActiveCombatArea(true);                       
    m_activeCombatArea1 = a;                            
    m_activeCombatArea2 = b;                            
    m_activeCombatArea3 = c;                            
    m_activeCombatArea4 = d;                            
}

#endif

void GameLogic::getActiveCombatArea(float* a, float* b, float* c, float* d)
/* RECON: different 33:36008 */ {
    *a = m_activeCombatArea1;
    *b = m_activeCombatArea2;
    *c = m_activeCombatArea3;
    *d = m_activeCombatArea4;
}

 
 
bool GameLogic::isServer() const
{
    return *reinterpret_cast<const bool*>(reinterpret_cast<const char*>(this) + 0x3a);
}

int GameLogic::getGameStatus()
{
    return *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x34);
}

BeginRoundState GameLogic::getBeginRoundState()
{
    return static_cast<BeginRoundState>(*reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x190));
}

 
unsigned int GameLogic::getNextStateChangeAtTick()
{
    return *reinterpret_cast<unsigned int*>(reinterpret_cast<char*>(this) + 0x194);
}

void GameLogic::setNextStateChangeAtTick(unsigned int tick)
{
    *reinterpret_cast<unsigned int*>(reinterpret_cast<char*>(this) + 0x194) = tick;
}

void GameLogic::setBeginRoundState(BeginRoundState state)
{
    *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + 0x190) = static_cast<int>(state);
}

bool GameLogic::isLevelLoaded() const
{
    return *reinterpret_cast<const bool*>(reinterpret_cast<const char*>(this) + 0x38);
}

 
bool GameLogic::isLevelLoadedXP()
{
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(this) + 0x39);
}

 
Vec3 GameLogic::getBeforeSpawnCameraPosition() const
{
    const char* self = reinterpret_cast<const char*>(this);
    return Vec3(*reinterpret_cast<const float*>(self + 0x198),
                *reinterpret_cast<const float*>(self + 0x19c),
                *reinterpret_cast<const float*>(self + 0x1a0));
}

Vec3 GameLogic::getBeforeSpawnCameraDirection() const
{
    const char* self = reinterpret_cast<const char*>(this);
    return Vec3(*reinterpret_cast<const float*>(self + 0x1a4),
                *reinterpret_cast<const float*>(self + 0x1a8),
                *reinterpret_cast<const float*>(self + 0x1ac));
}

 
 
 
void GameLogic::setBeforeSpawnCamera(Vec3 position, Vec3 direction)
/* RECON: different 33:66006 */ {
    m_beforeSpawnCameraPosition = position;             
    m_beforeSpawnCameraDirection = direction;           
    resetPlayerFreeCameraPosition(world::playerManager->getLocalHumanPlayer());    
}

 
 
 
void GameLogic::addProjectile(world::IObject* projectile)
{
    m_projectileMap.insert(std::make_pair(projectile->getObjectId(), projectile));
}

void* GameLogic::getProjectileMap() const
{
    return const_cast<std::map<unsigned int, world::IObject*>*>(&m_projectileMap);
}

void GameLogic::removeProjectile(world::IObject* projectile)
{
    std::map<unsigned int, world::IObject*>::iterator it =
        m_projectileMap.find(projectile->getObjectId());
    if (it != m_projectileMap.end())
        m_projectileMap.erase(it);
}

 
 
void GameLogic::addRemoteControlledObject(world::IObject* object)
/* RECON: different 33:67752 */ {
    const unsigned int id = static_cast<world::RemoteControlledObject*>(object)->m_objectId;
    m_remoteControlledObjectMap.insert(std::make_pair(id, object));
    if (static_cast<const world::RemoteControlledObjectTemplate*>(object->getTemplate())->rcType == 1)    
        if (world::artilleryManager)
            world::artilleryManager->refresh();
}

void* GameLogic::getRemoteControlledObjectMap() const
{
    return const_cast<std::map<unsigned int, world::IObject*>*>(&m_remoteControlledObjectMap);
}

void GameLogic::removeRemoteControlledObject(world::IObject* object)
/* RECON: different 33:47346 */ {
    const unsigned int id = static_cast<world::RemoteControlledObject*>(object)->m_objectId;
    std::map<unsigned int, world::IObject*>::iterator it =
        m_remoteControlledObjectMap.find(id);
    if (it != m_remoteControlledObjectMap.end())
        m_remoteControlledObjectMap.erase(it);
    if (static_cast<const world::RemoteControlledObjectTemplate*>(object->getTemplate())->rcType == 1)
        if (world::artilleryManager)
            world::artilleryManager->refresh();
}

world::IObject* GameLogic::getRemoteControlledObject(unsigned int id) const
{
    typedef std::map<unsigned int, world::IObject*> ObjectMap;
    const ObjectMap& remoteObjects =
        *reinterpret_cast<const ObjectMap*>(reinterpret_cast<const char*>(this) + 0xb4);
    ObjectMap::const_iterator it = remoteObjects.find(id);
    if (it != remoteObjects.end())
        return it->second;
    return 0;
}

void GameLogic::addSupplyDepot(world::IObject* depot)
{
    m_supplyDepotMap.insert(std::make_pair(depot->getObjectId(), depot));
}

void* GameLogic::getSupplyDepotMap() const
{
    return const_cast<char*>(reinterpret_cast<const char*>(this) + 0x84);
}

static inline std::map<unsigned int, world::IObject*>& supplyDepotsOf(GameLogic* logic)
/* RECON: unverified */ {
    return *reinterpret_cast<std::map<unsigned int, world::IObject*>*>(
        reinterpret_cast<char*>(logic) + 0x84);
}
static int stub_128(int*) /* RECON: stub 33:41400 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_128(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_128(a); } return x+y+z; }
void GameLogic::removeSupplyDepot(world::IObject* depot)
{
    std::map<unsigned int, world::IObject*>::iterator it =
        supplyDepotsOf(this).find(depot->getObjectId());
    if (it != supplyDepotsOf(this).end())
        supplyDepotsOf(this).erase(it);
}

 
 
 
void GameLogic::resetPlayerFreeCameraPosition(world::IPlayer* player)
/* RECON: different 33:43905 */ {
    if (!player)
        return;
    world::IObject* camera = player->getFreeCamera();                           
    if (!camera)
        return;

    Mat4 m = Mat4::getIdentity();
    const Vec3 direction = getBeforeSpawnCameraDirection();                     
    setRotationZXY(m, -direction.z, -direction.y, -direction.x);
    const Vec3 position = getBeforeSpawnCameraPosition();                       
    m.m[12] = position.x;
    m.m[13] = position.y;
    m.m[14] = position.z;
    camera->setAbsoluteTransformation(m);                                       
    static_cast<world::FreeCamera*>(camera)->setViewMode(
        static_cast<world::CameraViewMode>(1), 0, false);                        
}

 
 
 
void GameLogic::dropAllKits()
{
    const std::map<unsigned int, world::IObject*>& objects = world::objectManager->getAllRegisteredObjects();    
    std::map<unsigned int, world::IObject*>::const_iterator it(0);
    for (it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* object = it->second;
        if (!object->isObjectDestroyed()
            && object->getTemplate()->getClassID() != world::CID_FreeCameraTemplate
            && (object->getFlags() & 0x20) == 0
            && object->getTemplate()->getClassID() == world::CID_SoldierTemplate)
        {
            static_cast<world::Soldier*>(object)->handleDropOnItem(0, 0);       
        }
    }
}

 
 
 
 
bool GameLogic::setCreatedOnLoadFlag()
{
    const std::map<unsigned int, world::IObject*>& objects = world::objectManager->getAllRegisteredObjects();    
    std::map<unsigned int, world::IObject*>::const_iterator it(0);
    for (it = objects.begin(); it != objects.end(); ++it)
    {
        if (*(reinterpret_cast<const bool*>(this) + 0x1b0)) // [CHOSEN, not recovered] raw offset, header member offset is wrong
            return false;
        world::IObject* object = it->second;
        if (object->getFlags() & 0x01000000u)
            world::object_detail::LayoutAccess::createdOnLoad(object) = true;    
    }
    return true;
}

bool GameLogic::loadUpdateComponents()
{
    const std::map<unsigned int, world::IObject*>& objects = world::objectManager->getAllRegisteredObjects();
    std::map<unsigned int, world::IObject*>::const_iterator it;
    it = objects.begin();
    for (; it != objects.end(); ++it)
    {
        if (*(reinterpret_cast<const unsigned char*>(this) + 0x1b0)) // [CHOSEN, not recovered] raw offset, header member offset is wrong
            return false;
        it->second->updateGeometry();
    }
    return true;
}

 
 
 
void GameLogic::createSunTemplate()
{
    IBase* manager = classManager->getSingleton(std::string("ObjectTemplateManager"));
    if (manager)
        static_cast<world::ObjectTemplateManager*>(manager)->createTemplate(std::string("LightSource"),
                                                                            std::string("sunlight"));
}

 
 
void GameLogic::killAllPlayers()
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    
    std::list<world::IPlayer*>::const_iterator it;
    for (it = players.begin(); it != players.end(); ++it)
        killPlayer(*it, false, true);
}

void GameLogic::resetAllPlayers()
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    
    std::list<world::IPlayer*>::const_iterator it;
    for (it = players.begin(); it != players.end(); ++it)
        (*it)->reset();
}

 
 
 
 
void GameLogic::resetAllObjects()
{
    const std::map<unsigned int, world::IObject*>& objects = world::objectManager->getAllRegisteredObjects();
    std::map<unsigned int, world::IObject*>::const_iterator it(0);
    for (it = objects.begin(); it != objects.end(); ++it)
    {
        world::IObject* object = it->second;
        if (object->isObjectDestroyed())
            continue;

        world::ISoldier* soldier =
            static_cast<world::ISoldier*>(object->queryInterface(world::IID_ISoldier));
        if (soldier)
        {
            if (soldier->getUsedVehicle() || soldier->getOccupingPlayer())
            {
                while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "soldier is still in use during reset"; // [CHOSEN, not recovered] removed diagnostic, text guessed
                abort();
            }
            if (soldier->getKit())
                abort();
        }
        else if (object->getTemplate()->getClassID() == world::CID_PlayerControlObjectTemplate)
        {
            world::IPlayerControlObject* pco = owningPlayerControlObject(object); // [CHOSEN, not recovered] helper name; listing shows inlined copy
            if (pco)
            {
                if (pco->getOccupingPlayer())
                    abort();
                if (pco->isOccupied())
                    abort();
            }
        }

        if (((object->getFlags() & 0x01000000u) || object->queryInterface(world::IID_IProjectileObject))
            && !world::object_detail::LayoutAccess::createdOnLoad(object))
        {
            if (object->getObjectCacheID())
                game->destroyObject(object);
            else
                object->forceDestroy();
        }
    }

    for (it = m_controlPointMap.begin(); it != m_controlPointMap.end(); ++it)
        static_cast<world::ControlPoint*>(it->second)->reset();
    for (it = m_supplyDepotMap.begin(); it != m_supplyDepotMap.end(); ++it)
        static_cast<world::SupplyDepot*>(it->second)->reset();
    for (it = m_objectSpawnerMap.begin(); it != m_objectSpawnerMap.end(); ++it)
        static_cast<world::ObjectSpawner*>(it->second)->reset();

    world::objectManager->destroyObjects();

    {
        const std::map<unsigned int, world::IObject*>& remaining = world::objectManager->getAllRegisteredObjects(); // [CHOSEN, not recovered] name of the local guessed
        std::map<unsigned int, world::IObject*>::const_iterator left(0); // [CHOSEN, not recovered] name of the local guessed
        for (left = remaining.begin(); left != remaining.end(); ++left)
        {
            world::IObject* root = world::getRootParent(left->second);
            if (world::object_detail::LayoutAccess::createdOnLoad(root))
                continue; // [CHOSEN, not recovered] statement form fits the branch layout
            if (root->getFlags() & 0x20)
                continue; // [CHOSEN, not recovered] statement form fits the branch layout

            const std::string& name = root->getTemplate()->getName();
            Debug(DEBUGTYPE_7, "Game/GameLogic/GameLogic.cpp", 970).getStream() // [CHOSEN, not recovered] getStream form chosen for register state
                << "leaked object during reset (possible hierarchy change during destroy):" << name;
        }
    }
}

 
 
 
void GameLogic::reset()
/* RECON: different 33:32994 */ {
    eventManager->postEvent(static_cast<EventCategory>(0), 6, 0, 0.0f);          
    dropAllKits();
    killAllPlayers();                                                           
    world::objectManager->destroyObjects();                                     
    resetAllPlayers();                                                          
    resetAllObjects();                                                          
    if (!m_playerControlObjectMap.empty() || !m_projectileMap.empty())          
        abort();
    WorldPref::resetWorldTime(0.0);
    WorldPref::resetTickCount(0);
    if (squadManager)
        static_cast<ISquadManager*>(squadManager)->reset();                     
    setActiveCombatArea(0.0f, 0.0f, 512.0f, 512.0f);                            
    if (world::playerManager)
        resetPlayerFreeCameraPosition(world::playerManager->getLocalHumanPlayer());    
#if !DEDICATED
     
    if (!isDedicated())
        ClientVoteManager::getInstance()->resetActiveVote();
#endif
    if (isServer())                                                             
    {
        ServerVoteManager::getInstance()->reset();
        if (world::TriggerableManager::m_instance)
            world::TriggerableManager::m_instance->refresh();                               
    }

#if !DEDICATED
     
     
    if (!isDedicated())
    {
        ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(
            classManager->getSingleton(std::string("SwiffHost")));
        host->setFlag7B8(false);                             
    }
#endif
}



namespace {


 
 
void dropVehicleAttach(world::IObjectTemplate* dropVehicleTemplate, world::IObject* object)
/* RECON: unverified */ {
    world::DropVehicle* const controller =
        static_cast<world::DropVehicle*>(dropVehicleTemplate->createObject());
    controller->init();
    controller->setVehicle(object);
}

}  


 
 
GameLogic::GameLogic()
/* RECON: different 33:32782 33:53608 */ {
     
    m_isLevelLoaded   = false;                                   
    m_isLevelLoadedXP = false;                                   
    m_isServer        = false;                                   
    m_voiceMessages   = 0;                                       
                                                                 
    m_noVehiclesMode  = false;                                   
    m_teamLanguage[0] = "English";                              
    m_teamLanguage[1] = "English";                              
                                                                 
    m_teamFlag[0]     = "flag_neutral";                          
    m_teamFlag[1]     = "flag_ch";                               
    m_teamFlag[2]     = "flag_";                                 
                                                                 
     
     
    m_numDropVehiclesForTeam[0] = 2;                             
    m_numDropVehiclesForTeam[1] = 2;                             
    m_dropVehicleDeviationRadius    = 6;                         
    m_dropVehicleDeviationMinRadius = 0;                         
    m_defaultLevel    = "gulf_of_oman";                          
    m_isPrecaching    = false;                                   
    m_enableVoHelp    = false;                                   
    m_feslEnvironment = 0;
#if defined(_WIN32)
    m_airMouseInverted = false;
    m_airMouseSensitivity = 1.0f;
#else
    m_airMouseSensitivity = 1.0f;                                
    m_airMouseInverted = false;
#endif
    m_byte1B0         = false;                                   
    m_uavActiveTime   = 30.0f;                                   
    m_uavReloadTime   = 5.0f;                                    
    m_uavRadius       = 100.0f;                                  
    m_extraUAVVehicleFlightHeight = 0.0f;                        
    m_satelliteScanActiveTime  = 11.0f;                          
    m_satelliteScanReloadTime  = 16.0f;                          
    m_satelliteScanVisibleTime = 7.0f;                           

     
     
    eventManager->registerEventHandler(ECCore, this, 10000);     
    eventManager->registerEventHandler(ECGame, this, 0);
    eventManager->registerEventHandler(ECGameLogic, this, 0);

     
     
     
    static bool eventsRegistered = false;
    if (!eventsRegistered)
    {
        eventsRegistered = true;
        eventManager->registerEvent(ECGameLogic, 1, "ECGameLogicGLGameStatus");
        eventManager->registerEvent(ECGameLogic, 2, "ECGameLogicGLControlPointChangedTeam");
        eventManager->registerEvent(ECGameLogic, 3, "ECGameLogicGLKilledBy");
        eventManager->registerEvent(ECGameLogic, 4, "ECGameLogicGLLowOnTickets");
        eventManager->registerEvent(ECGameLogic, 5, "ECGameLogicGLFailedToChangePosition");
        eventManager->registerEvent(ECGameLogic, 6, "ECGameLogicGLReset");
        eventManager->registerEvent(ECGameLogic, 7, "ECGameLogicGLStartApplyForCommander");
        eventManager->registerEvent(ECGameLogic, 8, "ECGameLogicGLChangedTeam");
        eventManager->registerEvent(ECGameLogic, 9, "ECGameLogicGLAssistKill");
        eventManager->registerEvent(ECGameLogic, 13, "ECGameLogicGLTinnitus");
        eventManager->registerEvent(ECGameLogic, 11, "ECGameLogicGLTeamDamage");
        eventManager->registerEvent(ECGameLogic, 10, "ECGameLogicGLReplenish");
        eventManager->registerEvent(ECGameLogic, 12, "ECGameLogicGLConquest");
        eventManager->registerEvent(ECGameLogic, 14, "ECGameLogicGLRevive");
        eventManager->registerEvent(ECGameLogic, 15, "ECGameLogicGLGameEventLocal");
        eventManager->registerEvent(ECGameLogic, 17, "ECGameLogicGLUAV");
        eventManager->registerEvent(ECGameLogic, 18, "ECGameLogicGLScan");
        eventManager->registerEvent(ECGameLogic, 19, "ECGameLogicGLUAVVehicleCreated");
        eventManager->registerEvent(ECGameLogic, 20, "ECGameLogicGLUAVVehicleDestroyed");
        eventManager->registerEvent(ECGameLogic, 21, "ECGameLogicGLDropVehicle");
        eventManager->registerEvent(ECGameLogic, 22, "ECGameLogicGLAddParachuteToDropVehicle");
    }

     
     
    if (!isDedicated())
    {
        geom::IDecalManager* const decalManager = static_cast<geom::IDecalManager*>(
            classManager->getSingleton(std::string("DecalManager")));
        m_groundDecalObject = decalManager->createClient(0);
    }

     
     
    new world::AmbientEffectAreaManager();                        
    new world::TriggerableManager();                              
    new world::TriggerManager();                                  
    new CombatAreaManager();
}


 
 
 
GameLogic::~GameLogic()
/* RECON: different 33:18213 33:58801 33:68007 */ {
    eventManager->unregisterEventHandler(ECGame, this);
    eventManager->unregisterEventHandler(ECCore, this);
    eventManager->unregisterEventHandler(ECGameLogic, this);

    if (m_groundDecalObject)                                             
        geom::decal_object::release(m_groundDecalObject);                

    if (world::ambientEffectAreaManager)
        delete world::ambientEffectAreaManager;
    if (world::TriggerManager::m_instance)
        delete world::TriggerManager::m_instance;
    if (CombatAreaManager::getInstance())
        delete CombatAreaManager::getInstance();                            
    if (world::artilleryManager)
        delete world::artilleryManager;
    if (world::uavVehicleManager)
        delete world::uavVehicleManager;

    m_voipServerAddress   = 0;                                           
    m_voipServerPort      = 0;                                           
    m_voipBFClientPort    = 0;                                           
    m_voipQuality         = 3;                                           
    m_voipEnabled         = false;                                       
    m_isVoipClientRunning = false;                                       
#if !DEDICATED
     
    if (!isDedicated() && bf2VoipClient)
        bf2VoipClient->shutdown();                                       
#endif

    if (world::supplyDropManager)                                        
        world::supplyDropManager->reset();

    ClientVoteManager::getInstance();
    ClientVoteManager::release();
    if (isServer())
    {
        ServerVoteManager::getInstance();
        ServerVoteManager::release();
        VoipServerConnection::ReleaseInstance();
    }

    static_cast<world::IHeightmapCluster*>(world::heightmapCluster)->reset();    

    if (m_voiceMessages)                                                 
        delete m_voiceMessages;
}


 
 
 
void GameLogic::handleEvent(EventCategory category, unsigned int id, EventNode*  , void* data)
/* RECON: different 33:64301 */ {
    if (category == ECGameLogic)                                        
    {
        switch (id)
        {
        case 19:
            {
                 
                world::IObject* const object =
                    io::networkManager->getObject(*static_cast<unsigned short*>(data));
#if !DEDICATED
                if (object && SingletonServer::m_iNametagManager)
                    SingletonServer::m_iNametagManager->addTouchItem(
                        object, static_cast<int*>(data)[1]);             
#else
                (void)object;
#endif
            }
            break;

        case 20:
            {
                world::IObject* const object =
                    io::networkManager->getObject(*static_cast<unsigned short*>(data));
#if !DEDICATED
                if (object && SingletonServer::m_iNametagManager)
                    SingletonServer::m_iNametagManager->removeItem(2, object);    
#else
                (void)object;
#endif
                world::IPlayer* const local =
                    world::playerManager->getLocalHumanPlayer();         
#if !DEDICATED
                if (local && static_cast<int*>(data)[1] == local->getTeam())    
                    hudManager->getMap()->resetUAVReload();              
#else
                (void)local;
#endif
            }
            break;

        case 22:
            {
                world::IObject* object =
                    io::networkManager->getObject(*static_cast<unsigned short*>(data));
                if (object)
                {
                    world::IObjectTemplate* tmpl = world::objectTemplateManager->getTemplate(
                        std::string("dropVehicle"));                     
                    dropVehicleAttach(tmpl, object);
                }
            }
            break;

        case 23:
            {
                 
                world::IObject* object =
                    io::networkManager->getObject(*static_cast<unsigned short*>(data));
                if (object)
                {
                    std::vector<world::IObject*> childs;
                    world::getChilds(object, childs, 0, 0);
                    for (unsigned int i = 0; i < childs.size(); ++i)
                    {
                        world::IObject* child = childs[i];
                        if (!child)
                            continue;
                        if (child->getTemplate()->getName() == "supply_parachute")
                            world::objectManager->destroyObject(child);
                    }
                }
            }
            break;

        default:
            break;
        }
    }
    else if (category == ECCore)                                        
    {
        switch (id)
        {
        case 2:      
            {
                 
                 
                const std::string empty;
                std::string out;
                io::mainConsole->runFullAccess(std::string("GameLogicInit.con"),
                                               empty, empty, empty, empty,
                                               empty, empty, empty, empty, out);
            }
            break;

        case 3:      
             
            if (SingletonServer::m_iNametagManager)
                SingletonServer::m_iNametagManager->init(getTeamName(1), getTeamName(2));   
            createPreStoredObjects();                                    
            break;

        case 4:      
             
             
            if (data)
                loadStat->setNextLoadPart(static_cast<NextLoadPart*>(data));
            break;

        case 7:      
            endLoadStats();
#if !DEDICATED
             
             
             
            if (!isDedicated())
            {
                ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(
                    classManager->getSingleton(std::string("SwiffHost")));
                host->setFlag7B8(false);                     
            }
#endif
            break;

        case 14:     
             
             
             
            m_byte1B0 = true;
            break;

        default:
            break;
        }
    }
}


 
 
 
void GameLogic::setTeamName(int team, const std::string& name)
/* RECON: different 33:26783 */ {
    m_teamNameMap[name] = team;
    m_teamNames[team] = name;
}


const std::string& GameLogic::getTeamName(int team)
/* RECON: different 33:15905 */ {
    std::map<int, std::string>::iterator it = m_teamNames.find(team);
    if (it == m_teamNames.end())
    {
        static const std::string ret;
        return ret;
    }

    return it->second;
}


int GameLogic::getTeamFromName(const std::string& name)
/* RECON: different 33:40109 */ {
    typedef std::map<std::string, int, NoCaseStringCompare> TeamNameMap;
    TeamNameMap* teamNameMap = reinterpret_cast<TeamNameMap*>(reinterpret_cast<char*>(this) + 0x3c);
    return teamNameMap->find(name)->second;
}


 
 
void GameLogic::endLoadStats()
{
    loadStat->unregisterLoadCallback();
    eventManager->postEvent(ECHud, 8, 0, 0.0f);                          
}


 
 
 
void GameLogic::createPreStoredObjects()
/* RECON: different 33:12878 */ {
    bool useCache = true;
    if (!settings->boolGet(std::string("GSUseObjectCache"), true))
        useCache = false;
    if (useCache)
    {
        m_startPreStoredNetID = io::networkManager->regressNetworkableIds();

        for (std::map<unsigned int, unsigned int>::iterator it = m_preStoredObjects.begin();
             it != m_preStoredObjects.end(); ++it)
        {
            world::IObjectTemplate* tmpl =
                world::objectTemplateManager->getTemplate(it->first);     
            unsigned int count = it->second;
            for (unsigned int n = 0; n < count; ++n)
                game->createAndDestroyObject(tmpl);
        }

        world::objectManager->destroyObjects();                           
        m_endPreStoredNetID = io::networkManager->regressNetworkableIds();
    }

     
    m_preStoredObjects.clear();
}


 
 
 
 
unsigned int GameLogic::getStartPreStoredNetID() const
{
    return m_startPreStoredNetID;                                        
}


unsigned int GameLogic::getEndPreStoredNetID() const
{
    return m_endPreStoredNetID;                                          
}


 
 
 
 
bool GameLogic::becomeSquadLeader(bool become)
{
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();

    if (become)
    {
        if (player && !player->getIsSquadLeader())
        {
            const int team = player->getTeam();
            const int squad = player->getSquadId();
            world::IPlayer* const leader = world::playerManager->getPlayerFromId(
                static_cast<ISquadManager*>(squadManager)->getSquadLeader(team, squad));
            if (leader && leader->getIsAIPlayer())
            {
                return static_cast<ISquadManager*>(squadManager)->setSquadLeader(
                    team, squad, player->getId(), false);
            }
        }
    }
    else if (player && player->getIsSquadLeader())
    {
        const int team = player->getTeam();
        const int squad = player->getSquadId();
        const int playerId = player->getId();
        return static_cast<ISquadManager*>(squadManager)->findNewSquadLeader(
            team, squad, playerId);
    }
    return false;
}



namespace {

 
inline bool weaponObjectIsSelectable(IBase* w)    /* RECON: unverified */ { return static_cast<world::IWeaponObject*>(w)->isSelectable(); }
inline bool weaponObjectIsUnselectable(IBase* w)  /* RECON: unverified */ { return static_cast<world::IWeaponObject*>(w)->isUnselectable(); }
inline bool weaponObjectGetWorksInWater(IBase* w) /* RECON: unverified */ { return static_cast<world::IWeaponObject*>(w)->getWorksInWater(); }
inline int  weaponObjectGetItemIndex(IBase* w)    /* RECON: unverified */ { return static_cast<world::IWeaponObject*>(w)->getItemIndex(); }


 
inline int itemObjectGetItemIndex(IBase* i)       /* RECON: unverified */ { return static_cast<world::IItemObject*>(i)->getItemIndex(); }

 
 
}


 
 
bool GameLogic::getIsSprintRequested(io::PlayerInput input, world::IObject* vehicle)
/* RECON: different 33:25596 */ {
    world::IPlayerControlObjectTemplate* pcoTemplate = 0;
    if (vehicle)
        pcoTemplate = static_cast<world::IPlayerControlObjectTemplate*>(
            vehicle->getTemplate()->queryInterface(world::IID_IPlayerControlObjectTemplate));

    bool sprint;
    if (!pcoTemplate || pcoTemplate->getVehicleCategory())
    {
        sprint = false;
        if (input.getValue(io::PIThrottle) > 0.0f &&
            (input.isPressed(io::PISprint) || input.isPressed(io::PIAltSprint)))
            sprint = true;
    }
    else
    {
        sprint = false;
        if (input.getValue(io::PIThrottle) > 0.0f && input.isPressed(io::PISprint))
            sprint = true;
    }
    return sprint;
}


 
void sendFireMessages(unsigned int fireMask,
                      world::IPlayer* player,
                      world::IObject* vehicle,
                      bool flag)
{
    if (fireMask & 1u)
    {
        player->setCurrentFiringButton(io::PIFire);
        vehicle->handleMessage(static_cast<world::TemplateMessage>(6), player, flag);
    }
    if (fireMask & 2u)
    {
        player->setCurrentFiringButton(io::PIAltFire);
        vehicle->handleMessage(static_cast<world::TemplateMessage>(6), player, flag);
    }
    if (fireMask & 4u)
    {
        player->setCurrentFiringButton(io::PIFlareFire);
        vehicle->handleMessage(static_cast<world::TemplateMessage>(6), player, flag);
    }
}



namespace {


 
 
 
inline unsigned long long inputMask(const io::PlayerInput& input)
/* RECON: unverified */ {
    return input.mappingFlags;
}


 
 
inline bool fireRateTraceArmed()
/* RECON: unverified */ {
    static int armed = -1;
    if (armed < 0)
        armed = std::getenv("BF2_TRACE_FIRERATE") ? 1 : 0;
    return armed != 0;
}


inline bool inputPressed(const io::PlayerInput& input, io::PlayerInputMap index)
/* RECON: unverified */ {
    if (!(inputMask(input) & (1ULL << index)))
        return false;
    return input.inputs[index] > 0.5f;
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
    IBase* weaponObject = static_cast<IBase*>(weapon->queryInterface(world::IID_IWeaponObject));
    if (!weaponObject)
        return false;
    return !weaponObjectIsUnselectable(weaponObject);                           
}


 
bool itemIndexSort(world::IObject* a, world::IObject* b)
/* RECON: unverified */ {
    IBase* ia = 0;
    if (a)
        ia = static_cast<IBase*>(a->queryInterface(world::IID_IItemObject));
    const int ka = itemObjectGetItemIndex(ia);                                  

    IBase* ib = 0;
    if (b)
        ib = static_cast<IBase*>(b->queryInterface(world::IID_IItemObject));
    return ka < itemObjectGetItemIndex(ib);                                     
}

}  

 
 
 

 
 
 
 
void GameLogic::selectWeapon(world::IPlayer* player, world::IObject* vehicle,
                             io::PlayerInput input, bool flag)
/* RECON: different 33:38456 */ {
     
    int itemIndex = -1;
    if      (inputPressed(input, io::PIWeaponSelect1)) itemIndex = 1;
    else if (inputPressed(input, io::PIWeaponSelect2)) itemIndex = 2;
    else if (inputPressed(input, io::PIWeaponSelect3)) itemIndex = 3;
    else if (inputPressed(input, io::PIWeaponSelect4)) itemIndex = 4;
    else if (inputPressed(input, io::PIWeaponSelect5)) itemIndex = 5;
    else if (inputPressed(input, io::PIWeaponSelect6)) itemIndex = 6;
    else if (inputPressed(input, io::PIWeaponSelect7)) itemIndex = 7;
    else if (inputPressed(input, io::PIWeaponSelect8)) itemIndex = 8;
    else if (inputPressed(input, io::PIWeaponSelect9)) itemIndex = 9;

     
    world::IObject* soldier = player->getDefaultVehicle();                      
    if (soldier && soldier->getTemplate()->getClassID() == world::CID_SoldierTemplate)
    {
        world::IObject* weapon =
            static_cast<world::Soldier*>(soldier)->getWeaponFromIndex(itemIndex);
        if (weapon)
        {
             
            const world::GenericFireArmTemplate* weaponTemplate =
                static_cast<const world::GenericFireArmTemplate*>(weapon->getTemplate());

            if (weaponTemplate->m_isGasMask)                                    
            {
                if (itemIndex != -1)
                {
#if !DEDICATED
                     
                    if (hudManager && hudManager->isCommanderShown())
                        return;
#endif
                    bool clearedTheOther = false;
                    if (player->getNightVision())                               
                    {
                        clearedTheOther = true;
                        player->setNightVision(false, true);                    
                    }
                    player->setIsGasMaskOn(!player->getIsGasMaskOn(),           
                                           clearedTheOther);
                }
                return;
            }

            if (weaponTemplate->m_isNightVision)                                
            {
                if (itemIndex != -1)
                {
                    bool clearedTheOther = false;
                     
                    if (player->getIsGasMaskOn() && player->isPlayerInNightMap())    
                    {
                        clearedTheOther = true;
                        player->setIsGasMaskOn(false, true);                    
                    }
                    player->setNightVision(!player->getNightVision(),           
                                           clearedTheOther);
                }
                return;
            }
        }
    }

     
    bool handWeaponActive = false;
    bool specialToggle    = false;
    world::IPlayerControlObject* pco = 0;

    if (vehicle)
    {
        if (vehicle->getTemplate()->getClassID() == world::CID_PlayerControlObjectTemplate)
        {
            world::IPlayerControlObject* vehiclePco = controlObjectAtOrAbove(vehicle);
            if (vehiclePco)
                specialToggle = vehiclePco->checkSpecialToggle(input);          

        }

        if (vehicle != player->getDefaultVehicle())
        {
            world::IObject* ownSoldier = player->getDefaultVehicle();
            world::IPlayerControlObject* soldierPco = controlObjectAtOrAbove(ownSoldier);
            if (soldierPco && ownSoldier &&
                ownSoldier->getTemplate()->getClassID() == world::CID_SoldierTemplate)
            {
                handWeaponActive =
                    static_cast<world::Soldier*>(ownSoldier)->hasHandWeaponActive();
                if (handWeaponActive)
                    pco = controlObjectAtOrAbove(player->getDefaultVehicle());
            }
        }
    }
    if (!handWeaponActive)
        pco = controlObjectAtOrAbove(vehicle);

     
    if (pco && pco->getIsUnderwater())                                          
    {
        world::IObject* held = pco->getActiveWeapon(0);                         
        if (held)
        {
            IBase* heldWeapon = static_cast<IBase*>(
                held->queryInterface(world::IID_IWeaponObject));
            if (heldWeapon &&
                !weaponObjectGetWorksInWater(heldWeapon) &&                     
                weaponObjectGetItemIndex(heldWeapon) != 1)                      
            {
                for (int i = 1; i <= 9; ++i)
                    if (switchToWeaponFromIndex(pco, player, vehicle, flag, i))
                        break;
            }
        }
    }

     
    if (itemIndex != -1)
    {
         
        if (fireRateTraceArmed())
        {
            std::fprintf(stderr,
                         "[FRTRACE] press p%d idx=%d pco=%d holdsSelectable=%d\n",
                         player->getId(), itemIndex, pco ? 1 : 0,
                         playerHoldsSelectableWeapon(effectiveControlObject(player)) ? 1 : 0);
            std::fflush(stderr);
        }

        if (!pco)
        {
            vehicle->handleMessage(static_cast<world::TemplateMessage>(11), player, flag);
            return;
        }
        if (!playerHoldsSelectableWeapon(effectiveControlObject(player)))
            switchToWeaponFromIndex(pco, player, vehicle, flag, itemIndex);
        return;
    }

     
    if (inputPressed(input, io::PIToggleWeapon) || specialToggle)
    {
        pco = handWeaponActive ? controlObjectAtOrAbove(player->getDefaultVehicle())
                               : controlObjectAtOrAbove(vehicle);
        if (!pco)
            return;
        if (playerHoldsSelectableWeapon(effectiveControlObject(player)))
            return;

        for (int slot = 0; slot <= 2; ++slot)
        {
            world::IObject* current = pco->getActiveWeapon(slot);               
            if (!current)
                continue;

             
             
            std::vector<world::IObject*>* weapons =
                static_cast<std::vector<world::IObject*>*>(pco->getWeapons(slot));    
            std::vector<world::IObject*> ordered(*weapons);
            std::sort(ordered.begin(), ordered.end(), itemIndexSort);

            std::vector<world::IObject*>::iterator at =
                std::find(ordered.begin(), ordered.end(), current);
            if (at == ordered.end())
            {
                 
                Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 3259, __FILE__)
                    << "Current weapon not found in weapon vector.";
                continue;
            }

            std::vector<world::IObject*>::iterator it = at + 1;
            if (it == ordered.end())
                it = ordered.begin();
            if (it == at)
                continue;                                                       

            bool found = false;
            for (;;)
            {
                IBase* candidate = 0;
                if (*it)
                    candidate = static_cast<IBase*>(
                        (*it)->queryInterface(world::IID_IWeaponObject));

                if (candidate &&
                    (weaponObjectIsSelectable(candidate) || specialToggle))      
                {
                     
                    const world::GenericFireArmTemplate* t =
                        static_cast<const world::GenericFireArmTemplate*>((*it)->getTemplate());
                    if (!t->m_isGasMask && !t->m_isNightVision)
                    {
                        found = true;
                        break;
                    }
                }

                ++it;
                if (it == ordered.end())
                    it = ordered.begin();
                if (it == at)
                    break;                                                      
            }

            if (found)
                pco->setActiveWeapon(*it, slot);                                
        }
        return;
    }

     
    if (inputPressed(input, io::PIToggleFireRate))
    {
         
        if (fireRateTraceArmed())
        {
            std::fprintf(stderr,
                         "[FRTRACE] press p%d PIToggleFireRate handWeapon=%d\n",
                         player->getId(), handWeaponActive ? 1 : 0);
            std::fflush(stderr);
        }

        if (handWeaponActive)
            player->getDefaultVehicle()->handleMessage(
                static_cast<world::TemplateMessage>(11), player, flag);
        else
            vehicle->handleMessage(static_cast<world::TemplateMessage>(11), player, flag);
    }
}



 
 
void GameLogic::setKit(int team, int kit,
                       const std::string& kitTemplate,
                       const std::string& soldierTemplate)
{
    std::map<int, std::string>::iterator k;
    const int key = kit + (team << 8);

    k = m_kits.find(key);
    if (k == m_kits.end())
        m_kits.insert(std::make_pair(key, kitTemplate));
    else
        k->second.assign(kitTemplate);                                   

    k = m_soldierSkins.find(key);
    if (k == m_soldierSkins.end())
        m_soldierSkins.insert(std::make_pair(key, soldierTemplate));
    else
        k->second.assign(soldierTemplate);
}


 
 
world::IObjectTemplate* GameLogic::getKitTemplate(int team, int kit)
/* RECON: different 33:12868 */ {
    const int key = kit + (team << 8);

    std::map<int, const world::IObjectTemplate*>::iterator c = m_kitTemplates.find(key);
    if (c != m_kitTemplates.end())
        return const_cast<world::IObjectTemplate*>(c->second);

    std::map<int, std::string>::iterator n = m_kits.find(key);
    if (n == m_kits.end())
    {
        char message[320];
        return 0;
    }

    const world::IObjectTemplate* t = world::objectTemplateManager->getTemplate(n->second);
    m_kitTemplates.insert(std::make_pair(key, t));                       
    return const_cast<world::IObjectTemplate*>(t);
}


 
 
std::string GameLogic::getKitTemplateString(int team, int kit)
{
    std::map<int, std::string>::iterator it = m_kits.find(kit + (team << 8));    
    if (it != m_kits.end())
        return it->second;
    return std::string("");
}


 
std::string GameLogic::getSoldierSkin(int team, int kit)
{
    std::map<int, std::string>::iterator it = m_soldierSkins.find(kit + (team << 8));    
    if (it != m_soldierSkins.end())
        return it->second;
    return std::string("");
}


 
 
 
void* GameLogic::getKits() const
{
    return const_cast<char*>(reinterpret_cast<const char*>(this)) + 0x1c;
}



 
 
 
 
int g_debugMissiles  = 0;                                    
namespace {
int g_debugReplenish = 0;                                    
}  


 
 
 
void GameLogic::playEffect(Vec3, const world::IObjectTemplate*, Vec3) /* RECON: different 33:64105 */ {}

 
 

 
int GameLogic::reportMapEntitlement(const char*, const char*, int) /* RECON: different 33:10511 */ { return 0; }



world::IObject* GameLogic::spawnObject(const std::string&, Vec3, Vec3) { return 0; }
int GameLogic::handleGameEventManagerEvent(world::IPlayer*, GameEvent*) { return 0; }
void GameLogic::checkPlayerTriggers(world::IPlayer*, world::IObject*, io::PlayerInput, bool) {}



 
world::IObject* GameLogic::spawnObject(const world::IObjectTemplate* objectTemplate,
                                       Vec3 position, Vec3 direction)
/* RECON: different 33:47998 */ {
    Vec3 localPosition = position;
    Vec3 localDirection = direction;
    return game->createObjectOnAllClients(objectTemplate, localPosition, localDirection,
                                          true, 0, 0);
}



void GameLogic::handleDrop(world::IObject*, world::IPlayer*, world::IObject*, bool) {}
void GameLogic::handlePickup(world::IObject*, world::IPlayer*, world::IObject*, bool) {}
void GameLogic::restartDemoPlayback()                       {}
void GameLogic::setHitIndicationThreshold(float)            {}
void GameLogic::suicide()                                   {}
void GameLogic::triggerSpecialGameEvent(SpecialGameEventType, void*) {}



 
 
void GameLogic::handleExplosion(Vec3 position, float radius, int material, float damage,
                                world::IPlayer* player, world::IArmorGLComp* ignoredArmor,
                                int team, world::IObject* weapon, world::IObject* vehicle,
                                float force, world::IObject* sourceProjectile,
                                world::IObject* affectedObject, float yMod,
                                bool canTK, bool includeSource)
{
    world::GameLogicExplosion::handleExplosion(position, radius, material, damage, player,
                                               ignoredArmor, team, weapon, vehicle, force,
                                               sourceProjectile, affectedObject, yMod,
                                               canTK, includeSource);
}



 
 
 
static bool finishKillPlayer(world::IPlayer*)
/* RECON: unverified */ {
    return true;
}



 
 
 
 
static inline world::IArmorGLComp* findVehicleArmor(world::IObject* object) // [CHOSEN, not recovered] helper for inlined armor traversal
/* RECON: unverified */ { // [CHOSEN, not recovered] helper scope chosen for lookup
    for (; object; object = object->getParent()) // [CHOSEN, not recovered] parent loop follows control lookup
    { // [CHOSEN, not recovered] scope for component lookup
        world::IArmorGLComp* const armor = static_cast<world::IArmorGLComp*>(object->getArmorComponent()); // [CHOSEN, not recovered] local name and downcast form
        if (armor) // [CHOSEN, not recovered] component test inside helper
            return armor; // [CHOSEN, not recovered] helper returns first component found
    } // [CHOSEN, not recovered] end of parent loop
    return 0; // [CHOSEN, not recovered] separate null result after traversal
} // [CHOSEN, not recovered] end of inline lookup

bool GameLogic::killPlayer(world::IPlayer* player, bool a4, bool a5) // [CHOSEN, not recovered] parameter names retained from reconstruction
{
    if (!player)
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Null player in killPlayer. Current players " << game->listPlayers(); // [CHOSEN, not recovered] removed diagnostic, text guessed
        return false;
    }

    player->setIsAlive(false);

    struct // [CHOSEN, not recovered] local structure for eight event bytes
    { // [CHOSEN, not recovered] local event declaration form
        int playerId; // [CHOSEN, not recovered] name for first four bytes
        bool flag; // [CHOSEN, not recovered] name for byte at offset four
    } payload; // [CHOSEN, not recovered] local name for event data
    payload.playerId = player->getId(); // [CHOSEN, not recovered] event field name and assignment form
    payload.flag = a5; // [CHOSEN, not recovered] event field name and assignment form

    if (isServer())
    {
        PostRemoteEvent* const event = // [CHOSEN, not recovered] separate local for remote event
            new PostRemoteEvent(ECNetwork, 10, false, &payload, sizeof(payload), 0.0f); // [CHOSEN, not recovered] symbolic category and payload size
        game->sendGameEventToAllConnected(event); // [CHOSEN, not recovered] retained send after truncated listing
    }
    eventManager->postEvent(ECGame, 8, &payload, 0.0f); // [CHOSEN, not recovered] local event data name chosen

    world::IObject* vehicle = player->getVehicle(); // [CHOSEN, not recovered] name for current vehicle
    world::IObject* const originalVehicle = vehicle; // [CHOSEN, not recovered] separate copy for later camera use
    if (vehicle && vehicle->getTemplate()->getClassID() == world::CID_LadderContainerTemplate) // [CHOSEN, not recovered] independent test using inline accessor
        owningPlayerControlObject(vehicle)->exit(); // [CHOSEN, not recovered] existing helper matches parent walk
    if (vehicle && vehicle->getTemplate()->getClassID() == world::CID_ZiplineContainerTemplate) // [CHOSEN, not recovered] independent test using inline accessor
        owningPlayerControlObject(vehicle)->exit(); // [CHOSEN, not recovered] existing helper matches parent walk

    while ((vehicle = player->getVehicle()) && vehicle != player->getFreeCamera()) // [CHOSEN, not recovered] assignment in loop condition
        game->exitVehicle(player, false, a4);

    player->setDefaultVehicle(0);

    if (*reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + 0x34) != GameStatus_EndGame // [CHOSEN, not recovered] raw access follows getGameStatus
        && !player->getFreeCameraEnabled()) // [CHOSEN, not recovered] combined status and camera checks
    {
        if (player->getCamera())
        {
            world::ICameraObject* const camera = player->getCamera(); // [CHOSEN, not recovered] name for repeated camera lookup
            camera->setViewMode(static_cast<world::CameraViewMode>(6), originalVehicle, false); // [CHOSEN, not recovered] cast for numeric camera mode
            const Mat4& transform = vehicle->getAbsoluteTransformation(); // [CHOSEN, not recovered] named reference keeps lookup order
            player->getVehicle()->setAbsoluteTransformation(transform); // [CHOSEN, not recovered] separated transformation read and write
        }
    }

    static_cast<Player*>(getPlayer(player))->m_fieldD8 = true; // [CHOSEN, not recovered] retained field name at proven offset

    const int status = *reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + 0x34); // [CHOSEN, not recovered] local name and getGameStatus access form
    if (status == GameStatus_EndGame || status == GameStatus_Restart) // [CHOSEN, not recovered] early return and symbolic status names
        return true; // [CHOSEN, not recovered] early return shares success path

    world::IArmorGLComp* const armor = findVehicleArmor(vehicle); // [CHOSEN, not recovered] inline lookup mirrors control object traversal
    if (armor)
    {
        world::IPlayer* const hitter = armor->getLastHitPlayer(); // [CHOSEN, not recovered] local name for last hitter
        if (hitter && hitter->getIsAlive() && player != hitter) // [CHOSEN, not recovered] combined last hitter tests
            player->setTracePlayerId(armor->getLastHitPlayer()->getId());
    }

    world::IObject* const soldier = player->getDefaultVehicle(); // [CHOSEN, not recovered] local name for default vehicle
    if (soldier && soldier->getTemplate()->getClassID() == world::CID_SoldierTemplate // [CHOSEN, not recovered] combined soldier tests using inline accessor
        && armor && !armor->isDestroyed()) // [CHOSEN, not recovered] combined armor and soldier tests
    {
        giveDamage(soldier, armor->getMaxHitPoints() + armor->getMaxWreckHitPoints() + 100000.0f, // [CHOSEN, not recovered] retained unlabelled damage addition constant
                   0, 0, 0, -1, 0, 0, Vec3(), Vec3(0.0f, 1.0f, 0.0f), -1, false, true, false); // [CHOSEN, not recovered] direct vector constructors avoid extra copies
        if (vehicle != soldier && vehicle->isObjectDestroyed()) // [CHOSEN, not recovered] combined destruction tests
            armor->fullDestroy();
    }
    return true;
}

 
 
bool GameLogic::close()                                     { return false; }
bool GameLogic::giveDamage(world::IObject*, float, world::IPlayer*,
                           std::list<WeakPtr<world::IPlayer> >*,
                           world::IObject*, int, world::IObject*,
                           world::IObject*, Vec3, Vec3, int,
                           bool, bool, bool)                { return false; }               
bool GameLogic::reSpawnPlayer(world::IPlayer*)              { return false; }             
bool GameLogic::selectSpawnGroup(world::IPlayer*, int)      { return false; }             
bool GameLogic::selectTeam(world::IPlayer*, int)            { return false; }             
 
 
 
bool GameLogic::switchToWeaponFromIndex(world::IPlayerControlObject* pco, world::IPlayer* player, // [CHOSEN, not recovered] placement with selection methods for register state
                                        world::IObject* vehicle, bool flag, int itemIndex)
/* RECON: different 33:33851 */ {
    bool switched = false;

    for (int slot = 0; slot <= 2; ++slot)
    {
        std::vector<world::IObject*>* weapons =
            static_cast<std::vector<world::IObject*>*>(pco->getWeapons(slot));      

        for (std::vector<world::IObject*>::iterator it = weapons->begin();
             it != weapons->end(); ++it)
        {
            world::IObject* weapon = *it;

            IBase* itemObject = 0;
            if (weapon)
                itemObject = static_cast<IBase*>(weapon->queryInterface(world::IID_IItemObject));

            IBase* weaponObject = 0;
            if (*it)                                        
                weaponObject = static_cast<IBase*>((*it)->queryInterface(world::IID_IWeaponObject));

            if (!itemObject || itemObjectGetItemIndex(itemObject) != itemIndex)     
                continue;
            if (!weaponObject || !weaponObjectIsSelectable(weaponObject))           
                continue;
            if (pco->getIsUnderwater() &&                                           
                !weaponObjectGetWorksInWater(weaponObject) &&                       
                itemIndex != 1)
                continue;

            if (pco->getActiveWeapon(slot) == *it)                                  
            {
                vehicle->handleMessage(static_cast<world::TemplateMessage>(11), player, flag);
            }
            else
            {
                pco->setActiveWeapon(*it, slot);                                    
                switched = true;
            }
        }
    }

    return switched;
}

void GameLogic::startupVoipClient()
/* RECON: different 33:35012 */ {
#if !DEDICATED
    if (isDedicated() || m_isVoipClientRunning || !m_voipEnabled || !bf2VoipClient)
        return;
    if (bf2VoipClient->startSession(m_voipServerAddress, m_voipServerPort, m_voipBFClientPort,
                                    m_voipQuality, true))                        
        m_isVoipClientRunning = true;
#endif
}

 
 
void GameLogic::doImpact(int materialA, int materialB,
                         world::MaterialCollisionType collisionType,
                         const Vec3& position, const Vec3& normal, const Vec3& direction,
                         world::IObject* objectA, world::IObject* objectB,
                         world::IProjectileObject* projectile,
                         world::CollisionFaceInfo* face, Vec3 effectRotation,
                         bool ignoreUnderWater)
{
    world::GameLogicCollision::doImpact(materialA, materialB, collisionType,
                                        position, normal, direction,
                                        objectA, objectB, projectile, face,
                                        effectRotation, ignoreUnderWater);
}

 
 
 
#if DEDICATED
void GameLogic::playCollisionEffect(Vec3, const world::IObjectTemplate*, Vec3, Vec3) /* RECON: different 33:56188 */ {}
#else
void GameLogic::playCollisionEffect(Vec3 position, const world::IObjectTemplate* effectTemplate,
                                    Vec3 up, Vec3 normal)
/* RECON: unverified */ {
    if (isDedicated())
        return;
    world::GameLogicCollision::playCollisionEffect(position, effectTemplate, up, normal);
}
#endif

 
 
 
float GameLogic::getHitIndicationThreshold()                { return 0.0f; }
float GameLogic::getTimeUntilRestartMap()                   { return 0.0f; }

 
 
int  GameLogic::getDebugMissiles()                          { return g_debugMissiles; }
void GameLogic::setDebugMissiles(int value)                 { g_debugMissiles = value; }
int  GameLogic::getDebugReplenish()                         /* RECON: different 33:32796 */ { return g_debugReplenish; }
void GameLogic::setDebugReplenish(int value)                /* RECON: different 33:64401 */ { g_debugReplenish = value; }

 
 
 
 
bool GameLogic::heal(world::IObject* object, float amount, world::IPlayer* player, // [CHOSEN, not recovered] parameter names and placement for register state
                     int materialA, int materialB, float* outAmount, bool queryOnly, // [CHOSEN, not recovered] argument names follow replenishAmmo
                     bool allowOwnVehicle) // [CHOSEN, not recovered] retained name for vehicle exception
{
    if (!isServer() && !queryOnly) // [CHOSEN, not recovered] combined guard follows replenishAmmo
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 2864).getStream() // [CHOSEN, not recovered] default function and stream follow replenishAmmo
            << "Can't heal from client!";
        return false;
    }
    if (!object) // [CHOSEN, not recovered] separate guard follows replenishAmmo
        return false;
    if (*reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + 0x34) != GameStatus_Playing) // [CHOSEN, not recovered] getGameStatus access and symbolic status
        return false;

    world::IArmorGLComp* const armor = findVehicleArmor(object); // [CHOSEN, not recovered] local name and existing traversal helper
    if (!armor)
        return false;

    if (!const_cast<world::IObjectTemplate*>(object->getTemplate())->queryImplementation(world::CID_SimpleObjectTemplate)) // [CHOSEN, not recovered] inline accessor and const cast
        return false;

    const float healAmount = // [CHOSEN, not recovered] named local for scaled amount
        static_cast<world::MaterialManager*>(world::materialManager) // [CHOSEN, not recovered] manager cast follows replenishAmmo
            ->getDamageMod(static_cast<unsigned int>(materialA), // [CHOSEN, not recovered] explicit material conversion follows replenishAmmo
                           static_cast<unsigned int>(materialB)) * amount; // [CHOSEN, not recovered] conversion and multiply order follow replenishAmmo
    if (healAmount <= 0.0f)
        return false;

    if (!allowOwnVehicle && player // [CHOSEN, not recovered] combined guard for vehicle exclusion
        && world::getRootParent(player->getVehicle()) == object // [CHOSEN, not recovered] root check within vehicle guard
        && object->getTemplate()->getClassID() != world::CID_SoldierTemplate) // [CHOSEN, not recovered] reloaded template through inline accessor
        return false;

    if (!queryOnly) // [CHOSEN, not recovered] output path as early return
    {
        if (outAmount)
            *outAmount = healAmount;
        return true;
    }

    world::ArmorGLCompTemplate* const armorTemplate = static_cast<world::ArmorGLCompTemplate*>( // [CHOSEN, not recovered] local name and component downcast
        object->getTemplate()->getComponentFromClassID(world::CID_ArmorGLCompTemplate)); // [CHOSEN, not recovered] reloaded template through inline accessor
    if (!armorTemplate)
        return false;
    if (armor->getHitPoints() > 0.0f || armorTemplate->getCanBeRepairedWhenWreck()) // [CHOSEN, not recovered] combined health and wreck condition
    {
        if (armor->getHitPoints() < armor->getMaxHitPoints()) // [CHOSEN, not recovered] nested comparison follows call order
            return true; // [CHOSEN, not recovered] separate return for damaged armor
    }
    return false; // [CHOSEN, not recovered] shared failure for repair checks
}

 
 
 
 
static inline void queryWeaponObject(world::IObject* object, world::IWeaponObject*& weapon) // [CHOSEN, not recovered] invented helper name and signature
/* RECON: unverified */ { // [CHOSEN, not recovered] invented helper scope
    weapon = static_cast<world::IWeaponObject*>(object->queryInterface(world::IID_IWeaponObject)); // [CHOSEN, not recovered] invented helper body
} // [CHOSEN, not recovered] end of invented helper

bool GameLogic::replenishAmmo(world::IObject* object, float amount, world::IPlayer* player,
                              int materialA, int materialB, float* outAmount, bool queryOnly)
{
    if (!isServer() && !queryOnly)                                        
    {
        Debug(DEBUGTYPE_6, "Game/GameLogic/GameLogic.cpp", 2918).getStream() // [CHOSEN, not recovered] getStream form instead of operator
            << "Can't repl from client!";
        return false;
    }
    if (!object) // [CHOSEN, not recovered] object and status tested separately
        return false;
    if (*reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + 0x34) != 1) // [CHOSEN, not recovered] raw access follows getGameStatus
        return false;

    const float maxReplenish = 100.0f; // [CHOSEN, not recovered] named limit set before the call
    const float wanted = // [CHOSEN, not recovered] separate local for unclamped amount
        static_cast<world::MaterialManager*>(world::materialManager)
            ->getDamageMod(static_cast<unsigned int>(materialA),
                           static_cast<unsigned int>(materialB)) * amount;
    const float replenish = wanted > maxReplenish ? maxReplenish : wanted; // [CHOSEN, not recovered] conditional form of the clamp
    if (replenish <= 0.0f)
        return false;

    bool anyTaken = false;
    world::IPlayerControlObject* const pco = owningPlayerControlObject(object); // [CHOSEN, not recovered] existing helper matches parent walk
    bool someoneElse = false;

    if (queryOnly)
    {
        if (pco && pco->getAmmoStatus() <= 14) // [CHOSEN, not recovered] ammo status test form unproven
            return true; // [CHOSEN, not recovered] ammo status test form unproven
        return false; // [CHOSEN, not recovered] ammo status test form unproven
    }

    if (pco)
    {
        typedef std::map<int, world::IPlayerControlObject*> PcoMap; // [CHOSEN, not recovered] local typedef name
        const PcoMap* const pcos = pco->getPcos(); // [CHOSEN, not recovered] const map keeps end in register
        PcoMap::const_iterator it(0); // [CHOSEN, not recovered] null start follows findBestTargetObject
        for (it = pcos->begin(); it != pcos->end(); ++it) // [CHOSEN, not recovered] statement form chosen, not recovered
        {
            if (it->second->getOccupingPlayer() != player) // [CHOSEN, not recovered] statement form chosen, not recovered
                someoneElse = true;
            const std::vector<world::IObject*>* const weapons = // [CHOSEN, not recovered] const vector like the const map
                static_cast<const std::vector<world::IObject*>*>(it->second->getWeapons()); // [CHOSEN, not recovered] const vector like the const map
            for (std::vector<world::IObject*>::const_iterator w = weapons->begin(); w != weapons->end(); ++w) // [CHOSEN, not recovered] const iterator over const vector
            {
                world::IWeaponObject* weapon; // [CHOSEN, not recovered] filled through helper reference
                queryWeaponObject(*w, weapon); // [CHOSEN, not recovered] invented helper, null branch order only
                if (!weapon)
                    continue;
                const float taken = replenish - weapon->reloadAmmoPercent(replenish, queryOnly); // [CHOSEN, not recovered] local name for the difference
                anyTaken = anyTaken || taken > 0.0f; // [CHOSEN, not recovered] statement form chosen, not recovered
            }
        }
    }

    if (outAmount)
    {
        if (player && someoneElse && (!pco || player->getTeam() == pco->getTeam()))    
            *outAmount = replenish;
        else
            *outAmount = 0.0f;
    }
    if (anyTaken) // [CHOSEN, not recovered] result returned through a test
        return true; // [CHOSEN, not recovered] result returned through a test
    return false; // [CHOSEN, not recovered] result returned through a test
}

 
 
 
bool world::ProjectileVsTargetPredicator::predicate(world::IObject* object)
{
    typedef world::object_detail::LayoutAccess L;
    if (world::getRootParent(object) == m_excluded)
        return false;
    if (world::getRootParent(object) == m_excluded2)
        return false;
    if ((L::flags(object) & m_flags) == 0)
        return false;
    world::IObject* const root = world::getRootParent(object);
    if (root && (L::flags(root) & m_rootExcludeFlags) != 0)
        return false;
    return true;
}

unsigned int world::ProjectileVsTargetPredicator::getFlags() const
{
    return m_flags;
}

bool world::ProjectileVsTargetPredicator::performCulling(world::IObject*)
{
    return true;
}

bool world::ProjectileVsTargetPredicator::predicateSurface(int surface)
{
    world::Material* const material = static_cast<world::MaterialManager*>(world::materialManager)
        ->getMaterialPtr(static_cast<unsigned int>(surface));             
    if (material->getIsSeeThrough())
        return false;
    return true;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:796 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:53672 std::operator+ */
