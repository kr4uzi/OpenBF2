#line 1 "Physics/PointPhysicsNode.h"
 
 
 
 
 
 

#ifndef PHYSICS_POINTPHYSICSNODE_H      
#define PHYSICS_POINTPHYSICSNODE_H

#include "StaticPhysicsNode.h"

namespace dice {
namespace hfe {
namespace world {

class PointPhysicsNode : public StaticPhysicsNode
{
public:
    PointPhysicsNode();
    virtual ~PointPhysicsNode();                      

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    

    virtual IPhysicsNode* getParent() const;          
    virtual const Vec3& getPositionalSpeed() const;   
    virtual void  setPositionalSpeed(const Vec3&);    
    virtual void  addPositionalSpeed(const Vec3&);    
    virtual void  setPositionalAcceleration(const Vec3&);    
    virtual void  addSpeedAtAbsolutePosition(const Vec3& pos, const Vec3& v);    
    virtual void  addSpeedAtRelativePosition(const Vec3& pos, const Vec3& v);    
    virtual void  addAccelerationAtAbsolutePosition(const Vec3& pos, const Vec3& a);    
    virtual void  addAccelerationAtRelativePosition(const Vec3& pos, const Vec3& a);    
    virtual const Vec3& getTangentSpeed(const Vec3&);         
    virtual const Vec3& getTangentAcceleration(const Vec3&);  
    virtual const Vec3& getPositionalAcceleration() const;    
    virtual void  updatePhysics(float dt);            
    virtual void  setDrag(float);                     
    virtual float getDrag() const;
    virtual void  setMass(float);                     
    virtual float getMass() const;
    virtual void  setGravityModifier(float);          
    virtual float getGravityModifier() const;
    virtual void  setHasSeparatePhysicsUpdate(bool);  
    virtual bool  getHasSeparatePhysicsUpdate() const;
    virtual void  setUnderWater(float);               
    virtual float getUnderWater() const;
    virtual void  reset(bool full);                   
    virtual bool  getIsSleeping() const;              
    virtual void  setIsSleeping();
    virtual void  setSleepiness(int);
    virtual int   getSleepiness() const;
    virtual void  setIsSleepier();
    virtual void  setIsAwake();                       
    virtual bool  getIsMobile() const;                
    virtual bool  getIsPoint() const;                 
    virtual const Vec3& getAbsolutePositionalSpeed();         
    virtual IPhysicsNode* getRootNode();              
    virtual void  addRelativeImpulse(const Vec3& pos, const Vec3& v);    
    virtual void  setFloaterMod(float);               
    virtual float getFloaterMod() const;
    virtual const Vec3& getLinearIntegrationVelocity() const;     
    virtual void  setLinearIntegrationVelocity(const Vec3&);
    virtual void  postFrameUpdate();                  
    virtual void  setLocalLinearSpeed(const Vec3&);   
    virtual const Vec3& getLocalLinearSpeed() const;
    virtual void  setOtherCollisionLod(int);          
    virtual int   getOtherCollisionLod() const;
    virtual void  setSleepTimeout(int);               

     
     
    void updatePositionalDragSimple(float radius, float dragMod);
    void updatePositionalPhysics(float dt);

protected:
     
      volatile int     m_refCount;                   
      Vec3    m_positionalSpeed;            
      Vec3    m_positionalAcceleration;     
      Vec3    m_localLinearSpeed;           
      Vec3    m_linearIntegrationVelocity;  
      float   m_drag;                       
      float   m_mass;                       
      float   m_gravityModifier;            
      float   m_underWater;                 
      bool    m_hasSeparatePhysicsUpdate;   
      int     m_sleepTimeout;               
      int     m_sleepiness;                 
      Vec3    m_lastPosition;               
      Vec3    m_absolutePositionalSpeed;    
      float   m_floaterMod;                 
      bool    m_byte88;                     
                                                      
                                                      
      int     m_otherCollisionLod;          
};

}  
}  
}  

#endif  
