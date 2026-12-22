#line 1 "Physics/SoldierPhysicsNode.h"
 
 
 
 

#ifndef PHYSICS_SOLDIERPHYSICSNODE_H      
#define PHYSICS_SOLDIERPHYSICSNODE_H

#include "PointPhysicsNode.h"
#include "../Math/Quat.h"

namespace dice {
namespace hfe {
namespace world {

class SoldierPhysicsNode : public PointPhysicsNode
{
public:
     
    struct LatencyEntry
    {
          Vec3  position;
          Quat  rotation;                   
         
          unsigned char pose;
          unsigned char pad[3];             
    };

    SoldierPhysicsNode();
    virtual ~SoldierPhysicsNode();                    

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual IPhysicsNode* getParent() const;          
    virtual void  setAbsoluteTransformation(const Mat4&);     
    virtual void  setAbsolutePosition(const Vec3&);           
    virtual const Mat4& getPrevTransformation() const;        
    virtual void  setPrevTransformation(const Mat4&);
    virtual const Vec3& getPositionalSpeed() const;           
    virtual const Vec3& getRotationalSpeed() const;           
    virtual void  setRotationalSpeed(const Vec3&);            
    virtual void  addRotationalSpeed(const Vec3&);            
    virtual void  setPositionalFriction(const Vec3&);         
    virtual void  addFrictionAtAbsolutePosition(const Vec3&, const Vec3&);    
    virtual const Vec3& getTangentSpeed(const Vec3&);         
    virtual const Vec3& getPositionalFriction() const;
    virtual void  updatePhysics(float dt);                    
    virtual void  setHasSeparatePhysicsUpdate(bool);          
    virtual void  reset(bool full);
    virtual bool  getIsSleeping() const;                      
    virtual void  setIsSleeping();                            
    virtual void  setSleepiness(int);                         
    virtual int   getSleepiness() const;                      
    virtual void  setIsSleepier();                            
    virtual void  setIsAwake();                               
    virtual bool  getIsPoint() const;                         
    virtual void  initLatencyCompensation();                  
    virtual bool  hasLatencyCompensation();
    virtual void  updateLatencyState();
    virtual const Mat4& getLatencyCompensatedTransformation(float, int*);
    virtual IPhysicsNode* getRootNode();                      

     
    void setCollidingMeshTangentSpeed(const Vec3&);
    void getCollidingMeshTangentSpeed(Vec3& out);
    void printDebug() const;                                  
    float getDragMod(float underWater);                       
    void updatePositionalDragSimple(float, float);            
    void updatePositionalDragAdvanced(float, float, float, float);
    void updatePositionalPhysics(float dt);  
#if !DEDICATED
     
    void addPositionalAcceleration(const Vec3& value);
#endif

protected:
     
      volatile int     m_refCount;                  
      Vec3    m_rotationalSpeed;           
      Vec3    m_positionalFriction;        
      int     m_frictionCount;             
      Vec3    m_collidingMeshTangentSpeed; 
      int     m_tangentSpeedTtl;           
      Mat4    m_prevTransformation;        
      bool    m_prevTransformationIsObjects;    
      LatencyEntry* m_latency;             
      int     m_latencyIndex;              
};

}  
}  
}  

#endif  
