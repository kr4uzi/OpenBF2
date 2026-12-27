#line 1 "Physics/PhysicsNode.h"
 
 
 
 
 

#ifndef PHYSICS_PHYSICSNODE_H      
#define PHYSICS_PHYSICSNODE_H

#include <cstring>
#include "PointPhysicsNode.h"
#include "../Math/Quat.h"
#include "../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace world {

class PhysicsNode : public PointPhysicsNode
{
public:
    PhysicsNode();
    virtual ~PhysicsNode();                           

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual IPhysicsNode* getParent() const;          
    virtual void  setAbsoluteTransformation(const Mat4&);     
    virtual void  setAbsolutePosition(const Vec3&);           
    virtual const Mat4& getPrevTransformation() const;        
    virtual void  setPrevTransformation(const Mat4&);         
    virtual void  setOldPosition(const Vec3&);                
    virtual const Vec3& getPositionalSpeed() const;           
    virtual const Vec3& getRotationalSpeed() const;           
    virtual void  setRotationalSpeed(const Vec3&);            
    virtual void  addRotationalSpeed(const Vec3&);            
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
    virtual const Vec3& getRotationalAcceleration() const;    
    virtual const Vec3& getPositionalFriction() const;        
    virtual const Vec3& getRotationalFriction() const;        
    virtual void  updatePhysics(float dt);
    virtual void  setDragOffset(const Vec3&);                 
    virtual const Vec3& getDragOffset() const;
    virtual void  setDragModifier(const Vec3&);               
    virtual const Vec3& getDragModifier() const;
    virtual void  setCenterOfMassOffset(const Vec3&);         
    virtual const Vec3& getCenterOfMassOffset() const;
    virtual void  setCenterOfCollisionOffset(const Vec3&);    
    virtual const Vec3& getCenterOfCollisionOffset() const;
    virtual void  setInertiaModifier(const Vec3&);            
    virtual const Vec3& getInertiaModifier() const;
    virtual void  setGravityModifier(float);                  
    virtual void  reset(bool full);                           
    virtual bool  getIsPoint() const;                         
    virtual void  initLatencyCompensation();                  
    virtual bool  hasLatencyCompensation();                   
    virtual void  updateLatencyState();
    virtual const Mat4& getLatencyCompensatedTransformation(float, int*);    
    virtual IPhysicsNode* getRootNode();                      
    virtual const Vec3& getInverseInertia();
    virtual void  addRelativeImpulse(const Vec3&, const Vec3&);    
    virtual const Vec3& getAngularIntegrationVelocity() const;     
    virtual void  setAngularIntegrationVelocity(const Vec3&);
    virtual void  setLocalAngularSpeed(const Vec3&);          
    virtual const Vec3& getLocalAngularSpeed() const;
    virtual bool  getShouldGravityCompensateOnContact() const;     
    virtual void  setHasContact(bool);                        
    virtual bool  getHasContact() const;
    virtual void  setIsInAir(bool);                           
    virtual bool  getIsInAir() const;
    virtual void  setIsPlatformPhysics(bool);                 
    virtual bool  getIsPlatformPhysics() const;

     
    PhysicsNode* getTopFixParent();                           
    float getDragMod(float underWater);                       
#if DEDICATED && !defined(_MSC_VER)
    float getDragModLive(float underWater);
#endif
    void updatePositionalDragSimple(float, float);
    void updateRotationalDragSimple(float, float);
    void updatePositionalDragAdvanced(float, float, float, float);
    void updateRotationalDragAdvanced(float, float, float, float);
    void updatePositionalPhysics(float dt);
    void updateRotationalPhysics(float dt);

protected:
     
     
      volatile int     m_refCount;                  
      Vec3    m_rotationalSpeed;
      Vec3    m_rotationalAcceleration;
      Vec3    m_localAngularSpeed;
      Vec3    m_angularIntegrationVelocity;
      Vec3    m_positionalFriction;
      Vec3    m_rotationalFriction;
      Vec3    m_dragOffset;
      Vec3    m_dragModifier;
      int     m_dwordF4;                   
      Vec3    m_centerOfMassOffset;
      Vec3    m_centerOfCollisionOffset;
      Vec3    m_inertiaModifier;           
      bool    m_fixToParent;               
      Vec3*   m_latencyPositions;          
      Quat*   m_latencyRotations;          
      int     m_latencyIndex;              
      Vec3    m_vec12C;                    
      Vec3    m_vec138;                    
      bool    m_byte144;                   
      Vec3    m_oldPosition;               
      Vec3    m_vec154;                    
      Vec3    m_vec160[5];                 
      int     m_dword19C;                  
      Vec3    m_vec1A0;                    
      Vec3    m_vec1AC[3];                 
      int     m_dword1D0;                  
      Mat4    m_prevTransformation;        
      bool    m_prevTransformationIsObjects;    
                                                      
      bool    m_isPlatformPhysics;         
      bool    m_inverseInertiaValid;       
      Vec3    m_inverseInertia;            
                                                      
      int     m_gravityCompensateOnContact;     
      bool    m_hasContact;                
      bool    m_isInAir;                   
};

}  
}  
}  

#endif  
