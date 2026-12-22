#line 1 "Game/Objects/Projectiles/FollowComponents/DefaultFollowComp.h"
 

#ifndef GAME_OBJECTS_PROJECTILES_FOLLOWCOMPONENTS_DEFAULTFOLLOWCOMP_H
#define GAME_OBJECTS_PROJECTILES_FOLLOWCOMPONENTS_DEFAULTFOLLOWCOMP_H

#include "../GenericProjectile.h"       
#include "../../WeaponComp.h"           
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class DefaultFollowCompTemplate;
class IObject;

 
class DefaultFollowComp : public ProjectileComp, public IProjectileFollowComp
{
public:
    explicit DefaultFollowComp(DefaultFollowCompTemplate* objectTemplate);

    virtual ~DefaultFollowComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool hasUpdate() const;                      
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void activate();

    virtual void setTargetObject(IObject* target);
    virtual void setDelayTick(unsigned int tick);

private:
    bool followTarget(IObject* target);

      volatile int m_refCount;
      DefaultFollowCompTemplate* m_template;
      float m_yawTurn;
      float m_pitchTurn;
      WeakPtr<IObject> m_targetObject;
      unsigned int m_delayTick;
      float m_initialSpeedMagnitude;
      bool m_firstFollow;
                  
      Vec3 m_previousSpeed;
      bool m_terminal;
      bool m_killDistanceReached;
                  
};

}  
}  
}  

#endif  
