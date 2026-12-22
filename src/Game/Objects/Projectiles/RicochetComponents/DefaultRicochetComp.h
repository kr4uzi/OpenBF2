#line 1 "Game/Objects/Projectiles/RicochetComponents/DefaultRicochetComp.h"
 
 
 

#ifndef GAME_OBJECTS_PROJECTILES_RICOCHETCOMPONENTS_DEFAULTRICOCHETCOMP_H
#define GAME_OBJECTS_PROJECTILES_RICOCHETCOMPONENTS_DEFAULTRICOCHETCOMP_H

#include "../GenericProjectile.h"       
#include "../../WeaponComp.h"           

namespace dice {
namespace hfe {
namespace world {

class DefaultRicochetCompTemplate;

 
 
class DefaultRicochetComp : public ProjectileComp, public IProjectileRicochetComp
{
public:
    explicit DefaultRicochetComp(DefaultRicochetCompTemplate* objectTemplate);
    virtual ~DefaultRicochetComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool hasUpdate() const;
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void activate();

     
     
     
     
    virtual bool ricochet(const Vec3& impactOffset,
                          const Vec3& incomingVelocity,
                          const Vec3& surfaceNormal,
                          float retainedFraction,
                          float baseProjectileDamage,
                          float sampledLifetime,
                          float& lastRicochetTime,
                          Vec3& ricochetWorldPosition,
                          float& currentDamage);

private:
      volatile int m_refCount;
      DefaultRicochetCompTemplate* m_template;
};

}  
}  
}  

#endif  
