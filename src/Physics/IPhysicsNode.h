/* RECON: partial */ #line 1 "Physics/IPhysicsNode.h"
 
 
 
 

#ifndef PHYSICS_IPHYSICSNODE_H      
#define PHYSICS_IPHYSICSNODE_H

#include <list>

#include "../Core/IBase.h"
#include "../Math/Vec3.h"
#include "../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;

class IPhysicsNode : public IBase
{
public:
    IPhysicsNode();                                   
     
     
    virtual ~IPhysicsNode();

     
    virtual void  setEnabled(bool) = 0;                                         
    virtual bool  getEnabled() const = 0;                                       
    virtual void  setIsDamaged(bool) = 0;                                       
    virtual bool  getIsDamaged() const = 0;                                     
    virtual void  setObject(IObject*) = 0;                                      
    virtual IObject* getObject() const = 0;                                     
    virtual void  setParent(IPhysicsNode*) = 0;                                 
    virtual IPhysicsNode* getParent() const = 0;                                
    virtual float getBoundingRadius() const = 0;                                
    virtual const Mat4& getAbsoluteTransformation() const = 0;                  
    virtual void  setAbsoluteTransformation(const Mat4&) = 0;                   
    virtual const Mat4& getRelativeTransformation() const = 0;                  
    virtual const Vec3& getAbsolutePosition() const = 0;                        
    virtual void  setAbsolutePosition(const Vec3&) = 0;                         
    virtual const Mat4& getPrevTransformation() const = 0;                      
    virtual void  setPrevTransformation(const Mat4&) = 0;                       
    virtual void  setOldPosition(const Vec3&) = 0;                              
    virtual const Vec3& getRelativePosition() const = 0;                        
    virtual const Vec3& getPositionalSpeed() const = 0;                         
    virtual const Vec3& getRotationalSpeed() const = 0;                         
    virtual void  setPositionalSpeed(const Vec3&) = 0;                          
    virtual void  setRotationalSpeed(const Vec3&) = 0;                          
    virtual void  addPositionalSpeed(const Vec3&) = 0;                          
    virtual void  addRotationalSpeed(const Vec3&) = 0;                          
    virtual void  setPositionalAcceleration(const Vec3&) = 0;                   
    virtual void  setRotationalAcceleration(const Vec3&) = 0;                   
    virtual void  setPositionalFriction(const Vec3&) = 0;                       
    virtual void  setRotationalFriction(const Vec3&) = 0;                       
    virtual void  addSpeedAtAbsolutePosition(const Vec3&, const Vec3&) = 0;     
    virtual void  addSpeedAtRelativePosition(const Vec3&, const Vec3&) = 0;     
    virtual void  addAccelerationAtAbsolutePosition(const Vec3&, const Vec3&) = 0;    
    virtual void  addAccelerationAtRelativePosition(const Vec3&, const Vec3&) = 0;    
    virtual void  addFrictionAtAbsolutePosition(const Vec3&, const Vec3&) = 0;  
    virtual void  addPositionalAccelerationToRootParent(const Vec3&) = 0;       
    virtual void  addRotationalAccelerationAtAbsolutePosition(const Vec3&, const Vec3&) = 0;  
     
    virtual const Vec3& getTangentSpeed(const Vec3&) = 0;                       
    virtual const Vec3& getTangentAcceleration(const Vec3&) = 0;                
    virtual const Vec3& getPositionalAcceleration() const = 0;                  
    virtual const Vec3& getRotationalAcceleration() const = 0;                  
    virtual const Vec3& getPositionalFriction() const = 0;                      
    virtual const Vec3& getRotationalFriction() const = 0;                      
    virtual void  updatePhysics(float dt) = 0;                                  
                                                                                
                                                                                
    virtual void  setDrag(float) = 0;                                           
    virtual float getDrag() const = 0;                                          
    virtual void  setDragOffset(const Vec3&) = 0;                               
    virtual const Vec3& getDragOffset() const = 0;                              
    virtual void  setDragModifier(const Vec3&) = 0;                             
    virtual const Vec3& getDragModifier() const = 0;                            
    virtual void  setMass(float) = 0;                                           
    virtual float getMass() const = 0;                                          
    virtual void  setCenterOfMassOffset(const Vec3&) = 0;                       
    virtual const Vec3& getCenterOfMassOffset() const = 0;                      
    virtual void  setCenterOfCollisionOffset(const Vec3&) = 0;                  
    virtual const Vec3& getCenterOfCollisionOffset() const = 0;                 
    virtual void  setInertiaModifier(const Vec3&) = 0;                          
    virtual const Vec3& getInertiaModifier() const = 0;                         
    virtual void  setGravityModifier(float) = 0;                                
    virtual float getGravityModifier() const = 0;                               
    virtual void  setHasSeparatePhysicsUpdate(bool) = 0;                        
    virtual bool  getHasSeparatePhysicsUpdate() const = 0;                      
    virtual void  setUnderWater(float) = 0;                                     
    virtual float getUnderWater() const = 0;                                    
    virtual void  setUnderwaterYComponent(float) = 0;                           
    virtual bool  getIsTreadingWater() const = 0;                               
    virtual void  reset(bool) = 0;                                              
    virtual bool  getIsSleeping() const = 0;                                    
    virtual void  setIsSleeping() = 0;                                          
    virtual void  setSleepiness(int) = 0;                                       
    virtual int   getSleepiness() const = 0;                                    
    virtual void  setIsSleepier() = 0;                                          
    virtual void  setIsAwake() = 0;                                             
    virtual bool  getIsMobile() const = 0;                                      
                                                                                
                                                                                
    virtual bool  getIsPoint() const = 0;                                       
    virtual void  initLatencyCompensation() = 0;                                
    virtual bool  hasLatencyCompensation() = 0;                                 
    virtual void  updateLatencyState() = 0;                                     
    virtual const Mat4& getLatencyCompensatedTransformation(float, int*) = 0;   
    virtual const Vec3& getAbsolutePositionalSpeed() = 0;                       
    virtual IPhysicsNode* getRootNode() = 0;                                    
    virtual void  setHandleCollisionSpeed(float) = 0;                           
    virtual float getHandleCollisionSpeed() const = 0;                          
    virtual const Vec3& getInverseInertia() = 0;                                
    virtual void  addRelativeImpulse(const Vec3&, const Vec3&) = 0;             
    virtual void  setFloaterMod(float) = 0;                                     
    virtual float getFloaterMod() const = 0;                                    
    virtual const Vec3& getLinearIntegrationVelocity() const = 0;               
    virtual void  setLinearIntegrationVelocity(const Vec3&) = 0;                
    virtual const Vec3& getAngularIntegrationVelocity() const = 0;              
    virtual void  setAngularIntegrationVelocity(const Vec3&) = 0;               
    virtual void  setTreeCollisionRadius(float) = 0;                            
    virtual float getTreeCollisionRadius() const = 0;                           
    virtual void  postFrameUpdate() = 0;                                        
    virtual void  setLocalLinearSpeed(const Vec3&) = 0;                         
    virtual const Vec3& getLocalLinearSpeed() const = 0;                        
    virtual void  setLocalAngularSpeed(const Vec3&) = 0;                        
    virtual const Vec3& getLocalAngularSpeed() const = 0;                       
    virtual void  setOtherCollisionLod(int) = 0;                                
    virtual int   getOtherCollisionLod() const = 0;                             
    virtual bool  getShouldGravityCompensateOnContact() const = 0;              
    virtual void  setHasContact(bool) = 0;                                      
    virtual bool  getHasContact() const = 0;                                    
    virtual void  setIsInAir(bool) = 0;                                         
    virtual bool  getIsInAir() const = 0;                                       
    virtual void  setSleepTimeout(int) = 0;                                     
    virtual void  setIsPlatformPhysics(bool) = 0;                               
    virtual bool  getIsPlatformPhysics() const = 0;                             

protected:
     
     
     
    friend class PhysicsNodeManager;
    bool isListed(const std::list<IPhysicsNode*>& list) const /* RECON: unverified */ { return m_listPosition != list.end(); }
      std::list<IPhysicsNode*>::iterator m_listPosition;
};

}  
}  
}  

#endif  
