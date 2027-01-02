/* RECON: partial 33:1031 */ #line 1 "Game/Main/BF2Engine.cpp"
 
 
 

#include "BF2Engine.h"
#include "ModRestartPolicy.h"
#if defined(_WIN32)
#include <windows.h>
#endif
#include "../PunkBuster/PbGlue.h"
#include "../PunkBuster/PbAvailability.h"    
#include "PerformanceLogging.h"              
#include "BF2EngineSetup.h"
#include "BF2Log.h"                          
#include "BF2Console.h"                      
#include "IFSMoviePlayer.h"                  
#include "../../Menu/ISwiffHost.h"           
#include "../../IO/Input/Input.h"            
#include "../../Core/System.h"               
#include "../../Core/EventManager.h"         
#include "../../Core/IProfilerClient.h"      
#include "../../Core/DebugDraw.h"            
#include "../../Core/ClassManager.h"
#include "../../Core/SettingsRepostitory.h"
#include "../../Core/SystemInfo.h"           
                                             
#include "../../Core/DebugCounterManager.h"  
#include "../IModInfo.h"                     
#include "../SingletonServer.h"
#include "../../IO/File/FileChangeManager.h"  
#include "../IGame.h"                        
#include "../ControlSettings.h"              
#include "../GlobalSettings.h"               
#include "../IGameServer.h"
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
#include "../../Platform/macOS/Warmup.h"    
#include "../../Platform/macOS/HitchTrace.h"  
#endif                  
#include "../IGameClient.h"
#include "../IGameLogic.h"                   
#include "../../Core/Thread.h"               
#include "Game.h"                            
#include "../../IO/SettingsManager.h"        
#include "../../IO/Console/Console.h"        
#include "../../IO/File/FileManager.h"       
#include "../Objects/IObject.h"              
#include "StatusMonitor.h"                   
#include "../../Core/LoadStat.h"
#include "../GameServer/ServerSettings.h"
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../Scene/Object/ObjectManager.h"         
#include "../../Animation/BoneAnimation/RagDollTemplate.h"    
#include "../Python/PythonHost.h"            
                                             
                                             
#include "../../Core/StringUtil.h"                 
#include "../../Core/Registry.h"
#include "../../IO/Localization/ExcelLexicon.h"
#include "../Utility/SimpleParser.h"
#include "../MatchMaking/OnlineProvider.h"   
#include "../Objects/Game/SupplyDropManager.h"    
#include "../MapList.h"                      
#include "../Utility/Vars.h"                 
#include "../../IO/TickCalculator.h"
#include "Demo.h"                            
#include "../../Scene/Object/PlayerManager.h"  
#include "../Objects/IPlayer.h"               
#include "../Objects/IObjectTemplate.h"      
#include "../Objects/ICameraObject.h"        
#if !DEDICATED
#include "../VoipClient/BF2VoipClient.h"      
#include "../../Menu/HudWidescreen.h"
#endif

#include <list>
#include <string>
#if !defined(_WIN32)
#include <unistd.h>
#endif
#include <sstream>       
#include <numeric>       
#include <cmath>         
#include <utility>       

#include "../DemoRecorder/DemoConfig.h"      
#include "BF2.h"                             
#include "BF2FrameInterpolator.h"            
#if !DEDICATED
#include "../../RendMisc/IRenderView.h"
#include "../../RendMisc/IRenderer.h"
#include "../HudInformationLayer.h"
#include "../Objects/Fx/PersistentExplosionEffectManager.h"
#endif
#include "../../Sound/BfSound.h"
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
#include "../../Sound/SoundEngine/BfSoundEngine.h"    
#endif             
#include "../../IO/Input/Input.h"            
#include <ctime>                             
#include <cctype>                            
#include <map>
#include <cstring>                           
#include <cstdio>                            
#include <cstdlib>                           
#if !DEDICATED
#include "BF2ClientSeams.h"                  
#include "../../AI/AIInterface/AIInstance.h"    
#include "../LocalProfileManager.h"         
#include "../ProfileManager.h"              
#include "../../Menu/BF2HudManager.h"        
#if !DEDICATED
#include "../../Geom/GeometryTemplateManager.h"    
#endif
#include <cstdio>
#include <cstdlib>
#include "../../Core/Ids.h"                  
#include "BF2Window.h"                       
#include "../../Menu/IMenuLogic.h"           
#include "../../Sound/BfSound/MusicPlayer.h"
#include "../../IO/Input/PlayerInput.h"      
#if defined(_WIN32)
#include <shellapi.h>                        
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
 
#include "../../Platform/Host/ClientHost.h"
#include "../../Platform/macOS/MacSystem.h"
#include "../../Platform/macOS/ClientPaths.h"
#include <unistd.h>
#endif
#endif

#if !DEDICATED && (defined(_WIN32) || defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
#include "../../Platform/InputScript.h"      
#include <cctype>
#include <cstdio>
#include <map>
#endif

#include <cctype>

namespace {
 
bool HandleCommandHookPB(const char* command, int length)
/* RECON: different 33:44504 */ {
    if (length < 3 || std::toupper(command[0]) != 'P' || std::toupper(command[1]) != 'B' || command[2] != '_')
        return false;
    if (length >= 6 && std::toupper(command[3]) == 'S' && std::toupper(command[4]) == 'V' && command[5] == '_') {
        PbServerTrapConsole(const_cast<char*>(command), length);
        return true;
    }
#if !DEDICATED
    PbClientTrapConsole(const_cast<char*>(command), length);
#endif
    return true;
}
}  

 
void openAlCreditNotice();
void oggVorbisCreditNotice();
void pcreCreditNotice();
void pmeCreditNotice();
void zlibCreditNotice();

namespace dice {
namespace hfe {

 
class ISettingsRepostitory { public: static void createSingleton(); };
 
extern BF2Engine* bf2Engine;

 
 
 
class CheckServerAliveThread : public Thread
{
public:
    explicit CheckServerAliveThread(BF2Engine*);
    virtual void run();                              

private:
      BF2Engine* m_engine;
      int        m_lastTouchedCount;       
      bool       m_firstCheck;             
};

 
 
bool BF2Engine::getMenuActive() const
{
#if DEDICATED
    return false;                                        
#else
    return menuLogic != 0;                               
#endif
}

 
 
#if DEDICATED
 
#define BF2_HOST_TRACE_SITE(step, value) ((void)0)
#endif

bool BF2Engine::isMoviePlaying() const
/* RECON: unverified */ {
#if DEDICATED
    return false;
#else
    return moviePlayer != 0;
#endif
}

 
CheckServerAliveThread::CheckServerAliveThread(BF2Engine* engine)
    : m_engine(engine)
    , m_lastTouchedCount(0)
    , m_firstCheck(true)
{
}

 
 
void CheckServerAliveThread::run()
{
    struct ScopedLock
    {
        Mutex* m_mutex;
        explicit ScopedLock(Mutex& mutex) : m_mutex(&mutex) { m_mutex->lock(); }
        ~ScopedLock() { m_mutex->unlock(); }
    };

    for (;;)
    {
        {
            ScopedLock lock1(m_engine->mutex1);
            if (m_engine->byteC4)
                return;
        }

        m_engine->mutex2.lock();
        const int touched = m_engine->getTouchedServerCount();
        m_engine->mutex2.unlock();
#if defined(_WIN32)
         
         
        if (IsDebuggerPresent())
            m_firstCheck = true;
#endif
        if (!m_firstCheck && m_lastTouchedCount == touched)
            *static_cast<volatile unsigned int*>(0) = 0xDEADBEEF;
        m_lastTouchedCount = touched;
        m_firstCheck = false;
        g_system->sleep(30000);
    }
}

 
void bf2ExitCallback(void*);                     
 
 
void atIncLoadCallback();                        
void atIncLoadCallback()
{
    if (bf2Engine)
    {
#if !DEDICATED
         
         
        if (!isDedicated())
            return;
#endif
        bf2Engine->markAsStillRunning();
    }
}
extern EventManager*         eventManager;    
extern SettingsRepostitory*  settings;        
                                              
extern IProfilerClient*      profilerClient;
extern ClassManager*         classManager;    
extern System*               g_system;        
                                              
                                              
                                              
extern ServerSettings*       serverSettings;

 
 
 
extern IGame*                game;
extern IGameLogic*           gameLogic;       

 
 
extern EventManager*         frameEventManager;

namespace io { extern OldConsole* mainConsole; }

 
 
namespace world { extern ObjectManager* objectManager; }
namespace world { extern ObjectTemplateManager* objectTemplateManager; }

 
extern const unsigned int IID_IGame;
extern const unsigned int IID_IGameServer;
extern const unsigned int IID_IGameClient;
extern const unsigned int CID_GameServer;
extern const unsigned int CID_GameClient;
extern const unsigned int CID_ServerGameLogic;
extern const unsigned int CID_ClientGameLogic;

 
 
IGameLogic* setGameLogic(unsigned int classId);

 
 
extern DebugDraw* debugDraw;    

 
 
 
extern IBase* debugCounterManager;

namespace world {
extern PlayerManager* playerManager;    
}

 
 
 
 
namespace memory { void nextVisualFrame(); }

 
 
namespace memory { void nextVisualFrame() { } }    

namespace io { extern IBase* inputManager; extern IBase* inputDeviceManager; }    
#if !DEDICATED
extern Mat4 g_demoTraceCameraMatrix;     
extern bool g_demoTraceCameraValid;
#endif

namespace {
#if !DEDICATED
 
 
 
void musicTraceSite(const char* site)
/* RECON: unverified */ {
    static int armed = -1;
    if (armed < 0) armed = std::getenv("BF2_TRACE_MUSIC") ? 1 : 0;
    if (armed) { std::fprintf(stderr, "[MUSIC] event 0 from %s\n", site); std::fflush(stderr); }
}
#if defined(__APPLE__)
 
 
 
void hostTrace(const char* step, int value)
/* RECON: unverified */ {
    static int armed = -1;
    if (armed < 0) armed = std::getenv("BF2_HOST_TRACE") ? 1 : 0;
    if (armed) { std::fprintf(stderr, "[host] %s %d\n", step, value); std::fflush(stderr); }
}
#define BF2_HOST_TRACE_SITE(step, value) hostTrace(step, static_cast<int>(value))
#else
#define BF2_HOST_TRACE_SITE(step, value) ((void)0)
#endif
#if defined(__APPLE__) || defined(BF2_LINUX_CLIENT)
 
 
 
 
 
void playTraceTick()
/* RECON: unverified */ {
    static int armed = -1;
    if (armed < 0) armed = std::getenv("BF2_PLAY_TRACE") ? 1 : 0;
    if (!armed || !world::playerManager)
        return;
    static double last = 0.0;
    const double now = static_cast<double>(std::clock()) / CLOCKS_PER_SEC;
    if (now - last < 1.0 && last != 0.0)
        return;
    last = now;
    int alive[3] = { 0, 0, 0 }, total[3] = { 0, 0, 0 };
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        const int team = (*it)->getTeam();
        if (team < 0 || team > 2) continue;
        ++total[team];
        if ((*it)->getIsAlive()) ++alive[team];
    }
    char sound[256] = "sound=none";
    if (g_soundEngine && g_soundEngine->isInitialized())
    {
        const SoundStats* st = static_cast<const SoundStats*>(g_soundEngine->getStats());
        if (st)
            snprintf(sound, sizeof sound, "sound=on provider=\"%s\" playing=%d waiting=%d sources=%d maxVoices=%d",
                          st->providerInfo ? st->providerInfo : "", st->playing, st->waiting, st->sources, st->maxVoices);
    }
    else if (g_soundEngine)
        snprintf(sound, sizeof sound, "sound=not-initialized");
    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();
    if (!player)
    {
        std::fprintf(stderr, "[PLAY] no local player; players t1 %d/%d t2 %d/%d; %s\n",
                     alive[1], total[1], alive[2], total[2], sound);
         
         
        if (game && game->isPlayingDemo())
        {
            if (IGameClient* client = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient)))
            {
                const int followed = client->demoGetCurrentPlayerId();
                const bool freeFlying = client->demoIsFreeFlying();
                float fpos[3] = { 0, 0, 0 };
                int followedAlive = -1;
                std::string followedName = "-";
                if (world::IPlayer* target = followed >= 0 ? world::playerManager->getPlayerFromId(followed) : 0)
                {
                    followedAlive = target->getIsAlive() ? 1 : 0;
                    followedName = target->getName();
                    if (world::IObject* vehicle = target->getVehicle())
                    {
                        world::IObject* root = world::getRootParent(vehicle);
                        const Vec3& p = (root ? root : vehicle)->getAbsolutePosition();
                        fpos[0] = p.x; fpos[1] = p.y; fpos[2] = p.z;
                    }
                }
                 
                 
                float cam[3] = { 0, 0, 0 }, camInv[3] = { 0, 0, 0 };
#if !DEDICATED
                if (g_demoTraceCameraValid)
                {
                    const float* m = g_demoTraceCameraMatrix.m;
                    cam[0] = m[12]; cam[1] = m[13]; cam[2] = m[14];
                    for (int k = 0; k < 3; ++k)
                        camInv[k] = -(m[12] * m[k * 4 + 0] + m[13] * m[k * 4 + 1] + m[14] * m[k * 4 + 2]);
                }
#endif
                 
                const char* hudName = "-";
#if !DEDICATED
                if (g_hudInformationLayer)
                    if (const char** slot = static_cast<HudInformationLayer*>(g_hudInformationLayer)
                                                ->getStringByName("DemoPlayerNameString"))
                        hudName = *slot ? *slot : "(null)";
#endif
                std::fprintf(stderr, "[PLAY] demo free=%d follow=%d followAlive=%d followPos=%.2f/%.2f/%.2f "
                                     "cam=%.2f/%.2f/%.2f camInv=%.2f/%.2f/%.2f hudName=%s| followName=%s\n",
                             freeFlying ? 1 : 0, followed, followedAlive, fpos[0], fpos[1], fpos[2],
                             cam[0], cam[1], cam[2], camInv[0], camInv[1], camInv[2], hudName, followedName.c_str());
            }
        }
        std::fflush(stderr);
        return;
    }
    const char* vehicleName = "-";
    float pos[3] = { 0, 0, 0 };
    if (world::IObject* vehicle = player->getVehicle())
    {
        world::IObject* root = world::getRootParent(vehicle);
        if (vehicle->getTemplate()) vehicleName = vehicle->getTemplate()->getName().c_str();
        const Vec3& p = (root ? root : vehicle)->getAbsolutePosition();
        pos[0] = p.x; pos[1] = p.y; pos[2] = p.z;
    }
    float fwd[3] = { 0, 0, 0 };
    if (world::ICameraObject* camera = player->getCamera())
    {
        const Mat4& m = camera->getTransformation(0.0f);
        fwd[0] = m.m[8]; fwd[1] = m.m[9]; fwd[2] = m.m[10];
    }
    std::fprintf(stderr, "[PLAY] alive=%d manDown=%d team=%d vehicle=%s pos=%.1f/%.1f/%.1f fwd=%.2f/%.2f/%.2f "
                         "players t1 %d/%d t2 %d/%d; %s\n",
                 player->getIsAlive() ? 1 : 0, player->getIsManDown() ? 1 : 0, player->getTeam(), vehicleName,
                 pos[0], pos[1], pos[2], fwd[0], fwd[1], fwd[2], alive[1], total[1], alive[2], total[2], sound);
    std::fflush(stderr);
}

 
 
 
 
 
namespace frametrace {
enum Section { Pre, Update, Script, Objects, Render, Tail, Count };
static int  s_armed = -1;
static std::chrono::steady_clock::time_point s_mark, s_frameStart, s_windowStart;
static double s_sum[Count], s_frameMax, s_frameSum;
static int    s_frames, s_ticks;
inline bool armed()
/* RECON: unverified */ {
    if (s_armed < 0) s_armed = (std::getenv("BF2_FRAME_TRACE") ? 1 : 0) | (bf2hitch::enabled() ? 2 : 0);
    return s_armed != 0;
}
inline void begin()
/* RECON: unverified */ {
    if (!armed()) return;
    s_frameStart = s_mark = std::chrono::steady_clock::now();
    if (s_windowStart.time_since_epoch().count() == 0) s_windowStart = s_frameStart;
}
inline void mark(Section s)
/* RECON: unverified */ {
    if (!armed()) return;
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(now - s_mark).count();
    s_sum[s] += ms;
    if (s_armed & 2) bf2hitch::section(s, ms);
    s_mark = now;
}
inline void end(int ticks, bool inGame)
/* RECON: unverified */ {
    if (!armed()) return;
    mark(Tail);
    if (s_armed & 2) bf2hitch::frame(inGame);
    if (!(s_armed & 1)) return;
    const double ms = std::chrono::duration<double, std::milli>(s_mark - s_frameStart).count();
    s_frameSum += ms;
    if (ms > s_frameMax) s_frameMax = ms;
    ++s_frames;
    s_ticks += ticks;
    const double window = std::chrono::duration<double>(s_mark - s_windowStart).count();
    if (window < 1.0) return;
    const double n = s_frames ? s_frames : 1;
    std::fprintf(stderr, "[FRAME] %s fps=%.1f mean=%.1fms max=%.1fms ticks=%d | pre %.1f update %.1f script %.1f "
                         "objects %.1f render %.1f tail %.1f\n",
                 inGame ? "game" : "menu", s_frames / window, s_frameSum / n, s_frameMax, s_ticks,
                 s_sum[Pre] / n, s_sum[Update] / n, s_sum[Script] / n, s_sum[Objects] / n, s_sum[Render] / n,
                 s_sum[Tail] / n);
    std::fflush(stderr);
    for (int i = 0; i < Count; ++i) s_sum[i] = 0.0;
    s_frameMax = s_frameSum = 0.0;
    s_frames = s_ticks = 0;
    s_windowStart = s_mark;
}
}  
#define BF2_FRAME_MARK(s) frametrace::mark(frametrace::s)
#endif
#if !DEDICATED && (defined(_WIN32) || defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
 
 
bool scriptQuery(const char* target, float viewPos[3], float viewFwd[3], float targetPos[3])
/* RECON: unverified */ {
    if (!world::playerManager)
        return false;
    world::IPlayer* self = world::playerManager->getLocalHumanPlayer();
    if (!self || !self->getIsAlive())
        return false;
    world::ICameraObject* camera = self->getCamera();
    if (!camera)
        return false;
    const Mat4& m = camera->getTransformation(0.0f);
    for (int i = 0; i < 3; ++i) { viewPos[i] = m.m[12 + i]; viewFwd[i] = m.m[8 + i]; }
    float x, y, z;
    if (std::sscanf(target, "%f/%f/%f", &x, &y, &z) == 3)
    {
        targetPos[0] = x; targetPos[1] = y; targetPos[2] = z;
        return true;
    }
    const std::string kind(target);
    if (kind.compare(0, 5, "tmpl:") == 0 && world::objectManager)
    {
         
        std::string names = "," + kind.substr(5) + ",";
        for (__typeof__((names).begin()) ir12_5669=(names).begin(), er12_5669=(names).end(); ir12_5669!=er12_5669; ++ir12_5669) if (bool fr12_5669=false) {} else for (char& c=*ir12_5669; !fr12_5669; fr12_5669=true) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        float bestT = 1e30f;
        bool foundT = false;
        std::map<unsigned int, world::IObject*>& all = world::objectManager->getAllObjectsFromGrid();
        for (std::map<unsigned int, world::IObject*>::iterator it = all.begin(); it != all.end(); ++it)
        {
            world::IObject* o = it->second;
            if (!o || o->getParent() || !o->getTemplate())
                continue;
            std::string n = "," + o->getTemplate()->getName() + ",";
            for (__typeof__((n).begin()) ir10_6247=(n).begin(), er10_6247=(n).end(); ir10_6247!=er10_6247; ++ir10_6247) if (bool fr10_6247=false) {} else for (char& c=*ir10_6247; !fr10_6247; fr10_6247=true) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (names.find(n) == std::string::npos)
                continue;
            const Vec3& pos = o->getAbsolutePosition();
            const float dx = pos.x - viewPos[0], dy = pos.y - viewPos[1], dz = pos.z - viewPos[2];
            const float d = dx * dx + dy * dy + dz * dz;
            if (d < bestT)
            {
                bestT = d; foundT = true;
                targetPos[0] = pos.x; targetPos[1] = pos.y + 1.0f; targetPos[2] = pos.z;
            }
        }
        return foundT;
    }
    const int team = self->getTeam();
    float best = 1e30f;
    bool found = false;
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* p = *it;
        if (p == self || !p->getIsAlive() || !p->getVehicle())
            continue;
        if ((kind == "enemy" && p->getTeam() == team) || (kind == "friend" && p->getTeam() != team))
            continue;
        if (kind != "enemy" && kind != "friend" && kind != "player")
            return false;
        world::IObject* root = world::getRootParent(p->getVehicle());
        const Vec3& pos = (root ? root : p->getVehicle())->getAbsolutePosition();
        const float dx = pos.x - viewPos[0], dy = pos.y - viewPos[1], dz = pos.z - viewPos[2];
        const float d = dx * dx + dy * dy + dz * dz;
        if (d < best)
        {
            best = d; found = true;
            targetPos[0] = pos.x; targetPos[1] = pos.y + 1.2f; targetPos[2] = pos.z;    
        }
    }
    return found;
}
const bool s_scriptQueryRegistered = (inputscript::setScriptQuery(&scriptQuery), true);
#endif
bool s_menuMusicHold        = true;     
bool s_cursorShown          = true;     
bool s_activateMenuOnFrame1 = true;     

 
 
 
void restoreMenuPause(int& state)
/* RECON: unverified */ {
    if (game)
    {
        if (state < 0)
            return;
        if (game->isPlayingDemo())                                   
        {
            if (IBase* client = static_cast<IBase*>(game->queryInterface(IID_IGameClient)))
                static_cast<IGameClient*>(client)->setPause(state != 0);
        }
        else if (gameLogic)
        {
            gameLogic->setPause(state != 0);                         
            state = -1;
            return;
        }
    }
    state = -1;
}

 
void updateMenuPause(int& state, bool menuUp)
/* RECON: unverified */ {
    if (!game) { restoreMenuPause(state); return; }
    IBase* client = static_cast<IBase*>(game->queryInterface(IID_IGameClient));    
    if (!game) { restoreMenuPause(state); return; }                  
    if (!gameLogic || !unresolvedGlobalA33C08)
    {
        if (!client || !game->isPlayingDemo())
        {
            restoreMenuPause(state);
            return;
        }
    }
    const bool playingDemo = game->isPlayingDemo();
    bool wantPause;
    if (menuUp && (!gameLogic || gameLogic->getGameStatus() != 2))   
        wantPause = true;
    else
        wantPause = playingDemo && client && static_cast<IGameClient*>(client)->isDemoAtEnd();      
    if (wantPause == (state >= 0))
        return;                                                      
    if (!wantPause)
    {
        restoreMenuPause(state);
        return;
    }
    if (playingDemo)
    {
        state = static_cast<IGameClient*>(client)->getPause() ? 1 : 0;    
        static_cast<IGameClient*>(client)->setPause(true);                
    }
    else
    {
        state = gameLogic->getPause() ? 1 : 0;                       
        gameLogic->setPause(true);                                   
    }
}

 
 
 
void applyProfileNameSettings()
/* RECON: unverified */ {
    IBase* lpm = classManager->getSingleton("LocalProfileManager");
    IBase* pm  = classManager->getSingleton("ProfileManager");
    IBase* gs  = classManager->getSingleton("GlobalSettings");
    std::string name;
    if (!static_cast<IProfileManager*>(pm)->getUniqueNick(name))
        name = static_cast<ILocalProfileManager*>(lpm)->getName();
    settings->stringSet("GSPlayerNameNoClanTag", name);                     
    IGlobalSettings* globalSettings = static_cast<IGlobalSettings*>(gs);    
    if (globalSettings->getNamePrefix().empty())
    {
        settings->stringSet("GSPlayerName", name);
        settings->stringSet("GSPlayerClanTag", std::string(""));
    }
    else
    {
        settings->stringSet("GSPlayerClanTag", globalSettings->getNamePrefix());
        settings->stringSet("GSPlayerName", globalSettings->getNamePrefix() + " " + name);    
    }
}
#endif  
}  

 
 
#if defined(_WIN32) && !DEDICATED && !(defined(BF2_IMAGE_EDITOR) && BF2_IMAGE_EDITOR)
#  define BF2_ENGINE_INSTANCE_MUTEX 1
#else
#  define BF2_ENGINE_INSTANCE_MUTEX 0
#endif
SingleInstanceGuard::SingleInstanceGuard()
    : isFirstInstance(false)
/* RECON: unverified */ {
#if BF2_ENGINE_INSTANCE_MUTEX
    handle = CreateMutexA(0, 0, "Battlefield2_Instance_Mutex");
    isFirstInstance = GetLastError() != ERROR_ALREADY_EXISTS;       
#elif defined(_WIN32) && !DEDICATED
    handle = 0;                                                      
    isFirstInstance = true;
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
    lockFd = macos::acquireClientInstanceLock();
    isFirstInstance = lockFd >= 0;
#endif
}

SingleInstanceGuard::~SingleInstanceGuard()
/* RECON: unverified */ {
#if BF2_ENGINE_INSTANCE_MUTEX
    ReleaseMutex(handle);                                            
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
    if (lockFd >= 0)
        close(lockFd);
#endif
}
#undef BF2_ENGINE_INSTANCE_MUTEX

BF2Engine::BF2Engine(BF2* bf2Ptr)
    : bf2(bf2Ptr)                        
    , bf2EngineSetup(0)                  
    , window(0)                          
    , bf2Console(0)                      
    , bf2Render(0)                       
    , frameInterpolator(0)               
    , statusMonitor(0)                   
                                         
    , frameTime(0.0f)                    
    , framesIndex(0)                     
    , dword3C(0)                         
    , dword40(0)                         
    , quitNextFrameFlag(false)           
    , menuActive(true)                   
    , byte51(false)                      
    , byte52(true)                       
    , byte53(true)                       
    , dword54(0)                         
    , bf2Log(0)                          
    , byte5C(false)                      
    , lockFPS(100)                       
    , byte64(false)                      
    , dword6C(0)                         
    , byte70(true)                       
    , performanceLogging(0)              
    , byte78(false)                      
    , double7C(-1.0)                     
    , dword84(0)                         
    , dword88(0)
    , dword8C(0)
    , dword90(0)
    , qword94(0)
    , dword9C(0)
    , dwordA0(0)
    , dwordA4(-1)                        
    , musicPlayer(0)                     
    , dwordB0(0)                         
                                         
                                         
    , checkServerAliveThread(0)          
    , byteC4(false)                      
    , touchedServerCount(0)              
    , instanceGuard(new SingleInstanceGuard())    
    , savedPauseState(new int(-1))       
/* RECON: different 33:29041 33:48087 */ {
     
     
    tickCalculator = new TickCalculator(10, 30.0f);        
    demo           = new Demo();                           
    classManager   = new ClassManager();                   

     
    openAlCreditNotice();
    oggVorbisCreditNotice();
    pcreCreditNotice();
    pmeCreditNotice();
    zlibCreditNotice();

     
    bf2Engine = this;                                      

     
    frames.resize(100, 0.0f);

#if !DEDICATED
     
     
     
    hudManager  = 0;                                          
    dwordF0     = 0;
    moviePlayer = 0;
    time(&sessionStartTime);                                  
#endif
}

 
 
 
static bool s_parsingProcessArguments = false;

bool BF2Engine::init(const std::string& commandLine)
/* RECON: different 33:22400 */ {
    bf2Log = new BF2Log();                               

    ISettingsRepostitory::createSingleton();
    initDefaultSettings();

    s_parsingProcessArguments = true;
    const bool parsed = parseParameters(commandLine);
    s_parsingProcessArguments = false;
    if (!parsed)
        return false;

#if !DEDICATED
    hud::widescreen::configureMod(settings->stringGet("GSModDirectory", "mods/bf2"));

     
     
     
     
    if (!instanceGuard->isFirstInstance)
    {
        if (!settings->boolGet("GSAllowMultipleInstances", false))     
            return false;
    }
#endif

    bf2EngineSetup = new BF2EngineSetup(this);           
    bf2Console     = new BF2Console();                   
    if (isDedicated())                                   
        lockFPS = 60;                                    

     
     
    if (!systemInfo()->getIsDebuggerInstalled() && !isDedicated())    
        Vars::setValue("hack-ignore-asserts", "0");

#if !DEDICATED
    if (!isDedicated())                                  
    {
        frameInterpolator = new BF2FrameInterpolator();                        
        hudManager = new hud::BF2HudManager();                                
         
         
         
         
        {
            SingletonRegInfo sri = { std::string("HudManager"), reinterpret_cast<IBase**>(&hudManager), 0, 0, 4 };
            classManager->registerSingleton(sri);                              
        }
         
         
        bf2VoipClient = new BF2VoipClient();
        {
            SingletonRegInfo sri = { std::string("Bf2VoipClient"), reinterpret_cast<IBase**>(&bf2VoipClient), 0, 0, 4 };
            classManager->registerSingleton(sri);                              
        }
    }
#endif

    if (!bf2EngineSetup->initModules())                  
    {                                                    
        bf2EngineSetup->shutdownModules();               
        return false;
    }

    initSettingsRepostitory();

     
     
    if (!isDedicated())
        static_cast<io::IInputManager*>(io::inputManager)->registerInputFilter(this);

     
    eventManager->registerEventHandler((EventCategory)5,  this, 0);
    eventManager->registerEventHandler((EventCategory)10, this, 0);
    frameEventManager->registerEventHandler((EventCategory)10, this, 0);
    eventManager->registerEventHandler((EventCategory)11, this, 0);

     
    if (!demo || !eventManager || !eventManager->registerEventHandler((EventCategory)2, demo, 100))
    {
        Debug(DEBUGTYPE_6, "Game/Main/BF2Engine.cpp", 767)
            << "Failed to register Demo as event handler for ECHud.";
    }

#if !DEDICATED
    if (!isDedicated())                                  
    {
        window    = new BF2Window();                     
        bf2Render = new BF2Render(this);                 
    }
#endif

    if (!bf2EngineSetup->initLateModules())              
    {
        bf2EngineSetup->shutdownModules();
        return false;
    }

    if (!initEngine())
    {
        shutdownEngine();
        return false;
    }

     
     
     
    if (!isDedicated() && !m_playerName.empty())
        settings->stringSet("GSPlayerName", m_playerName);           


    io::mainConsole->setExitCallBack(bf2ExitCallback, this);

     
     
     
     
    if (settings->boolGet("GSFileChangeMonitor", false))     
        io::fileChangeManager->setEnable(true);              

     
     
    if (!isDedicated())
    {
        static_cast<io::IInputManager*>(io::inputManager)->setPlayerControlMap(std::string("defaultPlayerInputControlMap"));
        static_cast<io::IInputManager*>(io::inputManager)->setGameControlMap(std::string("defaultGameControlMap"));
    }


    io::mainConsole->loadCommandHistory("Logs/BfCommandHistory.con");    

     
    if (!isDedicated())
    {
        io::mainConsole->run("Settings/Sound.con", "", "", "", "", "", "", "", "", io::Console::ignoredString_);
        io::mainConsole->run("Menu/MenuSounds.con", "", "", "", "", "", "", "", "", io::Console::ignoredString_);
    }

    io::mainConsole->runFullAccess("Init.con", "", "", "", "", "", "", "", "",
                                   io::Console::ignoredString_);    

     
    PbServerInitialize();
    io::mainConsole->setHandleCommandHook(HandleCommandHookPB);

    debugDraw = new DebugDraw;                       

    if (isDedicated() && !checkServerAliveThread)        
    {
        checkServerAliveThread = new CheckServerAliveThread(this);    
        if (checkServerAliveThread)
        {
             
             
             
             
            checkServerAliveThread->start("CheckServerAliveThread", (Thread::Priority)2);
        }
         
         
         
        loadStat->registerAtIncLoadCallback(atIncLoadCallback);
    }

    return true;
}

#if !DEDICATED
namespace {
 
 
void shutdownGeometryTemplates(IBase* manager)
/* RECON: unverified */ {
    static_cast<geom::IGeometryTemplateManager*>(manager)->clear();
}
}  
#endif

 
 
namespace
{
class ScopedMutexLock // [CHOSEN, not recovered] invented helper class
{
public:
    explicit ScopedMutexLock(Mutex& mutex) : m_mutex(&mutex)
    /* RECON: unverified */ {
        m_mutex->lock();
    }

    ~ScopedMutexLock()
    /* RECON: unverified */ {
        m_mutex->unlock();
    }

private:
    Mutex* m_mutex;
};
}

bool BF2Engine::shutdown()
{
     
     
    if (checkServerAliveThread)
    {
        {
            ScopedMutexLock lock(mutex1);
            byteC4 = true;
        }
                                         

        checkServerAliveThread->stop();              
                                                     
                                                     
        if (checkServerAliveThread)
            delete checkServerAliveThread;           

        byteC4 = false;
        checkServerAliveThread = 0;
    }

     
     
    operator delete(debugDraw);                      

     
     
     
    if (!demo || !eventManager || !eventManager->unregisterEventHandler((EventCategory)2, demo))
    {
        Debug(DEBUGTYPE_6, "Game/Main/BF2Engine.cpp", 882).getStream()
            << "Failed to unregister Demo as event handler for ECHud.";
    }

     
    io::mainConsole->saveCommandHistory("Logs/BfCommandHistory.con");    
    io::settingsManager->save("Settings/Usersettings.con", io::VariableSet(0));    

     
     
     
    eventManager->unregisterEventHandler((EventCategory)5,  this);
    eventManager->unregisterEventHandler((EventCategory)10, this);
    frameEventManager->unregisterEventHandler((EventCategory)10, this);
    eventManager->unregisterEventHandler((EventCategory)11, this);

    shutdownGame(true);                  

#if !DEDICATED
     
     
     
    delete musicPlayer;
    musicPlayer = 0;
#endif

     
     
     
    world::IObject* terrain =
        world::objectManager->getObjectFromNameHash("mainTerrain");      
    if (terrain)
        terrain->release();                                             

    world::objectTemplateManager->deleteAll(false);                     

#if !DEDICATED
     
     
    if (g_geometryTemplateManager)
        shutdownGeometryTemplates(g_geometryTemplateManager);
#endif

     
     
    world::SupplyDropManager::Instance();
    world::SupplyDropManager::Release();

#if !DEDICATED
     
     
     
    if (hudManager)
    {
        delete hudManager;
        hudManager = 0;
    }

     
    if (bf2VoipClient)
        bf2VoipClient->shutdown();
#endif

    shutdownSettingsRepostitory();       
    shutdownEngine();

    return true;
}

namespace
{
// Same layout as the BF2Engine members byte78 to dwordA0, which the original clears through one base pointer.
struct PerformanceCounters // [CHOSEN, not recovered] invented helper type, base pointer proven
{
    void reset() // [CHOSEN, not recovered] invented helper name, store order proven
    /* RECON: unverified */ {
        flag00 = false; // [CHOSEN, not recovered] guessed member name, store proven
        double04 = -1.0; // [CHOSEN, not recovered] guessed member name, store proven
        dword0C = 0; // [CHOSEN, not recovered] guessed member name, store proven
        dword10 = 0; // [CHOSEN, not recovered] guessed member name, store proven
        dword14 = 0; // [CHOSEN, not recovered] guessed member name, store proven
        dword18 = 0; // [CHOSEN, not recovered] guessed member name, store proven
        qword1C = 0; // [CHOSEN, not recovered] guessed member name, store proven
        dword24 = 0; // [CHOSEN, not recovered] guessed member name, store proven
        dword28 = 0; // [CHOSEN, not recovered] guessed member name, store proven
    }

    bool               flag00; // [CHOSEN, not recovered] type taken from byte78
    double             double04; // [CHOSEN, not recovered] type taken from double7C
    int                dword0C; // [CHOSEN, not recovered] type taken from dword84
    int                dword10; // [CHOSEN, not recovered] type taken from dword88
    int                dword14; // [CHOSEN, not recovered] type taken from dword8C
    int                dword18; // [CHOSEN, not recovered] type taken from dword90
    unsigned long long qword1C; // [CHOSEN, not recovered] type taken from qword94
    int                dword24; // [CHOSEN, not recovered] type taken from dword9C
    int                dword28; // [CHOSEN, not recovered] type taken from dwordA0
};
}

void BF2Engine::shutdownGame(bool activateMenuAfter) // [CHOSEN, not recovered] place in the file, for register state
/* RECON: different 33:15993 */ {
    if (!game)
        return;

    if (performanceLogging)
    {
        delete performanceLogging;
        performanceLogging = 0;

        reinterpret_cast<PerformanceCounters*>(&byte78)->reset(); // [CHOSEN, not recovered] stands for a nested member's reset
    }

    g_system->setSimulationRate(100);

    if (demo)
        demo->stop(game);

    eventManager->postEvent((EventCategory)5, 6, 0, 0.0f);

    if (quitNextFrameFlag)
        deactivateMenu();

    if (game)
    {
        game->shutdown();
        BF_ASSERT(classManager); // [CHOSEN, not recovered] removed diagnostic, text guessed
        classManager->unregisterSingleton("Game");
        game = 0;
    }

    if (gameLogic)
    {
        gameLogic->release();
        gameLogic = 0;
    }

    const char* levelSingletons[] = { "Terrain", "HeightMap", 0 };
    for (const char* const* name = levelSingletons; *name; ++name)
    {
        BF_ASSERT(classManager); // [CHOSEN, not recovered] removed diagnostic, text guessed
        if (classManager->getSingleton(*name))
            classManager->unregisterSingleton(*name);
    }

#if !DEDICATED
    settings->boolSet("MNCommandLine", false);
    mapList->clear(false);
    mapList->save();
    if (activateMenuAfter && !quitNextFrameFlag && !byte51)
        activateMenu(0);
#endif
}

 
 
namespace io {

inline void SettingsManagerBase::registerVar(const std::string& name, const int& defaultValue,
                                             bool archive, VariableSet set)
/* RECON: unverified */ {
    if (registerUserVar(name, archive, set))
    {
        if (!settings->intExists(name))
            settings->intSet(name, defaultValue);
        m_intDefaults.insert(std::make_pair(name, defaultValue));
        m_intUnknown.insert(name);
    }
}

inline void SettingsManagerBase::registerVar(const std::string& name, const unsigned int& defaultValue,
                                             bool archive, VariableSet set)
/* RECON: unverified */ {
    if (registerUserVar(name, archive, set))
    {
        if (!settings->U32Exists(name))
            settings->U32Set(name, defaultValue);
        m_U32Defaults.insert(std::make_pair(name, defaultValue));
        m_U32Unknown.insert(name);
    }
}

inline void SettingsManagerBase::registerVar(const std::string& name, const bool& defaultValue,
                                             bool archive, VariableSet set)
/* RECON: unverified */ {
    if (registerUserVar(name, archive, set))
    {
        if (!settings->boolExists(name))
            settings->boolSet(name, defaultValue);
        m_boolDefaults.insert(std::make_pair(name, defaultValue));
        m_boolUnknown.insert(name);
    }
}

inline void SettingsManagerBase::registerVar(const std::string& name, const float& defaultValue,
                                             bool archive, VariableSet set)
/* RECON: unverified */ {
    if (registerUserVar(name, archive, set))
    {
        if (!settings->floatExists(name))
            settings->floatSet(name, defaultValue);
        m_floatDefaults.insert(std::make_pair(name, defaultValue));
        m_floatUnknown.insert(name);
    }
}

inline void SettingsManagerBase::registerVar(const std::string& name, const std::string& defaultValue,
                                             bool archive, VariableSet set)
/* RECON: unverified */ {
    if (registerUserVar(name, archive, set))
    {
        if (!settings->stringExists(name))
            settings->stringSet(name, defaultValue);
        m_stringDefaults.insert(std::make_pair(name, defaultValue));
        m_stringUnknown.insert(name);
    }
}

}

void BF2Engine::initDefaultSettings()
{
                                                          
                                                          
    settings->boolSet("GSMenu", false);                     
                                                            
    settings->stringSet("GSModDirectory",   "mods/bf2");    
    settings->stringSet("GSLevelDirectory", "Levels/");     

     
    io::settingsManager->registerVar("GSPerfLogAtPlayerCount",       30u,   true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSUseObjectCache",             true,  true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSInterpolationTime",          100u,  true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSExtrapolationTime",          1200u, true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSDefaultLatencyCompensation", 0.1f,  true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSUseLatencyCompensation",     false, false, io::VariableSet(0));
    io::settingsManager->registerVar("GSUseClientSidePrediction",    true,  false, io::VariableSet(0));
    io::settingsManager->registerVar("GSDebugBitStream",             false, false, io::VariableSet(0));
    io::settingsManager->registerVar("GSPlayerName",                 std::string("DefaultPlayerName"), true, io::VariableSet(0));

     
     
    settings->intSet("GSViewDistance", 850);                
                                                            
    settings->boolSet("GSLoadObfuscated", true);            
                                                            

     
     
     
     
     
     
    io::settingsManager->registerVar("GSFullScreen",                 true,  false, io::VariableSet(0));
    io::settingsManager->registerVar("GSExtrapolateFrame",           false, true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSShowNetGraph",               false, true,  io::VariableSet(0));
    io::settingsManager->registerVar("GSClPunkBuster",               false, true,  io::VariableSet(0));

     
     
     
}

 
 
bool BF2Engine::parseParameters(const std::string& commandLine)
/* RECON: different 33:67395 */ {
     
     
#if DEDICATED && defined(_WIN64)
     
     
    std::string aiDll("aidll.dll");
#elif DEDICATED
    std::string aiDll("AIDLL_w32ded.dll");
#else
    std::string aiDll("aidll.dll");         
#endif
#if !defined(_WIN32)
    aiDll = "aidll.so";                       
                                              
                                              
#endif

     
     
    bool isServer              = true;    
     
     
    bool dedicated             = DEDICATED != 0;  
    bool useAI                 = false;   
    bool useEffectTextureAtlas = true;    
    int  renderPath            = 3;       
    int  deviceType            = 1;       
    int  deviceBehavior        = 80;      
     
     
    std::string joinAddress;              
    std::string loadLevel;                


    std::string cmd(commandLine);             
    this->commandLine.assign(commandLine);    
                                              
    if (cmd.length() != 0)
    {
        SimpleParser parser('+');    
        parser.add( 57, "help",                   "Displays this help");
        parser.add( 58, "?",                      "Same as +help");
        parser.add(  0, "dedicated",              "Start in dedicated server mode");
        parser.add(  1, "multi",                  "Allow starting multiple BF2 instances");
        parser.add(  8, "config",                 "Sets path to the ServerSettings.con file to use");
        parser.add( 71, "rsconfig",               "Sets path to the ReservedSlots.con file to use");
        parser.add(  9, "mapList",                "Sets the path to the MapList.con file to use");
         
         
         
        parser.add( 67, "pbPath",                 "Set the path to use for PunkBuster on multi-instance configurations (defaults to {install_dir}/pb");
        parser.add(  2, "joinServer",             "Join a server by ip address or hostname");
        parser.add( 66, "port",                   "specifies the network port to be used");
        parser.add(  5, "password",               "Set the server password when joining a server");
        parser.add( 46, "modPath",                "Set the mod path (default mods/bf2)");
        parser.add(  6, "checkForAvailablePatch", "");
        parser.add(  7, "checkForPatch",          "");
        parser.add( 13, "ai",                     "");
        parser.add( 20, "fullscreen",             "Start game in full screen mode");
        parser.add( 14, "wx",                     "Position game window on the screen at certain x-position");
        parser.add( 15, "wy",                     "Position game window on the screen at certain y-position");
        parser.add( 16, "szx",                    "Set resolution witdth");    
        parser.add( 17, "szy",                    "Set resolution height");
        parser.add( 21, "noSound",                "Start game without sound");
        parser.add( 70, "restart",                "Used when restarting executable.");
        parser.add( 72, "skipDXCheck",            "Skips DirectX version check. Use with caution.");
        parser.add( 48, "noStatusMonitor",        "Start game without status monitor screen");
        parser.add( 39, "demo",                   "Sets the con-file with demo options");
        parser.add( 11, "loadLevel",              "Set the level to load");
        parser.add(  4, "playerName",             "Set the player name");
        parser.add( 61, "playerPassword",         "Set the player password");
        parser.add( 65, "playNow",                "use playnow functionality");
        parser.add(  3, "hostServer",             "");
        parser.add( 10, "lowPriority",            "Run the game with slightly lower priority");
        parser.add( 45, "gameMode",               "Sets the game mode.");
        parser.add( 44, "maxPlayers",             "Sets max players.");
        parser.add( 59, "ranked",                 "Allows gamespy snapshot sending");
        parser.add( 73, "dropDynamicSpawns",      "Don't re-add dynamic spawn groups as round (re)starts.");
#if defined(__APPLE__) && !DEDICATED
         
         
        parser.add( 74, "warmupLevel",            "Host the level locally, build its shaders, then quit (setup)");
#endif
         
         
         
         
        parser.add( 91, "onlineProviderConfig",   "Read the online service provider from this JSON file");
#if !DEDICATED
         
         
        parser.add( 78, "tutorialMessages",       "Show tutorial messages this session (0 or 1; default: profile)");
#endif

         
        std::list<std::pair<int, std::string> > keyList;         
        if (parser.parseString(cmd, keyList))                    
        {
            for (std::list<std::pair<int, std::string> >::const_iterator it = keyList.begin();
                 it != keyList.end(); ++it)
            {
                const std::string& value = it->second;           

                switch (it->first)                               
                {
                case 0:      
                    dedicated = true;
                    break;

                case 1:      
                     
                     
                     
                    settings->boolSet("GSAllowMultipleInstances", atoi(value.c_str()) != 0);
                    break;

                case 2:      
                    isServer = false;
                    joinAddress.assign(value);
                    break;

                case 3:      
                    if (value.compare("1") == 0)
                        isServer = true;
                    break;

                case 4:      
                    m_playerName.assign(value);
                    break;

                case 5:      
                    settings->stringSet("GSPassword", value);
                    break;

                case 8:      
                    serverSettings->m_configFile.assign(value);  
                    break;

                case 9:      
                    mapList->m_configFile.assign(value);         
                    break;

                case 11:     
                    if (value.compare("") != 0)                  
                        loadLevel.assign(value);
                    break;

                case 13:     
                    if (value.compare("1") == 0)
                        useAI = true;
                    break;

                case 14:     
                    Vars::set("opt-window-x", value);
                    break;

                case 15:     
                    Vars::set("opt-window-y", value);
                    break;

                case 16:     
                    settings->intSet("GSWindowSizeX", atoi(value.c_str()));
                    break;

                case 17:     
                    settings->intSet("GSWindowSizeY", atoi(value.c_str()));
                    break;

                case 20:     
#if defined(__APPLE__) && !DEDICATED
                    if (bf2warmup::active())                         
                        break;
#endif
                    settings->boolSet("GSFullScreen", atoi(value.c_str()) != 0);
                    break;

                case 21:     
                             
                    Vars::set("opt-nosound", value);
                    break;

#if !DEDICATED
                case 35:     
                             
                             
                    if (value == "1")
                    {
                         
                         
                        setLightmapRenderingNode(true);
                    }
                    break;
#endif

                case 39:     
                    settings->stringSet("GSDemo", value);
                    setMenuActive(false);
                    isServer = false;
                    break;

                case 44:     
                             
                             
                    settings->intSet("GSMaxNrOfPlayers", atoi(value.c_str()));
                    settings->intSet("GSCommandLineMaxNrOfPlayers", atoi(value.c_str()));
                    break;

                case 45:     
                    settings->stringSet("GSGameMode", value);
                    settings->stringSet("GSCommandLineGameMode", value);
                    break;

                case 46:     
                    settings->stringSet("GSModDirectory", value);
                    break;

                case 48:     
                             
                             
                    settings->boolSet("GSStatusMonitor", atoi(value.c_str()) == 0);
                    break;

                case 57:     
                case 58:     
                             
                             
                             
                    parser.showHelp("BF2.exe");
                    return false;

                case 59:     
                             
                    settings->boolSet("GSRanked", true);
                    break;

                case 61:     
                    settings->stringSet("GSPlayerPassword", value);
                    break;

                case 65:     
                    settings->intSet("playNow", atoi(value.c_str()));
                    break;

                case 66:     
                    settings->intSet("GSPort", atoi(value.c_str()));
                    break;

                case 67:     
                    settings->stringSet("GSPunkBusterPath", value);
                    break;

                case 70:     
                             
                    settings->boolSet("skipMovies", true);
                    break;

                case 71:     
                    reservedSlots->setConfigFile(value);         
                    break;

                case 72:     
                    settings->boolSet("GSSkipDXCheck", true);
                    break;

                case 73:     
                    settings->boolSet("dropDynamicSpawns", true);
                    break;

#if defined(__APPLE__) && !DEDICATED
                case 74:     
                             
                             
                    if (value.compare("") != 0)
                    {
                        loadLevel.assign(value);
                        isServer = true;
                        bf2warmup::configure(value);
                         
                         
                         
                         
                         
                         
                        settings->boolSet("GSFullScreen", false);
                    }
                    break;
#endif

                case 91:     
                             
                             
                             
                             
                             
                             
                {
                    if (!s_parsingProcessArguments)
                    {
                        std::fprintf(stderr, "+onlineProviderConfig: ignored outside the process command line\n");
                        std::fflush(stderr);
                        break;
                    }
                    std::string error;
                    if (onlineProvider::hasRedirect())
                        error = "given more than once";
                    else
                        onlineProvider::loadConfigFile(value, error);
                    if (!error.empty())
                    {
                        std::fprintf(stderr, "+onlineProviderConfig \"%s\": %s\n", value.c_str(), error.c_str());
                        std::fflush(stderr);
                        return false;
                    }
                    break;
                }

#if !DEDICATED
                case 78:  
                          
                          
                          
                          
                    if (value != "0" && value != "1") {
                        std::fprintf(stderr, "+tutorialMessages: expected 0 or 1\n");
                        std::fflush(stderr);
                        return false;
                    }
                    settings->boolSet("GSCommandLineShowTutorialMessages", value == "1");
                    break;
#endif
                 
                 
                default:
                    break;
                }
            }
        }
    }

     
     
     
    if (s_parsingProcessArguments)
    {
        onlineProvider::prepareGameSpySdk();
        if (!isDedicated())
        {
            std::fprintf(stderr, "%s\n", onlineProvider::describe().c_str());
            std::fflush(stderr);
        }
    }

     
     
     
     
    if (serverSettings->m_configFile.empty())
        serverSettings->m_configFile =
            settings->stringGet(std::string("GSModDirectory"), std::string("mods/bf2"))
            + std::string("/settings/serversettings.con");

    if (reservedSlots->getConfigFile().empty())
        reservedSlots->setConfigFile(
            settings->stringGet(std::string("GSModDirectory"), std::string("mods/bf2"))
            + std::string("/settings/reservedSlots.con"));

    if (mapList->m_configFile.empty())
        mapList->m_configFile =
            settings->stringGet(std::string("GSModDirectory"), std::string("mods/bf2"))
            + std::string("/settings/maplist.con");

     
     
    settings->boolSet("GSIsServer", isServer);
     
     
     
    isServer = settings->boolGet("GSIsServer", true);
    settings->boolSet("GSDedicated", dedicated);
#if !DEDICATED
    setDedicated(dedicated);                                      
                                                                  
                                                                  
#endif

     
    if (isDedicated())
        Vars::set("opt-nosound", "1");

    settings->intSet("GSRenderPath", renderPath);
    settings->intSet("GSDeviceType", deviceType);
    settings->intSet("GSDeviceBehavior", deviceBehavior);
    settings->boolSet("GSUseEffectTextureAtlas", useEffectTextureAtlas);

     
     
    if (isServer)
    {
        settings->stringSet("GSJoinAddress", std::string(""));    
        settings->stringSet("GSLoadLevel", loadLevel);
    }
    else
    {
        settings->stringSet("GSJoinAddress", joinAddress);
    }

    settings->stringSet("AIDLL", aiDll);                          
                                                                  
    settings->boolSet("UseAI", useAI);

    return true;                                                  
                                                                  
                                                                  
                                                                  
}

 
 
namespace
{
// Same layout as SingletonRegInfo, which has no constructor in its shared header.
struct GameRegInfo // [CHOSEN, not recovered] stands for a SingletonRegInfo constructor
{
    GameRegInfo(const std::string& aName, IBase** aInstance, unsigned int aIid, unsigned int aClassId, int aFlags) // [CHOSEN, not recovered] invented helper constructor
        : name(aName), instance(aInstance), iid(aIid), classId(aClassId), flags(aFlags)
    /* RECON: unverified */ {
    }

    operator const SingletonRegInfo&() const /* RECON: unverified */ { return *reinterpret_cast<const SingletonRegInfo*>(this); } // [CHOSEN, not recovered] invented conversion to registered type

    std::string  name;
    IBase**      instance;
    unsigned int iid;
    unsigned int classId;
    int          flags;
};

inline BF2Log* getLog(BF2Log* log) /* RECON: unverified */ { return log; } // [CHOSEN, not recovered] stands for an inline log accessor
inline const std::string& getServerIP(const ServerSettings* s) /* RECON: unverified */ { return s->m_serverIP; } // [CHOSEN, not recovered] stands for an inline settings accessor
}




bool BF2Engine::startGame(bool noAutoJoin, bool startFromMenu)
                                                                  
                                                                  
/* RECON: different 33:48260 */ {
    bool ok = true;                                      

     
     
    if (dwordB0)
        ::operator delete(dwordB0);
    dwordB0 = new char;

#if !DEDICATED
     
     
     
     
    if (!isDedicated())
    {
        ui::ISwiffHost* swiffHost = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));
        bool menuFlow = false;
        if (startFromMenu)
            menuFlow = !settings->boolGet("GSDeveloper", false);             
#if defined(__APPLE__)
        if (bf2warmup::active())                                             
        {                                                                    
            menuFlow = false;
             
             
             
            ILocalProfileManager* lpm = static_cast<ILocalProfileManager*>(classManager->getSingleton("LocalProfileManager"));
            std::string profile = settings->stringGet("GSPlayerName", std::string());
            if (profile.empty())
                if (IBase* gs = classManager->getSingleton("GlobalSettings"))
                    profile = static_cast<IGlobalSettings*>(gs)->getDefaultUser();
            bool loggedIn = lpm && lpm->getCurrentProfile();
            if (!loggedIn && lpm && !profile.empty())
                loggedIn = lpm->quickLogin(profile, settings->stringGet("GSPlayerPassword", std::string()));
            bf2warmup::profile(loggedIn ? profile : std::string());
        }
#endif
        if (!menuFlow)
        {
            swiffHost->setGameStarting(true);                            
        }
        else
        {
            if (settings->intGet("playNow", 0) == 1)                        
            {
                swiffHost->setPage(1);                                       
                activateMenu(0);
                return true;
            }
            std::string name     = settings->stringGet("GSPlayerName", std::string());
            std::string password = settings->stringGet("GSPlayerPassword", std::string());
            if (name != "")
            {
                IBase* lpm = classManager->getSingleton("LocalProfileManager");
                if (!static_cast<ILocalProfileManager*>(lpm)->quickLogin(name, password))  
                {
                    activateMenu(0);
                    return false;
                }
            }
            bool needLogin = false;
            if (!isDedicated() && !settings->boolGet("GSDeveloper", false))
                needLogin = true;
            if (needLogin)
            {
                IBase* lpm = classManager->getSingleton("LocalProfileManager");
                if (!static_cast<ILocalProfileManager*>(lpm)->getCurrentProfile())
                    return false;
            }
            settings->boolSet("MNCommandLine", true);                       
            if (settings->boolGet("GSIsServer", false))
            {
                 
                swiffHost->setPage((serverSettings->m_internet != 1) + 4);
            }
            else
            {
                std::string address = swiffHost->resolveHostName(settings->stringGet("GSJoinAddress", "127.0.0.1"));    
                settings->stringSet("GSJoinAddress", address);
                if (swiffHost->isPrivateAddress(settings->stringGet("GSJoinAddress", "127.0.0.1")))    
                    swiffHost->setPage(3);
                else
                    swiffHost->setPage(2);
            }
            activateMenu(0);
#if defined(__APPLE__)
             
             
             
             
             
             
             
            if (!settings->boolGet("GSIsServer", false))
            {
                const char* commandLineJoin = std::getenv("BF2_MAC_COMMANDLINE_JOIN");
                if (commandLineJoin && commandLineJoin[0] == '1')
                {
                    const int page = swiffHost->getPage();
                    const int port = swiffHost->getPortSetting();
                    const std::string address = swiffHost->getJoinAddressSetting();
                    const bool queued = swiffHost->joinServer(address, port, 0);
                    std::fprintf(stderr, "[TEMP] BF2_MAC_COMMANDLINE_JOIN: page %d, joinServer(%s, %d, 0) -> %d\n",
                                 page, address.c_str(), port, queued ? 1 : 0);
                    std::fflush(stderr);
                }
            }
#endif
            return true;
        }
    }
#endif

    if (settings->boolGet("GSIsServer", false))          
    {
         
         
        classManager->registerSingleton(
            GameRegInfo("Game", reinterpret_cast<IBase**>(&game), IID_IGame, CID_GameServer, 2)); // [CHOSEN, not recovered] helper instead of SingletonRegInfo constructor

        const bool gameInit = game->init();
        BF2_HOST_TRACE_SITE("server game->init", gameInit);
        if (!gameInit)
            return false;




        getLog(bf2Log)->renameAndReOpenPureLog("", "server"); // [CHOSEN, not recovered] guessed accessor name, load order proven

        IGameServer* gameServer =
            (IGameServer*)game->queryInterface(IID_IGameServer);
        if (gameServer)
        {
            setGameLogic(CID_ServerGameLogic);

            const bool logicInit = gameLogic->init();
            BF2_HOST_TRACE_SITE("server gameLogic->init", logicInit);
            if (!logicInit)
                return false;

            int port = serverSettings->m_serverPort;
            if (settings->intGet("GSPort", 16567) != 16567)
                port = settings->intGet("GSPort", 16567);

            ok = gameServer->startServer(getServerIP(serverSettings), port, 0); // [CHOSEN, not recovered] guessed accessor name, load order proven
            BF2_HOST_TRACE_SITE("server startServer", ok);
        }
    }
    else
    {



        classManager->registerSingleton(
            GameRegInfo("Game", reinterpret_cast<IBase**>(&game), IID_IGame, CID_GameClient, 2)); // [CHOSEN, not recovered] helper instead of SingletonRegInfo constructor
        if (!game->init())
            return false;

         
         
         
         
        setGameLogic(CID_ClientGameLogic);
        if (!gameLogic->init())
            return false;

        getLog(bf2Log)->renameAndReOpenPureLog("", "client"); // [CHOSEN, not recovered] guessed accessor name, load order proven

        IGameClient* gameClient =
            (IGameClient*)game->queryInterface(IID_IGameClient);
        if (gameClient && !noAutoJoin)
        {
            const std::string& joinAddress = settings->stringGet("GSJoinAddress", "127.0.0.1");
            const std::string& password    = settings->stringGet("GSPassword", "");
            int  port         = settings->intGet("GSPort", 16567);
#if DEDICATED
            bool clPunkBuster = settings->boolGet("GSClPunkBuster", false);
#else


            bool clPunkBuster = pb::clientRequest(settings->boolGet("GSClPunkBuster", false));
#endif


            const int joinResult = gameClient->joinServer(joinAddress, port, password, 5.0f, clPunkBuster);
            if (joinResult == 1)
            {
                ok = true;
#if !DEDICATED
                static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"))->setJoinPassword(std::string(""));
#endif
            }
            else
            {
                ok = false;
#if DEDICATED
                if (!isDedicated()) // [CHOSEN, not recovered] dead block, only its stack space shows
                    Debug(DEBUGTYPE_6, "Game/Main/BF2Engine.cpp", __LINE__).getStream() << "Failed to join server."; // [CHOSEN, not recovered] guessed text, fits 240 unused bytes
#else
                if (!isDedicated())
                {
                    ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));
                    switch (joinResult)
                    {
                    case 2:  host->setMessageId(11); break;
                    case 3:  host->setMessageId(12); break;
                    case 4:  host->setMessageId(8);  break;
                    case 5:  host->setMessageId(9);  break;
                    case 6:  host->setMessageId(13); break;
                    case 7:  host->setMessageId(14); break;
                    case 8:
                    {
                        std::string mod = host->getServerMod();
                        IBase* modInfo = classManager->getSingleton("ModInfo");
                        if (!modInfo_vslot0x30(modInfo, mod))
                        {
                            if (compareIgnoreCase(mod, "mods/xpack") == 0)
                                host->setMessageId(26);
                            else if (compareIgnoreCase(mod, "mods/xpack2") == 0)
                                host->setMessageId(27);
                            else
                                host->setMessageId(30);
                        }



                        else if (!modrestart::acceptableModPath(mod))
                        {
                            host->setMessageId(30);
                            std::fprintf(stderr, "Mod restart refused: mod path contains command-line syntax.\n");
                            std::fflush(stderr);
                        }
                        else
                            activateModAndJoinServer(mod, joinAddress);
                        break;
                    }
                    case 9:  host->setMessageId(2);  break;
                    default: host->setMessageId(15); break;
                    }
                }
#endif
            }
        }
    }

    if (!ok)
        shutdownGame(false);
    return ok;
}

 
static int stub_32(int*) /* RECON: stub 33:66153 */ { int a[40]; a[0] = 0; a[1] = 0; stub_32(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_32(a); } return x+y+z; }  
bool BF2Engine::hostServer(const std::string& level,
                           const std::string&  )
{
    if (level.empty())
        return false;

     
     
     
    shutdownGame(false);                                 
    deactivateMenu();                                    

    settings->boolSet("GSIsServer", true);               
    settings->stringSet("GSLoadLevel", level);           

     
#if !DEDICATED
    const bool ok = startGame(false, false);             
    if (!ok)                                             
        activateMenu(0);                                 
    return ok;
#else
    return startGame(false, false);
#endif
}

 
 
 
bool BF2Engine::initEngine()
/* RECON: different 33:11254 */ {
     
    if (profilerClient)
        profilerClient->getEnable();             

     
     
     
    if (!bf2Log->initDebugCallback())
        return false;

    io::mainConsole->setUseRelativePaths(true);   

    if (!bf2EngineSetup->initFileSystem())       
        return false;

     
     
    const std::string& modDirectory = settings->stringGet("GSModDirectory", "");    
    if (compareIgnoreCase(modDirectory, "mods/bf2"))
        io::fileManager->addPath("mods/bf2");
    io::fileManager->addPath(modDirectory);

     
     
     
    if (!bf2Log->initLogFiles(""))
        return false;

     
    io::fileManager->permitMountArchives(true);          
    io::mainConsole->runFullAccess("ServerArchives.con", "", "", "", "", "", "", "", "",
                                   io::Console::ignoredString_);    
    if (!isDedicated())                                  
        io::mainConsole->runFullAccess("ClientArchives.con", "", "", "", "", "", "", "", "",
                                       io::Console::ignoredString_);

    io::fileManager->permitMountArchives(false);

    if (!initLocalization())
        return false;

    io::settingsManager->load("Settings/Usersettings.con");

    if (!statusMonitor)
    {
         
         
         
         
        if (isDedicated() && settings->boolGet("GSStatusMonitor", true))    
                                                         
            statusMonitor = new StatusMonitor();             
    }

     
     
     
#if !DEDICATED
    if (!isDedicated())                                  
        static_cast<ILocalProfileManager*>(classManager->getSingleton("LocalProfileManager"))->init();  
#endif

    IModInfo* modInfo = (IModInfo*)classManager->getSingleton("ModInfo");
    modInfo->init();                             
                                                 
                                                 
    if (bf2EngineSetup->initRenderer())
    {
        if (!isDedicated())
        {
#if !DEDICATED
             
             
             
            static_cast<LocalProfileManager*>(static_cast<ILocalProfileManager*>(
                classManager->getSingleton("LocalProfileManager")))->applyFirstStartVideoDefaults();
#endif
            if (!static_cast<io::IInputManager*>(io::inputManager)->init(1087))    
                return false;
            io::mainConsole->run("Settings/Controls.con", "", "", "", "", "", "", "", "", io::Console::ignoredString_);
        }
        isDedicated();                                   
                                                         
        if (!bf2EngineSetup->initConsole())              
            return false;
#if !DEDICATED
         
         
         
         
        if (!world::g_pPersistentExplosionEffectManager)
            world::g_pPersistentExplosionEffectManager = new world::CPersistentExplosionEffectManager();
        if (hudManager && !hudManager->init())          
            return false;
#endif
    }
#if !DEDICATED
     
     
     
    eventManager->registerEvent(static_cast<EventCategory>(10), 1,  "ECMenuMenuEvent_Enable");
    eventManager->registerEvent(static_cast<EventCategory>(10), 2,  "ECMenuMenuEvent_Disable");
    eventManager->registerEvent(static_cast<EventCategory>(10), 3,  "ECMenuMenuEvent_InitLoadingScreen");
    eventManager->registerEvent(static_cast<EventCategory>(10), 5,  "ECMenuMenuEvent_RemoveLoadingScreen");
    eventManager->registerEvent(static_cast<EventCategory>(10), 4,  "ECMenuMenuEvent_UpdateLoadingScreen");
    eventManager->registerEvent(static_cast<EventCategory>(10), 6,  "ECMenuMenuEvent_SetLoadingScreenDebug");
    eventManager->registerEvent(static_cast<EventCategory>(10), 7,  "ECMenuMenuEvent_InitGameLoadingScreen");
    eventManager->registerEvent(static_cast<EventCategory>(10), 8,  "ECMenuMenuEvent_RemoveGameLoadingScreen");
    eventManager->registerEvent(static_cast<EventCategory>(10), 9,  "ECMenuMenuEvent_EnableBetweenRounds");
    eventManager->registerEvent(static_cast<EventCategory>(10), 10, "ECMenuMenuEvent_DisableBetweenRounds");
    eventManager->registerEvent(static_cast<EventCategory>(10), 11, "ECMenuMenuEvent_ActivateMainMenu");
    frameEventManager->registerEvent(static_cast<EventCategory>(10), 12, "ECMenuMenuEvent_EnableEscapeKeyMapping");
    if (!isDedicated())
    {
        if (IBase* host = classManager->getSingleton("SwiffHost"))
            static_cast<ui::ISwiffHost*>(host)->init();  
    }
#endif
    if (!bf2EngineSetup->initNetwork())
        return false;
    SingletonServer::init();                             
#if !DEDICATED
    musicPlayer = new MusicPlayer();                     
#endif
    return true;
}

 
 
 
 
bool BF2Engine::initLocalization()
{
    if (!isDedicated())
    {
        char unused[0x160];
        unused[0] = 0;
        std::string language;
        std::list<std::string> directories;
         
        io::ILexicon* lexicon = static_cast<io::ILexicon*>(io::lexicon);
        if (!lexicon)
            return false;
        language = registry->getString(RegKeyLocalMachine, "Language", "English", "");
        settings->stringSet("GSLanguage", language);
        const std::string localizationPath = std::string("localization/") + language + "/";
        directories.push_back(std::string("localization/") + language + "/");
        if (settings->stringGet("GSModDirectory", "") != "mods/bf2")
            directories.push_back(std::string("../../mods/bf2/localization/") + language + "/");
        for (__typeof__((directories).begin()) ir6_2558=(directories).begin(), er6_2558=(directories).end(); ir6_2558!=er6_2558; ++ir6_2558) if (bool fr6_2558=false) {} else for (const std::string& directory=*ir6_2558; !fr6_2558; fr6_2558=true)
        {
            std::list<io::FileInfo> files;
            io::fileManager->findFiles(directory, true, files);
            for (__typeof__((files).begin()) ir5_2736=(files).begin(), er5_2736=(files).end(); ir5_2736!=er5_2736; ++ir5_2736) if (bool fr5_2736=false) {} else for (const io::FileInfo& file=*ir5_2736; !fr5_2736; fr5_2736=true)
                if (!file.name.empty() && !file.isDirectory)
                    lexicon->load(directory + file.name);
        }
    }
    return true;
}

 
void BF2Engine::closeLog()
{
    if (bf2Log)                  
        delete bf2Log;           
    bf2Log = 0;
}

 
 
 
bool BF2Engine::shutdownEngine()
/* RECON: different 33:57403 */ {
    if (dwordB0)                     
        ::operator delete(dwordB0);  
    dwordB0 = 0;

    if (performanceLogging)
        delete performanceLogging;       
    performanceLogging = 0;          

    byte78 = false;
    double7C = -1.0;
    dword84 = 0;
    dword88 = 0;
    dword8C = 0;
    dword90 = 0;
    qword94 = 0;
    dword9C = 0;
    dwordA0 = 0;

    deactivateMenu();                

    if (demo)                        
        delete demo;
    demo = 0;

    if (window)                      
        delete window;               
    window = 0;

    if (bf2Render)                   
        delete bf2Render;            
    bf2Render = 0;                   

    if (bf2Console)                  
        delete bf2Console;
    bf2Console = 0;

    if (frameInterpolator)           
        delete frameInterpolator;
    frameInterpolator = 0;

    operator delete(tickCalculator);     
    tickCalculator = 0;                  
                                         
                                         
                                         

    bf2EngineSetup->shutdownModules();       
                                             
    if (bf2EngineSetup)
        delete bf2EngineSetup;               
    bf2EngineSetup = 0;

    return true;
}

 
static double s_prevWallClockTime = 0.0;                         

 
 
static float* const s_sleepOverheadTime =                        
    Vars::getFloat("server-sleep-overhead-time", 0.005f);        

#ifndef BF2_FRAME_MARK
#define BF2_FRAME_MARK(s) ((void)0)                        
#endif
bool BF2Engine::mainLoop()
/* RECON: different 33:29703 */ {
     
    if (quitNextFrameFlag)
        return false;
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
    frametrace::begin();                                             
#endif
#if defined(__APPLE__) && !DEDICATED
    bf2warmup::tick();                                               
     
     
     
     
     
     
     
    if (bf2warmup::active())
        if (ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost")))
            if (!host->getFlag7B8() && !host->getFlagEA8() && bf2warmup::wantsJoinGame())
            {
                MenuEvent event;
                event.type = 15;
                host->pushEvent(event);
            }
#endif

     
     
     
     
    if (!byte52)
    {
#if defined(_WIN32)
        Sleep(100);
#else
        usleep(100 * 1000);
#endif
    }

     
     
    if (world::playerManager && dwordB0)
        world::playerManager->getNumberOfPlayers();              
    if (game)
    {
#if !DEDICATED
        if ((game->queryInterface(IID_IGameClient)
             && static_cast<IGameClient*>(game->queryInterface(IID_IGameClient))->getDisconnectRequested())    
            || (game && game->getAbortLoadLevel()))              
            shutdownGame(true);
#else
        if (game->getAbortLoadLevel())                           
            shutdownGame(true);
#endif
    }


     
    demo->beginMainLoop(bf2Render, bf2Console);

     
    double preferredFrameTime =
        demo->overridePreferredFrameTime(lockFPS ? 1.0 / (double)lockFPS : 0.0);

     
     
    double frameStartWallClock = g_system->getWallClockTime();       
    double lastWallDelta       = frameStartWallClock - s_prevWallClockTime;    
    double wallNow             = frameStartWallClock;                
    double wallDelta           = 0.0;                                 

     
     
    if (demo->allowLockFps() && (!isDedicated() || *s_sleepOverheadTime > 1.0f))
                                                                     
    {
        double target = frameStartWallClock + preferredFrameTime - lastWallDelta;
        while (target > wallNow)                                     
            wallNow = g_system->getWallClockTime();                  
    }

     
     
    {
        wallDelta = wallNow - s_prevWallClockTime;

        float d = (float)(wallNow - s_prevWallClockTime);            
        if (d < 0.0000099999997f)                                    
            d = 0.0000099999997f;
        else if (d > 0.06666667f)                                    
            d = 0.06666667f;
        mainLoopDeltaTime = d;                                       
        s_prevWallClockTime = wallNow;                               
    }

     
    float exactBefore = (float)g_system->getExactTime();             

    if (!demo->overrideAdvanceTime())
        g_system->advanceExactTime();                               

    float exactNow = (float)g_system->getExactTime();                

     
    {
        float dt = exactNow - exactBefore;                           
        int   n  = (int)frames.size();                               
        framesIndex = (framesIndex + 1) % n;                         
        frameTime = dt;                                              
        frames[framesIndex] = dt;                                    
        if (frameTime < 0.0000099999997f)
            frameTime = 0.0000099999997f;
        else if (frameTime > 0.06666667f)                            
            frameTime = 0.06666667f;                                 
    }

     
     
     
     
    const bool simRateZero = (g_system->getSimulationRate() == 0);   

     
    int   ticks       = tickCalculator->compute(g_system->getExactTime());
    int   renderTicks = ticks;                                       
    float renderDt    = tickCalculator->tickLength;                  
     
     
     

    if (game)                                                        
    {
         
         
        demo->updateTicks(&frameTime, &ticks, &renderTicks, &renderDt, tickCalculator);

    }

     
     
     
    if (!isMoviePlaying() && game)
    {
        if (!getMenuActive())
            updateInput(renderTicks, renderDt);                     
    }
    if (!isMoviePlaying())
    {
        if (game && !getMenuActive())
            demo->handlePlayerInput(game->getSimulationRate());      
        if (!isMoviePlaying())
            checkMovie();                                            
    }

#if !DEDICATED
     
    if (menuActive && !menuLogic && s_activateMenuOnFrame1)
    {
         
        std::string name     = settings->stringGet("GSPlayerName", std::string());        
        std::string password = settings->stringGet("GSPlayerPassword", std::string());
        if (name != "" && password != "")
        {
            if (IBase* lpm = classManager->getSingleton("LocalProfileManager"))
                static_cast<ILocalProfileManager*>(lpm)->quickLogin(name, password);  
        }
        activateMenu(0);
        renderMenu(1, 1.0f, 1.0, false);
        s_activateMenuOnFrame1 = false;
    }
    else if (moviePlayer)
    {
        if (s_cursorShown)
        {
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
            host::ClientHost::instance().showCursor(false);    
#else
            ShowCursor(FALSE);
#endif
            s_cursorShown = false;
        }
        byte70 = true;
        static_cast<IFSMoviePlayer*>(moviePlayer)->drawFrame();      
         
        io::IKeyboardDevice* keyboard = static_cast<io::IKeyboardDevice*>(
            static_cast<io::IInputDeviceManager*>(io::inputDeviceManager)->getInputDevice(io::IDFKeyboard));    
        keyboard->update(-1.0f);                                     
        keyboard->update(0.1f);
         
         
         
        if ((keyboard->keyPressed(static_cast<io::InputDeviceKeys>(1)) && movieFlag != 1)
            || static_cast<IFSMoviePlayer*>(moviePlayer)->finished())    
        {
            if (moviePlayer)
                moviePlayer->release();                              
            moviePlayer = 0;
            checkMovie();
        }
    }
    else if (menuLogic)
    {
        if (byte52)
        {
            if (byte70)
            {
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
                 
                if (host::ClientHost::instance().showCursor(true) == 1)
                    host::ClientHost::instance().showCursor(false);
#else
                if (ShowCursor(TRUE) == 1)
                    ShowCursor(FALSE);
#endif
                if (musicPlayer)
                {
                    musicTraceSite("mainLoop byte70");                
                    musicPlayer->setState(0, 0);
                }
                byte70 = false;
            }
            renderMenu(renderTicks, renderDt, wallDelta, true);
        }
    }

#if !DEDICATED
     
    if (!isDedicated() && bf2VoipClient && game)
        bf2VoipClient->updateClient();
#endif
    if (game)
        updateMenuPause(*savedPauseState, menuLogic != 0);           
    {
        const bool hudOrMenuUp = menuLogic != 0
                              || (hudManager && hudManager->isMenuLoading())
                              || g_system->getSimulationRate() != 100;
         
        g_bfSound->setMuteState(static_cast<MuteState>(2), hudOrMenuUp);
         
         
        if ((!isDedicated() && ticks > 0 && !game) || g_bfSound->getForceUpdate())
            g_bfSound->update(ticks);                                
    }
#if defined(__APPLE__) || defined(BF2_LINUX_CLIENT)
    if (game && !isDedicated())
        playTraceTick();                                             
#endif
    if (game && gameLogic && !isDedicated() && renderTicks > 0)
         
        static_cast<HudInformationLayer*>(g_hudInformationLayer)->update(static_cast<float>(renderTicks) * renderDt);
#endif


     
     
    BF2_FRAME_MARK(Pre);                                             
    if (!isMoviePlaying() && ticks > 0 && game && gameLogic)         
    {
#if !DEDICATED
        if (!isDedicated() && demo->allowRendering())                
            frameInterpolator->update(ticks);
#endif
        if (!simRateZero)
        {
            g_system->restoreFPUExceptions();                        
            if (!game->update(ticks, 1.0f / 30.0f))                  
                shutdownGame(true);                                 
        }
    }

     
     
    BF2_FRAME_MARK(Update);                                          
    if (renderTicks > 0)
    {
        if (python::pythonHost()->isInitialized())
            python::pythonHost()->update();
    }

     
     
    world::IPlayer* localPlayer = world::playerManager->getLocalHumanPlayer();    
    (void)localPlayer;

     
     
    frameEventManager->processEvents(frameTime);
    BF2_FRAME_MARK(Script);                                          

     
    if (!isMoviePlaying() && game && !simRateZero)                   
    {
        world::objectManager->updateObjectsInGrid();                 

         
         
        if (anim::g_ragDollTemplate)
        {
             
            Vec3 viewerPos( 0.0f, 0.0f, 0.0f );
            Vec3 viewerDir( 0.0f, 0.0f, 0.0f );
            bool hasViewer = false;
#if !DEDICATED
             
             
             
             
            const bool aiViewer = unresolvedGlobalA33C08 && unresolvedGlobalA33C08_vslot0x18();
            if (bf2Render && (aiViewer || (gameLogic && !gameLogic->isServer())))
            {
                IBase* renderView = bf2Render->getRenderView();               
                 
                const float* m = static_cast<dx9rend::IRenderView*>(renderView)->getViewMatrixPtr()->m;
                viewerPos.x = m[12]; viewerPos.y = m[13]; viewerPos.z = m[14];
                m = static_cast<dx9rend::IRenderView*>(renderView)->getViewMatrixPtr()->m;
                viewerDir.x = m[8];  viewerDir.y = m[9];  viewerDir.z = m[10];
                hasViewer = true;
            }
#endif
            anim::g_ragDollTemplate->updateInstances(hasViewer, viewerPos, viewerDir, frameTime);
        }

        world::objectManager->handleFrameUpdates(frameTime);         

         
         
        const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
        for (std::list<world::IPlayer*>::const_iterator it = players.begin();
             it != players.end(); ++it)
        {
            (*it)->handleFrameUpdate(frameTime);
        }
    }

    BF2_FRAME_MARK(Objects);                                         
#if !DEDICATED
     
     
    bool rendered = false;
    if (!moviePlayer && !isDedicated() && demo->allowRendering() && !menuLogic && byte52)
    {
         
        world::ICameraObject* heldCamera = 0;
        if (game)
        {
            if (localPlayer)
            {
                heldCamera = localPlayer->getCamera();               
                if (heldCamera)
                    heldCamera->setInterpolatedMode(true);           
            }
             
             
             
            frameInterpolator->interpolate(static_cast<float>(g_system->getExactTime()),
                                           static_cast<float>(tickCalculator->prevTickTime));
            demo->visualUpdate(frameTime, static_cast<float>(lockFPS),
                               frameInterpolator->getInterpolationFraction(),
                               game->getSimulationRate());           
                                                                     
                                                                     
        }
         
        bf2Render->beforeFrame();                                    
        rendered = true;
         
        bf2Render->render(frameTime, demo->recorder());              
        if (game)
            frameInterpolator->postRender();
        if (heldCamera)
            heldCamera->setInterpolatedMode(false);                  
    }
    if (!isDedicated() && !rendered)
         
         
        bf2Render->update(frameTime);                                
#endif

    BF2_FRAME_MARK(Render);                                          
    bf2Console->updateConsole();
#if !DEDICATED
    if (hudManager)
        hudManager->executeQueuedConsoleCommands();                  
#endif

     
     
     
    if (settings->boolGet(std::string("GSFileChangeMonitor"), false))
    {
        io::fileManager->update();                                   
        io::fileChangeManager->update();                             
    }

     
    if (debugCounterManager)
        ((DebugCounterManager*)debugCounterManager)->update();       

    updateStatusMonitor(false);

     
     
    if (isDedicated())                                               
    {
    double remaining = (1.0 / 30.0)                                  
                     - (g_system->getWallClockTime() - frameStartWallClock)
                     - *s_sleepOverheadTime;                         
    if (remaining > 0.0)
    {
        double sleepStart = g_system->getWallClockTime();            
        if (remaining > 0.0)                                         
        {
            do
            {
                 
                 
                g_system->sleep((int)(remaining * 1000.0f));         
                double elapsed = g_system->getWallClockTime() - sleepStart;
                if (elapsed >= 0.0)
                    remaining = remaining - elapsed - *s_sleepOverheadTime;
                else
                    remaining = -1.0f;                               
            }
            while (remaining > 0.0);
        }
    }

     
     
    }    
    else if (byte5C)                                                 
        g_system->sleep(0);


    memory::nextVisualFrame();                                       

    if (demo->endMainLoop(bf2Render, quitNextFrameFlag))
        quitNextFrameFlag = true;                                   

     
     
    if (isDedicated())                                               
        markAsStillRunning();                                        
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
    frametrace::end(ticks, game != 0 && menuLogic == 0);             
#endif

     
    if (game && game->isPunkBusterEnabled())
    {
#if !DEDICATED
        PbClientProcessEvents();
#endif
        if (game->queryInterface(IID_IGameServer))
            PbServerProcessEvents();
    }
     
    return !quitNextFrameFlag;
}

int BF2Engine::getTouchedServerCount()
{
    if (gameLogic && gameLogic->getGameStatus() != 1)
        ++touchedServerCount;                            
    return touchedServerCount;
}

 
 
 
void BF2Engine::markAsStillRunning()
{
    mutex2.lock();                                   
    ++touchedServerCount;                            
    mutex2.unlock();                                 
}

 
 
 
BF2Engine::~BF2Engine()
/* RECON: different 33:29540 33:33350 33:35226 */ {
    if (checkServerAliveThread)
    {
        mutex1.lock();
        byteC4 = true;                           
        mutex1.unlock();

        checkServerAliveThread->stop();
        if (checkServerAliveThread)              
            delete checkServerAliveThread;       
                                                 

        byteC4 = false;
        checkServerAliveThread = 0;
    }

    closeLog();                                  

    if (classManager)
    {
        delete classManager;                     
        classManager = 0;
    }

    delete savedPauseState;                      
    delete instanceGuard;                        
                                                 

     
     
}

 
 
 
void BF2Engine::setLockFPS(int fps)
{
    if (fps > 0)
        lockFPS = fps;
    else if (!isDedicated())
        lockFPS = 0;
}

 
int  BF2Engine::getLockFPS() const   { return lockFPS; }

 
 
 
void BF2Engine::setMenuActive(bool active) { menuActive = active; }

void BF2Engine::recordDemo(const std::string& name)
/* RECON: different 33:24269 */ {
    if (gameLogic && gameLogic->isServer())
    {
        demo->recordDemo(game, name, bf2Console);

        if (!demo->demoRecorder)
            io::mainConsole->output("Failed to record demo. Maybe the demo '" + name
                                    + "' already exists.");
    }
    else if (io::mainConsole)
    {
        io::mainConsole->output("can't record demos as a client\n");
    }
}
void BF2Engine::stopRecording()
{
    if (gameLogic && gameLogic->isServer())
        demo->stop(game);
}

 
 
 
 
void BF2Engine::quitNextFrame()  { quitNextFrameFlag = true; }

 
void BF2Engine::updateStatusMonitor(bool force)
{
    if (!statusMonitor)
        return;

    statusMonitor->update(force);
}

 
 
bool BF2Engine::filterPlayerInput(io::PlayerInput& input)
/* RECON: different 33:19671 */ {
    unsigned int* raw = reinterpret_cast<unsigned int*>(&input);
#if !DEDICATED
    if (menuLogic)                                           
        return false;
#endif
    if (*reinterpret_cast<const bool*>(bf2Console))          
    {
        for (unsigned int i = 0; i <= 0x3F; ++i)             
            raw[i] = 0;
        return false;                                        
    }
    return true;
}

 
 
 
bool BF2Engine::filterGameInput(io::GameInput& input)
/* RECON: different 33:30837 */ {
    const unsigned int* masks = reinterpret_cast<const unsigned int*>(&input);
    const float*        axes  = reinterpret_cast<const float*>(&input);
    const unsigned int  maskA = masks[0x128 / 4];
    const unsigned int  maskB = masks[0x12C / 4];

#if !DEDICATED
    if (menuLogic)                                           
    {
        menuLogic->handleInput(input);                       
        return false;
    }
#if defined(_WIN32) || (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))                
    menuKeyCount = 0;                                        
    menuKeyRead  = menuKeyWrite;                             
#endif
#endif
    io::mainConsole->updateKeyMacros(input);                 

    if ((maskA & 4) && axes[8 / 4] > 0.5f)                   
    {
        time_t now;
        time(&now);
        const bool heldLongEnough = difftime(now, sessionStartTime) > 1.0;    
#if !DEDICATED
        bool showMenu = false;
        if (hudManager && !hudManager->isChatActive()
            && hudManager->getMode() != 13 && hudManager->getMode() != 14)
        {
            if (settings->boolGet("GSMenu", false) == true && heldLongEnough)    
                showMenu = true;
        }
        if (showMenu)
        {
            hudManager->setMenuLoading(true);
            hudManager->showWideHelp(
                hudManager->getLocalizedString("HUD_MENU_HELP_MENU_IS_LOADING"), 5.0f);
            if (hudManager->isCommanderShown())
                hudManager->setMode(15, true);
            hudManager->setMode(0, true);
            g_system->setSimulationRate(100);
            if (!menuLogic)
                eventManager->postEvent(static_cast<EventCategory>(10), 11, 0, 2.0f);    
            return false;
        }
#else
        (void)heldLongEnough;                                
#endif
    }
    if ((maskA & 2) && axes[4 / 4] > 0.5f)                   
    {
        bf2Console->setConsoleActive(!bf2Console->getConsoleActive());
         
        consoleCharCount = 0;
        consoleCharRead  = consoleCharWrite;
    }
    if (bf2Console->getConsoleActive())
    {
        io::mainConsole->updateGameInput(input);             
        return false;
    }
    if ((maskB & 1) && axes[0x80 / 4] > 0.5f)                
    {
        if (byte53 && byte64)
        {
            byte53 = false;
#if !DEDICATED
            bf2Render->toggleFullscreen();                   
#endif                                                       
            return false;
        }
    }
    else
        byte53 = true;
    if ((maskA & 0x8000000) && axes[0x6C / 4] > 0.5f)        
        quitNextFrameFlag = true;
#if !DEDICATED
    if (!hudManager)
        return false;
    if ((maskA & 0x40000) && axes[0x48 / 4] > 0.5f           
        && !io::mainConsole->getConsoleActive()              
        && !hudManager->isChatActive() && !hudManager->isSquadRenameActive() && !hudManager->isSquadCreateActive())
    {
        io::mainConsole->executeLine(std::string("renderer.dumpScreen\n"), io::Console::ignoredString_,
                                     false, false, false, false, false);    
    }
    if (!hudManager)
        return false;
    hudManager->handleGameInput(frameTime, input);                     
    return true;                                                     
#else
    return false;                                            
#endif
}

 
 
 
 
void BF2Engine::updateInput(int renderTicks, float renderDt)
{
     
     
     
     
    if (isDedicated())
        return;
    io::IInputManager* manager = static_cast<io::IInputManager*>(io::inputManager);
    manager->update(renderTicks, renderDt);                                      
    if (renderTicks >= 1)
    {
        for (int n = manager->getNumEntries(); n > 0; --n)                       
        {
            manager->getNewGameInputSample();                                    
            io::PlayerInput sample;
            std::memcpy(&sample, manager->getNewPlayerInputSample(), sizeof(io::PlayerInput));    
                                                                                 
            demo->addPlayerInput(sample);                                        
            if (game)
                game->addPlayerInput(sample);                                    
            manager->advanceNextUnread();                                        
        }
    }
}

 
 
 
void BF2Engine::updateMenuInput(int renderTicks, float renderDt)
{
    if (renderTicks >= 1)
    {
        static_cast<io::IInputManager*>(io::inputManager)->update(renderTicks, renderDt);
        int n = static_cast<io::IInputManager*>(io::inputManager)->getNumEntries();
        for (int i = 0; i < n; ++i)
        {
            static_cast<io::IInputManager*>(io::inputManager)->getNewGameInputSample();
            io::PlayerInput input;
            memcpy(&input, static_cast<io::IInputManager*>(io::inputManager)->getNewPlayerInputSample(), 273);
            static_cast<io::IInputManager*>(io::inputManager)->advanceNextUnread();
        }
    }
}

 
 
 
void BF2Engine::playMovie(std::string name, int flag)
{
    const bool skip = settings->boolGet(std::string("skipMovies"), false);  
#if !DEDICATED
    if (!skip && !isDedicated())                             
    {
        MovieEntry entry;
        entry.name = name;
        entry.flag = flag;
        movies.push_back(entry);
    }
#else
    (void)skip; (void)name; (void)flag;
#endif
}

 
 
 
float BF2Engine::getAverageFPS() const
{
    double average = std::accumulate(frames.begin(), frames.end(), 0.0f)
                   / static_cast<double>(frames.size());
    if (average <= 1.1920929e-07f)
        average = 1.0;

    return static_cast<float>(floor(1.0 / average + 0.5));
}

 
 
bool BF2Engine::joinServer(const std::string& address, int  )
/* RECON: different 33:66153 */ {
#if !DEDICATED
     
     
     
    if (isDedicated())
        return false;
    bool needLogin = false;
    if (!isDedicated() && !settings->boolGet("GSDeveloper", false))
        needLogin = true;
    if (needLogin)
    {
        IBase* lpm = classManager->getSingleton("LocalProfileManager");
        if (!static_cast<ILocalProfileManager*>(lpm)->getCurrentProfile())
            return false;
    }
    shutdownGame(false);
    deactivateMenu();
    settings->boolSet("GSIsServer", false);                  
    settings->stringSet("GSJoinAddress", address);           
    if (!isDedicated())
    {
        ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));
        if (host)
            host->setJoinAddress(address);                   
        std::string password = host->getJoinPassword();      
        settings->stringSet("GSPassword", password);
        applyProfileNameSettings();
    }
    const bool ok = startGame(false, false);
    if (!ok)
        activateMenu(0);
    return ok;
#else
    (void)address;
    return false;                                            
#endif
}

 
 
 
bool BF2Engine::playDemo(bool fromConfigName, const std::string& name)
/* RECON: different 33:39083 */ {
    shutdownGame(false);
    deactivateMenu();

    bool isServer = false;
    settings->boolSet(std::string("GSIsServer"), isServer);

    if (startGame(true, false))
    {
        IGameClient* gameClient = 0;
        if (game)
            gameClient = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));

        bool started;
        if (fromConfigName)
        {
            started = demo->playDemo(gameClient, name);
        }
        else
        {
            DemoConfig config;
            config.demoFile.assign(name);        
                                                 
            started = demo->playDemo(gameClient, config);
        }

        if (started)
        {
#if !DEDICATED
             
             
            hudManager->setPaint(false);
#endif
            return true;
        }
    }

    activateMenu(0);
    return true;                                             
}

 
 
bool BF2Engine::startMission(const std::string& map, const std::string&  )
{
#if !DEDICATED
     
     
    bool needLogin = false;
    if (!isDedicated() && !settings->boolGet("GSDeveloper", false))
        needLogin = true;
    if (needLogin)
    {
        IBase* lpm = classManager->getSingleton("LocalProfileManager");
        if (!static_cast<ILocalProfileManager*>(lpm)->getCurrentProfile())
            return false;
    }
    if (map.empty())
    {
        static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"))->postMessage(SwiffHostMessage(1, std::string("Map not found"), 0));    
        return false;
    }
#endif
    shutdownGame(false);
    deactivateMenu();

    settings->boolSet("GSIsServer", true);
    settings->stringSet(std::string("GSLoadLevel"), std::string(map.c_str()));
#if !DEDICATED
    if (!isDedicated())
        applyProfileNameSettings();                          
#endif

    const bool started = startGame(false, false);
    BF2_HOST_TRACE_SITE("startMission startGame", started);
    if (!started)
    {
        activateMenu(0);
#if !DEDICATED
        static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"))->requestRestartMenu();    
#endif
    }
    return started;
}

 
void BF2Engine::shutdownDemo()
{
    if (game && game->isPlayingDemo())
        shutdownGame(true);
}

 
 
 
void BF2Engine::handleEvent(EventCategory category, unsigned int id, EventNode*  ,
                            void* data)
{
    if (category == static_cast<EventCategory>(5))
    {
        switch (id)
        {
        case 1:
        {
             
             
             
             
            if (static_cast<const std::string*>(data)->compare("GSExtrapolateFrame") == 0 && !isDedicated())
                settings->boolGet("GSExtrapolateFrame", true);       
            break;
        }

        case 9:
        {
            typedef std::vector<std::pair<std::string, std::string> > InfoRows;
            InfoRows& rows = *static_cast<InfoRows*>(data);

            rows.push_back(std::pair<std::string, std::string>("- BF2Engine -", ""));
            rows.push_back(std::pair<std::string, std::string>("Command line", commandLine));

            if (gameLogic && serverSettings && gameLogic->isServer())
            {
                std::stringstream settingsText;              
                serverSettings->save(settingsText);
                rows.push_back(std::pair<std::string, std::string>("Server settings",
                                                                  settingsText.str()));
            }
            break;
        }

        case 10:
        {
            systemInfo()->getMemoryUsage();
            unsigned int totalPhysical;
            unsigned int availablePhysical;
            systemInfo()->getMemoryInfo(totalPhysical, availablePhysical);
            break;
        }

        case 11:
        {
            if (qword94 > 0)
            {
                const double elapsed = g_system->getWallClockTime() - double7C;
                const double average = qword94 / elapsed;
                (void)average;
            }
            break;
        }

        case 15:
            byte52 = *static_cast<bool*>(data);              
            break;

        case 16:
            bf2->handleInGameWinMessages();
            break;

        default:
            break;
        }
    }
    else if (category == static_cast<EventCategory>(10))
    {
        if (id == 11)
            activateMenu(0);                                     
#if !DEDICATED
        else if (id == 12 && !isDedicated())                     
        {
            if (IBase* controlSettings = classManager->getSingleton("ControlSettings"))
                static_cast<IControlSettings*>(controlSettings)->setMappingInput(false);    
        }
#endif
    }
#if !DEDICATED
    else if (category == static_cast<EventCategory>(11) && id == 2)    
    {                                                                 
        ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));        
        const unsigned int packed = *static_cast<const unsigned int*>(data);
        int x = static_cast<int>(packed >> 16);
        int y = static_cast<int>(packed & 0xFFFF);
#if defined(_WIN32)
         
         
         
         
        RECT client;
        if (window && !window->getFullscreen() && GetClientRect(window->getHwnd(), &client)
            && client.right > 0 && client.bottom > 0)
        {
            x = client.right;
            y = client.bottom;
        }
#endif
        if (menuLogic)
        {
            menuLogic->onResize(x, y);                               
            if (menuLogic->getClassId() == CID_MainMenuLogic)
                host->setFlagE80(true);                              
        }
        host->setViewportSize(x, y);                                 
    }
#endif
}

 
 
 
bool BF2Engine::loadAI()
{
    const bool useAI = settings->boolGet(std::string("UseAI"), false);

    if (useAI)
    {
        if (!bf2EngineSetup->initAI())
            return false;
        return true;
    }
    return false;
}

void BF2Engine::shutdownAI()
{
    bf2EngineSetup->shutdownAI();
}

 
 
 
 
void BF2Engine::checkMovie()
{
#if !DEDICATED
    if (settings->boolGet("skipMovies", false))              
        return;
    if (moviePlayer)
        return;
    if (movies.empty())
        return;
    for (;;)
    {
        const std::string name = movies.front().name;
        movieFlag = movies.front().flag;
        movies.pop_front();
        moviePlayer = classManager->createInstance(std::string("dice.hfe.geom.FSMoviePlayer"), 80047u, 0);    
                                                         
        if (static_cast<IFSMoviePlayer*>(moviePlayer)->load(name))    
            break;
        moviePlayer->release();                              
        moviePlayer = 0;
        if (movies.empty())
            return;
    }
#endif
}

 
 
void BF2Engine::renderMenu(int renderTicks, float renderDt, double wallDelta, bool draw)
{
#if !DEDICATED
    if (!menuLogic)
        return;
     
     
    menuLogic->update(wallDelta);                            
    if (draw && menuLogic->beginFrame())                     
    {
        menuLogic->display();                                
        if (io::mainConsole->getConsoleActive())             
             
            static_cast<dx9rend::IRenderer*>(g_renderer)->slot_0x58();    
        menuLogic->endFrame();                               
    }
    updateMenuInput(renderTicks, renderDt);

    MenuEvent event;
    ui::ISwiffHost* host = menuLogic->getSwiffHost();        
    if (host->pollEvent(event))                              
    {
#if defined(__APPLE__)
         
         
         
         
         
        if (bf2warmup::active() && (event.type == 8 || event.type == 13 || event.type == 14 || event.type == 17))
        {
            bf2warmup::menuEventDropped(event.type);
            event.type = 0;                                  
        }
#endif
        ui::ISwiffHost* swiffHost = 0;
        switch (event.type)
        {
        case 2:  quitNextFrameFlag = true; break;
        case 3:  joinServer(event.args[0], 0); break;
        case 4:  startMission(event.args[0], event.args[1]); break;
        case 5:  parseParameters(event.args[0]); break;
        case 6:  g_bfSound->playSound(event.args[0]); break;           
        case 7:  hostServer(event.args[0], event.args[1]); break;
        case 8:  deactivateMenu(); shutdownGame(true); break;
        case 9:  deactivateMenu(); break;
        case 10: browseModHomepage(event.args[0]); break;
        case 11: activateMod(event.args[0]); break;
        case 12: playDemo(false, event.args[0]); break;
        case 13:
        {
            IBase* lpm = classManager->getSingleton("LocalProfileManager");
            if (static_cast<ILocalProfileManager*>(lpm)->getCurrentProfile())
                static_cast<ILocalProfileManager*>(lpm)->saveCurrentProfile();
            static_cast<ILocalProfileManager*>(lpm)->shutdown();  
            byte51 = true;
            shutdownGame(false);
            byte51 = false;
            break;
        }
        case 14:
        {
            swiffHost = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));
            if (IBase* pm = classManager->getSingleton("ProfileManager"))
                 
                static_cast<IProfileManager*>(pm)->setPendingTransition(false, std::string(""));
            shutdownGame(false);
            activateMenu(0);
            swiffHost->postMessage(SwiffHostMessage(1, event.args[0], 0));    
            break;
        }
        case 15:
            swiffHost = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));
            eventManager->postEvent(static_cast<EventCategory>(10), 5, 0, 0.0f);    
            swiffHost->setGameStarting(false);                       
            break;
        case 16: restartMenu(); break;
        case 17: byte51 = false; shutdownGame(false); break;
        case 18: restartBF2(); break;
        case 19: activateModAndJoinServer(event.args[0], event.args[1]); break;
        default: break;
        }
    }
#else
    (void)renderTicks; (void)renderDt; (void)wallDelta; (void)draw;
#endif
}

 
 
void BF2Engine::filterMenuInput(io::GameInput&)                            /* RECON: different 33:17904 */ {}

 
void BF2Engine::deactivateMenu()
{
#if !DEDICATED
    if (!menuLogic)
        return;
    time(&sessionStartTime);                                 
    if (menuLogic->getClassId() == CID_MainMenuLogic && musicPlayer)
        musicPlayer->setState(1, 0);
    else if (menuLogic->getClassId() == CID_BetweenRoundsLogic && musicPlayer)
        musicPlayer->setState(3, 0);
    menuActive = false;                                      
    if (hudManager)
        hudManager->showHelp(std::string(""), 0.0f);
    if (menuLogic)
        menuLogic->release();                                
    menuLogic = 0;
#endif
}

 
 
 
void BF2Engine::activateMenu(unsigned int classId)
{
#if !DEDICATED
    if (quitNextFrameFlag || isDedicated())
        return;
    settings->boolSet("GSMenu", true);                       
    IMenuLogic* logic = menuLogic;
    if (menuLogic)
    {
        deactivateMenu();
        logic = menuLogic;
    }
    unsigned int create = CID_MainMenuLogic;
    if (!classId || classId == CID_MainMenuLogic
        || (create = CID_EndOfRoundLogic,   classId == CID_EndOfRoundLogic)
        || (create = CID_BetweenRoundsLogic, classId == CID_BetweenRoundsLogic))
    {
        logic = static_cast<IMenuLogic*>(classManager->createInstance(create, IID_IMenuLogic, 0));    
        menuLogic = logic;
    }
    logic->setConsole(bf2Console);                           
    menuLogic->init();                                       
    menuLogic->getSwiffHost()->onMenuActivated();            
    menuActive = true;                                       
    if (gameLogic)
        gameLogic->stopPlayingVoMessages();                  
    if ((!classId || classId == CID_MainMenuLogic) && !s_menuMusicHold)
    {
        if (musicPlayer)
        {
            musicTraceSite("activateMenu");                           
            musicPlayer->setState(0, 0);
        }
    }
    s_menuMusicHold = false;
#else
    (void)classId;
#endif
}

 
void BF2Engine::restartMenu()
/* RECON: different 33:48523 */ {
#if !DEDICATED
    if (isDedicated())
        return;
    if (!menuLogic)
        return;
    const unsigned int classId = menuLogic->getClassId();
    deactivateMenu();
    ui::ISwiffHost* host = static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"));
    host->setMessageId(20);
    activateMenu(classId);
    host->setFlagE80(false);
#endif
}

 
 
void BF2Engine::playSound(const std::string&)                              {}

 
void BF2Engine::browseModHomepage(const std::string& url)
/* RECON: different 33:33911 */ {
#if !DEDICATED
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
     
    host::ClientHost::instance().minimize();
    if (!host::ClientHost::instance().openURL(url))
        return;
#else
    ShowWindow(window->getHwnd(), SW_MINIMIZE);              
    if (reinterpret_cast<INT_PTR>(ShellExecuteA(0, "open", url.c_str(), 0, 0, SW_SHOWNORMAL)) <= 32)
        return;
#endif
    quitNextFrameFlag = true;
#else
    (void)url;
#endif
}

 
 
bool BF2Engine::restartBF2()
{
#if !DEDICATED
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
     
     
     
     
    if (!macos::relaunchExecutable(commandLine))
        return false;
#else
     
     
    char fileName[MAX_PATH];
    GetModuleFileNameA(0, fileName, MAX_PATH);
    if (reinterpret_cast<INT_PTR>(ShellExecuteA(0, "open", fileName, commandLine.c_str(), 0, SW_SHOWNORMAL)) <= 32)
        return false;
#endif
    quitNextFrameFlag = true;
#endif
    return true;
}

#if !DEDICATED
 
 
bool BF2Engine::buildRestartCommandLine(const std::string& modPath, const std::string* joinAddress)
/* RECON: unverified */ {
     
     
     
    if (!modrestart::acceptableModPath(modPath))
    {
        std::fprintf(stderr, "Mod restart refused: mod path contains command-line syntax.\n");
        std::fflush(stderr);
        static_cast<ui::ISwiffHost*>(classManager->getSingleton("SwiffHost"))->postMessage(
            SwiffHostMessage(1, std::string("Cannot switch mods: the mod path contains command-line syntax."), 0));
        return false;
    }
     
     
    commandLine  = std::string(joinAddress ? " +modPath " : "+modPath ") + modPath;
    commandLine += " +multi 1";
    commandLine += " +restart 1";
     
     
    commandLine += onlineProvider::commandLineArguments();
    if (!settings->boolGet("GSFullScreen", false))
        commandLine += " +fullscreen 0";
    if (joinAddress)
    {
        commandLine += std::string(" +joinServer ") + *joinAddress;
        commandLine += std::string(" +port ") + formatString("%d", settings->intGet("GSPort", 16567));
    }
    if (IBase* lpm = classManager->getSingleton("LocalProfileManager"))
    {
        ILocalProfileManager* profiles = static_cast<ILocalProfileManager*>(lpm);
        if (LocalProfile* profile = profiles->getCurrentProfile())              
        {
             
             
             
            profiles->setPassword(profiles->getLoginPassword(), true);          
            std::string password = profiles->getPassword();                     
            commandLine += std::string(" +playerName ") + profile->gamespyNick;
            commandLine += std::string(" +playerPassword ") + password;
        }
    }
    return true;
}
#endif

 
bool BF2Engine::activateMod(const std::string& modPath)
{
#if !DEDICATED
    if (buildRestartCommandLine(modPath, 0))
        restartBF2();
    return true;
#else
    (void)modPath;
    return true;
#endif
}

 
bool BF2Engine::activateModAndJoinServer(const std::string& modPath, const std::string& address)
{
#if !DEDICATED
    if (buildRestartCommandLine(modPath, &address))
        restartBF2();
    return true;
#else
    (void)modPath; (void)address;
    return true;
#endif
}

 
 
void bf2ExitCallback(void* engine)
{
    if (engine)
        static_cast<BF2Engine*>(engine)->quitNextFrame();
}


#if !DEDICATED
IMenuLogic* menuLogic = 0;                   
hud::BF2HudManager* hudManager = 0;          
BF2VoipClient* bf2VoipClient = 0;            
IBase* g_renderer = 0;                       
 
 
IBase*& unresolvedGlobalA33C08 = ai::g_aiInstance;

 
 
 
bool modInfo_vslot0x30(IBase* modInfo, const std::string& modName)
/* RECON: unverified */ {
    return static_cast<IModInfo*>(modInfo)->getModFromPath(modName) != 0;
}

 
 
bool unresolvedGlobalA33C08_vslot0x18()
/* RECON: unverified */ {
    return ai::aiInstance()->isInitialized();
}
 
 
 
IBase* g_hudInformationLayer = 0;      IBase* g_distributedLightRenderer = 0;  IBase* g_localProfileManager = 0;
IBase* g_profileManager = 0;           IBase* g_rankManager = 0;               IBase* g_clanManager = 0;
IBase* g_newsManager = 0;              IBase* g_autoPatch = 0;                 IBase* g_persistence = 0;
IBase* g_menuTeamManager = 0;          IBase* g_globalSettings = 0;            IBase* g_videoSettings = 0;
IBase* g_audioSettings = 0;            IBase* g_controlSettings = 0;           IBase* g_generalSettings = 0;
IBase* g_hapticSettings = 0;           IBase* g_serverBrowserManager = 0;      IBase* g_swiffHost = 0;
IBase* g_demoLibrary = 0;              IBase* g_serverLogoManager = 0;
IBase* g_gameServerSettings = 0;        
#endif

}  
}  
static int stub_end(int*) /* RECON: stub 33:1040 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:35383 dice::hfe::PerformanceLogging::handleEvent */
/* RECON: missing 33:57054 std::_Rb_tree::_Rb_tree */
