/* RECON: partial */ #line 1 "Platform/macOS/NativeFullscreen.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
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
    /* RECON: unverified */ {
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
    /* RECON: unverified */ {
        m_waiting = false;
        m_failed = false;
        m_attempts = 0;
        return next();
    }

     
     
    void willEnter() /* RECON: unverified */ { m_reportedAsExit = false; m_announced = true;
                       if (m_transition == None) { m_transition = Enter; m_own = false; } }
    void willExit()  /* RECON: unverified */ { m_announced = true;
                       if (m_transition == None) { m_transition = Exit;  m_own = false; } }

     
    Action didEnter()
    /* RECON: unverified */ {
        if (!m_own)
            m_wanted = true;
        endTransition();
        m_inSpace = true;
        m_attempts = 0;
        m_reportedAsExit = false;
        return next();
    }

     
     
     
    Action didExit()
    /* RECON: unverified */ {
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
    /* RECON: unverified */ {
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
     
    void exitRefused() /* RECON: unverified */ { endTransition(); m_failed = true; }
     
    void toggled() /* RECON: unverified */ { m_reportedAsExit = false; }
     
     
    void postpone() /* RECON: unverified */ { if (m_transition == Enter) { endTransition(); m_waiting = true; } }
     
    void abandon() /* RECON: unverified */ { endTransition(); m_failed = true; }

    bool entering() const /* RECON: unverified */ { return m_transition == Enter; }
    bool announced() const /* RECON: unverified */ { return m_transition != None && m_announced; }

    bool wanted() const       /* RECON: unverified */ { return m_wanted; }       
    bool inSpace() const      /* RECON: unverified */ { return m_inSpace; }      
    bool transitioning() const /* RECON: unverified */ { return m_transition != None; }
    bool windowed() const     /* RECON: unverified */ { return !m_inSpace && m_transition == None; }   
    bool waiting() const      /* RECON: unverified */ { return m_waiting; }      
    bool userLeft() const     /* RECON: unverified */ { return m_userLeft; }     
    bool ownTransition() const /* RECON: unverified */ { return m_transition != None && m_own; }

private:
    void endTransition() /* RECON: unverified */ { m_transition = None; m_announced = false; }
    bool m_announced;
    bool m_reportedAsExit;
    int m_attempts;   

    Action next()
    /* RECON: unverified */ {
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
/* RECON: unverified */ {
    const bool target = configuredFullscreen != engineFullscreen ? configuredFullscreen : hostFullscreen;
    if (target != engineFullscreen)
        toggle();
}

} } }
#endif
