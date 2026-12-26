#line 1 "Physics/StaticResponsePhysics.h"
 
 
 

#ifndef PHYSICS_STATICRESPONSEPHYSICS_H      
#define PHYSICS_STATICRESPONSEPHYSICS_H

#include "IResponsePhysics.h"

namespace dice {
namespace hfe {
namespace world {

class StaticResponsePhysics : public IResponsePhysics
{
public:
    StaticResponsePhysics();
    virtual ~StaticResponsePhysics();

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    

    virtual void  setEnabled(bool);                   
    virtual bool  getEnabled() const;
    virtual void  reset();                            
    virtual unsigned int getClassID() const;          
    virtual void  checkObjectVsObject(IObject*, IObject*, float, bool);    
    virtual void  checkVsTerrain(float);              
    virtual void  impulseOn(const Vec3&, const Vec3&, const Vec3&, float, int, int);    
    virtual void  solveImpulse(IPhysicsNode*);        
    virtual void  addFriction(IPhysicsNode*);         
    virtual void  setObject(IObject*);                
    virtual IObject* getObject() const;
    virtual void  setCollisionChecked(unsigned int);  
    virtual unsigned int getCollisionChecked() const; 
    virtual void  addToCollisionGroup(unsigned int);        
    virtual void  removeFromCollisionGroup(unsigned int);   
    virtual unsigned int getCollisionGroups() const;
    virtual void  setCollisionGroups(unsigned int);
    virtual void  setDirtyNextToCheck();              
    virtual IResponsePhysics* getNextToCheck();       
    virtual IResponsePhysics* getSimpleNextToCheck(); 
    virtual void  setNextToCheck(IResponsePhysics*);  
    virtual void  resetNextToCheck();                 
    virtual bool  shouldCheckCollision();             
    virtual bool  hasCollisionLod(int) const;         
    virtual void* getCollisionMesh() const;           
    virtual bool  getIsIntersectingTerrain(Vec3&) const;    
    virtual unsigned char getPermanentGrip() const;   
    virtual void  setPermanentGrip(unsigned char);    
    virtual void  setSurfacePositionalSpeed(const Vec3&);   
    virtual const Vec3& getSurfacePositionalSpeed() const;  
    virtual const Vec3& getPositionalAdjusts() const;       
    virtual IResponsePhysics* getRootResponse() const;      
    virtual bool  poseChangeTest(IObject*, IObject*, float);         
    virtual bool  testIfValidTransformation(const Mat4&, bool);      
    virtual void  updateEffect(float);                
     

     
    void addToTmpResponseList(const IObject* object);

protected:
     
     
      volatile int     m_refCount;                   
      bool    m_enabled;                    
      IObject* m_object;                    
      unsigned int m_collisionGroups;       
      bool    m_nextToCheckIsReset;         
                                                      
      IResponsePhysics* m_simpleNextToCheck;    
};

}  
}  
}  

#endif  
