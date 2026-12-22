#line 1 "Physics/PhysicsFloatingBundle.h"
 
 
 
 

#ifndef PHYSICS_PHYSICSFLOATINGBUNDLE_H      
#define PHYSICS_PHYSICSFLOATINGBUNDLE_H

#include "PhysicsNode.h"

namespace dice {
namespace hfe {
namespace world {

class FloatingBundleTemplate;

class PhysicsFloatingBundle : public PhysicsNode
{
public:
    PhysicsFloatingBundle(const FloatingBundleTemplate* floatingTemplate, const IObject* object);    
    virtual ~PhysicsFloatingBundle();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;                     
    virtual void  updatePhysics(float dt);

    friend class FloatingBundle;                                              

protected:
      volatile int   m_refCount;
      const FloatingBundleTemplate* m_template;
      float m_floaterValue;
      float m_float238;
      float m_float23C;
};

}  
}  
}  

#endif  
