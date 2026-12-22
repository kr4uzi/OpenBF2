#line 1 "Game/Objects/Weapons/FireComponents/SpawnObjectFireComp.h"
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_SPAWNOBJECTFIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_SPAWNOBJECTFIRECOMP_H

#include "SingleFireComp.h"

namespace dice {
namespace hfe {
namespace world {

class ICollisionMesh;
class SpawnObjectFireCompTemplate;

class SpawnObjectFireComp : public SingleFireComp
{
public:
    explicit SpawnObjectFireComp(SpawnObjectFireCompTemplate* objectTemplate);
    virtual ~SpawnObjectFireComp();

     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual unsigned int getInterfaceID() const;
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool isSelectable() const;
    virtual const Mat4& getProjectileOrigin() const;
    virtual bool preEnable();

private:
    bool checkHeight();
    bool canSpawn();

     
     
     
      volatile int                          m_refCount;
      SpawnObjectFireCompTemplate* m_spawnObjectTemplate;
      ICollisionMesh*              m_collisionMesh;
      bool                         m_tryCollisionMesh;
};

}  
}  
}  

#endif  
