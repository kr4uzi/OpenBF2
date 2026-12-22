/* RECON: partial */ #line 1 "Game/Objects/CompTemplateBases.h"
 
 
 

#ifndef GAME_OBJECTS_COMPTEMPLATEBASES_H      
#define GAME_OBJECTS_COMPTEMPLATEBASES_H

#include <iosfwd>
#include <string>

#include "AmmoCompTemplate.h"
#include "Weapons/DeviationComponents/DeviationCompTemplate.h"
#include "FireCompTemplate.h"
#include "ZoomCompTemplate.h"
#include "Weapons/AnimationComponents/AnimationComp.h"

#include "CompTemplateInterfaces.h"
#include "IObjectTemplateComponent.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../IO/Input/Input.h"

namespace dice {
namespace hfe {
namespace io { class IStream; }
namespace world {

class IObject;
class Object;
class ObjectTemplate;
class IObjectTemplate;
class IObjectComponent;

 
 
#define BF2_COMP_TEMPLATE_CONTRACT                                          \
    virtual unsigned int getClassID() const;                                \
    virtual unsigned int getInterfaceID();                                  \
    virtual void  objectCreated(IObject*);                                  \
    virtual void  objectDestroyed(IObject*);                                \
    virtual void  setTemplate(IObjectTemplate*);                            \
    virtual void* queryImplementation(unsigned int)

 
class RecoilCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{ public:
          RecoilCompTemplate();
          BF2_COMP_TEMPLATE_CONTRACT;
          virtual IObjectComponent* createComponent() = 0;
          virtual ~RecoilCompTemplate();                   
          virtual bool makeScript(io::IStream*);           
};

 

#ifndef ENUMDEF_TargetSystem
#define ENUMDEF_TargetSystem
enum TargetSystem {
    TSNone        = 0,
    TSHeatSeeking = 1,
    TSLaserGuided = 2,
    TSWireGuided  = 3,
    TSTVGuided    = 4,
    TSParabellic  = 5
};
#endif


std::ostream& operator<<(std::ostream&, TargetSystem);
std::istream& operator>>(std::istream&, TargetSystem&);

class TargetCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{ public:
    TargetCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent() = 0;
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual bool  makeScript(io::IStream*);
     

    void setTargetInput(io::PlayerInputMap value) /* RECON: unverified */ { m_targetInput = value; }
    io::PlayerInputMap getTargetInput() const /* RECON: unverified */ { return m_targetInput; }

    void setOnLockChangeToWeapon(bool enabled, std::string weaponName);
    bool getOnLockChangeToWeapon() const /* RECON: unverified */ { return m_onLockChangeToWeapon; }
    const std::string& getOnLockChangeToWeaponName() const /* RECON: unverified */ { return m_onLockChangeToWeaponName; }
    void setSendVehicleLockWarning(bool value) /* RECON: unverified */ { m_sendVehicleLockWarning = value; }
    bool getSendVehicleLockWarning() const /* RECON: unverified */ { return m_sendVehicleLockWarning; }
    void setConnectionEffect(const std::string& value) /* RECON: unverified */ { m_connectionEffect = value; }
    const std::string& getConnectionEffect() const /* RECON: unverified */ { return m_connectionEffect; }
    void setConnectionEffectOnlyWhenZoomed(bool value) /* RECON: unverified */ { m_connectionEffectOnlyWhenZoomed = value; }
    bool getConnectionEffectOnlyWhenZoomed() const /* RECON: unverified */ { return m_connectionEffectOnlyWhenZoomed; }
    void setMaxDistance(float value) /* RECON: unverified */ { m_maxDistance = value; }
    float getMaxDistance() const /* RECON: unverified */ { return m_maxDistance; }
    void setSetTargetAtMaxDistance(bool value) /* RECON: unverified */ { m_setTargetAtMaxDistance = value; }
    bool getSetTargetAtMaxDistance() const /* RECON: unverified */ { return m_setTargetAtMaxDistance; }
    void setUseCameraDirectionToTarget(bool value) /* RECON: unverified */ { m_useCameraDirectionToTarget = value; }
    bool getUseCameraDirectionToTarget() const /* RECON: unverified */ { return m_useCameraDirectionToTarget; }
    void setTargetSystem(TargetSystem value) /* RECON: unverified */ { m_targetSystem = value; }
    TargetSystem getTargetSystem() const /* RECON: unverified */ { return m_targetSystem; }

protected:
      volatile int m_refCount;
      io::PlayerInputMap m_targetInput;
      std::string m_unresolvedString;
     
     
     
     
      unsigned char m_unresolved14[12];
      std::string m_onLockChangeToWeaponName;
      bool m_onLockChangeToWeapon;
      bool m_sendVehicleLockWarning;
                  
      std::string m_connectionEffect;
      bool m_connectionEffectOnlyWhenZoomed;
                  
      float m_maxDistance;
      bool m_setTargetAtMaxDistance;
      bool m_useCameraDirectionToTarget;
                  
      TargetSystem m_targetSystem;
};


}  
}  
}  

#endif  
