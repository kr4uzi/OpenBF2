/* RECON: partial 33:1068 */ #line 1 "Game/Main/BF2Window.cpp"
 

#include "BF2Window.h"

#if DEDICATED && !defined(_WIN32)
namespace dice { namespace hfe {
 
BF2Window::BF2Window() {}
BF2Window::~BF2Window() {}

 
bool BF2Window::open(const std::string&, int, int, bool, bool, int)
{
    return true;
}

 
void BF2Window::resize(int, int)
{
}
 
void BF2Window::toggleFullscreenStyle() {}
} }
#endif

 
#if !DEDICATED && defined(_WIN32)

#include "BF2Engine.h"                               
#include "../../Core/EventManager.h"                 
#include "../IEventListener.h"                       
#include "../Utility/Vars.h"                         
#include "../../Platform/Windows/WinInputScript.h"   
#include <cstring>

namespace dice {
namespace hfe {

Window* mainWindow = 0;                              

 

 
 
 
Window::Window()
    : m_hwnd(0)
    , m_width(0)
    , m_height(0)
    , m_fullscreen(false)                            
    , m_hasFocus(false)                              
    , m_visible(true)                                
    , m_hideCursor(false)                            
/* RECON: unverified */ {
    mainWindow = this;
}

 
 
 
Window::~Window()
/* RECON: unverified */ {
    if (m_hwnd)
    {
        ShowWindow(m_hwnd, SW_HIDE);
        if (m_hwnd)
        {
            PostQuitMessage(0);
            DestroyWindow(m_hwnd);
            m_hwnd = 0;
        }
    }
    mainWindow = 0;
}

 
 
 
bool Window::create(const std::string& title, int width, int height, bool fullscreen,
                    bool hideCursor, int iconId, int x, int y)
/* RECON: unverified */ {
    if (m_hwnd)
        destroy();                                   

     
    SystemParametersInfoA(0x2001, 0, 0, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);

    m_hideCursor = hideCursor;                       
    m_title      = title;                            

    const int icon = (iconId != -1) ? iconId : 32512;        

    WNDCLASSEXA wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize        = sizeof(WNDCLASSEXA);          
    wc.style         = CS_DBLCLKS;                   
    wc.lpfnWndProc   = wndProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = GetModuleHandleA(0);
    wc.hIcon         = LoadIconA(wc.hInstance, MAKEINTRESOURCEA(icon));
    wc.hIconSm       = 0;
    wc.hCursor       = LoadCursorA(0, IDC_ARROW);    
    wc.hbrBackground = CreateSolidBrush(0);          
    wc.lpszClassName = m_title.c_str();
    if (!RegisterClassExA(&wc))
        return false;

    const int posX = (x != -1) ? x : 50;
    const int posY = (y != -1) ? y : 50;

    HWND hwnd;
    if (fullscreen)
    {
        hwnd = CreateWindowExA(WS_EX_TOPMOST, m_title.c_str(), m_title.c_str(),
                               WS_POPUP | WS_VISIBLE,
                               0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
                               0, 0, GetModuleHandleA(0), this);
    }
    else
    {
        const int outerWidth  = width + 2 * GetSystemMetrics(SM_CXFRAME);                                
        const int cyFrame     = GetSystemMetrics(SM_CYFRAME);                                            
        const int outerHeight = height + GetSystemMetrics(SM_CYCAPTION) + 2 * cyFrame;                   
        hwnd = CreateWindowExA(0, m_title.c_str(), m_title.c_str(),
                               WS_OVERLAPPEDWINDOW,
                               posX, posY, outerWidth, outerHeight,
                               0, 0, GetModuleHandleA(0), this);
    }
    m_hwnd = hwnd;                                   
    if (!hwnd)
        return false;

    if (m_hideCursor)
    {
        SetCursor(0);
        ShowCursor(FALSE);
    }
    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
    UpdateWindow(m_hwnd);
    return true;
}

bool               Window::isCreated() const      /* RECON: unverified */ { return m_hwnd != 0; }
 
 
bool               Window::getHasFocus() const    /* RECON: unverified */ { return m_hasFocus || inputscript::winInputScriptActive(); }
const std::string& Window::getTitle() const       /* RECON: unverified */ { return m_title; }
int                Window::getWidth() const       /* RECON: unverified */ { return m_width; }
int                Window::getHeight() const      /* RECON: unverified */ { return m_height; }
bool               Window::unresolved18() const   /* RECON: unverified */ { return true; }           
bool               Window::getVisible() const     /* RECON: unverified */ { return m_visible; }
bool               Window::getFullscreen() const  /* RECON: unverified */ { return m_fullscreen; }
HWND               Window::getHwnd() const        /* RECON: unverified */ { return m_hwnd; }

 
void Window::destroy()
/* RECON: unverified */ {
    if (m_hwnd)
    {
        PostQuitMessage(0);
        DestroyWindow(m_hwnd);
        m_hwnd = 0;
    }
}

 
 
void Window::show(bool visible)
/* RECON: unverified */ {
    m_visible = visible;
    if (m_hwnd)
    {
        ShowWindow(m_hwnd, visible ? SW_SHOW : SW_HIDE);
        if (m_visible)
            SetFocus(m_hwnd);
    }
}

 
 
 
 
void Window::addMessageHandler(MessageHandler handler)      /* RECON: unverified */ { m_handlers.push_back(handler); }
 
void Window::removeMessageHandler(MessageHandler handler)   /* RECON: unverified */ { m_handlers.remove(handler); }

 
 
 
 
LRESULT CALLBACK Window::wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
/* RECON: unverified */ {
    if (!hwnd)
        return 0;

    Window* w = mainWindow;                          
    bool handled = true;

    if (message > WM_ACTIVATEAPP)                    
    {
        switch (message)
        {
        case WM_SETCURSOR:                           
            if (!menuLogic && w->m_hideCursor)
                SetCursor(0);
            goto dispatch;

        case WM_NCHITTEST:                           
            return HTCLIENT;                         

        case WM_SYSKEYDOWN:                          
            if (wParam == VK_F10)                    
                goto dispatch;
            break;

        case WM_COMMAND:                             
            if (static_cast<unsigned short>(wParam) != 2)  
                break;
            DestroyWindow(hwnd);
            goto dispatch;

        case WM_SYSCOMMAND:                          
            if (wParam <= SC_MAXIMIZE)               
            {
                if (wParam != SC_MAXIMIZE && wParam != SC_SIZE)        
                {
                    if (wParam != SC_MOVE)                             
                        break;
                    if (!w->m_fullscreen)            
                        return DefWindowProcA(hwnd, message, SC_MOVE, lParam);
                }
                goto dispatch;                       
            }
            if (wParam == SC_SCREENSAVE || wParam == SC_MONITORPOWER)      
                goto dispatch;                       
            break;

        default:
            break;
        }
    }
    else if (message == WM_ACTIVATEAPP)              
    {
        w->m_hasFocus = (wParam != 0);
        if (w->m_fullscreen)
        {
            bool activated = (wParam != 0);          
            eventManager->postEvent(ECCore, 15, &activated, 0.0f);    
        }
    }
    else
    {
        switch (message)
        {
        case WM_DESTROY:                             
            PostQuitMessage(0);
            goto dispatch;

        case WM_SIZE:                                
            w->m_width  = LOWORD(lParam);            
            w->m_height = HIWORD(lParam);            
            if (wParam == SIZE_MAXHIDE || wParam == SIZE_MINIMIZED)    
                break;
            w->m_hasFocus = true;
            break;

        case WM_ACTIVATE:                            
             
             
            w->m_hasFocus = (wParam == WA_ACTIVE);
            break;

        case WM_SETFOCUS:                            
            w->m_hasFocus = true;
            break;

        case WM_KILLFOCUS:                           
            w->m_hasFocus = false;
            break;

        default:
            break;
        }
    }
    handled = false;

dispatch:
    for (std::list<MessageHandler>::iterator it = w->m_handlers.begin(); it != w->m_handlers.end(); ++it)
        (*it)(hwnd, message, wParam, lParam);        

    return handled ? 0 : DefWindowProcA(hwnd, message, wParam, lParam);
}

 

 
BF2Window::BF2Window()                               
    : Window()
/* RECON: unverified */ {
}

BF2Window::~BF2Window()                              
/* RECON: unverified */ {
}

 
 
 
bool BF2Window::open(const std::string& title, int width, int height,
                                   bool fullscreen, bool hideCursor, int iconId)
/* RECON: unverified */ {
    const int y = *Vars::getInt("opt-window-y", -1);
    const int x = *Vars::getInt("opt-window-x", -1);
    return Window::create(title, width, height, fullscreen, hideCursor, iconId, x, y);
}

void BF2Window::setHwnd(HWND hwnd)                   
/* RECON: unverified */ {
    m_hwnd = hwnd;
}

 
 
void BF2Window::resize(int width, int height)
/* RECON: unverified */ {
    const int outerWidth  = width + 2 * GetSystemMetrics(SM_CXFRAME);            
    const int cyFrame     = GetSystemMetrics(SM_CYFRAME);                        
    const int outerHeight = height + GetSystemMetrics(SM_CYCAPTION) + 2 * cyFrame;    
    SetWindowPos(m_hwnd, 0, 0, 0, outerWidth, outerHeight, SWP_NOMOVE);         
}

 
 
void BF2Window::toggleFullscreenStyle()
/* RECON: unverified */ {
    if (m_fullscreen)
    {
        SetWindowLongA(m_hwnd, GWL_EXSTYLE, 0);
        SetWindowLongA(m_hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW);
    }
    else
    {
        SetWindowLongA(m_hwnd, GWL_EXSTYLE, WS_EX_TOPMOST);                     
        SetWindowLongA(m_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    }
    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
    UpdateWindow(m_hwnd);
    m_fullscreen = !m_fullscreen;
}

}  
}  

#endif  
