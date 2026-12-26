/* RECON: partial 33:1041 */ #line 1 "Game/Main/BF2EngineSetup.cpp"
 
 
#include <iostream>
#include "BF2EngineSetup.h"
#include "Game.h"      
#include "../../Core/PluginDll.h"
#include "BF2Engine.h"
#include "../../Core/IModule.h"              
#include "../../IO/Network/SocketManager.h"    
#include "../../IO/Network/NetworkManager.h"   
#include "../../Core/Modules.h"              
#include "../../Core/Module.h"               
#include "../../Core/ClassManager.h"
#include "../../IO/File/FileManager.h"
#include "../../Core/Ids.h"                  
#if !DEDICATED
#include "BF2ClientSeams.h"                  
#include "../../Menu/ClientConsoleModules.h"
#endif

namespace dice {
namespace hfe {

 
namespace world {
void setMaterialManager(unsigned int classId);
void setScoreManager(unsigned int classId);
}
void setSpawnManager(unsigned int classId);

namespace io {

 
 
extern const unsigned int CID_UnixFileSystem;        
extern const unsigned int CID_ZipArchiveHandler;     

class IFileSystem;
class IArchiveHandler;

// external-linkage copies so they can be used as SmartItf template arguments
extern const unsigned int IID_IFileSystemArg = IID_IFileSystem;
extern const unsigned int IID_IArchiveHandlerArg = IID_IArchiveHandler;


}  


}  
}  

#include <vector>

#include "../../Core/SmartItf.h"

namespace dice {
namespace hfe {

 
 
 
 
std::vector<IModule*> modules;

 
 
static IModule* s_lateModules[4];
#if defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR
 
static bool s_editorHud = false;
void setEditorHudModules(bool on) /* RECON: unverified */ { s_editorHud = on; }
#endif                

extern ClassManager* classManager;               

 
 
 
extern ai::AIInterfaceModule* aiInterfaceModule; 
extern ai::AIInterfaceModule* aiModule;

BF2EngineSetup::BF2EngineSetup(BF2Engine* engine)
    : m_engine(engine)
    , m_swiffPlayerDll(0)
    , m_unknown8(0)
    , m_aiInitialised(false)
/* RECON: different 33:43459 33:57386 */ {
}

BF2EngineSetup::~BF2EngineSetup()
{
    shutdownNetwork();
}

 
 
bool BF2EngineSetup::initModules()
/* RECON: different 33:56337 */ {
    modules.push_back(new Module());
    modules.push_back(new ModuleBF2());
    modules.push_back(new ModuleGame());
    modules.push_back(new ModuleGameLogic());
    modules.push_back(new MathModule());
    modules.push_back(new io::ModuleIO());
    modules.push_back(new io::FileModule());
#if !DEDICATED
    if (!isDedicated())                                                  
    {
        modules.push_back(new io::InputDX8Module());
    }
#endif
    modules.push_back(new world::Module());
    modules.push_back(new world::ObjectModule());
    modules.push_back(new world::ObjTemplPortalModule());
    modules.push_back(new ModuleNetworkables());
    modules.push_back(new world::ObjTemplBaseModule());
    modules.push_back(new tool::ModuleToolObject());
    modules.push_back(new world::PhysicsModule());
    modules.push_back(new animationTools::AnimModule());
    modules.push_back(new io::NetworkModule());
    modules.push_back(new BfSoundModule());
    modules.push_back(new world::BFMaterialSystemModule());
    modules.push_back(new world::ScoreSystemModule());
    modules.push_back(new world::GameLogicObjTemplBaseModule());
    modules.push_back(new world::GameLogicObjTemplFxModule());
    modules.push_back(new world::GameLogicObjTemplVehicleModule());
    modules.push_back(new world::GameLogicObjTemplBFModule());
    modules.push_back(new world::GameLogicCompModule());
    modules.push_back(new SpawnSystemModule());
#if !DEDICATED && !(defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR)
    if (!isDedicated())                                                  
    {
        modules.push_back(new world::HudCompModule());
        modules.push_back(new hud::HudConsoleModule());
        modules.push_back(new hud::ProfileConsoleModule());
    }
#endif
#if defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR
     
     
    if (s_editorHud)
    {
        modules.push_back(new world::HudCompModule());
        modules.push_back(new hud::HudConsoleModule());
    }
#endif
     
     
    for (int i = 0; i < (int)modules.size(); ++i)
        classManager->registerServer(modules[i]);

    classManager->setDefaultClass(IID_IMemoryPool, CID_MemoryPool);
#if defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR
     
     
    classManager->setSingletonClass("HeightmapCluster", world::CID_HeightmapClusterEditable);
#endif
#if !DEDICATED
    if (!isDedicated())                                                  
    {
        classManager->setSingletonClass("InputDeviceManager", 120508928u);    
        classManager->setSingletonClass("InputManager", 3139421003u);         
    }
#endif
    classManager->initSingletons();

     
     
    for (int i = 0; i < (int)modules.size(); ++i)
    {
        if (!modules[i]->init())
        {
            modules[i]->close();
            classManager->unregisterServer(modules[i]);
        }
    }

    setSpawnManager(CID_SpawnManager);
    world::setMaterialManager(0xC4AF);           
    world::setScoreManager(0xC4B9);              
    return true;
}

bool BF2EngineSetup::initFileSystem()
/* RECON: different 33:13703 */ {
    SmartItf<io::IFileSystem,     &io::IID_IFileSystemArg>     fileSystem;
    SmartItf<io::IArchiveHandler, &io::IID_IArchiveHandlerArg> archiveHandler;

     
#if defined(_WIN32)
    if (fileSystem.create(io::CID_Win32FileSystem))
#else
    if (fileSystem.create(io::CID_UnixFileSystem))
#endif
        io::fileManager->setBaseSystem(fileSystem);

    if (archiveHandler.create(io::CID_ZipArchiveHandler))
        io::fileManager->addArchiveHandler(archiveHandler);

    return true;                                 
}

bool BF2EngineSetup::initNetwork()
{
    io::NetworkManager* nm = new io::NetworkManager();    
    io::networkManager = nm;                              
    if (!nm)
        return false;
    return io::setSocketManager() != 0;
}

bool BF2EngineSetup::initAI()
/* RECON: different 33:32722 */ {
    if (!aiInterfaceModule)
    {
        aiInterfaceModule = new ai::AIInterfaceModule();   
        classManager->registerServer(aiInterfaceModule);
    }
    if (!aiInterfaceModule)
        return false;

    if (aiInterfaceModule->init())
    {
        m_aiInitialised = true;
        return true;
    }

    aiInterfaceModule->close();
    classManager->unregisterServer(aiInterfaceModule);
    aiInterfaceModule->release();
    aiInterfaceModule = 0;
    m_aiInitialised = false;
    return false;
}

 
 
void BF2EngineSetup::shutdownAI()
/* RECON: different 33:63859 */ {
    if (aiModule)
        aiModule->reset();              

    m_aiInitialised = false;                     
}

 
 
 
bool BF2EngineSetup::initSwiff()
{
#if !DEDICATED
    if (isDedicated())
        return true;
    m_swiffPlayerDll = LoadLibraryBf("SwiffPlayer.dll");
    return m_swiffPlayerDll != 0;
#else
    return true;
#endif
}
void BF2EngineSetup::shutdownSwiff()
{
#if !DEDICATED
     
    if (m_swiffPlayerDll)
    {
        FreeLibraryBf(m_swiffPlayerDll, "no name");
        m_swiffPlayerDll = 0;
    }
#endif
}

 
 
bool BF2EngineSetup::initLateModules()
/* RECON: different 33:29965 */ {
    for (int i = 0; s_lateModules[i]; ++i)
        classManager->registerServer(s_lateModules[i]);

    for (int i = 0; s_lateModules[i]; ++i)
    {
        if (!s_lateModules[i]->init())                   
        {
            s_lateModules[i]->close();                   
            classManager->unregisterServer(s_lateModules[i]);
            s_lateModules[i]->release();                 
            s_lateModules[i] = 0;
        }
    }
    return true;
}

 
 
bool BF2EngineSetup::initConsole()
{
    return true;
}

 
 
bool BF2EngineSetup::initRenderer()
/* RECON: different 33:15605 */ {
    BF2Render* renderer = m_engine->bf2Render;           
    if (!renderer)
        return false;
#if !DEDICATED
    return renderer->init();                             
#else
     
    return false;
#endif
}

 
bool BF2EngineSetup::shutdownModules()
/* RECON: different 33:23754 */ {
    shutdownNetwork();
    m_engine->closeLog();                

     
     
    if (aiInterfaceModule)
    {
        aiInterfaceModule->close();                      
        aiInterfaceModule->release();                    
        classManager->unregisterServer(aiInterfaceModule);
        aiInterfaceModule = 0;
        m_aiInitialised = false;
    }

    int count = 0;
    while (s_lateModules[count])
        ++count;

    for (int i = count - 1; i >= 0; --i)
    {
        if (!s_lateModules[i])
            continue;

        s_lateModules[i]->close();
        s_lateModules[i]->release();
        classManager->unregisterServer(s_lateModules[i]);
        s_lateModules[i] = 0;
    }

    for (int i = (int)modules.size() - 1; i >= 0; --i)
    {
        if (!modules[i])
            continue;

        modules[i]->close();
        modules[i]->release();
        classManager->unregisterServer(modules[i]);
        modules[i] = 0;
    }

     
     
     
    modules.clear();

    return true;
}

 
 
 
void BF2EngineSetup::shutdownNetwork()
{
    io::shutdownSocketManager();

    if (io::networkManager)
    {
        delete io::networkManager;               
        io::networkManager = 0;
    }
}

 
}  
}  
static int stub_end(int*) /* RECON: stub 33:1051 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:22906 dice::hfe::SmartItf::create */
/* RECON: missing 33:37606 dice::hfe::SmartItf::create */
