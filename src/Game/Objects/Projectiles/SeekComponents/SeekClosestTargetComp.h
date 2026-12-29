#line 1 "Game/Objects/Projectiles/SeekComponents/SeekClosestTargetComp.h"
 

#ifndef GAME_OBJECTS_PROJECTILES_SEEKCOMPONENTS_SEEKCLOSESTTARGETCOMP_H
#define GAME_OBJECTS_PROJECTILES_SEEKCOMPONENTS_SEEKCLOSESTTARGETCOMP_H

#include "../GenericProjectile.h"      
#include "../../WeaponComp.h"          
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class SeekClosestTargetCompTemplate;

 
 
class SeekClosestTargetComp : public ProjectileComp, public IProjectileSeekComp
{
public:
    explicit SeekClosestTargetComp(SeekClosestTargetCompTemplate* objectTemplate);

    virtual ~SeekClosestTargetComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool hasUpdate() const;                       
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void activate();

     
     
    virtual void setTargetObject(IObject* target, bool forced);
    virtual IObject* getTargetObject() const;
    virtual int getTrackingDelayTick() const;
    virtual float getMaxTargetDistance() const;
    virtual float getMaxTargetAngle() const;
    virtual TargetType getTargetType() const;

private:
    void lockVehicle(IObject* vehicle);
    virtual int getTargetObjectNetworkId() const;
    void seekForBestTarget();
    void checkTarget();

      volatile int m_refCount;
      WeakPtr<IObject> m_targetObject;
      WeakPtr<IObject> m_lockedVehicle;
      bool m_reLockPending;
      bool m_forcedTarget;
                  
      WeakPtr<IObject> m_pendingVehicle;
      unsigned int m_reLockStartTick;
      SeekClosestTargetCompTemplate* m_template;
      float m_ignoreFriendlyElapsed;
};

}  
}  
}  

#endif  
