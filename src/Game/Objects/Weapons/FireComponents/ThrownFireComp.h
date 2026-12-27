/* RECON: partial */ #line 1 "Game/Objects/Weapons/FireComponents/ThrownFireComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_THROWNFIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_THROWNFIRECOMP_H

#include "FireComp.h"

namespace dice {
namespace hfe {
namespace world {

class ThrownFireCompTemplate;

class ThrownFireComp : public FireComp
{
public:
    explicit ThrownFireComp(ThrownFireCompTemplate* objectTemplate);
    virtual ~ThrownFireComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool preUpdate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void reload(ReloadState state);
    virtual bool requestFire(bool first, bool second);
    virtual float getAcceptDelay(bool value) const;
    virtual bool launchesProjectiles(int index) const;
    virtual void outOfAmmo(bool value);
    virtual int fire(bool value, int index);
    virtual void exit();
    virtual void enable();
    virtual void disable();
    virtual void fireStop(bool value);
    virtual void fireComplete(unsigned int tick);
    virtual const Mat4& getProjectileOrigin() const;
    virtual bool busy();
    virtual void reset();

private:
    void fireUpdateStrength();
    bool setThrowState(FireState state, bool simulate);
    bool launchProjectile();
    bool isRequestingFire() const /* RECON: unverified */ { return m_requestingFire; }

     
     
      volatile int          m_refCount;
      float        m_fireStrength;
      unsigned int m_pullbackStartedAtTick;
      unsigned int m_launchDelayStartedAtTick;
     
     
     
      unsigned int m_reloadStartedAtTick;
      bool         m_requestingFire;
      bool         m_reloading;
      mutable FireCompTransform m_thrownProjectileOrigin;
      unsigned int m_fireCompleteAtTick;
      bool         m_pendingFireStop;
      ThrownFireCompTemplate* m_thrownTemplate;
};

}  
}  
}  

#endif  
