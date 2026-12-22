#line 1 "Physics/IResponsePhysics.h"
 
 
 

#ifndef PHYSICS_IRESPONSEPHYSICS_H      
#define PHYSICS_IRESPONSEPHYSICS_H

#include "../Core/IBase.h"
#include "../Math/Vec3.h"
#include "../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPhysicsNode;
struct ResponsePhysicsList;             

class IResponsePhysics : public IBase
{
public:
    IResponsePhysics();                               
    virtual ~IResponsePhysics();                      
                                                      

    virtual void  setEnabled(bool) = 0;                                         
    virtual bool  getEnabled() const = 0;                                       
    virtual void  reset() = 0;                                                  
    virtual unsigned int getClassID() const = 0;                                
                                                                                
    virtual void  checkObjectVsObject(IObject*, IObject*, float, bool) = 0;     
    virtual void  checkVsTerrain(float) = 0;                                    
    virtual void  impulseOn(const Vec3&, const Vec3&, const Vec3&, float, int, int) = 0;  
    virtual void  solveImpulse(IPhysicsNode*) = 0;                              
    virtual void  addFriction(IPhysicsNode*) = 0;                               
    virtual void  setObject(IObject*) = 0;                                      
    virtual IObject* getObject() const = 0;                                     
    virtual void  setCollisionChecked(unsigned int) = 0;                        
    virtual unsigned int getCollisionChecked() const = 0;                       
    virtual void  addToCollisionGroup(unsigned int) = 0;                        
    virtual void  removeFromCollisionGroup(unsigned int) = 0;                   
    virtual unsigned int getCollisionGroups() const = 0;                        
    virtual void  setCollisionGroups(unsigned int) = 0;                         
    virtual void  setDirtyNextToCheck() = 0;                                    
    virtual IResponsePhysics* getNextToCheck() = 0;                             
    virtual IResponsePhysics* getSimpleNextToCheck() = 0;                       
    virtual void  setNextToCheck(IResponsePhysics*) = 0;                        
    virtual void  resetNextToCheck() = 0;                                       
    virtual bool  shouldCheckCollision() = 0;                                   
    virtual bool  hasCollisionLod(int) const = 0;                               
    virtual void* getCollisionMesh() const = 0;                                 
                                                                                
                                                                                
                                                                                
    virtual bool  getIsIntersectingTerrain(Vec3&) const = 0;                    
    virtual unsigned char getPermanentGrip() const = 0;                         
    virtual void  setPermanentGrip(unsigned char) = 0;                          
    virtual void  setSurfacePositionalSpeed(const Vec3&) = 0;                   
    virtual const Vec3& getSurfacePositionalSpeed() const = 0;                  
    virtual const Vec3& getPositionalAdjusts() const = 0;                       
    virtual IResponsePhysics* getRootResponse() const = 0;                      
    virtual bool  poseChangeTest(IObject*, IObject*, float) = 0;                
    virtual bool  testIfValidTransformation(const Mat4&, bool) = 0;             
    virtual void  updateEffect(float) = 0;                                      

     
     
    virtual unsigned char isInList() const;

     
     
    bool pushBackOnList(ResponsePhysicsList& list, unsigned char tag);

     
     
    bool removeFromList(ResponsePhysicsList& list);

protected:
    friend class ResponsePhysicsManager;              
      IResponsePhysics* m_listPrev;
      IResponsePhysics* m_listNext;
      unsigned char     m_listTag;
};

}  
}  
}  

#endif  
