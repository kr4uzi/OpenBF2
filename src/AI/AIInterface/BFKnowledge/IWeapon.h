/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/IWeapon.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_IWEAPON_H
#define AI_AIINTERFACE_BFKNOWLEDGE_IWEAPON_H

#include <string>

#include "AIAdapterTypes.h"
#include "SoldierPose.h"
#include "../../../Game/Objects/IObjectComponent.h"

namespace dice {
namespace hfe {
namespace ai {

class IAIObject;

class IWeapon : public world::IObjectComponent
{
public:
    virtual ~IWeapon() /* RECON: unverified */ {}                                                        

    virtual bool update() = 0;                                                   
    virtual unsigned int getInformation(int side, int ownSide) = 0;              
    virtual unsigned int createInformation(int side, int ownSide) = 0;           
    virtual unsigned int createInformation(double time, int side, int ownSide) = 0;    
    virtual void deleteInformation(int side) = 0;                                
    virtual void deleteAllInformation() = 0;                                     
    virtual const Mat4& getAbsoluteTransformation() const = 0;                   
    virtual const Vec3& getPosition() const = 0;                                 
    virtual const Mat4& getProjectileOrigin() = 0;                               
    virtual int getWeaponActivate() const = 0;                                   
    virtual int getWeaponFire() const = 0;                                       
    virtual int getWeaponZoom() const = 0;                                       
    virtual int getWeaponAltFire() const = 0;                                    
    virtual bool isZoomed() const = 0;                                           
    virtual int getWeaponState() const = 0;                                      
    virtual float getDrag() const = 0;                                           
    virtual float getGravityModifier() const = 0;                                
    virtual float getExitVelocity() const = 0;                                   
    virtual float getMinRange() const = 0;                                       
    virtual float getMaxRange() const = 0;                                       
    virtual float getOptimalRangePercentage() const = 0;                         
    virtual SoldierPose getFiringPose() const = 0;                               
    virtual float getAllowedDeviation() const = 0;                               
    virtual bool getFiresThroughTransparent() const = 0;                         
    virtual const int* getStrengths() const = 0;                                 
    virtual int getStrength(int index) const = 0;                                
    virtual float getExplosionRadius() const = 0;                                
    virtual bool getIsThrown() const = 0;                                        
    virtual bool useAimerOnly() const = 0;                                       
    virtual int getFireRate() const = 0;                                         
    virtual int getAmmo() const = 0;                                             
    virtual int getCurrentAmmo() const = 0;                                      
    virtual int getAmmoInMag(int mag) const = 0;                                 
    virtual int getMaxAmmo() const = 0;                                          
    virtual int getMaxAmmoInMag() const = 0;                                     
    virtual int getNumberOfMags() const = 0;                                     
    virtual bool hasAutoReload() const = 0;                                      
    virtual float getReloadTime() const = 0;                                     
    virtual bool refillAmmo(float fraction) = 0;                                 
    virtual int getWeaponType() const = 0;                                       
    virtual int getWeaponGuidingSystem() const = 0;                              
    virtual void setTimeOfFiring(double time) = 0;                               
    virtual double getTimeOfFiring() const = 0;                                  
    virtual bool getBurst() const = 0;                                           
    virtual bool getIndirect() const = 0;                                        
    virtual float getHeat() const = 0;                                           
    virtual bool hasHeat() const = 0;                                            
    virtual bool usesHeat() const = 0;                                           
    virtual bool isReadyToFire() const = 0;                                      
    virtual bool setFakeFire(bool fake) = 0;                                     
    virtual bool getFakeFire() const = 0;                                        
    virtual float getSoundSphereRadius() const = 0;                              
    virtual int getProjectileMaterial() const = 0;                               
    virtual float getReplenishRadius() const = 0;                                
    virtual void setBotSkill(float skill, double since, float scale) = 0;        
    virtual world::IObject* getProjectile() const = 0;                           
    virtual bool setTarget(unsigned int targetId) = 0;                           
    virtual bool hasTargetLocked() const = 0;                                    
    virtual IAIObject* getLockedTarget() const = 0;                              
    virtual const std::string& getName() const = 0;                              
};

}  
}  
}  

#endif  
