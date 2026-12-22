#line 1 "Game/Objects/AbilityGLCompTemplate.h"
 

#ifndef GAME_OBJECTS_ABILITYGLCOMPTEMPLATE_H      
#define GAME_OBJECTS_ABILITYGLCOMPTEMPLATE_H

#include <string>

#include "CompTemplateInterfaces.h"
#include "GameLogicComp/IAbilityGLComp.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class AbilityGLComp;
class IObjectComponent;

 
class AbilityGLCompTemplate : public IAbilityGLCompTemplate, public io::IConsoleSaveable
{
public:
    AbilityGLCompTemplate();                      

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual void  setHasHealingAbility(bool);       virtual bool  getHasHealingAbility();
    virtual void  setHasRepairingAbility(bool);     virtual bool  getHasRepairingAbility();
    virtual void  setHasAmmoAbility(bool);          virtual bool  getHasAmmoAbility();
    virtual void  setRadarRadius(int);              virtual int   getRadarRadius();
    virtual ~AbilityGLCompTemplate();
    virtual bool  makeScript(io::IStream*);

     
    friend class AbilityGLComp;

protected:
      volatile int   m_refCount;

      bool  m_needsBuild;                   
                                                   
      bool  _byteD;                         
      bool  _byteE;
      bool  _byteF;

      AbilityGLInfo m_info;
      std::string _string18;                
      std::string _string1C;                
};

}  
}  
}  

#endif  
