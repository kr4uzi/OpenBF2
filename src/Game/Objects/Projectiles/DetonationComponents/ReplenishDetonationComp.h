#line 1 "Game/Objects/Projectiles/DetonationComponents/ReplenishDetonationComp.h"
 

#ifndef GAME_OBJECTS_PROJECTILES_DETONATIONCOMPONENTS_REPLENISHDETONATIONCOMP_H
#define GAME_OBJECTS_PROJECTILES_DETONATIONCOMPONENTS_REPLENISHDETONATIONCOMP_H

#include "DefaultDetonationComp.h"

namespace dice {
namespace hfe {
namespace world {

class ReplenishDetonationCompTemplate;

 
 
class ReplenishDetonationComp : public DefaultDetonationComp
{
public:
    explicit ReplenishDetonationComp(ReplenishDetonationCompTemplate* objectTemplate);
    virtual ~ReplenishDetonationComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void activate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void detonate(IObject* source, int collisionType, Vec3 position,
                          unsigned int tick, Vec3 normal,
                          CollisionFaceInfo* face);

protected:
    virtual bool checkIfObjectCanTrigger(IObject* candidate);

private:
    bool doReplenish(IObject* candidate, bool testOnly);

      volatile int m_refCount;
      WeakPtr<IObject> m_replenishTarget;
      unsigned int m_replenishTick;
      ReplenishDetonationCompTemplate* m_template;
};

}  
}  
}  

#endif  
