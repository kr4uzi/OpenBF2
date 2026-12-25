/* RECON: partial */ #line 1 "Game/Objects/Weapons/AmmoComponents/AmmoComp.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_AMMOCOMPONENTS_AMMOCOMP_H
#define GAME_OBJECTS_WEAPONS_AMMOCOMPONENTS_AMMOCOMP_H

#include <vector>

#include "../../WeaponComp.h"
#include "../../AmmoCompTemplate.h"
#include "../FireComponents/FireComp.h"    

namespace dice {
namespace hfe {
namespace world {

class GenericFireArm;
class IWeaponObject;

 
 
class IWeaponAmmoComp : public IWeaponComp
{
public:
     
    virtual ~IWeaponAmmoComp() {}

     
     
    virtual void reload(ReloadState state);                           
    virtual void postReload();                                        
    virtual void outOfAmmo(bool value);                               

    virtual void reload() = 0;                                        
    virtual void queueReload() = 0;                                   
    virtual bool shouldReload() const = 0;                            
    virtual bool needsReload() const = 0;                             
    virtual bool canBeRefilled();                                     
    virtual float refillPercent(float percent, bool testOnly) = 0;    
    virtual unsigned int refillAbsolute(unsigned int amount,
                                        bool testOnly) = 0;           
    virtual float getReloadTimeLeftInPercent() const = 0;             
    virtual float getTotalReloadTimeLeftInPercent() const = 0;        
    virtual bool getSignalReloadComplete() = 0;                       
    virtual bool getSignalReload() = 0;                               
    virtual bool getBulletInChamber() const = 0;                      
    virtual bool getIsReloading() const = 0;                          
    virtual float getReloadTime() const = 0;                          
    virtual ReloadState getReloadState() const = 0;                   
    virtual int getMagSize() const = 0;                               
    virtual int getMaxNrOfMags() const = 0;                           
    virtual bool getAutoReload() const = 0;                           
    virtual int getMagVectorSize() const = 0;                         
    virtual int getMag0Size() const = 0;                              
    virtual std::vector<int>* getAmmo() = 0;                          
};

 
 
 
class AmmoComp : public WeaponComp, public IWeaponAmmoComp
{
public:
    explicit AmmoComp(AmmoCompTemplate* objectTemplate);
    virtual ~AmmoComp();

    virtual unsigned int getInterfaceID() const;

    virtual void initComponent(WeaponInitEvent& event);
    virtual bool preUpdate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool isSelectable() const;
    virtual float getAcceptDelay(bool alternate) const;
    virtual void fireStop(bool alternate);
    virtual bool requestFire(bool continuing, bool alternate);
    virtual void postFire(WeaponFireEvent& event);
    virtual void fireComplete(unsigned int tick);
    virtual void postSwitchFireRate(FireRate rate);
    virtual bool requestReload(bool automatic);
    virtual void stoppedTracking();
    virtual void postChangeTarget(IObject* target);
    virtual void projectileWasReset(IObject* projectile);
    virtual void enable();
    virtual void disable();
    virtual void stop();
    virtual bool busy();
    virtual void exit();
    virtual void destroy();
    virtual void pickup();
    virtual void reset();

    virtual void reload();
    virtual void queueReload();
    virtual bool shouldReload() const;
    virtual float refillPercent(float percent, bool testOnly);
    virtual unsigned int refillAbsolute(unsigned int amount,
                                        bool testOnly);
    virtual float getReloadTimeLeftInPercent() const;
    virtual float getTotalReloadTimeLeftInPercent() const;
    virtual bool getSignalReloadComplete();
    virtual bool getSignalReload();
    virtual bool getBulletInChamber() const;
    virtual float getReloadTime() const;
    virtual int getMag0Size() const;
    virtual ReloadState getReloadState() const;
    virtual bool getIsReloading() const;
    virtual int getMagSize() const;
    virtual int getMaxNrOfMags() const;
    virtual bool getAutoReload() const;
    virtual int getMagVectorSize() const;
    virtual bool needsReload() const;
    virtual std::vector<int>* getAmmo();

     
     
     
     
     
     
    virtual void reloadMag();
    virtual bool canReload() const;

     
    void reloadComplete();
    void doReload(unsigned int startTick);
    unsigned int refillInternal(unsigned int amount, bool testOnly);
    bool shouldRefillBullets();
    bool needsRefill();
    int  getMaxRefillAmount();

protected:
     
     
      std::vector<int> m_magazines;

     
     
      bool m_byte20;

     
     
      unsigned int m_acceptFireAtTick;
     
      unsigned int m_changeMagAtTick;
     
      unsigned int m_reloadDoneAtTick;
     
     
      unsigned int m_lastFireTick;
     
      unsigned int m_autoReloadStartTick;
     
     
      unsigned int m_lastRefillTick;
      float m_refillCarry;
     
     
      int m_reloadStepsLeft;
      int m_reloadStepsTotal;
      ReloadState m_reloadState;

     
     
      bool m_magSwapped;
     
      bool m_outOfAmmoNotified;
      bool m_signalReloadComplete;    
      bool m_signalReload;            
     
      bool m_autoReloadPending;

     
     

     
     
      IWeaponObject* m_linkedWeapon;
      AmmoCompTemplate* m_template;

     
     
    GenericFireArm* firearm() const
    /* RECON: unverified */ {
        return reinterpret_cast<GenericFireArm*>(m_initObject);
    }
};

}  
}  
}  

#endif  
