#line 1 "Game/Objects/Weapons/FireComponents/ExplosivesFireComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_EXPLOSIVESFIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_EXPLOSIVESFIRECOMP_H

#include <set>

#include "FireComp.h"

namespace dice {
namespace hfe {
namespace world {

class ExplosivesFireCompTemplate;

class ExplosivesFireComp : public FireComp
{
public:
    explicit ExplosivesFireComp(ExplosivesFireCompTemplate* objectTemplate);
    virtual ~ExplosivesFireComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void initComponent(WeaponInitEvent& event);
    virtual bool preUpdate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool requestFire(bool first, bool second);
    virtual bool launchesProjectiles(int index) const;
    virtual int fire(bool value, int index);
    virtual void fireComplete(unsigned int tick);
    virtual bool requestReload(bool value);
    virtual void reload(ReloadState state);
    virtual void postReload();
    virtual void projectileWasReset(IObject* projectile);
    virtual void enable();
    virtual void disable();
    virtual bool busy();
    virtual void destroy();
    virtual void pickup();
    virtual void reset();

    virtual IObject* getAlternateObject() const;
    virtual void switchFireRate();
    virtual void setWeaponState(unsigned int state);
    virtual unsigned int getWeaponState() const;
    virtual void addProjectileReference(IObject* projectile);
    virtual bool ownsProjectile(IObject* projectile) const;
    virtual bool releaseProjectile(IObject* projectile);

protected:
     
     
    virtual IObject* createProjectile(const IObjectTemplate* objectTemplate,
                                      const Mat4& transform);

private:
    
#ifndef ENUMFWD_WeaponState
#define ENUMFWD_WeaponState
enum WeaponState {};
#endif


    void showDetonator(bool show);
    void fireCompleteUpdateStates();
    bool launchProjectile(int index);
    void toggleWeaponState(WeaponState state);
    void destroyPlantedCharges(bool trigger);
    void triggerPlantedCharges();

      volatile int          m_refCount;
      unsigned int m_fireCompleteAtTick;
      unsigned int m_fireLaunchDelayStartedAtTick;
      bool         m_waitingForFireLaunchDelay;
      WeaponState  m_weaponState;
      WeaponState  m_pendingWeaponState;
      std::set<IObject*> m_plantedProjectiles;
      int          m_toggleCompleteAtTick;
      bool         m_switchToDetonatorAfterFire;
      unsigned int m_lastBusyAtTick;
      int          m_triggerChargesAtTick;
      bool         m_triggerChargesPending;
      unsigned int m_explosivesReloadAtTick;
      bool         m_reloading;
      IObject*     m_alternateObject;
      bool         m_destroyingPlantedCharges;
      ExplosivesFireCompTemplate* m_explosivesTemplate;
};

}  
}  
}  

#endif  
