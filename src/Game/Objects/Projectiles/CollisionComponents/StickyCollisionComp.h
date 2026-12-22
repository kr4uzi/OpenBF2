#line 1 "Game/Objects/Projectiles/CollisionComponents/StickyCollisionComp.h"
 
 
 
 

#ifndef GAME_OBJECTS_PROJECTILES_COLLISIONCOMPONENTS_STICKYCOLLISIONCOMP_H
#define GAME_OBJECTS_PROJECTILES_COLLISIONCOMPONENTS_STICKYCOLLISIONCOMP_H

#include "../GenericProjectile.h"       
#include "../../WeaponComp.h"           
#include "../../../../Math/Mat4.h"
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class StickyCollisionCompTemplate;
class IObject;

class StickyCollisionComp : public ProjectileComp, public IProjectileCollisionComp
{
public:
    explicit StickyCollisionComp(StickyCollisionCompTemplate* objectTemplate);
    virtual ~StickyCollisionComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool hasUpdate() const;
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void activate();

    virtual void resetProjectile(bool keepParent);
    virtual void preResetProjectile(bool keepParent);
    virtual bool handleCollision(IObject* target, const Vec3& velocity, const Vec3& normal,
                                 const Vec3& collisionOffset, int collisionType, int b,
                                 int collisionTypeOverride,
                                 CollisionFaceInfo* face1, CollisionFaceInfo* face2);
    virtual int  getDefaultCollisionType(int collisionType) const;
    virtual void stick(IObject* host, const Mat4& transform);
    virtual void stickAbsolute(const Mat4& transform);
    virtual IObject* getHostObject() const;
    virtual const Mat4& getStickTransformation() const;
    virtual bool hasCollisionEffect() const;
    virtual bool getIsBouncing() const;
    virtual float getHealEffect(Vec3& out) const;

private:
     
     
    void restoreProjectileState(bool keepParent);

      volatile int m_refCount;
      StickyCollisionCompTemplate* m_template;
      int m_dword1C;           
     
     
     
      WeakPtr<IObject> m_hostHandle;
     
      bool m_pendingStick;
      Mat4 m_stickTransform;   
     
      bool m_physicsDisabled;
};

}  
}  
}  

#endif  
