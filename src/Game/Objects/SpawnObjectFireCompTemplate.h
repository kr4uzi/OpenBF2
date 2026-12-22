#line 1 "Game/Objects/SpawnObjectFireCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_SPAWNOBJECTFIRECOMPTEMPLATE_H      
#define GAME_OBJECTS_SPAWNOBJECTFIRECOMPTEMPLATE_H

#include "SingleFireCompTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class SpawnObjectFireCompTemplate : public SingleFireCompTemplate
{
public:
    SpawnObjectFireCompTemplate();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int);
    virtual ~SpawnObjectFireCompTemplate();
    virtual bool  makeScript(io::IStream*);

protected:
     
      volatile int m_refCount;
};

}  
}  
}  

#endif  
