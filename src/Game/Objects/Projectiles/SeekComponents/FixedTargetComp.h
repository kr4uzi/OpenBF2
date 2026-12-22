#line 1 "Game/Objects/Projectiles/SeekComponents/FixedTargetComp.h"
 
 

#ifndef GAME_OBJECTS_PROJECTILES_SEEKCOMPONENTS_FIXEDTARGETCOMP_H
#define GAME_OBJECTS_PROJECTILES_SEEKCOMPONENTS_FIXEDTARGETCOMP_H

#include "../GenericProjectile.h"      
#include "../../WeaponComp.h"          
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class FixedTargetCompTemplate;
class IObject;

class FixedTargetComp : public ProjectileComp, public IProjectileSeekComp
{
public:
    explicit FixedTargetComp(FixedTargetCompTemplate* objectTemplate);
    virtual ~FixedTargetComp();

     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool hasUpdate() const;
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void activate();

     
    virtual void setTargetObject(IObject* target, bool value);
    virtual IObject* getTargetObject() const;
    virtual int getTrackingDelayTick() const;
    virtual float getMaxTargetDistance() const;
    virtual float getMaxTargetAngle() const;
    virtual TargetType getTargetType() const;

private:
    void checkTarget();

      volatile int m_refCount;
      WeakPtr<IObject> m_targetObject;
      FixedTargetCompTemplate* m_template;
};

}  
}  
}  

#endif  
