#line 1 "Game/Objects/Weapons/AmmoComponents/DefaultAmmoComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_AMMOCOMPONENTS_DEFAULTAMMOCOMP_H
#define GAME_OBJECTS_WEAPONS_AMMOCOMPONENTS_DEFAULTAMMOCOMP_H

#include "AmmoComp.h"

namespace dice {
namespace hfe {
namespace world {

class DefaultAmmoCompTemplate;

class DefaultAmmoComp : public AmmoComp
{
public:
    explicit DefaultAmmoComp(DefaultAmmoCompTemplate* objectTemplate);
    virtual ~DefaultAmmoComp();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

private:
      volatile int m_refCount;
      DefaultAmmoCompTemplate* m_defaultTemplate;
};

}  
}  
}  

#endif  
