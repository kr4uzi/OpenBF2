/* RECON: partial */ #line 1 "Game/Objects/Weapons/TargetComponents/TargetComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_TARGETCOMP_H
#define GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_TARGETCOMP_H

#include "../FireComponents/FireComp.h"
#include "../../CompTemplateBases.h"

namespace dice {
namespace hfe {
namespace world {

class GenericFireArm;
class IWeaponObject;

class TargetComp : public WeaponComp, public IWeaponTargetComp
{
public:
    explicit TargetComp(TargetCompTemplate* objectTemplate);
    virtual ~TargetComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void initComponent(WeaponInitEvent& event);
    virtual bool preUpdate();
    virtual void updateComponent(float dt, unsigned int tick);
    virtual bool isSelectable() const;
    virtual void fireStop(bool primary);
    virtual bool requestFire(bool released, bool alternate);
    virtual void postFire(WeaponFireEvent& event);
    virtual void fireComplete(unsigned int tick);
    virtual void postSwitchFireRate(FireRate rate);
    virtual bool requestReload(bool primary);
    virtual void reload(ReloadState state);
    virtual void postReload();
    virtual void outOfAmmo(bool primary);
    virtual void setZoom(int camera);
    virtual void stoppedTracking();
    virtual void postChangeTarget(IObject* target);
    virtual void projectileWasReset(IObject* projectile);
    virtual void setWeaponState(unsigned int state);
    virtual unsigned int getWeaponState() const;
    virtual bool hasMissileConnection() const;
    virtual void enable();
    virtual void disable();
    virtual void stop();
    virtual bool busy();
    virtual void exit();
    virtual void destroy();
    virtual void pickup();
    virtual void reset();
    virtual void setCurrentProjectile(IObject* projectile);
    virtual void setTargetObject(IObject* target, bool locked, IObject* lockVehicle);
    virtual IObject* getTargetObject() const;
    virtual bool hasTargetLock() const;
    virtual float getDynamicVelocity() const;
    virtual void setAllowTargetSeek(bool allow);
    virtual void setTargetDirection(Vec3 start, Vec3 end);
    virtual io::PlayerInputMap getTargetInput() const;
    virtual bool getSignalChangeTarget();
    virtual int getTargetSystem() const;
    virtual float getMaxTargetDistance() const;
    virtual IObject* getProjectile() const;
    virtual int getTargetObjectNetworkId() const;

     
     
    virtual bool getLaunched();

     
     
    int getTargetType() const;

protected:
    GenericFireArm* firearm() const
    /* RECON: unverified */ {
        return reinterpret_cast<GenericFireArm*>(m_initObject);
    }

    void lockVehicle(IObject* vehicle);

      volatile int m_targetRefCount;
      Vec3 m_targetPoint;
      IWeaponObject* m_onLockWeapon;
      unsigned int m_onLockWeaponLastTick;
      WeakPtr<IObject> m_targetObject;
      bool m_targetLock;
                  
      WeakPtr<IObject> m_lockVehicle;
      bool m_reloadLatch;
      bool m_signalChangeTarget;
                  
      int m_dword3C;
      IObject* m_connectionEffect;
      bool m_zoomed;
      bool m_allowTargetSeek;
                  
      TargetCompTemplate* m_targetTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
