#line 1 "Physics/PhysicsSpring.h"
 
 
 
 
 

#ifndef PHYSICS_PHYSICSSPRING_H      
#define PHYSICS_PHYSICSSPRING_H

#include "PhysicsNode.h"

namespace dice {
namespace hfe {
class SpringNetworkable;
namespace world {

class SpringTemplate;

class PhysicsSpring : public PhysicsNode
{
public:
    PhysicsSpring(const SpringTemplate* springTemplate, const IObject* object);    
    virtual ~PhysicsSpring();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;                         

    virtual void  updatePhysics(float dt);
    virtual void  setIsSleeping();
    virtual void  setSleepiness(int sleepiness);
    virtual void  setIsSleepier();
    virtual void  setIsAwake();

     
    using PhysicsNode::reset;
    virtual void  reset();                                                        

    void  setRelationToParentPosition(const Vec3& position);
    void  rotateWheel(float angularStep, float dt);                               
    float getWheelRadius() const;
    const Vec3& calcDefaultPosition(const SpringTemplate* springTemplate, const IObject* object);    

     
     
    friend class ::dice::hfe::SpringNetworkable;
    friend class ResponsePhysics;                
                                                 

protected:
      volatile int   m_refCount;
      const SpringTemplate* m_template;
      Vec3  m_relationToParentPosition;
      Vec3  m_deflection;
      float m_float24C;
      float m_wheelSpin;
      float m_wheelAngle;
};

}  
}  
}  

#endif  
