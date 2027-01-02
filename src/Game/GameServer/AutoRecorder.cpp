/* RECON: partial 33:673 */ #line 1 "Game/GameServer/AutoRecorder.cpp"
 
 
#include <iostream>
#include "AutoRecorder.h"

#include "GameServer.h"
#include "ServerSettings.h"                    
#include "../IGame.h"                          
#include "../IGameLogic.h"                     
#include "../Main/BF2Engine.h"                 
#include "../Main/Demo.h"                      
#include "../../Core/Debug.h" // [CHOSEN, not recovered] existing include spelling retained
#include "../../Core/EventManager.h"           
#include "../../Core/StringUtil.h"             
#include "../../Core/System.h"                 
#include "../../Core/SystemInfo.h"             
#include "../../Core/SettingsRepostitory.h"    

#include <cstdlib> // [CHOSEN, not recovered] existing include spelling retained

#if defined(_WIN32) // [CHOSEN, not recovered] existing platform split retained
#include <windows.h> // [CHOSEN, not recovered] existing include spelling retained
#include <shellapi.h> // [CHOSEN, not recovered] existing include spelling retained
#endif // [CHOSEN, not recovered] existing platform split retained

#include <sstream> // [CHOSEN, not recovered] existing include spelling retained
#include <string> // [CHOSEN, not recovered] existing include spelling retained

namespace dice {
namespace hfe {

 
 
 
extern BF2Engine* bf2Engine;

 
 
 
const char* process_autodemo_synchronized_(const char* hookProgram, const char* file) // [CHOSEN, not recovered] existing parameter names retained
/* RECON: different 33:58468 */ {
#if defined(_WIN32) // [CHOSEN, not recovered] existing platform split retained
    std::ostringstream oss; // [CHOSEN, not recovered] Windows path absent from Linux listing
    oss << "\"\"\"" << file << "\"\"\""; // [CHOSEN, not recovered] Windows path absent from Linux listing
    const std::string parameters = oss.str(); // [CHOSEN, not recovered] Windows path absent from Linux listing

    SHELLEXECUTEINFOA info; // [CHOSEN, not recovered] Windows path absent from Linux listing
    std::memset(&info, 0, sizeof(info)); // [CHOSEN, not recovered] Windows path absent from Linux listing
    info.cbSize       = sizeof(SHELLEXECUTEINFOA); // [CHOSEN, not recovered] Windows path absent from Linux listing
    info.fMask        = 1344; // [CHOSEN, not recovered] Windows path absent from Linux listing
    info.lpVerb       = "open"; // [CHOSEN, not recovered] Windows path absent from Linux listing
    info.lpFile       = hookProgram; // [CHOSEN, not recovered] Windows path absent from Linux listing
    info.lpParameters = parameters.c_str(); // [CHOSEN, not recovered] Windows path absent from Linux listing

    if (!ShellExecuteExA(&info)) // [CHOSEN, not recovered] Windows path absent from Linux listing
        return "failed to launch hook program"; // [CHOSEN, not recovered] Windows path absent from Linux listing

    DWORD exitCode; // [CHOSEN, not recovered] Windows path absent from Linux listing
    if (info.hProcess) // [CHOSEN, not recovered] Windows path absent from Linux listing
    { // [CHOSEN, not recovered] Windows path absent from Linux listing
        for (;;) // [CHOSEN, not recovered] Windows path absent from Linux listing
        { // [CHOSEN, not recovered] Windows path absent from Linux listing
            while (WaitForSingleObject(info.hProcess, INFINITE)) // [CHOSEN, not recovered] Windows path absent from Linux listing
                ; // [CHOSEN, not recovered] Windows path absent from Linux listing
            if (GetExitCodeProcess(info.hProcess, &exitCode) && exitCode != STILL_ACTIVE) // [CHOSEN, not recovered] Windows path absent from Linux listing
                break; // [CHOSEN, not recovered] Windows path absent from Linux listing
        } // [CHOSEN, not recovered] Windows path absent from Linux listing
    } // [CHOSEN, not recovered] Windows path absent from Linux listing
    return exitCode != 0 ? "dep: autodemo hook program failed w/ non-zero exit code" : 0; // [CHOSEN, not recovered] Windows path absent from Linux listing
#else // [CHOSEN, not recovered] existing platform split retained
     
    std::ostringstream oss; // [CHOSEN, not recovered] existing stream name retained
    std::ostream& command = oss << hookProgram; // [CHOSEN, not recovered] separate prefix for filename check
    if (!file || !*file) // [CHOSEN, not recovered] check for missing demo filename
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "dep: missing filename for autodemo hook " << oss.str(); // [CHOSEN, not recovered] removed diagnostic, text guessed
    command << " " << file; // [CHOSEN, not recovered] remaining insertions follow filename check
    const int status = std::system(oss.str().c_str()); // [CHOSEN, not recovered] status name and qualification retained
    if (status == 0) // [CHOSEN, not recovered] early success return inferred from cleanup
        return 0;
    if (status == -1) // [CHOSEN, not recovered] separate failure test inferred from cleanup
        return "dep: autodemo hook system(3) failed (fork failed?)";
    return "dep: autodemo hook program failed w/ non-zero exit code";
#endif // [CHOSEN, not recovered] existing platform split retained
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
{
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

 
class AutoRecorderLock // [CHOSEN, not recovered] existing guard moved before first use
{ // [CHOSEN, not recovered] existing guard moved before first use
public: // [CHOSEN, not recovered] existing guard moved before first use
    explicit AutoRecorderLock(Mutex& mutex) : m_mutex(mutex) /* RECON: unverified */ { m_mutex.lock(); } // [CHOSEN, not recovered] existing guard moved before first use
    ~AutoRecorderLock() /* RECON: unverified */ { m_mutex.unlock(); } // [CHOSEN, not recovered] existing guard moved before first use

private: // [CHOSEN, not recovered] existing guard moved before first use
    Mutex& m_mutex; // [CHOSEN, not recovered] existing guard moved before first use
}; // [CHOSEN, not recovered] existing guard moved before first use

void AutoRecorder::roundFinished()
/* RECON: different 33:68316 */ {
    AutoRecorderLock lock(m_mutex); // [CHOSEN, not recovered] reuse update's guard for saved mutex

    if (m_recording) // [CHOSEN, not recovered] retain nested recording test
    {
        m_demo->stop(m_gameServer);

        AutoRecorderHookThread& hookThread = m_hookThread; // [CHOSEN, not recovered] reference for saved hook address
        const int hookState = hookThread.m_state; // [CHOSEN, not recovered] named local for shared state read
        if (hookState != 0) // [CHOSEN, not recovered] retain nested state tests
        {
            if (hookState == 2) // [CHOSEN, not recovered] retain busy branch first
            {
                Debug(DEBUGTYPE_8, "Game/GameServer/AutoRecorder.cpp", 136).getStream() // [CHOSEN, not recovered] enum alias and default function argument
                    << "dep: cannot call auto-recording hook for " << m_demoFile // [CHOSEN, not recovered] retain chained stream insertions
                    << ", last file (" << m_lastFile << ") is still processing"; // [CHOSEN, not recovered] retain chained stream insertions
            }
            else // [CHOSEN, not recovered] retain upload as alternative
            {
                Debug(DEBUGTYPE_1, "Game/GameServer/AutoRecorder.cpp", 139).getStream() // [CHOSEN, not recovered] enum alias and default function argument
                    << "Uploading demo file " << m_demoFile << " ..."; // [CHOSEN, not recovered] retain chained stream insertions
                m_lastFile = m_demoFile; // [CHOSEN, not recovered] assignment spelling for string assign
                m_demoFile.clear(); // [CHOSEN, not recovered] clear inferred from full string mutation
                hookThread.processFile(m_lastFile); // [CHOSEN, not recovered] call through saved hook reference
            }
        }
        m_recording = false;
    }
}


std::string AutoRecorder::makeFilename()
{
    std::string stamp = systemInfo()->getDateTimeString();

    for (;;)
    {
        const std::string::size_type bad = stamp.find_first_not_of("0123456789_");
        if (bad == std::string::npos)
            break;
        stamp[bad] = '_';
    }

    return settings->stringGet(std::string("GSModDirectory"), std::string("mods/bf2"))
        + "/" + std::string("demos/auto_") + stamp + ".bf2demo";
}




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
