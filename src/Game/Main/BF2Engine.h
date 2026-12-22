/* RECON: partial */ #line 1 "Game/Main/BF2Engine.h"

#ifndef BF2ENGINE_H
#define BF2ENGINE_H

#include <string>
#include <vector>

#include "../../IO/IInputFilter.h"
#include "../IEventListener.h"
#include "../../Core/Mutex.h"
#include <list>
#include <ctime>

namespace bf2editor { class EngineAccess; }

namespace dice {
namespace hfe {

class BF2;
class BF2Console;
class BF2EngineSetup;
class BF2Log;
class BF2Render;
class BF2Window;
class Window;
class IBase;
class BF2FrameInterpolator;
class MusicPlayer;
 
 
struct SingleInstanceGuard;
class IMenuLogic;
class Demo;
class EventNode;
class Mutex;
class PerformanceLogging;
class StatusMonitor;
class Thread;
class TickCalculator;

#include "enumfwd/EventCategory.h"


namespace io { class GameInput; class PlayerInput; }
namespace world { unsigned int getCurrentFrame(); }

 
 
 
class BF2Engine : public io::IInputFilter,
                  public IEventListener
{
public:
    explicit BF2Engine(BF2* bf2);
    virtual ~BF2Engine();

     
    bool init(const std::string& commandLine);
     
    bool shutdown();
    bool initEngine();
    bool shutdownEngine();
    void initDefaultSettings();
    bool parseParameters(const std::string& cmd);
    bool initLocalization();
    void closeLog();

     
    bool mainLoop();
    void quitNextFrame();
    float getAverageFPS() const;
    void  setLockFPS(int fps);
    int   getLockFPS() const;

     
    bool startGame(bool noAutoJoin, bool);
     
    void shutdownGame(bool);
    bool startMission(const std::string& map, const std::string& mode);
    bool hostServer(const std::string&, const std::string&);
    bool joinServer(const std::string& address, int port);

     
    bool playDemo(bool fromConfigName, const std::string& name);
     
    void recordDemo(const std::string& name);
    void stopRecording();
    void shutdownDemo();

     
    virtual bool filterGameInput(io::GameInput&);
    virtual bool filterPlayerInput(io::PlayerInput&);
    void updateInput(int, float);
    void updateMenuInput(int, float);

    virtual void handleEvent(EventCategory, unsigned int, EventNode*, void*);

    bool loadAI();
    void shutdownAI();

    int  getTouchedServerCount();
    void markAsStillRunning();
    void updateStatusMonitor(bool);

    void setMenuActive(bool);
     
    bool getMenuActive() const;
    bool isMoviePlaying() const;  

     
#if DEDICATED && defined(_WIN32)
     
     
     
    Window* getWindow() const /* RECON: unverified */ { return window; }
#else
    BF2Window* getWindow() const /* RECON: unverified */ { return window; }
#endif
     
    BF2* getApplication() const /* RECON: unverified */ { return bf2; }
    MusicPlayer* getMusicPlayer() const /* RECON: unverified */ { return musicPlayer; }
     
    bool getAllowToggleFullscreen() const /* RECON: unverified */ { return byte64; }
    void setAllowToggleFullscreen(bool allow) /* RECON: unverified */ { byte64 = allow; }
    BF2Render* getBF2Render() const /* RECON: unverified */ { return bf2Render; }
    void activateMenu(unsigned int);
    void deactivateMenu();
    void restartMenu();
    void renderMenu(int, float, double, bool);
    void filterMenuInput(io::GameInput&);
    void playMovie(std::string, int);
    void checkMovie();
    void playSound(const std::string&);
    void browseModHomepage(const std::string&);
    void restartBF2();
    void activateMod(const std::string&);
    void activateModAndJoinServer(const std::string&, const std::string&);
#if !DEDICATED
     
    bool buildRestartCommandLine(const std::string& modPath, const std::string* joinAddress);
#endif

     
    friend class BF2EngineSetup;
    friend class GameServer;
    friend class MainMenuLogic;
    friend class BetweenRoundsLogic;
    friend class EndOfRoundLogic;
    friend class LoadGameLogic;
    friend class SwiffHost;
    friend class AutoRecorder;
    friend class HealthMonitor;  
    friend class BF2FrameInterpolator;
     
    friend struct BF2EngineFixture;
    friend class BF2Render;
    friend class GameClient;
    friend unsigned int world::getCurrentFrame();
    friend class CheckServerAliveThread;
     
    friend class ::bf2editor::EngineAccess;

 
 
private:

      BF2*                bf2;  
      BF2EngineSetup*     bf2EngineSetup;  
#if DEDICATED && defined(_WIN32)
      Window*             window;  
#else
      BF2Window*          window;  
#endif
      BF2Console*         bf2Console;  
      BF2Render*          bf2Render;  
      BF2FrameInterpolator* frameInterpolator;  
      StatusMonitor*      statusMonitor;  
      float               frameTime;  
      std::vector<float>  frames;  
      float           mainLoopDeltaTime;  
      int                 framesIndex;  
      int                 dword3C;  
      int                 dword40;  
      bool            quitNextFrameFlag;  
      std::string         m_playerName;  
      std::string         commandLine;  
      bool                menuActive;  
      bool                byte51;  
      bool                byte52;  
      bool                byte53;  
      unsigned int        dword54;  
      BF2Log*             bf2Log;  
      bool                byte5C;  
      int                 lockFPS;  
      bool                byte64;  
      TickCalculator*     tickCalculator;  
      int                 dword6C;  
      bool                byte70;  
      PerformanceLogging* performanceLogging;  
      bool                byte78;  
      double              double7C;  
      int                 dword84;  
      int                 dword88;  
      int                 dword8C;  
      int                 dword90;  
      unsigned int        dword94;  
      unsigned int        dword98;  
      int                 dword9C;  
      int                 dwordA0;  
      int                 dwordA4;  

      Demo*               demo;  
      MusicPlayer*        musicPlayer;  
#if !DEDICATED
    struct MovieEntry  
    {
        std::string name;
        int         flag;
    };
      int                    dwordF0;  
      IBase*                 moviePlayer;  
      std::list<MovieEntry>  movies;  
      int                    movieFlag;  
#endif
      void*               dwordB0;  
      int                 dwordB4;  
      Mutex               mutex1;  
      Mutex               mutex2;  
      Thread*        checkServerAliveThread;  
      bool                byteC4;  
      unsigned int        touchedServerCount;  
      SingleInstanceGuard* instanceGuard;  
      int*                savedPauseState;  
      time_t              sessionStartTime;  
};
 
 
struct SingleInstanceGuard
{
#if defined(_WIN32) && !DEDICATED
      void* handle;  
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
    int lockFd;
#endif
      bool isFirstInstance;
    SingleInstanceGuard();
    ~SingleInstanceGuard();
};

#if !DEDICATED
 
extern IMenuLogic* menuLogic;
#endif

}  
}  

#endif
