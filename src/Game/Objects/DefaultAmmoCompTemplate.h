#line 1 "Game/Objects/DefaultAmmoCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_DEFAULTAMMOCOMPTEMPLATE_H      
#define GAME_OBJECTS_DEFAULTAMMOCOMPTEMPLATE_H

#include "AmmoCompTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

class DefaultAmmoCompTemplate : public AmmoCompTemplate
{
public:
    DefaultAmmoCompTemplate();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool  makeScript(io::IStream* stream);

private:
      volatile int m_refCount;
};

}  
}  
}  

#endif  
