/* RECON: partial */ #line 1 "Platform/Host/HostEvents.h"
 
#ifndef PLATFORM_HOST_HOSTEVENTS_H
#define PLATFORM_HOST_HOSTEVENTS_H

#include <vector>

namespace dice { namespace hfe { namespace host {

 

#ifndef ENUMDEF_HostModifier
#define ENUMDEF_HostModifier
enum HostModifier
{
    HostModCapsLock     = 1u << 16,
    HostModShift        = 1u << 17,
    HostModControl      = 1u << 18,
    HostModAlt          = 1u << 19,
    HostModSuper        = 1u << 20,
    HostModNumericPad   = 1u << 21,
    HostModFunction     = 1u << 23,
     
    HostModLeftControl  = 0x0001,
    HostModLeftShift    = 0x0002,
    HostModRightShift   = 0x0004,
    HostModLeftSuper    = 0x0008,
    HostModRightSuper   = 0x0010,
    HostModLeftAlt      = 0x0020,
    HostModRightAlt     = 0x0040,
    HostModRightControl = 0x2000
};
#endif


 
 
 
 
 
struct HostKeyEvent
{
    unsigned char  dik;              
    bool           down;
    bool           repeat;
    unsigned int   modifiers;        
    unsigned int   timeMs;           
};

 
 
struct HostTextEvent
{
    unsigned char         dik;       
    unsigned int          modifiers;
    std::vector<unsigned short> characters;
    bool                  repeat;
};

 
 
 
 
 
 
 
struct HostMouseMoveEvent
{
    float        dx, dy;
    float        x, y;
    bool         insideView;
    bool         captured;
    unsigned int timeMs;
};

 
 
struct HostMouseButtonEvent
{
    int          button;
    bool         down;
    int          clickCount;
    float        x, y;
    bool         captured;
    unsigned int timeMs;
};

 
 
 
 
 
struct HostMouseWheelEvent
{
    int          delta;
    bool         captured;
    unsigned int timeMs;
};

 
 
struct HostRawMouseEvent
{
    float        dx, dy;
    unsigned int timeMs;
};

 
class IHostEventListener
{
public:
    virtual void onKey(const HostKeyEvent&) /* RECON: unverified */ {}
    virtual void onText(const HostTextEvent&) /* RECON: unverified */ {}
    virtual void onMouseMove(const HostMouseMoveEvent&) /* RECON: unverified */ {}
    virtual void onMouseButton(const HostMouseButtonEvent&) /* RECON: unverified */ {}
    virtual void onMouseWheel(const HostMouseWheelEvent&) /* RECON: unverified */ {}
    virtual void onRawMouseMove(const HostRawMouseEvent&) /* RECON: unverified */ {}
     
    virtual void onFocusChanged(bool windowKey, bool appActive) /* RECON: unverified */ { (void)windowKey; (void)appActive; }
    virtual void onAppActivationChanged(bool appActive) /* RECON: unverified */ { (void)appActive; }
     
    virtual void onResize(int width, int height, bool minimized) /* RECON: unverified */ { (void)width; (void)height; (void)minimized; }
     
    virtual void onCloseRequested() /* RECON: unverified */ {}
protected:
    ~IHostEventListener() /* RECON: unverified */ {}
};

} } }

#endif
