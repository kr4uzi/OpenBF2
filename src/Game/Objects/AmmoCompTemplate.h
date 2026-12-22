#line 1 "Game/Objects/AmmoCompTemplate.h"
 
 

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

     
    int   getAmmoType() const                  { return m_ammoType; }
    void  setAmmoType(int value)               { m_ammoType = value; }
    float getReloadTime() const                { return m_reloadTime; }
    int   getReloadTimeTimes30() const         { return m_reloadTimeTimes30; }
    float getFirstShotExtraTime() const        { return m_firstShotExtraTime; }
    int   getExtraReloadTimeFirstTimes30() const { return m_extraReloadTimeFirstTimes30; }
    float getLastShotExtraTime() const         { return m_lastShotExtraTime; }
    int   getExtraReloadTimeLastTimes30() const  { return m_lastShotExtraTimeTimes30; }
    float getChangeMagAt() const               { return m_changeMagAt; }
    bool  getAutoReload() const                { return m_autoReload; }
    void  setAutoReload(bool value)            { m_autoReload = value; }
    bool  getInstantReloadOnEnable() const     { return m_instantReloadOnEnable; }
    void  setInstantReloadOnEnable(bool value) { m_instantReloadOnEnable = value; }
    float getMinimumTimeUntilReload() const    { return m_minimumTimeUntilReload; }
    int   getMinimumTimeToReloadTimes30() const { return m_minimumTimeToReloadTimes30; }
    int   getNrOfMags() const                  { return m_nrOfMags; }
    void  setNrOfMags(int value)               { m_nrOfMags = value; }
    int   getMagSize() const                   { return m_magSize; }
    void  setMagSize(int value)                { m_magSize = value; }
    int   getReloadAmount() const              { return m_reloadAmount; }
    void  setReloadAmount(int value)           { m_reloadAmount = value; }
    bool  getToggleWhenNoAmmo() const          { return m_toggleWhenNoAmmo; }
    void  setToggleWhenNoAmmo(bool value)      { m_toggleWhenNoAmmo = value; }
    bool  getReloadWithoutPlayer() const       { return m_reloadWithoutPlayer; }
    void  setReloadWithoutPlayer(bool value)   { m_reloadWithoutPlayer = value; }
    const std::string& getMagLinkWeapon() const { return m_magLinkWeapon; }
    void  setMagLinkWeapon(const std::string& value) { m_magLinkWeapon = value; }

     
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
