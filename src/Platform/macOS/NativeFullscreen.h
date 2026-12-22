#line 1 "Platform/macOS/NativeFullscreen.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#ifndef PLATFORM_MACOS_NATIVEFULLSCREEN_H
#define PLATFORM_MACOS_NATIVEFULLSCREEN_H

namespace dice { namespace hfe { namespace macos {

class NativeFullscreen
{
public:
    
#ifndef ENUMDEF_Action
#define ENUMDEF_Action
enum Action { None, Enter, Exit };
#endif
   

     
    
#ifndef ENUMDEF_Refusal
#define ENUMDEF_Refusal
enum Refusal
    {
        Duplicate,   
        Retry,       
        Waits,       
        GivenUp      
    };
#endif

    static const int kEnterAttempts = 3;

     
    Action request(bool fullscreen, bool appActive)
    {
        m_wanted = fullscreen;
        m_userLeft = false;
        m_failed = false;
        m_attempts = 0;
        m_waiting = fullscreen && !appActive && !m_inSpace;
         
         
        if (m_transition != None)
            m_own = true;
        return next();
    }

     
    Action activated()
    {
        m_waiting = false;
        m_failed = false;
        m_attempts = 0;
        return next();
    }

     
     
    void willEnter() { m_reportedAsExit = false; m_announced = true;
                       if (m_transition == None) { m_transition = Enter; m_own = false; } }
    void willExit()  { m_announced = true;
                       if (m_transition == None) { m_transition = Exit;  m_own = false; } }

     
    Action didEnter()
    {
        if (!m_own)
            m_wanted = true;
        endTransition();
        m_inSpace = true;
        m_attempts = 0;
        m_reportedAsExit = false;
        return next();
    }

     
     
     
    Action didExit()
    {
        const bool own = m_own;
        endTransition();
        m_inSpace = false;
        m_attempts = 0;
        if (!own && m_wanted)
        {
            m_wanted = false;
            m_userLeft = true;
        }
        return next();
    }

     
     
    Refusal enterRefused(bool appActive, bool asExit)
    {
        if (!asExit && m_reportedAsExit)
        {
            m_reportedAsExit = false;
            return Duplicate;
        }
        m_reportedAsExit = asExit;
        endTransition();
        m_inSpace = false;
        if (!m_wanted)
            return GivenUp;
        if (!appActive || m_waiting)
        {
            m_waiting = true;
            return Waits;
        }
        if (!m_failed && ++m_attempts < kEnterAttempts)
        {
            m_transition = Enter;
            m_own = true;
            return Retry;
        }
        m_failed = true;
        return GivenUp;
    }
     
    void exitRefused() { endTransition(); m_failed = true; }
     
    void toggled() { m_reportedAsExit = false; }
     
     
    void postpone() { if (m_transition == Enter) { endTransition(); m_waiting = true; } }
     
    void abandon() { endTransition(); m_failed = true; }

    bool entering() const { return m_transition == Enter; }
    bool announced() const { return m_transition != None && m_announced; }

    bool wanted() const       { return m_wanted; }       
    bool inSpace() const      { return m_inSpace; }      
    bool transitioning() const { return m_transition != None; }
    bool windowed() const     { return !m_inSpace && m_transition == None; }   
    bool waiting() const      { return m_waiting; }      
    bool userLeft() const     { return m_userLeft; }     
    bool ownTransition() const { return m_transition != None && m_own; }

private:
    void endTransition() { m_transition = None; m_announced = false; }
    bool m_announced;
    bool m_reportedAsExit;
    int m_attempts;   

    Action next()
    {
        if (m_transition != None || m_failed)
            return None;
        if (m_wanted && !m_inSpace && !m_waiting)
        {
            m_transition = Enter;
            m_own = true;
            return Enter;
        }
        if (!m_wanted && m_inSpace)
        {
            m_transition = Exit;
            m_own = true;
            return Exit;
        }
        return None;
    }

    bool   m_wanted;
    bool   m_inSpace;
    bool   m_waiting;
    bool   m_failed;
    bool   m_userLeft;
    bool   m_own;            
    Action m_transition;      
};

 
 
 
template<class Toggle>
void reconcileFullscreen(bool engineFullscreen, bool configuredFullscreen, bool hostFullscreen, Toggle toggle)
{
    const bool target = configuredFullscreen != engineFullscreen ? configuredFullscreen : hostFullscreen;
    if (target != engineFullscreen)
        toggle();
}

} } }
#endif
