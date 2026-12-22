#line 1 "Physics/PointResponsePhysics.h"
 
 

#ifndef PHYSICS_POINTRESPONSEPHYSICS_H      
#define PHYSICS_POINTRESPONSEPHYSICS_H

#include "StaticResponsePhysics.h"

namespace dice {
namespace hfe {
namespace world {

class CollisionFaceInfo;                              

class PointResponsePhysics : public StaticResponsePhysics
{
public:
    PointResponsePhysics();
    virtual ~PointResponsePhysics();

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    

    virtual unsigned int getClassID() const;          
    virtual void  checkObjectVsObject(IObject*, IObject*, float, bool);
    virtual void  checkVsTerrain(float);
    virtual void  solveImpulse(IPhysicsNode*);
    virtual void  setCollisionChecked(unsigned int);  
    virtual unsigned int getCollisionChecked() const;

     
    void doResponse(IObject*, IObject*, const Vec3&, float, const Vec3&, int, CollisionFaceInfo*,
                    const Vec3&, IPhysicsNode*);

protected:
     
     
     
      int     m_refCount;                   
      unsigned int m_collisionChecked;      
      float   m_contactDepthSq;             
      IObject* m_contactObject;             
      Vec3    m_contactPoint;               
      Vec3    m_contactPosition;            
      Vec3    m_contactSurfaceSpeed;        
      Vec3    m_contactSpeed;               
      float   m_contactScale;               
      float   m_contactFraction;            
      Vec3    m_contactNormal;              
      int     m_contactOwnMaterial;         
      int     m_contactMaterial;            
      bool    m_hasFaceInfo;                
      int     m_faceInfo;                   
      float   m_underWaterDepth;            
};

}  
}  
}  

#endif  
