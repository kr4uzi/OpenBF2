#line 1 "Platform/Host/ClientHost.h"
 
 
 
 
 

#ifndef PLATFORM_HOST_CLIENTHOST_H
#define PLATFORM_HOST_CLIENTHOST_H

#include "HostEvents.h"

#include <string>
#include <vector>

namespace dice {
namespace hfe {
#if defined(__APPLE__) && defined(OPENBF2_HOST_TEST_SEAMS)
namespace macos { class CocoaHostTestHooks; }
#endif
namespace host {

struct HostDisplayModeInfo
{
    int width;                       
    int height;
    int refreshHz;                   
    int bitsPerPixel;                
};


#ifndef ENUMDEF_HostCursorShape
#define ENUMDEF_HostCursorShape
enum HostCursorShape { HostCursorArrow = 0, HostCursorBusy = 1 };
#endif


 
struct HostWindowDesc
{
    std::string title;
    int  width;                      
    int  height;
    int  x;                          
    int  y;                          
    bool fullscreen;                 
    bool hideCursor;
};

class ClientHost
{
public:
    static ClientHost& instance();

     
    bool initApplication();

     
     
    bool createWindow(const HostWindowDesc& desc);
     
    void destroyWindow();
    bool hasWindow() const;

     
    void* rendererWindowHandle() const;

     
     
    int  clientWidth() const;
    int  clientHeight() const;

    void show(bool visible);
    bool isVisible() const;
    void minimize();
    void setTitle(const std::string& title);
     
    void resizeClient(int width, int height);
     
     
    void setFullscreen(bool fullscreen);
    bool isFullscreen() const;

     
    bool hasFocus() const;
    bool isAppActive() const;
     
     
     
    unsigned int deactivationCount() const;

     
     
    bool pumpEvents();
     
    bool waitEvents(double timeoutSeconds);
     
     
     
     
     
     
     
    void serviceWhileBusy();
     
    void requestQuit();
     
    void postQuitMessage();
    bool quitRequested() const;

    void addListener(IHostEventListener* listener);
    void removeListener(IHostEventListener* listener);

     
     
    int  showCursor(bool show);
     
     
    void setCursorHiddenInView(bool hidden);
    void setCursorShape(HostCursorShape shape);
     
     
     
    static void* cursorHandle(HostCursorShape shape);
     
     
     
     
    static void* loadCursorFromFile(const char* path);
    void setCursor(void* handle);
     
     
     
    void setRelativeMouseMode(bool enabled);
    bool relativeMouseMode() const;
     
     
    bool rawMouseAvailable() const;

     
    unsigned int modifierFlags() const;
     
     
     
    unsigned short consumeAsyncEnterState();
     
    bool controlShortcutDown() const;
     
     
    std::u16string keyCharacter(unsigned char dik, unsigned int modifiers = 0) const;
     
    const char* keyDisplayName(unsigned char dik) const;

     
    bool setClipboardText(const std::string& text);
    bool getClipboardText(std::string& text) const;

     
     
     
     
    std::vector<HostDisplayModeInfo> displayModes() const;
    HostDisplayModeInfo desktopMode() const;

     
    void preventDisplaySleep(bool prevent);

     
    bool openURL(const std::string& url);

     
     
    static unsigned int tickCountMs();

private:
#if defined(__APPLE__) && defined(OPENBF2_HOST_TEST_SEAMS)
    friend class dice::hfe::macos::CocoaHostTestHooks;
#endif
    ClientHost();
    ~ClientHost();
    ClientHost(const ClientHost&);
    ClientHost& operator=(const ClientHost&);

public:
    struct Impl;                     
private:
    Impl* m_impl;
};

}  
}  
}  

#endif  
