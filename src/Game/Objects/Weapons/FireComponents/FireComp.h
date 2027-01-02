/* RECON: partial */ #line 1 "Game/Objects/Weapons/FireComponents/FireComp.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_FIRECOMP_H
#define GAME_OBJECTS_WEAPONS_FIRECOMPONENTS_FIRECOMP_H

#include <cstddef>
#include <list>
#include <vector>

#include "../../WeaponComp.h"
#include "../../FireCompTemplate.h"
#include "../../IWeaponObject.h"
#include "../../../../Core/Random.h"
#include "../../../../Core/WeakPtr.h"
#include "../../../../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world {

class GenericFireArm;
class GenericFireArmTemplate;
class IObject;
class IObjectTemplate;
class IPlayerControlObject;
class IProjectileObject;

 
 

#ifndef ENUMFWD_FireState
#define ENUMFWD_FireState
enum FireState {};
#endif


#ifndef ENUMFWD_ReloadState
#define ENUMFWD_ReloadState
enum ReloadState {};
#endif


 
 

#ifndef ENUMDEF_WeaponTrigger
#define ENUMDEF_WeaponTrigger
enum WeaponTrigger {
    WTPostFire = 0,
    WTFireComplete = 1,
    WTReload = 2
};
#endif



#ifndef ENUMDEF_WeaponAction
#define ENUMDEF_WeaponAction
enum WeaponAction {
    WAShow = 0,
    WAHide = 1,
    WADrop = 2
};
#endif


struct WeaponInitEvent
{
    const GenericFireArmTemplate* firearmTemplate;
    int roundsPerMinute;
};

 
 
 
struct WeaponFireEvent
{
      int fireCount;
      IObject* projectile;
      int projectileIndex;
      int sequenceNumber;
      bool dummyProjectile;
      unsigned char padding11[3];
      int maxProjectilesToFire;
      FireRate fireRate;
      bool requestedStateAboveTwo;
      bool componentState;
      unsigned char padding1E[2];
      Vec3 start;
      Vec3 end;
      float fireStrength;
};

#if defined(_M_IX86) || defined(__i386__)





#endif

struct WEventStruct
{
    WeaponAction action;
    WeaponTrigger trigger;
    float seconds;
    int ticks;
};

 
 
class IWeaponComp : public IBase
{
public:
    virtual void initComponent(WeaponInitEvent&) = 0;                   
    virtual bool preUpdate() = 0;                                      
    virtual void updateComponent(float, unsigned int) = 0;             
    virtual bool isSelectable() const = 0;                             

    virtual void* getAbilityObjectList() { return 0; }                 
    virtual bool getAbilityWorking() { return false; }                 
    virtual float getAbility() const { return 0.0f; }                   
    virtual float getAcceptDelay(bool) const { return 0.0f; }          

    virtual void fireStop(bool) = 0;                                   
    virtual bool requestFire(bool, bool) = 0;                          
    virtual void postFire(WeaponFireEvent&) = 0;                       
    virtual void fireComplete(unsigned int) = 0;                       
    virtual void postSwitchFireRate(FireRate) = 0;                     
    virtual bool requestReload(bool) = 0;                              
    virtual void reload(ReloadState) = 0;                              
    virtual void postReload() = 0;                                    
    virtual void outOfAmmo(bool) = 0;                                 
    virtual void stoppedTracking() = 0;                               
    virtual void postChangeTarget(IObject*) = 0;                       
    virtual void projectileWasReset(IObject*) = 0;                     
    virtual void enable() = 0;                                        
    virtual void disable() = 0;                                       
    virtual void stop() = 0;                                          
    virtual bool busy() = 0;                                          
    virtual void exit() = 0;                                          
    virtual void destroy() = 0;                                       
    virtual void pickup() = 0;                                        
    virtual void reset() = 0;                                         
    virtual bool preEnable() { return true; }                          
};

 
 
 
 
class IWeaponSoundComp : public IWeaponComp
{
public:
    virtual ~IWeaponSoundComp();                                       
    virtual void toggleCamera() = 0;                                   
    virtual void setAlternateParent(GenericFireArm*) = 0;              
    virtual bool getNoisy() const = 0;                                 
    virtual int getMaxSoundsPerBurst() const = 0;                      
};

class IWeaponTargetComp : public IWeaponComp
{
public:
     
    virtual void stoppedTracking();
    virtual void postChangeTarget(IObject*);

    virtual ~IWeaponTargetComp();                                      
    virtual void setWeaponState(unsigned int) = 0;                     
    virtual unsigned int getWeaponState() const = 0;                   
    virtual void setZoom(int) = 0;                                     
    virtual void setAllowTargetSeek(bool) = 0;                         
    virtual IObject* getTargetObject() const = 0;                      
    virtual bool hasTargetLock() const = 0;                            
    virtual void setTargetObject(IObject*, bool, IObject*) = 0;        
    virtual void setTargetDirection(Vec3, Vec3) = 0;                   
    virtual bool getSignalChangeTarget() = 0;                          
    virtual void setCurrentProjectile(IObject*) = 0;                   
    virtual int getTargetSystem() const = 0;                           
    virtual float getMaxTargetDistance() const = 0;                    
    virtual IObject* getProjectile() const = 0;                        
    virtual float getDynamicVelocity() const = 0;                      
    virtual bool hasMissileConnection() const = 0;                     
    virtual io::PlayerInputMap getTargetInput() const = 0;             
};

class IWeaponDeviationComp : public IWeaponComp
{
public:
    virtual ~IWeaponDeviationComp();                                   
    virtual void updateDeviation(io::PlayerInput, bool, bool) = 0;     
    virtual void setZoom(int) = 0;                                     
     
     
    virtual Vec3 deviatePosition(Vec3&, int) = 0;                      
    virtual void setProjectileDeviationFixed(Vec3&, int) = 0;         
    virtual float getMinDeviation() const = 0;                         
    virtual float getMaxDeviation() const = 0;                         
    virtual float getDeviation() const = 0;                            
    virtual void setAIDeviation(float) = 0;                            
};

class IWeaponFireComp : public IWeaponComp
{
public:
     
     
    virtual void postFire(WeaponFireEvent&);
    virtual void fireComplete(unsigned int);
    virtual void postSwitchFireRate(FireRate);

     
    virtual ~IWeaponFireComp();

    virtual IObject* getAlternateObject() const = 0;
     
    virtual int fire(bool, int) = 0;
    virtual void switchFireRate() = 0;
    virtual bool isFireRateValid(FireRate) = 0;
    virtual void setFirebuttonLastHeldAtTick(io::PlayerInputMap, unsigned int) = 0;
    virtual void setWeaponState(unsigned int) = 0;
    virtual unsigned int getWeaponState() const = 0;
    virtual Vec3 getStartPos() const = 0;
    virtual Vec3 getEndPos() const = 0;
    virtual bool launchesProjectiles(int) const = 0;
    virtual void addProjectileReference(IObject*) = 0;
    virtual bool isWaitingForMissileConfirm() const = 0;
    virtual void setCurrentProjectile(IObject*) = 0;
    virtual bool getSignalFire() = 0;
    virtual bool getSignalComplete() = 0;
    virtual unsigned int getSignalCompleteAtTick() = 0;
    virtual void setMaxShots(int, int) = 0;
    virtual void setAllowEffects(bool) = 0;
    virtual const Mat4& getProjectileOrigin() const = 0;
    virtual FireState getFireState() const = 0;
    virtual FireRate getFireRate() const = 0;
    virtual float getFireStrength() const { return 1.0f; }
    virtual void setFireRate(FireRate) = 0;
    virtual void setFireAtTick(unsigned int) = 0;
    virtual unsigned int getFireAtTick() const = 0;
    virtual void setFireStartDelay(bool) = 0;
    virtual bool getFireStartDelay() const = 0;
    virtual bool ownsProjectile(IObject*) const = 0;
    virtual bool releaseProjectile(IObject*) = 0;
    virtual int getBurstSize() const = 0;
    virtual std::vector<IObject*>* getFiredProjectiles() = 0;
    virtual int getDummyShotsFired() const = 0;
    virtual int getLastFiredProjectileId() const = 0;
    virtual unsigned int getSequenceNr() = 0;
    virtual io::PlayerInputMap getFireInput() const = 0;
    virtual io::PlayerInputMap getAltFireInput() const = 0;
    virtual int getRoundsPerMinute() const = 0;
    virtual bool isFireLaunchDelay() const { return false; }
};

struct FireCompTransform : public Mat4
{
    FireCompTransform()
    /* RECON: unverified */ {
        float* row = m;
        for (int i = 3; i != -1; --i)
        {
            row[0] = 0.0f;
            row[1] = 0.0f;
            row[2] = 0.0f;
            row[3] = 0.0f;
            row += 4;
        }
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }

    FireCompTransform& operator=(const Mat4& source)
    /* RECON: unverified */ {
        Mat4::operator=(source);
        return *this;
    }
};

class FireComp : public WeaponComp, public IWeaponFireComp
{
public:
    explicit FireComp(FireCompTemplate*);
    virtual ~FireComp();

    virtual unsigned int getInterfaceID() const;

    virtual void initComponent(WeaponInitEvent&);
    virtual bool preUpdate();
    virtual void updateComponent(float, unsigned int);
    virtual bool isSelectable() const;
    virtual void fireStop(bool);
    virtual bool requestFire(bool, bool);
    virtual bool requestReload(bool);
    virtual void reload(ReloadState);
    virtual void postReload();
    virtual void outOfAmmo(bool);
    virtual void stoppedTracking();
    virtual void postChangeTarget(IObject*);
    virtual void projectileWasReset(IObject*);
    virtual void enable();
    virtual void disable();
    virtual void stop();
    virtual bool busy();
    virtual void exit();
    virtual void destroy();
    virtual void pickup();
    virtual void reset();

    virtual IObject* getAlternateObject() const;
    virtual int fire(bool, int);
    virtual void switchFireRate();
    virtual bool isFireRateValid(FireRate);
    virtual void setFirebuttonLastHeldAtTick(io::PlayerInputMap, unsigned int);
    virtual void setWeaponState(unsigned int);
    virtual unsigned int getWeaponState() const;
    virtual Vec3 getStartPos() const;
    virtual Vec3 getEndPos() const;
    virtual bool launchesProjectiles(int) const;
    virtual void addProjectileReference(IObject*);
    virtual bool isWaitingForMissileConfirm() const;
    virtual void setCurrentProjectile(IObject*);
    virtual bool getSignalFire();
    virtual bool getSignalComplete();
    virtual unsigned int getSignalCompleteAtTick();
    virtual void setMaxShots(int, int);
    virtual void setAllowEffects(bool);
    virtual IObject* createProjectile(const IObjectTemplate*, const Mat4&); // [CHOSEN, not recovered] moved here, keeps the other slots
    virtual FireRate getFireRate() const;
    virtual void setFireRate(FireRate);
    virtual void setFireAtTick(unsigned int);
    virtual unsigned int getFireAtTick() const;
    virtual void setFireStartDelay(bool);
    virtual bool getFireStartDelay() const;
    virtual bool ownsProjectile(IObject*) const;
    virtual bool releaseProjectile(IObject*);
    virtual int getBurstSize() const;
    virtual std::vector<IObject*>* getFiredProjectiles();
    virtual void fireComplete(unsigned int);
    virtual int getDummyShotsFired() const;
    virtual int getLastFiredProjectileId() const;
    virtual unsigned int getSequenceNr();
    virtual io::PlayerInputMap getFireInput() const;
    virtual io::PlayerInputMap getAltFireInput() const;
    virtual int getRoundsPerMinute() const;
    virtual FireState getFireState() const;
    virtual bool isFireLaunchDelay() const;

    int getFireStartDelayInTicks();
    void setFireState(FireState);

protected:
    bool launchProjectile(int);
    IObject* setupProjectile(const Mat4&, Vec3&);
    bool getUseLocalPrediction(dice::hfe::world::IObjectTemplate const*);
    bool ignoreNetworkedProjectileOnClient(dice::hfe::world::IObjectTemplate const*);
    virtual const Mat4& getProjectileOrigin() const; // [CHOSEN, not recovered] slot 0x128 proven, access and neighbours guessed
    void setProjectileParameters(IProjectileObject*, IPlayerControlObject*);

    std::list<WeakPtr<IObject> > m_projectiles;
    unsigned int m_weaponState;
    int m_lastMagazineIndex;
    FireRate m_fireRate;
    unsigned int m_fireAtTick;
    unsigned int m_reloadAtTick;
    unsigned int m_sequenceNumber;
    int m_maxShots;

     
      int m_cachedMagazineCount;  
     
      unsigned char m_fireData[40];

    unsigned int m_fireCompletionState;
    int m_lastFiredProjectileId;
    bool m_fireStartDelay;
    unsigned int m_fireStartDelayTicks;
    int m_postReloadState;
    bool m_fireLaunchDelayPending;
    bool m_signalFire;
    bool m_signalComplete;
    unsigned int m_signalCompleteAtTick;

    std::vector<IObject*> m_firedProjectiles;
    Random m_random;
    FireCompTemplate* m_template;
    mutable FireCompTransform m_projectileOrigin;
    FireCompTransform m_lockedCameraTransform;
    int m_dummyShotsFired;
    unsigned int m_fireButtonLastHeldAtTick;
    unsigned int m_altFireButtonLastHeldAtTick;
    bool m_allowEffects;
     
     
    unsigned int m_currentProjectile;
    FireState m_fireState;

     
     
    GenericFireArm* firearm() const
    /* RECON: unverified */ {
        return reinterpret_cast<GenericFireArm*>(m_initObject);
    }
};

}  
}  
}  

#endif  
