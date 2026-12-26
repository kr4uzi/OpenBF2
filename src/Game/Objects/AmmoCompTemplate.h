/* RECON: partial */ #line 1 "Game/Objects/AmmoCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_AMMOCOMPTEMPLATE_H      
#define GAME_OBJECTS_AMMOCOMPTEMPLATE_H

#include <string>

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

 
 
class AmmoCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{
    friend class AmmoComp;
public:
    AmmoCompTemplate();

    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();       
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual bool  makeScript(io::IStream*);            

     
    int   getAmmoType() const                  /* RECON: unverified */ { return m_ammoType; }
    void  setAmmoType(int value)               /* RECON: unverified */ { m_ammoType = value; }
    float getReloadTime() const                /* RECON: unverified */ { return m_reloadTime; }
    int   getReloadTimeTimes30() const         /* RECON: unverified */ { return m_reloadTimeTimes30; }
    float getFirstShotExtraTime() const        /* RECON: unverified */ { return m_firstShotExtraTime; }
    int   getExtraReloadTimeFirstTimes30() const /* RECON: unverified */ { return m_extraReloadTimeFirstTimes30; }
    float getLastShotExtraTime() const         /* RECON: unverified */ { return m_lastShotExtraTime; }
    int   getExtraReloadTimeLastTimes30() const  /* RECON: unverified */ { return m_lastShotExtraTimeTimes30; }
    float getChangeMagAt() const               /* RECON: unverified */ { return m_changeMagAt; }
    bool  getAutoReload() const                /* RECON: unverified */ { return m_autoReload; }
    void  setAutoReload(bool value)            /* RECON: unverified */ { m_autoReload = value; }
    bool  getInstantReloadOnEnable() const     /* RECON: unverified */ { return m_instantReloadOnEnable; }
    void  setInstantReloadOnEnable(bool value) /* RECON: unverified */ { m_instantReloadOnEnable = value; }
    float getMinimumTimeUntilReload() const    /* RECON: unverified */ { return m_minimumTimeUntilReload; }
    int   getMinimumTimeToReloadTimes30() const /* RECON: unverified */ { return m_minimumTimeToReloadTimes30; }
    int   getNrOfMags() const                  /* RECON: unverified */ { return m_nrOfMags; }
    void  setNrOfMags(int value)               /* RECON: unverified */ { m_nrOfMags = value; }
    int   getMagSize() const                   /* RECON: unverified */ { return m_magSize; }
    void  setMagSize(int value)                /* RECON: unverified */ { m_magSize = value; }
    int   getReloadAmount() const              /* RECON: unverified */ { return m_reloadAmount; }
    void  setReloadAmount(int value)           /* RECON: unverified */ { m_reloadAmount = value; }
    bool  getToggleWhenNoAmmo() const          /* RECON: unverified */ { return m_toggleWhenNoAmmo; }
    void  setToggleWhenNoAmmo(bool value)      /* RECON: unverified */ { m_toggleWhenNoAmmo = value; }
    bool  getReloadWithoutPlayer() const       /* RECON: unverified */ { return m_reloadWithoutPlayer; }
    void  setReloadWithoutPlayer(bool value)   /* RECON: unverified */ { m_reloadWithoutPlayer = value; }
    const std::string& getMagLinkWeapon() const /* RECON: unverified */ { return m_magLinkWeapon; }
    void  setMagLinkWeapon(const std::string& value) /* RECON: unverified */ { m_magLinkWeapon = value; }

     
    void setChangeMagAt(float value);
    void setReloadTime(float seconds);
    void setExtraReloadTimeFirst(float seconds);
    void setExtraReloadTimeLast(float seconds);
    void setMinimumTimeToReload(float seconds);

protected:
      int   m_ammoType;
      float m_reloadTime;
      int   m_reloadTimeTimes30;                
      float m_firstShotExtraTime;
      int   m_extraReloadTimeFirstTimes30;      
      float m_lastShotExtraTime;
      int   m_lastShotExtraTimeTimes30;         
      float m_changeMagAt;

      bool  m_autoReload;
      bool  m_instantReloadOnEnable;
      bool  _byte2A;                            
      bool  _byte2B;                            

      float m_minimumTimeUntilReload;
      int   m_minimumTimeToReloadTimes30;       

      int   m_nrOfMags;
      int   m_magSize;
      int   m_reloadAmount;

      bool  m_toggleWhenNoAmmo;
      bool  m_reloadWithoutPlayer;
      bool  _byte42;                            
      bool  _byte43;                            

      std::string m_magLinkWeapon;
};

}  
}  
}  

#endif  
