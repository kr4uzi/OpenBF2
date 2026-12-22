#line 1 "AI/AIInterface/BFKnowledge/AIObjectSecondaryReal.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTSECONDARYREAL_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTSECONDARYREAL_H

#include "AIObjectReal.h"

namespace dice {
namespace hfe {
namespace ai {

class AIObjectSecondaryReal : public AIObjectReal
{
public:
    AIObjectSecondaryReal(AITemplate* aiTemplate, int side, world::IObject* object);
    AIObjectSecondaryReal(AITemplate* aiTemplate, int side, world::IObject* object,
                          IAIObject* primary);
    virtual ~AIObjectSecondaryReal();

    virtual void addRef();                                       
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void init();                                         
    virtual void addInformationToGrid(int side);                 
    virtual void removeFromGrid();                               
    virtual void reInsertInGrid();                               
    virtual bool isPrimary() const;                              
    virtual IAIObject* getPrimaryObject();                       
    virtual void setPrimaryObject(IAIObject* primary);           
    virtual void setSide(int side);                              
    virtual void createInfoPlugins(unsigned int handle, bool real, int side);    

protected:
      volatile int m_refCount;
      IAIObject* m_primaryObject;
};

}  
}  
}  

#endif  
