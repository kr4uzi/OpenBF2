/* RECON: partial 33:79 */ #line 1 "Game/Main/BF2.cpp"
 

#if defined(__APPLE__) && !DEDICATED
#include "../../Platform/macOS/Warmup.h"    
#include "../../Platform/macOS/NativeFullscreen.h"
#include "BF2ClientSeams.h"
#endif
#include "BF2.h"

#include "BF2Engine.h"                               
                                                     
#include "../../Core/System.h"                       
#include "../../IO/SettingsManager.h"                
#include "../../Core/SettingsRepostitory.h"
#include "../../Core/Debug.h" // [CHOSEN, not recovered] include for inferred error logging
#include "CommandLineJoin.h"                          

 
 
namespace dice { namespace hfe {
namespace memory { void memory_update_modules(const char* = 0); }
} }

 
namespace dice { namespace hfe {
namespace memory { void memory_update_modules(const char*) { } }
} }

#include <sstream>
#include <iostream>
#include <cstdio>                                     

#if defined(_WIN32)
#  include <windows.h>
#  include <cstring>                                  
#  include <cstdlib>                                  
#  include "../../Core/SystemInfo.h"                  
#  include "../../Core/StringUtil.h"                  
#  include "../../IO/Input/Input.h"                   
#  include "../Utility/BuildNrUtil.h"                 
#  include "../Utility/Vars.h"                        
#  include "BF2Window.h"                              
#  if !DEDICATED
#    include <dbghelp.h>                              
#    include <psapi.h>                                
#    include "../../Sound/BfSound.h"                  
#    include "../../Sound/NullSound.h"                
#    include "../../Menu/IMenuLogic.h"                
#    include "../../Menu/ISwiffHost.h"                
#    include "BF2Console.h"                           
#    include "../../Platform/Windows/WinInputScript.h"  
#  endif
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
 
 
#  include <cstdlib>                                  
#  include "../../IO/Input/Input.h"                   
#  include "../Utility/Vars.h"                        
#  include "BF2Window.h"                              
#  include "../../Sound/BfSound.h"                    
#  include "../../Sound/NullSound.h"                  
#  include "../../Menu/IMenuLogic.h"                  
#  include "BF2Console.h"                             
#  include "../../Platform/Host/ClientHost.h"
#  include "../../Platform/macOS/MacSystem.h"
#  if defined(__APPLE__)
#    include "../../Platform/Gfx/Metal/EffectShaders.h"
#  endif
#endif

namespace dice {
namespace hfe {

 
 
 
extern System*              g_system;                
                                                     
extern BF2Engine*           bf2Engine;               
extern SettingsRepostitory* settings;                
                                                     
                                                     

#if defined(_WIN32)
class IBase;
namespace io { extern IBase* inputManager; }         

 
 
static void allowAccessibilityShortcutKeys(bool allow);
static void restoreDesktopSettings();
#  if !DEDICATED
#    if defined(_M_IX86)
typedef ULONG LoadedModuleBase;
#    else
 
 
typedef DWORD64 LoadedModuleBase;
#    endif
static BOOL CALLBACK lockLoadedModule(PCSTR moduleName, LoadedModuleBase moduleBase, ULONG moduleSize, PVOID userContext);
static void trimOtherProcessesAndFileCache();
static int  bf2MessageHandler(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
#  endif
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
class IBase;
namespace io { extern IBase* inputManager; }         

 
static void restoreDesktopSettings();
static int  bf2MessageHandler(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
#endif

BF2::BF2()
{
}

 
 
BF2::~BF2()
{
    shutdown();
}

bool BF2::init(const std::string& commandLine) // [CHOSEN, not recovered] retained command line parameter name
{
    m_engine = new BF2Engine(this); // [CHOSEN, not recovered] retained member name at offset zero
    if (!m_engine) // [CHOSEN, not recovered] retained allocation failure guard
        return false; // [CHOSEN, not recovered] retained early failure return

    bf2Engine = m_engine;

    if (!m_engine->init(commandLine)) // [CHOSEN, not recovered] retained initialization failure guard
        return false; // [CHOSEN, not recovered] retained early failure return

#if defined(_WIN32) && !DEDICATED // [CHOSEN, not recovered] retained Windows client guard
    EnumerateLoadedModules(GetCurrentProcess(), lockLoadedModule, 0); // [CHOSEN, not recovered] retained Windows client module handling
    trimOtherProcessesAndFileCache(); // [CHOSEN, not recovered] retained Windows client cache handling
#endif // [CHOSEN, not recovered] retained Windows client guard
    memory::memory_update_modules(); // [CHOSEN, not recovered] implicit null argument retained

    const bool hasLevel = !settings->stringGet("GSLoadLevel", "").empty(); // [CHOSEN, not recovered] empty literal and named emptiness test
    const bool hasJoin = !settings->stringGet("GSJoinAddress", "").empty(); // [CHOSEN, not recovered] empty literal and named emptiness test
    const bool playNow = settings->intGet("playNow", 0) == 1; // [CHOSEN, not recovered] retained named integer comparison

    m_engine->getMenuActive(); // [CHOSEN, not recovered] retained discarded menu result

    if (settings->boolGet("GSDedicated", false) || hasLevel || hasJoin || playNow) // [CHOSEN, not recovered] retained short circuit expression
    {
        BF_ASSERT(m_engine); // [CHOSEN, not recovered] removed diagnostic, text guessed
        const bool started = m_engine->startGame(false, true); // [CHOSEN, not recovered] retained named game start result
#if defined(__APPLE__) && !DEDICATED // [CHOSEN, not recovered] retained Apple client guard
        bf2warmup::startResult(started); // [CHOSEN, not recovered] retained Apple client warmup callback
#else // [CHOSEN, not recovered] retained other platform handling
        (void)started; // [CHOSEN, not recovered] retained unused result cast
#endif // [CHOSEN, not recovered] retained Apple client guard
    }

#if defined(_WIN32) && !DEDICATED // [CHOSEN, not recovered] retained Windows client guard
    if (Window* window = m_engine->getWindow()) // [CHOSEN, not recovered] retained Windows client window check
        window->addMessageHandler(bf2MessageHandler); // [CHOSEN, not recovered] retained Windows client message handler
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED // [CHOSEN, not recovered] retained Apple and Linux client guard
    if (Window* window = m_engine->getWindow()) // [CHOSEN, not recovered] retained native client window check
        window->addMessageHandler(bf2MessageHandler); // [CHOSEN, not recovered] retained native client message handler
#endif // [CHOSEN, not recovered] retained client window guards
    return true;
}

void BF2::shutdown()
{
    m_engine->shutdown();
     
     
    if (m_engine)
        delete m_engine;
}

bool BF2::run()
{
    handleInGameWinMessages();
    return m_engine->mainLoop();
}

void BF2::startDemo(const std::string& demoName)
{
    if (m_engine)
        m_engine->playDemo(true, demoName);
}

 
int BF2::handleInGameWinMessages()
{
#if defined(_WIN32)
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE | PM_NOYIELD))             
    {
        if (msg.message == WM_QUIT)                                           
        {
            restoreDesktopSettings();                
            exit(0);                                 
        }
#  if !DEDICATED
         
         
        if (inputscript::winInputScriptActive() && inputscript::winInputScriptIsRealInput(msg.message))
            continue;
#  endif
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    unsigned int deviceMask = static_cast<unsigned int>(-1);
#  if !DEDICATED
    if (menuLogic)
        deviceMask = static_cast<unsigned int>(-2);                           
     
    if (inputscript::winInputScriptActive() && m_engine && m_engine->getWindow())
        inputscript::winInputScriptPump(m_engine->getWindow()->getHwnd(), menuLogic != 0);
#  endif
    if (m_engine)
    {
         
        if (Window* window = m_engine->getWindow())                           
        {
            const bool hasFocus = window->getHasFocus();                      
            if (io::inputManager)
                static_cast<io::IInputManager*>(io::inputManager)->setHasFocus(hasFocus, deviceMask);    
#  if !DEDICATED
             
             
            if (!settings->boolGet("GSDeveloper", false) && g_bfSound && g_bfSound->engine())
            {
                ISoundEngine* engine = g_bfSound->engine();                   
                engine->setMasterVolume(hasFocus ? 1.0f : 0.0f);              
            }
#  endif
        }
    }
#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
     
     
    if (host::ClientHost::instance().pumpEvents())
    {
        restoreDesktopSettings();
        exit(0);                                     
    }

#if defined(__APPLE__)
     
     
    bf2metal::createFinishedEffectShaders();

     
     
     
    if (m_engine && m_engine->getWindow() && m_engine->getBF2Render()
        && m_engine->getBF2Render()->getRenderer())
        macos::reconcileFullscreen(m_engine->getWindow()->getFullscreen(),
                                  settings->boolGet("GSFullScreen", false),
                                  host::ClientHost::instance().isFullscreen(),
                                  [this] { m_engine->getBF2Render()->toggleFullscreen(); });
#endif

    unsigned int deviceMask = static_cast<unsigned int>(-1);
    if (menuLogic)
        deviceMask = static_cast<unsigned int>(-2);
    if (m_engine)
    {
        if (Window* window = m_engine->getWindow())
        {
            const bool hasFocus = window->getHasFocus();
            if (io::inputManager)
                static_cast<io::IInputManager*>(io::inputManager)->setHasFocus(hasFocus, deviceMask);
            if (!settings->boolGet("GSDeveloper", false) && g_bfSound && g_bfSound->engine())
            {
                ISoundEngine* engine = g_bfSound->engine();
                engine->setMasterVolume(hasFocus ? 1.0f : 0.0f);
            }
        }
    }
#endif
    return 0;
}

}  
}  


#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED

 
 

namespace dice {
namespace hfe {

using namespace hostmsg;

 
 
 
static void restoreDesktopSettings()
/* RECON: unverified */ {
    host::ClientHost& host = host::ClientHost::instance();
    host.setRelativeMouseMode(false);
    host.preventDisplaySleep(false);
}

 
char menuKeyBuffer[256];
int  menuKeyCount     = 0;
int  menuKeyRead      = 0;
int  menuKeyWrite     = 0;

 
static int pushConsoleChar(char c)
/* RECON: unverified */ {
    int index = consoleCharWrite;
    if (consoleCharWrite > 255)
        index = 0;
    consoleCharBuffer[index] = c;
    consoleCharWrite = index + 1;
    if (++consoleCharCount > 255)
        consoleCharCount = 0;
    return 0;
}

 
static int pushMenuKey(char key)
/* RECON: unverified */ {
    int index = menuKeyWrite;
    if (menuKeyWrite > 255)
        index = 0;
    menuKeyBuffer[index] = key;
    menuKeyWrite = index + 1;
    if (++menuKeyCount > 255)
        menuKeyCount = 0;
    return 0;
}

 
 
static bool controlKeyDown()
/* RECON: unverified */ {
    return host::ClientHost::instance().controlShortcutDown();
}

static bool altKeyDown()
/* RECON: unverified */ {
    return (host::ClientHost::instance().modifierFlags() & host::HostModAlt) != 0;
}

 
 
 
 
static int bf2MessageHandler(HWND  , UINT message, WPARAM wParam, LPARAM lParam)
/* RECON: unverified */ {
    if (message > WM_LBUTTONDOWN)
    {
        if (message == WM_LBUTTONUP)
        {
            if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            {
                menuLogic->onMouseButtonUp();
                return 0;
            }
        }
        else if (message == WM_LBUTTONDBLCLK)
        {
            if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            {
                menuLogic->onMouseDoubleClick();
                return 0;
            }
        }
        return 0;
    }
    if (message == WM_LBUTTONDOWN)
    {
        if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            menuLogic->onMouseButtonDown();
        return 0;
    }
    if (message == WM_MOUSEMOVE)
    {
        if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            menuLogic->onMouseMove(static_cast<unsigned short>(lParam & 0xFFFF),
                                   static_cast<unsigned short>((lParam >> 16) & 0xFFFF));
        return 0;
    }

    switch (message)
    {
    case WM_KEYDOWN:
        if (!settings)
            return 0;
        if (settings->boolGet("GSDedicated", false))
            return 0;
        if (!menuLogic || wParam != VK_DELETE)
            return 0;
        pushMenuKey(127);                            
        return 0;

    case WM_CHAR:
        if (!settings)
            return 0;
        if (settings->boolGet("GSDedicated", false))
            return 0;
        pushConsoleChar(static_cast<char>(wParam));
        if (!menuLogic || (menuLogic->getConsole() && menuLogic->getConsole()->getConsoleActive()))
            return 0;
        if (!controlKeyDown() || (controlKeyDown() && altKeyDown()))
        {
            if (static_cast<unsigned char>(wParam) == 27)  
                menuLogic->onEscape();
            else
                pushMenuKey(static_cast<char>(wParam));
            return 0;
        }
        {
            const char key = static_cast<char>(wParam | 0x60);
            if (key == 'v' || key == 'c' || key == 'x')
                pushMenuKey(key);
        }
        return 0;

    default:
        return 0;
    }
}

 
 
static int bf2NativeMain(const std::string& commandLine)
/* RECON: unverified */ {
    host::ClientHost& host = host::ClientHost::instance();
    if (!host.initApplication())                     
        return 42;
    host.preventDisplaySleep(true);                  

    g_system->restoreFPUExceptions();
    BF2* bf2 = new BF2();
    if (!bf2->init(commandLine))
    {
        restoreDesktopSettings();
        return 42;
    }

    Vars::enableProfiling(true);
    const std::string demo = settings->stringGet("GSDemo", std::string());
    if (!demo.empty() && bf2Engine)
        bf2Engine->playDemo(true, demo);

    do
    {
        g_system->restoreFPUExceptions();
        bf2->handleInGameWinMessages();
    }
    while (bf2Engine->mainLoop());

#if defined(__APPLE__)
     
     
     
    macos::handOverActivation(macos::relaunchedProcessId());
#endif

    Vars::enableProfiling(false);
    if (Window* window = bf2Engine->getWindow())
        window->removeMessageHandler(bf2MessageHandler);

    delete bf2;
    g_system->storeAndTurnOffFPUExceptions();
    restoreDesktopSettings();
    return 0;
}

}  
}  

#endif  

#if defined(_WIN32)

 
 

namespace dice {
namespace hfe {

 
 
 
 
namespace {
    STICKYKEYS s_startupStickyKeys  = { sizeof(STICKYKEYS), 0 };
    TOGGLEKEYS s_startupToggleKeys  = { sizeof(TOGGLEKEYS), 0 };
    FILTERKEYS s_startupFilterKeys  = { sizeof(FILTERKEYS), 0, 0, 0, 0, 0 };
    UINT       s_startupMouseTrails = 0;
    int        s_screenSaverActive  = 0;
}

 
 
 
 
static void allowAccessibilityShortcutKeys(bool allow)
/* RECON: unverified */ {
    if (allow)
    {
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &s_startupStickyKeys, 0);    
        SystemParametersInfoA(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), &s_startupToggleKeys, 0);    
        SystemParametersInfoA(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), &s_startupFilterKeys, 0);    
        SystemParametersInfoA(SPI_SETMOUSETRAILS, s_startupMouseTrails, 0, 0);                   
        return;
    }

    STICKYKEYS stickyKeys = s_startupStickyKeys;
    if ((stickyKeys.dwFlags & SKF_STICKYKEYSON) == 0)
    {
        stickyKeys.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &stickyKeys, 0);
    }
    TOGGLEKEYS toggleKeys = s_startupToggleKeys;
    if ((toggleKeys.dwFlags & TKF_TOGGLEKEYSON) == 0)
    {
        toggleKeys.dwFlags &= ~(TKF_HOTKEYACTIVE | TKF_CONFIRMHOTKEY);
        SystemParametersInfoA(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), &toggleKeys, 0);
    }
    FILTERKEYS filterKeys = s_startupFilterKeys;
    if ((filterKeys.dwFlags & FKF_FILTERKEYSON) == 0)
    {
        filterKeys.dwFlags &= ~(FKF_HOTKEYACTIVE | FKF_CONFIRMHOTKEY);
        SystemParametersInfoA(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), &filterKeys, 0);
    }
    if (s_startupMouseTrails > 1)
        SystemParametersInfoA(SPI_SETMOUSETRAILS, 0, 0, 0);
}

 
 
 
static void restoreDesktopSettings()
/* RECON: unverified */ {
    if (s_screenSaverActive)
        SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, 1, 0, SPIF_SENDCHANGE);                  
    allowAccessibilityShortcutKeys(true);
}

#if !DEDICATED
 

 
 
static BOOL CALLBACK lockLoadedModule(PCSTR  , LoadedModuleBase moduleBase, ULONG moduleSize, PVOID  )
/* RECON: unverified */ {
    VirtualLock(reinterpret_cast<LPVOID>(static_cast<ULONG_PTR>(moduleBase)), moduleSize);
    return TRUE;
}

 
 
 
 
static BOOL enablePrivilege(HANDLE token, LPCSTR privilegeName, bool enable)
/* RECON: unverified */ {
    TOKEN_PRIVILEGES newState;
    TOKEN_PRIVILEGES previousState;
    LUID  luid;
    DWORD returnLength = sizeof(TOKEN_PRIVILEGES);
    if (!LookupPrivilegeValueA(0, privilegeName, &luid))
        return FALSE;
    newState.PrivilegeCount           = 1;
    newState.Privileges[0].Luid       = luid;
    newState.Privileges[0].Attributes = 0;
    if (!AdjustTokenPrivileges(token, FALSE, &newState, sizeof(TOKEN_PRIVILEGES), &previousState, &returnLength))
        return FALSE;
    previousState.PrivilegeCount           = 1;
    previousState.Privileges[0].Luid       = luid;
    previousState.Privileges[0].Attributes = enable ? SE_PRIVILEGE_ENABLED : 0;
    return AdjustTokenPrivileges(token, FALSE, &previousState, returnLength, 0, 0);
}

typedef LONG (WINAPI* NtQuerySystemInformationFn)(ULONG, PVOID, ULONG, PULONG);
typedef LONG (WINAPI* NtSetSystemInformationFn)(ULONG, PVOID, ULONG);

 
 
 
 
 
static void flushSystemFileCache()
/* RECON: unverified */ {
    static NtSetSystemInformationFn   s_ntSetSystemInformation;
    static NtQuerySystemInformationFn s_ntQuerySystemInformation;

    s_ntSetSystemInformation = ((NtSetSystemInformationFn)(
        GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtSetSystemInformation")));
    if (!s_ntSetSystemInformation)
        return;
    s_ntQuerySystemInformation = ((NtQuerySystemInformationFn)(
        GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation")));
    if (!s_ntQuerySystemInformation)
        return;

    HANDLE token;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token))   
    {
        printf("You do not have the necessary privilege to run this program\n");
        return;
    }
    if (!enablePrivilege(token, "SeIncreaseQuotaPrivilege", true))
    {
        CloseHandle(token);
        return;
    }

    ULONG fileCacheInformation[9];                   
    ULONG returnLength;
    if (s_ntQuerySystemInformation(21, fileCacheInformation, sizeof(fileCacheInformation), &returnLength) == 0)
    {
        fileCacheInformation[3] = static_cast<ULONG>(-1);      
        fileCacheInformation[4] = static_cast<ULONG>(-1);      
        s_ntSetSystemInformation(21, fileCacheInformation, sizeof(fileCacheInformation));
    }
}

 
 
static void trimOtherProcessesAndFileCache()
/* RECON: unverified */ {
    DWORD processIds[1024];
    DWORD bytesReturned;
    if (!EnumProcesses(processIds, sizeof(processIds), &bytesReturned))
        return;
    const unsigned int count = bytesReturned / sizeof(DWORD);
    for (unsigned int i = 0; i < count; ++i)
    {
        const DWORD processId = processIds[i];
        if (processId == GetCurrentProcessId())
            continue;
        HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_SET_QUOTA | PROCESS_VM_READ, FALSE, processId);    
        if (process)
        {
            EmptyWorkingSet(process);
            CloseHandle(process);
        }
    }
    flushSystemFileCache();
}

 
 
 
char menuKeyBuffer[256];
int  menuKeyCount     = 0;
int  menuKeyRead      = 0;
int  menuKeyWrite     = 0;

 
 
static int pushConsoleChar(char c)
/* RECON: unverified */ {
    int index = consoleCharWrite;
    if (consoleCharWrite > 255)
        index = 0;
    consoleCharBuffer[index] = c;
    consoleCharWrite = index + 1;
    if (++consoleCharCount > 255)
        consoleCharCount = 0;
    return 0;
}

 
static int pushMenuKey(char key)
/* RECON: unverified */ {
    int index = menuKeyWrite;
    if (menuKeyWrite > 255)
        index = 0;
    menuKeyBuffer[index] = key;
    menuKeyWrite = index + 1;
    if (++menuKeyCount > 255)
        menuKeyCount = 0;
    return 0;
}

 
 
 
static void toggleCapsLockOff()
/* RECON: unverified */ {
    INPUT inputs[2];
    memset(inputs, 0, sizeof(inputs));
    inputs[0].type       = INPUT_KEYBOARD;
    inputs[0].ki.wVk     = VK_CAPITAL;
    inputs[1].type       = INPUT_KEYBOARD;
    inputs[1].ki.wVk     = VK_CAPITAL;
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, inputs, sizeof(INPUT));
}

 
 
 
 
 
 
 
static void menuPointerToViewport(HWND hwnd, LPARAM lParam, int& x, int& y)
/* RECON: unverified */ {
    const int clientX = static_cast<short>(LOWORD(lParam));
    const int clientY = static_cast<short>(HIWORD(lParam));
    ui::ISwiffHost* host = menuLogic->getSwiffHost();
    RECT client;
    if (!host || !hwnd || clientX < 0 || clientY < 0 || !GetClientRect(hwnd, &client)
        || client.right <= 0 || client.bottom <= 0)
        return;
    unsigned int width = 0, height = 0;
    host->getViewportSize(&width, &height);                                   
    if (!width || !height
        || (width == static_cast<unsigned int>(client.right) && height == static_cast<unsigned int>(client.bottom)))
        return;
    x = static_cast<int>(static_cast<long long>(clientX) * width / client.right);
    y = static_cast<int>(static_cast<long long>(clientY) * height / client.bottom);
}

 
 
 
 
 
static int bf2MessageHandler(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
/* RECON: unverified */ {
    if (message > WM_LBUTTONDOWN)                    
    {
        if (message == WM_LBUTTONUP)                 
        {
            if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            {
                menuLogic->onMouseButtonUp();        
                return 0;
            }
        }
        else if (message == WM_LBUTTONDBLCLK)        
        {
            if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            {
                menuLogic->onMouseDoubleClick();     
                return 0;
            }
        }
        return 0;
    }
    if (message == WM_LBUTTONDOWN)                   
    {
        if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
            menuLogic->onMouseButtonDown();          
        return 0;
    }
    if (message == WM_MOUSEMOVE)                     
    {
        if (settings && !settings->boolGet("GSDedicated", false) && menuLogic)
        {
            int x = LOWORD(lParam);                  
            int y = HIWORD(lParam);
            menuPointerToViewport(hwnd, lParam, x, y);
            menuLogic->onMouseMove(x, y);
        }
        return 0;
    }

    switch (message)
    {
    case WM_ACTIVATEAPP:                             
        if (wParam && (GetKeyState(VK_CAPITAL) & 1))
            toggleCapsLockOff();
        return 0;

    case WM_INPUTLANGCHANGEREQUEST:                  
        return 1;                                    

    case WM_KEYDOWN:                                 
        if (!menuLogic && wParam == VK_CAPITAL && (GetKeyState(VK_CAPITAL) & 1))
            toggleCapsLockOff();                     
        if (!settings)
            return 0;
        if (settings->boolGet("GSDedicated", false))
            return 0;
        if (!menuLogic || wParam != VK_DELETE)       
            return 0;
        pushMenuKey(127);                            
        return 0;

    case WM_CHAR:                                    
        if (!settings)
            return 0;
        if (settings->boolGet("GSDedicated", false))
            return 0;
        pushConsoleChar(static_cast<char>(wParam));  
        if (!menuLogic || (menuLogic->getConsole() && menuLogic->getConsole()->getConsoleActive()))
            return 0;                                
        if (!GetAsyncKeyState(VK_CONTROL) || (GetAsyncKeyState(VK_CONTROL) && GetAsyncKeyState(VK_MENU)))
        {
             
            if (static_cast<unsigned char>(wParam) == 27)  
                menuLogic->onEscape();               
            else
                pushMenuKey(static_cast<char>(wParam));
            return 0;
        }
        {
             
             
            const char key = static_cast<char>(wParam | 0x60);
            if (key == 'v' || key == 'c' || key == 'x')
                pushMenuKey(key);
        }
        return 0;

    default:
        return 0;
    }
}
#endif  

 
 
const wchar_t* getCrashDumpDirectory();

 
 
 
 
 
 
 
 
static const wchar_t* crashDumpFileName(const wchar_t* dumpDirectory)
/* RECON: unverified */ {
    static std::wstring s_fileName;
    if (s_fileName.empty())
    {
        const std::wstring directory(dumpDirectory);
        const bool separated = !directory.empty() && directory[directory.size() - 1] == L'\\';
        s_fileName = directory + (separated ? L"bf2_v" : L"\\bf2_v")
                   + toWideString(BuildNrUtil::getBuildNrString()) + L".dmp";
    }
    return s_fileName.c_str();
}

 
 
 
static int __stdcall bf2Main(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine)
/* RECON: unverified */ {
    (void)hInstance;
    (void)hPrevInstance;

    g_system->restoreFPUExceptions();                

    BF2* bf2 = new BF2();                            
    if (!bf2->init(std::string(lpCmdLine)))
        return 42;

    Vars::enableProfiling(true);                     

     
    const std::string demo = settings->stringGet("GSDemo", std::string());
    if (!demo.empty() && bf2Engine)
        bf2Engine->playDemo(true, demo);

    do
    {
        g_system->restoreFPUExceptions();
        bf2->handleInGameWinMessages();
    }
    while (bf2Engine->mainLoop());                   

    Vars::enableProfiling(false);

#if !DEDICATED
    if (Window* window = bf2Engine->getWindow())     
        window->removeMessageHandler(bf2MessageHandler);     
#endif

    delete bf2;                                      
    g_system->storeAndTurnOffFPUExceptions();        
    return 0;
}

 
 
static int bf2WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine)
/* RECON: unverified */ {
#if !DEDICATED
     
     
    for (SIZE_T size = 0x8000000; size > 0x4000000; size -= 0x1000000)
        if (SetProcessWorkingSetSize(GetCurrentProcess(), size, static_cast<SIZE_T>(-1)))
            break;
#endif

    SystemParametersInfoA(SPI_GETSTICKYKEYS, sizeof(STICKYKEYS), &s_startupStickyKeys, 0);       
    SystemParametersInfoA(SPI_GETTOGGLEKEYS, sizeof(TOGGLEKEYS), &s_startupToggleKeys, 0);       
    SystemParametersInfoA(SPI_GETFILTERKEYS, sizeof(FILTERKEYS), &s_startupFilterKeys, 0);       
    SystemParametersInfoA(SPI_GETMOUSETRAILS, 0, &s_startupMouseTrails, 0);                     
    s_screenSaverActive = 0;
    SystemParametersInfoA(SPI_GETSCREENSAVEACTIVE, 0, &s_screenSaverActive, 0);                 
    if (s_screenSaverActive)
        SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, 0, 0, SPIF_SENDCHANGE);                  
    allowAccessibilityShortcutKeys(false);

    const bool sehDisabled = strstr(lpCmdLine, "+seh 0") != 0;
    strstr(lpCmdLine, "lockMemory 0");               
    if (strstr(lpCmdLine, "+useFpuExceptions"))
        g_system->setUseFpuExceptions(true);         

    int result;
     
    const bool debuggerInstalled = systemInfo()->getIsDebuggerInstalled();
    if (sehDisabled || debuggerInstalled)
    {
        result = bf2Main(hInstance, hPrevInstance, lpCmdLine);
    }
    else
    {
        strstr(lpCmdLine, "+seh");                   
        const wchar_t* dumpFileName = crashDumpFileName(getCrashDumpDirectory());
         
        __try
        {
            result = bf2Main(hInstance, hPrevInstance, lpCmdLine);
        }
        __except (writeCrashDump(GetExceptionInformation(), crashDumpTargetName(dumpFileName)),
                  EXCEPTION_EXECUTE_HANDLER)
        {
            result = 42;                             
        }
    }

    restoreDesktopSettings();
    return result;
}

}  
}  

 
 
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int  )
/* RECON: unverified */ {
    dice::hfe::g_system = new dice::hfe::System();   
    const int result = dice::hfe::bf2WinMain(hInstance, hPrevInstance, lpCmdLine);
    if (dice::hfe::g_system)
        delete dice::hfe::g_system;
    return result;
}

#if DEDICATED
 
 
 
int main(int argc, char** argv)
/* RECON: unverified */ {
     
     
    std::setvbuf(stdout, 0, _IONBF, 0);
    std::setvbuf(stderr, 0, _IONBF, 0);

    dice::hfe::g_system = new dice::hfe::System();        

     
     
     
     
     
     
    const std::string commandLine = dice::hfe::commandLine::joinArgs(argc, argv);

    dice::hfe::BF2* bf2 = new dice::hfe::BF2();

    if (!bf2->init(commandLine))
    {
        std::cerr << "fatal error: argument parsing failed" << std::endl;
        return 42;
    }

    while (bf2->run())
        ;

    delete bf2;                                           
    if (dice::hfe::g_system)
        delete dice::hfe::g_system;                       
    return 0;
}

#endif  

#elif (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
#include <cstdio>
#include <cstdlib>
#include <execinfo.h>
#include <csignal>

 
 
 
 
 
static void bf2NativeExitTrace()
/* RECON: unverified */ {
    void* frames[64];
    const int count = backtrace(frames, 64);
    std::fprintf(stderr, "[exit-trace] exit() reached from:\n");
    backtrace_symbols_fd(frames, count, 2);
}

 
 
 
static void bf2NativeAbortTrace(int)
/* RECON: unverified */ {
    void* frames[64];
    const int count = backtrace(frames, 64);
    std::fprintf(stderr, "[abort-trace] SIGABRT raised from:\n");
    backtrace_symbols_fd(frames, count, 2);
    std::signal(SIGABRT, SIG_DFL);
}

int main(int argc, const char** argv)
/* RECON: unverified */ {
    if (std::getenv("BF2_EXIT_TRACE"))
        std::atexit(bf2NativeExitTrace);
    if (std::getenv("BF2_ABORT_TRACE"))
    {
        std::setvbuf(stdout, 0, _IONBF, 0);
        std::signal(SIGABRT, bf2NativeAbortTrace);
    }
    dice::hfe::g_system = new dice::hfe::System();

    const std::string commandLine = dice::hfe::commandLine::joinArgs(argc, argv);

    const int result = dice::hfe::bf2NativeMain(commandLine);
    if (result == 42)
        std::cerr << "fatal error: argument parsing failed" << std::endl;
    if (dice::hfe::g_system)
        delete dice::hfe::g_system;
    return result;
}

#else

 
int main(int argc, const char** argv, const char** envp)
/* RECON: different 33:11333 */ {
    dice::hfe::g_system = new dice::hfe::System();    

     
     
     
     
     
     
    const std::string commandLine = dice::hfe::commandLine::joinArgs(argc, argv);

    dice::hfe::BF2* bf2 = new dice::hfe::BF2();       

    if (!bf2->init(commandLine))
    {
        std::cerr << "fatal error: argument parsing failed" << std::endl;
        return 42;
    }

    while (bf2->run())
        ;

    return 0;
}

#endif
/* RECON: missing 33:14385 std::basic_string::_S_construct */
/* RECON: missing 33:17278 std::basic_stringbuf::setbuf */
/* RECON: missing 33:18184 std::basic_stringbuf::str */
/* RECON: missing 33:19556 std::basic_stringbuf::underflow */
/* RECON: missing 33:28669 std::basic_stringbuf::seekpos */
/* RECON: missing 33:30824 _ZTv0_n12_NSt19basic_ostringstreamIcSt11char_traitsIcESaIcEED1Ev */
/* RECON: missing 33:31136 std::basic_stringbuf::~basic_stringbuf */
/* RECON: missing 33:31603 std::basic_stringbuf::_M_really_sync */
/* RECON: missing 33:43696 std::basic_ostringstream::~basic_ostringstream */
/* RECON: missing 33:50557 std::basic_string::basic_string */
/* RECON: missing 33:51260 _ZTv0_n12_NSt19basic_ostringstreamIcSt11char_traitsIcESaIcEED0Ev */
/* RECON: missing 33:52292 std::basic_stringbuf::overflow */
/* RECON: missing 33:52605 std::basic_ostringstream::~basic_ostringstream */
/* RECON: missing 33:52663 std::basic_stringbuf::pbackfail */
/* RECON: missing 33:55195 std::basic_stringbuf::~basic_stringbuf */
/* RECON: missing 33:60991 std::basic_stringbuf::seekoff */
