#line 1 "Game/Objects/Projectiles/FollowComponents/PreDestinedFollowComp.h"
 
 

#ifndef GAME_OBJECTS_PROJECTILES_FOLLOWCOMPONENTS_PREDESTINEDFOLLOWCOMP_H
#define GAME_OBJECTS_PROJECTILES_FOLLOWCOMPONENTS_PREDESTINEDFOLLOWCOMP_H

#include <list>

#include "../GenericProjectile.h"       
#include "../../WeaponComp.h"           
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class PreDestinedFollowCompTemplate;

class PreDestinedFollowComp : public ProjectileComp, public IProjectileFollowComp
{
public:
    explicit PreDestinedFollowComp(PreDestinedFollowCompTemplate* objectTemplate);

    virtual ~PreDestinedFollowComp();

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
    bool followTarget(IObject* target, float seconds);

      volatile int m_refCount;
      PreDestinedFollowCompTemplate* m_template;
      WeakPtr<IObject> m_targetObject;
      unsigned int m_delayTick;
      bool m_firstFollow;
      Vec3 m_launchSpeed;
      float m_launchWorldTime;
      std::list<Vec3> m_debugPoints;
     
     
    int m_debugPointCounter;
};

}  
}  
}  

#endif  
