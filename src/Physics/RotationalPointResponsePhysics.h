#line 1 "Physics/RotationalPointResponsePhysics.h"
 
 

#ifndef PHYSICS_ROTATIONALPOINTRESPONSEPHYSICS_H      
#define PHYSICS_ROTATIONALPOINTRESPONSEPHYSICS_H

#include "PointResponsePhysics.h"

namespace dice {
namespace hfe {
namespace world {

class RotationalPointResponsePhysics : public PointResponsePhysics
{
public:
    RotationalPointResponsePhysics();
    virtual ~RotationalPointResponsePhysics();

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

protected:
      int     m_refCount;                   
};

}  
}  
}  

#endif  
