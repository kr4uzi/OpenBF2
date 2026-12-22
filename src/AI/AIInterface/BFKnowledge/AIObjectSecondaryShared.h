#line 1 "AI/AIInterface/BFKnowledge/AIObjectSecondaryShared.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTSECONDARYSHARED_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTSECONDARYSHARED_H

#include "AIObjectShared.h"

namespace dice {
namespace hfe {
namespace ai {

class AIObjectSecondaryShared : public AIObjectShared
{
public:
    AIObjectSecondaryShared(AITemplate* aiTemplate, int side, world::IObject* object);
    AIObjectSecondaryShared(AITemplate* aiTemplate, int side, world::IObject* object,
                            IAIObject* primary);
    virtual ~AIObjectSecondaryShared();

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
