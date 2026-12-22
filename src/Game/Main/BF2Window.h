#line 1 "Game/Main/BF2Window.h"
 
 
 
 

#ifndef GAME_MAIN_BF2WINDOW_H        
#define GAME_MAIN_BF2WINDOW_H

#if defined(_WIN32)
#include <windows.h>
#elif (defined(__APPLE__) || defined(BF2_PLATFORM_POSIX))
 
 
#include "../../Platform/Host/HostWindowTypes.h"
#endif
#include <list>
#include <string>

namespace dice {
namespace hfe {

 
typedef int (*MessageHandler)(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

class Window                                  
{
public:
    Window();
    ~Window();                                

     
     
     
     
    virtual bool create(const std::string& title, int width, int height, bool fullscreen,
                        bool hideCursor, int iconId, int x, int y);
    virtual bool isCreated() const;           
    virtual bool getHasFocus() const;         
    virtual const std::string& getTitle() const;    
    virtual int  getWidth() const;            
    virtual int  getHeight() const;           
    virtual bool unresolved18() const;        
    virtual void destroy();                   
    virtual void show(bool visible);          
    virtual bool getVisible() const;          
    virtual bool getFullscreen() const;       
    virtual HWND getHwnd() const;             
    virtual void addMessageHandler(MessageHandler handler);      
    virtual void removeMessageHandler(MessageHandler handler);   

     
     
     
#if defined(_WIN32)
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
#else
     
    static LRESULT wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
#endif

    friend class SwiffHost;                   
protected:
    std::list<MessageHandler> m_handlers;     
    HWND        m_hwnd;                       
    std::string m_title;                      
    int         m_width;                      
    int         m_height;                     
    bool        m_fullscreen;                 
    bool        m_hasFocus;                   
    bool        m_visible;                    
    bool        m_hideCursor;                 
};

#if DEDICATED
 
 
 
#if !defined(_WIN32)
 
 
class BF2Window
{
public:
    BF2Window();
    virtual ~BF2Window();
    virtual bool open(const std::string& title, int width, int height,
                      bool fullscreen, bool hideCursor, int iconId);
    virtual void resize(int width, int height);
    virtual void toggleFullscreenStyle();
};
#endif
#else
class BF2Window : public Window
{
public:
    BF2Window();                              
    virtual ~BF2Window();                     

     
     
    virtual bool open(const std::string& title, int width, int height,
                                    bool fullscreen, bool hideCursor, int iconId);
    virtual void setHwnd(HWND hwnd);          
     
     
    virtual void resize(int width, int height);
     
     
     
    virtual void toggleFullscreenStyle();
};
#endif

 
extern Window* mainWindow;                    

}  
}  

#endif  
