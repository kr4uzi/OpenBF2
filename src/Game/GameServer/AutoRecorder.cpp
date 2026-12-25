/* RECON: partial 33:673 */ #line 1 "Game/GameServer/AutoRecorder.cpp"
 
 

#include "AutoRecorder.h"

#include "GameServer.h"
#include "ServerSettings.h"                    
#include "../IGame.h"                          
#include "../IGameLogic.h"                     
#include "../Main/BF2Engine.h"                 
#include "../Main/Demo.h"                      
#include "../../Core/Debug.h"                  
#include "../../Core/EventManager.h"           
#include "../../Core/StringUtil.h"             
#include "../../Core/System.h"                 
#include "../../Core/SystemInfo.h"             
#include "../../Core/SettingsRepostitory.h"    

#include <cstdlib>                             

#if defined(_WIN32)
#include <windows.h>                           
#include <shellapi.h>
#endif

#include <sstream>
#include <string>

namespace dice {
namespace hfe {

 
 
 
extern BF2Engine* bf2Engine;

 
 
 
const char* process_autodemo_synchronized_(const char* hookProgram, const char* file)
/* RECON: different 33:58468 */ {
#if defined(_WIN32)
    std::ostringstream oss;
    oss << "\"\"\"" << file << "\"\"\"";
    const std::string parameters = oss.str();

    SHELLEXECUTEINFOA info;
    std::memset(&info, 0, sizeof(info));
    info.cbSize       = sizeof(SHELLEXECUTEINFOA);             
    info.fMask        = 1344;                                  
    info.lpVerb       = "open";
    info.lpFile       = hookProgram;
    info.lpParameters = parameters.c_str();

    if (!ShellExecuteExA(&info))
        return "failed to launch hook program";

    DWORD exitCode;
    if (info.hProcess)
    {
        for (;;)
        {
            while (WaitForSingleObject(info.hProcess, INFINITE))
                ;
            if (GetExitCodeProcess(info.hProcess, &exitCode) && exitCode != STILL_ACTIVE)
                break;
        }
    }
    return exitCode != 0 ? "dep: autodemo hook program failed w/ non-zero exit code" : 0;
#else
     
    std::ostringstream oss;
    oss << hookProgram << " " << file;
    const std::string command = oss.str();
    const int status = std::system(command.c_str());
    if (status == 0)
        return 0;
    if (status == -1)
        return "dep: autodemo hook system(3) failed (fork failed?)";
    return "dep: autodemo hook program failed w/ non-zero exit code";
#endif
}

 

 
AutoRecorderHookThread::AutoRecorderHookThread()
    : m_state(0)
    , m_owner(0)
    , m_mutex(0)
    , m_quit(false)
{
}

AutoRecorderHookThread::~AutoRecorderHookThread()
{
}

 
void AutoRecorderHookThread::init(AutoRecorder* owner, Mutex* mutex, const std::string& hookCommand)
{
    m_owner = owner;
    m_mutex = mutex;
    m_hookCommand = hookCommand;
}

 
void AutoRecorderHookThread::processFile(const std::string& file)
{
    m_pendingFile = file;
}

 
 
 
void AutoRecorderHookThread::run()
/* RECON: unverified 33:44478 */ {
    m_mutex->lock();

    while (!m_quit)
    {
        m_state = 1;                                           

        while (!m_quit && m_pendingFile.empty())
        {
            m_mutex->unlock();
            g_system->sleep(500);
            m_mutex->lock();
        }

        m_state = 2;                                           
        const char* error = 0;
        m_mutex->unlock();

         
        if (!m_quit || !m_pendingFile.empty())
            error = process_autodemo_synchronized_(m_hookCommand.c_str(), m_pendingFile.c_str());

        m_mutex->lock();
        m_pendingFile.clear();                                 
        m_owner->hookCompleted(error);                         
    }

    m_mutex->unlock();
}

 

 
 
AutoRecorder::AutoRecorder(GameServer* gameServer, Demo* demo)
    : m_gameServer(gameServer)
    , m_demo(demo)
    , m_recording(false)
    , m_hookDone(false)
/* RECON: different 33:13547 33:62979 */ {
    const std::string hook(serverSettings->m_autoDemoHook);    
    if (!hook.empty())
    {
        m_hookThread.init(this, &m_mutex, hook);
        m_hookThread.start(0, static_cast<Thread::Priority>(2));    
    }

    eventManager->registerEventHandler(ECGameLogic, this, 0);       
}

 
 
 
AutoRecorder::~AutoRecorder()
/* RECON: different 33:12409 33:36518 33:60123 */ {
    eventManager->unregisterEventHandler(ECGameLogic, this);        

    m_mutex.lock();
    m_hookThread.m_quit = true;
    m_mutex.unlock();

    m_hookThread.stop();
}

 
void AutoRecorder::handleEvent(EventCategory category, unsigned int id, EventNode*, void* data)
{
    if (category == ECGameLogic && id == 1 && *static_cast<int*>(data) == 2)
        roundFinished();
}

 
void AutoRecorder::hookCompleted(const char* error)
{
    m_hookDone = true;
    if (!error)
        m_hookError.clear();
    else
        m_hookError = error;
}

 
std::string AutoRecorder::makeFilename()
/* RECON: different 33:40727 */ {
    std::string stamp = systemInfo()->getDateTimeString();

    for (;;)
    {
        const std::string::size_type bad = stamp.find_first_not_of("0123456789_");
        if (bad == std::string::npos)
            break;
        stamp[bad] = '_';
    }

    std::string modDir = settings->stringGet(std::string("GSModDirectory"), std::string("mods/bf2"));
    modDir.append("/");

    std::string name = modDir + std::string("demos/auto_") + stamp;
    name.append(".bf2demo");
    return name;
}

 
 
 
void AutoRecorder::roundStarted()
/* RECON: different 33:57468 */ {
    m_mutex.lock();

    if (gameLogic->getBeginRoundState() == 3
        && !m_recording
        && serverSettings->m_autoRecord)
    {
        m_demoFile = makeFilename();
        if (!m_demoFile.empty())
        {
            m_demo->recordDemo(m_gameServer, m_demoFile, bf2Engine->bf2Console);
            m_recording = true;
            if (game)
                m_mapName = game->getCurrentMapName();
        }
    }

    m_mutex.unlock();
}

 
void AutoRecorder::roundFinished()
/* RECON: different 33:68316 */ {
    m_mutex.lock();

    if (m_recording)
    {
        m_demo->stop(m_gameServer);

        const int hookState = m_hookThread.m_state;
        if (hookState != 0)
        {
            if (hookState == 2)
            {
                Debug(DEBUGTYPE_8, "Game/GameServer/AutoRecorder.cpp", 136, __FUNCTION__)
                    << "dep: cannot call auto-recording hook for " << m_demoFile
                    << ", last file (" << m_lastFile << ") is still processing";
            }
            else
            {
                Debug(DEBUGTYPE_1, "Game/GameServer/AutoRecorder.cpp", 139, __FUNCTION__)
                    << "Uploading demo file " << m_demoFile << " ...";
                m_lastFile = m_demoFile;
                m_demoFile.erase();                            
                m_hookThread.processFile(m_lastFile);
            }
        }
        m_recording = false;
    }

    m_mutex.unlock();
}

 
 
 
class AutoRecorderLock
{
public:
    explicit AutoRecorderLock(Mutex& mutex) : m_mutex(mutex) /* RECON: unverified */ { m_mutex.lock(); }
    ~AutoRecorderLock() /* RECON: unverified */ { m_mutex.unlock(); }

private:
    Mutex& m_mutex;
};

void AutoRecorder::update()
/* RECON: different 33:33076 */ {
    bool completed = false;
    bool failed    = false;
    std::string fileName;

    {
    AutoRecorderLock lock(m_mutex);

    if (m_hookDone)
    {
        completed = true;
        fileName  = extractFileName(m_lastFile);
        m_hookDone = false;

        if (!m_hookError.empty())
        {
            Debug(DEBUGTYPE_1, "Game/GameServer/AutoRecorder.cpp", 87)
                << "Demo upload failed. Check 'rotate_demo_err.txt' for more info.";
            failed = true;
        }
    }
    }

    if (completed && !failed)
        m_gameServer->onAutoRecordingAvailable(fileName, m_mapName);
}

}  
}  
