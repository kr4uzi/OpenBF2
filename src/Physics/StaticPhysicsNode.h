#line 1 "Physics/StaticPhysicsNode.h"
 
 
 
 

#ifndef PHYSICS_STATICPHYSICSNODE_H      
#define PHYSICS_STATICPHYSICSNODE_H

#include "IPhysicsNode.h"

namespace dice {
namespace hfe {
namespace world {

class StaticPhysicsNode : public IPhysicsNode
{
public:
    StaticPhysicsNode();
    virtual ~StaticPhysicsNode();                     

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    

    virtual void  setEnabled(bool);                   
    virtual bool  getEnabled() const;
    virtual void  setIsDamaged(bool);                 
    virtual bool  getIsDamaged() const;               
    virtual void  setObject(IObject*);                
    virtual IObject* getObject() const;
    virtual void  setParent(IPhysicsNode*);           
    virtual IPhysicsNode* getParent() const;          
    virtual float getBoundingRadius() const;          
    virtual const Mat4& getAbsoluteTransformation() const;    
    virtual void  setAbsoluteTransformation(const Mat4&);     
    virtual const Mat4& getRelativeTransformation() const;    
    virtual const Vec3& getAbsolutePosition() const;          
    virtual void  setAbsolutePosition(const Vec3&);           
    virtual const Mat4& getPrevTransformation() const;        
    virtual void  setPrevTransformation(const Mat4&);         
    virtual void  setOldPosition(const Vec3&);                
    virtual const Vec3& getRelativePosition() const;          
    virtual const Vec3& getPositionalSpeed() const;           
    virtual const Vec3& getRotationalSpeed() const;           
    virtual void  setPositionalSpeed(const Vec3&);            
    virtual void  setRotationalSpeed(const Vec3&);
    virtual void  addPositionalSpeed(const Vec3&);
    virtual void  addRotationalSpeed(const Vec3&);
    virtual void  setPositionalAcceleration(const Vec3&);
    virtual void  setRotationalAcceleration(const Vec3&);
    virtual void  setPositionalFriction(const Vec3&);
    virtual void  setRotationalFriction(const Vec3&);
    virtual void  addSpeedAtAbsolutePosition(const Vec3&, const Vec3&);
    virtual void  addSpeedAtRelativePosition(const Vec3&, const Vec3&);
    virtual void  addAccelerationAtAbsolutePosition(const Vec3&, const Vec3&);
    virtual void  addAccelerationAtRelativePosition(const Vec3&, const Vec3&);
    virtual void  addFrictionAtAbsolutePosition(const Vec3&, const Vec3&);
    virtual void  addPositionalAccelerationToRootParent(const Vec3&);
    virtual void  addRotationalAccelerationAtAbsolutePosition(const Vec3&, const Vec3&);
    virtual const Vec3& getTangentSpeed(const Vec3&);         
    virtual const Vec3& getTangentAcceleration(const Vec3&);  
    virtual const Vec3& getPositionalAcceleration() const;    
    virtual const Vec3& getRotationalAcceleration() const;    
    virtual const Vec3& getPositionalFriction() const;        
    virtual const Vec3& getRotationalFriction() const;        
    virtual void  updatePhysics(float);                       
    virtual void  setDrag(float);                             
    virtual float getDrag() const;                            
    virtual void  setDragOffset(const Vec3&);                 
    virtual const Vec3& getDragOffset() const;                
    virtual void  setDragModifier(const Vec3&);               
    virtual const Vec3& getDragModifier() const;              
    virtual void  setMass(float);                             
    virtual float getMass() const;                            
    virtual void  setCenterOfMassOffset(const Vec3&);         
    virtual const Vec3& getCenterOfMassOffset() const;        
    virtual void  setCenterOfCollisionOffset(const Vec3&);    
    virtual const Vec3& getCenterOfCollisionOffset() const;   
    virtual void  setInertiaModifier(const Vec3&);            
    virtual const Vec3& getInertiaModifier() const;           
                                                              
    virtual void  setGravityModifier(float);                  
    virtual float getGravityModifier() const;                 
    virtual void  setHasSeparatePhysicsUpdate(bool);          
    virtual bool  getHasSeparatePhysicsUpdate() const;        
    virtual void  setUnderWater(float);                       
    virtual float getUnderWater() const;                      
    virtual void  setUnderwaterYComponent(float);             
    virtual bool  getIsTreadingWater() const;                 
    virtual void  reset(bool);                                
    virtual bool  getIsSleeping() const;                      
    virtual void  setIsSleeping();                            
    virtual void  setSleepiness(int);                         
    virtual int   getSleepiness() const;                      
    virtual void  setIsSleepier();                            
    virtual void  setIsAwake();                               
    virtual bool  getIsMobile() const;                        
    virtual bool  getIsPoint() const;                         
    virtual void  initLatencyCompensation();                  
    virtual bool  hasLatencyCompensation();                   
    virtual void  updateLatencyState();                       
    virtual const Mat4& getLatencyCompensatedTransformation(float, int*);    
                                                              
                                                              
    virtual const Vec3& getAbsolutePositionalSpeed();         
    virtual IPhysicsNode* getRootNode();                      
    virtual void  setHandleCollisionSpeed(float);             
    virtual float getHandleCollisionSpeed() const;
    virtual const Vec3& getInverseInertia();                  
    virtual void  addRelativeImpulse(const Vec3&, const Vec3&);    
    virtual void  setFloaterMod(float);                       
    virtual float getFloaterMod() const;                      
    virtual const Vec3& getLinearIntegrationVelocity() const;      
    virtual void  setLinearIntegrationVelocity(const Vec3&);       
    virtual const Vec3& getAngularIntegrationVelocity() const;     
    virtual void  setAngularIntegrationVelocity(const Vec3&);      
    virtual void  setTreeCollisionRadius(float);              
    virtual float getTreeCollisionRadius() const;
    virtual void  postFrameUpdate();                          
    virtual void  setLocalLinearSpeed(const Vec3&);           
    virtual const Vec3& getLocalLinearSpeed() const;          
    virtual void  setLocalAngularSpeed(const Vec3&);          
    virtual const Vec3& getLocalAngularSpeed() const;         
    virtual void  setOtherCollisionLod(int);                  
    virtual int   getOtherCollisionLod() const;               
    virtual bool  getShouldGravityCompensateOnContact() const;     
    virtual void  setHasContact(bool);                        
    virtual bool  getHasContact() const;                      
    virtual void  setIsInAir(bool);                           
    virtual bool  getIsInAir() const;                         
    virtual void  setSleepTimeout(int);                       
    virtual void  setIsPlatformPhysics(bool);                 
    virtual bool  getIsPlatformPhysics() const;               

protected:
     
     
      volatile int     m_refCount;                   
      bool    m_enabled;                    
      IObject* m_object;                    
      float   m_handleCollisionSpeed;       
      float   m_treeCollisionRadius;        
};

}  
}  
}  

#endif  
