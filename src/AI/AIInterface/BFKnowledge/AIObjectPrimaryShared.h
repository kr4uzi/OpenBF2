#line 1 "AI/AIInterface/BFKnowledge/AIObjectPrimaryShared.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTPRIMARYSHARED_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTPRIMARYSHARED_H

#include <vector>

#include "AIObjectShared.h"

namespace dice {
namespace hfe {
namespace ai {

class AIObjectPrimaryShared : public AIObjectShared
{
public:
    AIObjectPrimaryShared(AITemplate* aiTemplate, int side, world::IObject* object);
    virtual ~AIObjectPrimaryShared();

    virtual void addRef();                                       
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void init();                                         
    virtual void addInformationToGrid(int side);                 
    virtual void removeFromGrid();                               
    virtual void reInsertInGrid();                               
    virtual bool isPrimary() const;                              
    virtual void positionChanged();                              
    virtual bool hasSecondaryPosition() const;                   
    virtual void registrateSecondaryPosition(IAIObject* secondary);    
    virtual void unregisterSecondaryPosition(IAIObject* secondary);    
    virtual IAIObject* getSecondaryObject(int& iterator);        
    virtual const IAIObject* getSecondaryObject(int& iterator) const;    
    virtual IAIObject* getFirstSecondaryObject(int& iterator);   
    virtual const IAIObject* getFirstSecondaryObject(int& iterator) const;    
    virtual int getFirstSecondaryObjectIterator() const;         
    virtual void setSide(int side);                              

protected:
    void traverseObject(world::IObject* object);

      volatile int m_refCount;
      std::vector<IAIObject*> m_secondaryObjects;
      bool m_isDestroying;
      Vec3 m_lastGridPosition;
};

}  
}  
}  

#endif  
