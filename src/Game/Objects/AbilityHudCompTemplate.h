#line 1 "Game/Objects/AbilityHudCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_ABILITYHUDCOMPTEMPLATE_H      
#define GAME_OBJECTS_ABILITYHUDCOMPTEMPLATE_H

#include <string>

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;
class AbilityHudComp;

 
 
class AbilityHudCompTemplate : public IAbilityHudCompTemplate, public io::IConsoleSaveable
{
public:
    AbilityHudCompTemplate();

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
    virtual void setHealingSound(std::string);      virtual std::string getHealingSound();
    virtual void setRepairingSound(std::string);    virtual std::string getRepairingSound();
    virtual void setAmmoSound(std::string);         virtual std::string getAmmoSound();
    virtual ~AbilityHudCompTemplate();
    virtual bool makeScript(io::IStream*);                            

protected:
    friend class AbilityHudComp;

      volatile int   m_refCount;

      bool  m_needsBuild;                    
      char  _padD[3];                        

      std::string m_healingSound;
      std::string m_repairingSound;
      std::string m_ammoSound;

     
     
     
      std::string m_unknownString1C;         
      std::string m_unknownString20;         
};

}  
}  
}  

#endif  
