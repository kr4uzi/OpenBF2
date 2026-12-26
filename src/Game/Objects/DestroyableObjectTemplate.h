#line 1 "Game/Objects/DestroyableObjectTemplate.h"
 
 

#ifndef GAME_OBJECTS_DESTROYABLEOBJECTTEMPLATE_H      
#define GAME_OBJECTS_DESTROYABLEOBJECTTEMPLATE_H

#include "Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class DestroyableObjectTemplate : public BundleTemplate
{
public:
    DestroyableObjectTemplate();                  

    virtual void  addRef();                       
    virtual int   getRef();
    virtual int   release();                      
    virtual void* queryInterface(unsigned int) const;    
    virtual unsigned int getClassID() const;      
    virtual ~DestroyableObjectTemplate();         
    virtual void* queryImplementation(unsigned int);     
    virtual IObject* createObject() const;        
    virtual bool  makeScript(io::IStream*);

    friend struct GameTemplateConsoleAccess;      

protected:
      volatile int   m_refCount;                 

     
public:
      float respawnDelay;               
      int   nrOfRespawns;               

     
      bool  usedByAi;
      bool  initiallyWalkable;
      char  _pad18A[2];

     
      float minCorner[3];               
      float maxCorner[3];               

     
     
     
};

}  
}  
}  

#endif  
