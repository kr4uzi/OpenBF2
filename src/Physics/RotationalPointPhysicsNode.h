#line 1 "Physics/RotationalPointPhysicsNode.h"
 
 
 

#ifndef PHYSICS_ROTATIONALPOINTPHYSICSNODE_H      
#define PHYSICS_ROTATIONALPOINTPHYSICSNODE_H

#include "PointPhysicsNode.h"

namespace dice {
namespace hfe {
namespace world {

class RotationalPointPhysicsNode : public PointPhysicsNode
{
public:
    RotationalPointPhysicsNode();
    virtual ~RotationalPointPhysicsNode();            

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual const Vec3& getRotationalSpeed() const;   
    virtual void  setRotationalSpeed(const Vec3&);    
    virtual void  addRotationalSpeed(const Vec3&);    
    virtual void  setRotationalAcceleration(const Vec3&);    
    virtual void  setPositionalFriction(const Vec3&);        
    virtual void  setRotationalFriction(const Vec3&);        
    virtual const Vec3& getRotationalAcceleration() const;
    virtual const Vec3& getPositionalFriction() const;
    virtual const Vec3& getRotationalFriction() const;
    virtual void  updatePhysics(float dt);            
    virtual void  setCenterOfCollisionOffset(const Vec3&);   
    virtual const Vec3& getCenterOfCollisionOffset() const;
    virtual void  reset(bool full);

     
    void updatePositionalDragSimple(float radius, float dragMod);
    void updateRotationalDragSimple(float radius, float dragMod);
    void updateRotationalPhysics(float dt);

protected:
     
      volatile int     m_refCount;                   
      Vec3    m_rotationalSpeed;
      Vec3    m_angularIntegrationVelocity;
      Vec3    m_rotationalAcceleration;
      Vec3    m_positionalFriction;
      Vec3    m_rotationalFriction;
      int     m_dwordD0;                    
      Vec3    m_centerOfCollisionOffset;
};

}  
}  
}  

#endif  
