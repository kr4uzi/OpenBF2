#line 1 "Game/Objects/IWeaponObject.h"
 
 

#ifndef GAME_OBJECTS_IWEAPONOBJECT_H      
#define GAME_OBJECTS_IWEAPONOBJECT_H

#include "../../Core/IBase.h"
#include "../../Core/Random.h"
#include "../../IO/Input/Input.h"         
#include "../../Math/Vec3.h"

#include <vector>

namespace dice {
namespace hfe {

namespace io { class PlayerInput; }
struct Mat4;

namespace world {

class IObject;
class IPlayer;
class IObjectTemplate;

 
 

#ifndef ENUMFWD_FireRate
#define ENUMFWD_FireRate
enum FireRate {};
#endif


 
 
struct WeaponState
{
    int          ammoInMag;
    FireRate     fireRate;
    int          currentNrOfMags;
    int          camera;
    unsigned int flags;
    float        heat;
};

class IWeaponObject : public IBase
{
public:
     
     
    virtual float getTimeToNotAllowChange() = 0;                      
    virtual FireRate getFireRate() = 0;                               
    virtual int   getFireAtTick() const = 0;                          
    virtual bool  isFiring() const = 0;                               
    virtual bool  isReadyToUseFire() = 0;                             
    virtual float getHeat() const = 0;                                
    virtual void  setHeat(float) = 0;                                 
    virtual bool  getHasHeat() const = 0;                             
    virtual bool  getUsesHeat() const = 0;                            
    virtual bool  getShowHudIcon() const = 0;                         
    virtual io::PlayerInputMap getFireInput() const = 0;              
    virtual io::PlayerInputMap getAltFireInput() const = 0;           
    virtual bool  launchesProjectile(int) const = 0;                  

     
    virtual void* getAbilityObjectList() const = 0;                   
    virtual bool  getAbilityWorking() const = 0;                      
    virtual float getAbility() const = 0;                             

     
    virtual void  setAmmoInMag(unsigned int, int) = 0;                
    virtual void  setFireRate(FireRate) = 0;                          
    virtual void  setZoom(int) = 0;                                   
    virtual void  setWeaponState(unsigned int) = 0;                   
    virtual void  setStateSync(const WeaponState&) = 0;               

    virtual IPlayer* getPlayer() = 0;                                 
    virtual void  setPlayer(IPlayer*) = 0;                            
     
     
    virtual const Mat4& getProjectileOrigin() = 0;                    
    virtual void  detonateProjectiles() = 0;                          

     
    virtual bool  canBeRefilled() = 0;                                
    virtual bool  shouldReload() const = 0;                           
     
    virtual unsigned int reloadAmmo(unsigned int, bool) = 0;         
    virtual float reloadAmmoPercent(float, bool) = 0;                 
    virtual int   getTotalAmmo() const = 0;                           
    virtual bool  isReadyToUse() = 0;                                 
    virtual float getReloadTimeLeftInPercent() const = 0;             
    virtual float getTotalReloadTimeLeftInPercent() const = 0;        
    virtual int   getAmmoInMag(unsigned int) const = 0;               
    virtual int   getMaxNrOfMags() const = 0;                         
    virtual void  setCurrentNrOfMags(int) = 0;                        
    virtual int   getCurrentNrOfMags() const = 0;                     
    virtual int   getAmmoType() = 0;                                  
    virtual int   getMagSize() = 0;                                   
    virtual int   getMag0Size() = 0;                                  
    virtual float getReloadTime() const = 0;                          
    virtual bool  isReloading() const = 0;                            
    virtual bool  getAutoReload() const = 0;                          
    virtual bool  needsReload() const = 0;                            

     
    virtual void  updateDeviation(io::PlayerInput, bool) = 0;         
    virtual float getDeviation() = 0;                                 
    virtual float getMinDeviation() = 0;                              
    virtual float getMaxDeviation() = 0;                              
    virtual void  setAIDeviation(float) = 0;                          
    virtual Vec3  deviatePosition(Vec3&, int) = 0;                    
    virtual void  setProjectileDeviationFixed(Vec3&, int) = 0;        

     
    virtual bool  getHasRecoilForce() = 0;                            
    virtual const RandomDistribution& getRecoilForceLeftRight() = 0; 
    virtual const RandomDistribution& getRecoilForceUp() = 0;        
    virtual bool  getGoBackOnRecoil() = 0;                            
    virtual float getDevMod() = 0;                                    
    virtual float getRecoilForceModifier() const = 0;                 
     
     
    virtual const std::vector<float>& getRecoilVector() const = 0;    
    virtual float getPitchRecoil() = 0;                               
    virtual float getYawRecoil() = 0;                                 

     
    virtual int   getPrevCameraId() const = 0;                        
    virtual int   getChangeCameraId() const = 0;                      
    virtual int   getZoom() = 0;                                      
    virtual float getMouseSpeedMod() = 0;                             
    virtual float getZoomFactor(unsigned int) const = 0;              
    virtual bool  getNoisy() const = 0;                               

     
    virtual void  setFlags(unsigned int) = 0;                         
    virtual int   getFlags() const = 0;                               

     
    virtual IObject* getTargetObject() const = 0;                     
    virtual bool  hasTargetLock() const = 0;                          
    virtual int   getLastFiredProjectileId() const = 0;               
    virtual void  setTargetDirection(Vec3, Vec3) = 0;                 
    virtual int   getTargetSystemType() const = 0;                    
    virtual float getMaxTargetDistance() const = 0;                   
    virtual float getMaxTargetAngle() const = 0;                      

    virtual bool  isAnimationReadyToUse() = 0;                        
    virtual bool  getUseScope() = 0;                                  

     
    virtual void  projectileWasReset(IObject*) = 0;                   
    virtual void  addProjectileReference(IObject*) = 0;               

     
    virtual bool  isSelectable() const = 0;                           
    virtual bool  isUnselectable() const = 0;                         
    virtual bool  getWorksInWater() const = 0;                        
    virtual int   getItemIndex() = 0;                                 
    virtual IObject* getProjectile() const = 0;                       
    virtual void* getActiveWeaponGeometry() const = 0;                
    virtual int   getWeaponState() const = 0;                         

    virtual bool  hasMissileConnection() const = 0;                   
    virtual bool  isWaitingForMissileConfirm() const = 0;             
    virtual bool  ownsProjectile(IObject*) const = 0;                 
    virtual void  releaseProjectile(IObject*) = 0;                    

    virtual int   getNetworkSafeItemIndex() const = 0;                
    virtual void  setNetworkSafeItemIndex(int) = 0;                   

    virtual void  enableWeapon() = 0;                                 
    virtual void  disableWeapon() = 0;                                
    virtual bool  getDisableOnFire() = 0;                             
    virtual float getVelocity() const = 0;                            
    virtual IObjectTemplate* getProjectileTemplate() const = 0;       

    virtual void  addNetworkableParts() = 0;                          
    virtual void  removeNetworkableParts() = 0;                       
};

}  
}  
}  

#endif  
