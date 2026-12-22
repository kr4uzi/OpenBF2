#line 1 "Game/Objects/Weapons/GenericFireArm.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_GENERICFIREARM_H
#define GAME_OBJECTS_WEAPONS_GENERICFIREARM_H
#include "../../../Platform/X87Compat.h"

#include "../Game/AnimatedBundle.h"
#include "../Game/PlayerControlObject.h"       
#include "../IItemObject.h"
#include "../IWeaponObject.h"
#include "../IKitPart.h"
#include "../../../Core/WeakPtr.h"

#include <list>
#include <string>
#include <vector>

namespace dice {
namespace hfe {
class ArtilleryEvent;
namespace world {

class GenericFireArmTemplate;
class FireComp;
class ThrownFireComp;
class IWeaponComp;
class IWeaponAmmoComp;
class IWeaponAnimationComp;
class IWeaponDeviationComp;
class IWeaponFireComp;
class IWeaponRecoilComp;
class IWeaponSoundComp;
class IWeaponTargetComp;
class IWeaponZoomComp;
class RotationalBundle;
class ArtilleryHandler;
class Soldier;
class ZiplineTemplate;

#ifndef ENUMFWD_FireState
#define ENUMFWD_FireState
enum FireState {};
#endif


 
 
 

#ifndef ENUMFWD_AlternateDisplayMode
#define ENUMFWD_AlternateDisplayMode
enum AlternateDisplayMode {};
#endif


class GenericFireArm : public AnimatedBundle,
                       public IItemObject,
                       public IWeaponObject,
                       public IKitPart
{
     
     
    friend class FireComp;
    friend class ThrownFireComp;
     
     
     
    friend class AmmoComp;
     
     
    friend class Soldier;
    friend class ArtilleryHandler;                    
    friend class ::dice::hfe::ArtilleryEvent;         

public:
    explicit GenericFireArm(const GenericFireArmTemplate* objectTemplate);
    virtual ~GenericFireArm();

     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;    

     
    virtual void  init();
    virtual void  disableCachedObject();
    virtual void  enableCachedObject();
    virtual void  destroy(bool force);
    virtual void  updateGeometry();
    virtual void  handleUpdate(float, unsigned int);
    virtual void  handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void  setActiveAnimationSystem(int);
    virtual void* getActiveAnimationSystem();

     
     
     
    virtual void  initNetworkableComp();

     
    virtual void  handlePickup(IPlayer* player, IObject* container);
    virtual void  handleDrop(IPlayer* player, IObject* container);
    virtual void  setOwnerId(int ownerId);                              
    virtual int   getOwnerId();
    virtual void  setItemType(int type);
    virtual int   getItemType() const;
    virtual bool  enableItem();
    virtual void  disableItem();
     

     
    virtual int   getKitPartIndex();
     
    virtual int   getRank() const;                                      

     
    virtual float getTimeToNotAllowChange();                          
    virtual FireRate getFireRate();
    virtual int   getFireAtTick() const;
    virtual bool  isFiring() const;
    virtual bool  isReadyToUseFire();
    virtual float getHeat() const;
    virtual void  setHeat(float);
    virtual bool  getHasHeat() const;
    virtual bool  getUsesHeat() const;
    virtual bool  getShowHudIcon() const;
    virtual io::PlayerInputMap getFireInput() const;
    virtual io::PlayerInputMap getAltFireInput() const;
    virtual bool  launchesProjectile(int) const;
    virtual void* getAbilityObjectList() const;
    virtual bool  getAbilityWorking() const;
    virtual float getAbility() const;
    virtual void  setAmmoInMag(unsigned int, int);
    virtual void  setFireRate(FireRate);
    virtual void  setZoom(int);
    virtual void  setWeaponState(unsigned int);
    virtual void  setStateSync(const WeaponState&);
    virtual IPlayer* getPlayer();
    virtual void  setPlayer(IPlayer*);
    virtual const Mat4& getProjectileOrigin();
    virtual void  detonateProjectiles();
    virtual bool  canBeRefilled();
    virtual bool  shouldReload() const;
    virtual unsigned int reloadAmmo(unsigned int, bool);
    virtual float reloadAmmoPercent(float, bool);
    virtual int   getTotalAmmo() const;
    virtual bool  isReadyToUse();
    virtual float getReloadTimeLeftInPercent() const;
    virtual float getTotalReloadTimeLeftInPercent() const;
    virtual int   getAmmoInMag(unsigned int) const;
    virtual int   getMaxNrOfMags() const;
    virtual void  setCurrentNrOfMags(int);
    virtual int   getCurrentNrOfMags() const;
    virtual int   getAmmoType();
    virtual int   getMagSize();
    virtual int   getMag0Size();
    virtual float getReloadTime() const;
    virtual bool  isReloading() const;
    virtual bool  getAutoReload() const;
    virtual bool  needsReload() const;
    virtual void  updateDeviation(io::PlayerInput, bool);
    virtual float getDeviation();
    virtual float getMinDeviation();
    virtual float getMaxDeviation();
    virtual void  setAIDeviation(float);
    virtual Vec3  deviatePosition(Vec3&, int);
    virtual void  setProjectileDeviationFixed(Vec3&, int);
    virtual bool  getHasRecoilForce();
    virtual const RandomDistribution& getRecoilForceLeftRight();
    virtual const RandomDistribution& getRecoilForceUp();
    virtual bool  getGoBackOnRecoil();
    virtual float getDevMod();
    virtual float getRecoilForceModifier() const;
    virtual const std::vector<float>& getRecoilVector() const;
    virtual float getPitchRecoil();
    virtual float getYawRecoil();
#if DEDICATED && !defined(_MSC_VER)
     
    float getRecoilExtended(bool pitch);
#endif
    virtual int   getPrevCameraId() const;
    virtual int   getChangeCameraId() const;
    virtual int   getZoom();
    virtual float getMouseSpeedMod();
    virtual float getZoomFactor(unsigned int) const;
    virtual bool  getNoisy() const;
    virtual void  setFlags(unsigned int);
    virtual int   getFlags() const;
    virtual IObject* getTargetObject() const;
    virtual bool  hasTargetLock() const;
    virtual int   getLastFiredProjectileId() const;
    virtual void  setTargetDirection(Vec3, Vec3);
    virtual int   getTargetSystemType() const;
    virtual float getMaxTargetDistance() const;
    virtual float getMaxTargetAngle() const;
    virtual bool  isAnimationReadyToUse();
    virtual bool  getUseScope();
    virtual void  projectileWasReset(IObject*);
    virtual void  addProjectileReference(IObject*);
    virtual bool  isSelectable() const;
    virtual bool  isUnselectable() const;
    virtual bool  getWorksInWater() const;
    virtual int   getItemIndex();
    virtual IObject* getProjectile() const;
    virtual void* getActiveWeaponGeometry() const;
    virtual int   getWeaponState() const;
    virtual bool  hasMissileConnection() const;
    virtual bool  isWaitingForMissileConfirm() const;
    virtual bool  ownsProjectile(IObject*) const;
    virtual void  releaseProjectile(IObject*);
    virtual int   getNetworkSafeItemIndex() const;
    virtual void  setNetworkSafeItemIndex(int);
    virtual void  enableWeapon();
    virtual void  disableWeapon();
    virtual bool  getDisableOnFire();
    virtual float getVelocity() const;
    virtual IObjectTemplate* getProjectileTemplate() const;
    virtual void  addNetworkableParts();
    virtual void  removeNetworkableParts();

     
    bool  busy(bool exceptSelf);               
    bool  is1P();                              
    void  coolWeapon(float seconds);           
    void  setBlockRotBundleInput(bool);        
    void  setAlternateDisplayObject(IObject*, AlternateDisplayMode);
    bool  busyExcept(IWeaponComp*, bool);
    unsigned int updateAcceptStateSyncAtTick(bool);
    void  internalHandleMessage(TemplateMessage, IPlayer*);
    bool  requestFire(bool, bool);
    void  doFire(FireState, bool);
    bool  checkAreaToFireZipline(Soldier*, const ZiplineTemplate*);
    void  postFire(FireState, int, int, int, std::vector<IObject*>*,
                   Vec3&, Vec3&);
    int   getMaxProjectilesToFire(int);
    bool  requestReload(bool);
    void  doReload();
    void  fireStop(io::PlayerInputMap);

     
    IPlayer* getPlayerByForce() const;
    int getWeaponClass() const;
    IObjectTemplate* getSecondaryProjectileTemplate() const;

    void toggleCamera(TemplateMessage);
    void setCamera(int);
    void setCurrentProjectile(IObject*);
    int getFireState();
    int getReloadState();
    int getBurstSize() const;
    void setTargetObject(IObject*);
    void processStateSyncedData();

    void setSyncedFlags(unsigned int);
    void setAsyncFlags(unsigned int);

    void initComponents();
    void resetFirearm();
    void setLocalPredictedProjectile(IObject*);
    IObject* getLocalPredictedProjectile();


private:
     
     
     
      volatile int   m_refCount;                  
      bool  m_byte164;                   
      RotationalBundle* m_blockInputRotBundle;  

     
     
     
      IWeaponFireComp* m_fireComp;        
      int    m_dword170;
      IWeaponZoomComp* m_zoomComp;        
      IWeaponSoundComp* m_soundComp;
      IWeaponAmmoComp* m_ammoComp;
      IWeaponRecoilComp* m_recoilComp;
      IWeaponTargetComp* m_targetComp;    
      IWeaponDeviationComp* m_deviationComp;
      IWeaponAnimationComp* m_animationComp;
      IObject* m_alternateDisplayObject;
      IObject* m_activeDisplayObject;
      IWeaponSoundComp* m_defaultSoundComp;
      IWeaponAnimationComp* m_defaultAnimationComp;

      float m_heat;                      
                                                    
      float m_float1A4;
      int   m_heatSetTick;
      int   m_itemType;                  
      int   m_networkSafeItemIndex;      
      bool  m_itemEnabled;               
      int   m_deployDoneTick;            
      int   m_lastCoolTick;              
      bool  m_showHudIcon;
      int   m_dword1C4;
      float m_float1C8;                  
      WeakPtr<IPlayer> m_player;         
      const GenericFireArmTemplate* m_template;
      bool  m_byte1D4;                   
      unsigned int m_acceptStateSyncAtTick;
     
     
      int          m_syncedAmmoInMag;
      FireRate     m_syncedFireRate;
      int          m_syncedCurrentNrOfMags;
      int          m_syncedCamera;
      unsigned int m_syncedFlags;
      float        m_syncedHeat;
      IObject* m_pendingActiveWeapon;    
      FireButtonState m_fireButtons[3];  
     
     
     
      std::list<WeakPtr<IObject> > m_projectiles;
      bool  m_byte208;
      int   m_enableTick;                
      bool  m_byte210;                   
                                                    
};

}  
}  
}  

#endif  
