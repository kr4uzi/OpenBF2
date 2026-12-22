#line 1 "Physics/PhysicsWing.h"
 
 
 
 

#ifndef PHYSICS_PHYSICSWING_H      
#define PHYSICS_PHYSICSWING_H

#include "PhysicsNode.h"
#include "LiveScalar.h"
#include "../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world {

class WingTemplate;

 
 
 
LiveScalar calculateLift(const Vec3& airflow, const Vec3& unused, const Vec3& surfaceNormal, float scale);

class PhysicsWing : public PhysicsNode
{
public:
    PhysicsWing(const WingTemplate* wingTemplate, const IObject* object);
    virtual ~PhysicsWing();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;                     
    virtual void  updatePhysics(float dt);
    virtual void  setIsSleeping();
    virtual void  setSleepiness(int sleepiness);
    virtual void  setIsSleepier();
    virtual void  setIsAwake();
    virtual void  reset(bool full);

protected:
      volatile int   m_refCount;
     
     
    friend class Wing;

      int   m_startTick;
      const WingTemplate* m_template;
      const IObject* m_object2;
      Mat4  m_matrix;
};

}  
}  
}  

#endif  
