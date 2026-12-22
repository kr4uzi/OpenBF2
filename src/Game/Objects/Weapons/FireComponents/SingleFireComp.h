#line 1 "Game/Objects/Weapons/FireComponents/SingleFireComp.h"
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_SINGLEFIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_SINGLEFIRECOMP_H

#include "FireComp.h"

namespace dice {
namespace hfe {
namespace world {

class SingleFireCompTemplate;

class SingleFireComp : public FireComp
{
    friend class FireComp;

public:
    explicit SingleFireComp(SingleFireCompTemplate* objectTemplate);
    virtual ~SingleFireComp();

     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual bool preUpdate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool requestFire(bool first, bool second);
    virtual bool launchesProjectiles(int index) const;
    virtual void outOfAmmo(bool value);
    virtual void enable();
    virtual int fire(bool value, int index);
    virtual void fireComplete(unsigned int tick);
    virtual void postReload();
    virtual void reload(ReloadState state);
    virtual void fireStop(bool value);
    virtual bool busy();
    virtual bool isFireLaunchDelay() const;

private:
    void handleTimeEventAction(const WEventStruct& event);
    void enableTimeEvents(WeaponTrigger trigger);
    void disableTimeEvents();
    void fireCompleteUpdateStates();
    bool launchProjectile(int index);

     
     
      volatile int          m_refCount;
      unsigned int m_fireCompleteAtTick;

     
     
      unsigned int m_fireLaunchDelayStartedAtTick;

      bool         m_waitingForFireLaunchDelay;
      bool         m_enabledTimeEventActions[3];
      bool         m_requestingFire;
      bool         m_dropWeaponFxPending;
      Vec3         m_dropWeaponFxPosition;
      unsigned int m_dropWeaponFxAtTick;
      SingleFireCompTemplate* m_singleFireTemplate;
};

}  
}  
}  

#endif  
