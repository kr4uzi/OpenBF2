/* RECON: partial */ #line 1 "Game/Objects/SingleFireCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_SINGLEFIRECOMPTEMPLATE_H      
#define GAME_OBJECTS_SINGLEFIRECOMPTEMPLATE_H

#include <vector>

#include "FireCompTemplate.h"
#include "Weapons/FireComponents/FireComp.h"      

namespace dice {
namespace hfe {
namespace world {

class SingleFireCompTemplate : public FireCompTemplate
{
public:
    SingleFireCompTemplate();

     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual ~SingleFireCompTemplate();
    virtual bool  makeScript(io::IStream* stream);

     
     
    void addWeaponTimeEvent(WeaponTrigger trigger, WeaponAction action, float value);
    float getWeaponTimeEventValue(WeaponAction action, WeaponTrigger trigger);

    void setDropWeaponAfterFiringDelay(float value);
    void setHideWeaponAfterFiringDelay(float value);
    void setShowWeaponAfterReloadDelay(float value);
    void setHideWeaponAfterReloadDelay(float value);
    void setDropWeaponAfterReloadDelay(float value);

    float getDropWeaponAfterFiringDelay();
    float getHideWeaponAfterFiringDelay();
    float getShowWeaponAfterReloadDelay();
    float getHideWeaponAfterReloadDelay();
    float getDropWeaponAfterReloadDelay();

     
    void setBusyUntilButtonRelease(bool value) /* RECON: unverified */ { m_busyUntilButtonRelease = value; }
    bool getBusyUntilButtonRelease() const /* RECON: unverified */ { return m_busyUntilButtonRelease; }
    void setOnlyFireWhenProne(bool value) /* RECON: unverified */ { m_onlyFireWhenProne = value; }
    bool getOnlyFireWhenProne() const /* RECON: unverified */ { return m_onlyFireWhenProne; }
    void setHideLod(int value) /* RECON: unverified */ { m_hideLod = value; }
    int getHideLod() const /* RECON: unverified */ { return m_hideLod; }
    void setDropLod(int value) /* RECON: unverified */ { m_dropLod = value; }
    int getDropLod() const /* RECON: unverified */ { return m_dropLod; }

    const std::vector<WEventStruct>& getWeaponTimeEvents() const /* RECON: unverified */ { return m_weaponTimeEvents; }

protected:
     
     
     
      volatile int                       m_refCount;
      std::vector<WEventStruct> m_weaponTimeEvents;
      bool                      m_busyUntilButtonRelease;
      bool                      m_onlyFireWhenProne;
                               
      int                       m_hideLod;
      int                       m_dropLod;
};

}  
}  
}  

#endif  
