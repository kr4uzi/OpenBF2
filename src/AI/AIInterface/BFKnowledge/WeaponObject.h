#line 1 "AI/AIInterface/BFKnowledge/WeaponObject.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_WEAPONOBJECT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_WEAPONOBJECT_H

#include "IWeapon.h"
#include "WeaponTemplate.h"                      

namespace dice {
namespace hfe {
namespace world {
class IWeaponObject;

#include "enumfwd/TargetSystem.h"
                         
}
namespace ai {

class WeaponObject : public IWeapon
{
public:
    explicit WeaponObject(WeaponTemplate* weaponTemplate);
    virtual ~WeaponObject();

     
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual void init(world::IObject* object);                   
    virtual void setObject(world::IObject* object);              
    virtual world::IObject* getObject() const;                   

     
    virtual bool update();                                       
    virtual unsigned int getInformation(int side, int ownSide);          
    virtual unsigned int createInformation(int side, int ownSide);       
    virtual unsigned int createInformation(double time, int side, int ownSide);    
    virtual void deleteInformation(int side);                    
    virtual void deleteAllInformation();                         
    virtual const Mat4& getAbsoluteTransformation() const;       
    virtual const Vec3& getPosition() const;                     
    virtual const Mat4& getProjectileOrigin();                   
    virtual int getWeaponActivate() const;                       
    virtual int getWeaponFire() const;                           
    virtual int getWeaponZoom() const;                           
    virtual int getWeaponAltFire() const;                        
    virtual bool isZoomed() const;                               
    virtual int getWeaponState() const;                          
    virtual float getDrag() const;                               
    virtual float getGravityModifier() const;                    
    virtual float getExitVelocity() const;                       
    virtual float getMinRange() const;                           
    virtual float getMaxRange() const;                           
    virtual float getOptimalRangePercentage() const;             
    virtual SoldierPose getFiringPose() const;                   
    virtual float getAllowedDeviation() const;                   
    virtual bool getFiresThroughTransparent() const;             
    virtual const int* getStrengths() const;                     
    virtual int getStrength(int index) const;                    
    virtual float getExplosionRadius() const;                    
    virtual bool getIsThrown() const;                            
    virtual bool useAimerOnly() const;                           
    virtual int getFireRate() const;                             
    virtual int getAmmo() const;                                 
    virtual int getCurrentAmmo() const;                          
    virtual int getAmmoInMag(int mag) const;                     
    virtual int getMaxAmmo() const;                              
    virtual int getMaxAmmoInMag() const;                         
    virtual int getNumberOfMags() const;                         
    virtual bool hasAutoReload() const;                          
    virtual float getReloadTime() const;                         
    virtual bool refillAmmo(float fraction);                     
    virtual int getWeaponType() const;                           
    virtual int getWeaponGuidingSystem() const;                  
    virtual void setTimeOfFiring(double time);                   
    virtual double getTimeOfFiring() const;                      
    virtual bool getBurst() const;                               
    virtual bool getIndirect() const;                            
    virtual float getHeat() const;                               
    virtual bool hasHeat() const;                                
    virtual bool usesHeat() const;                               
    virtual bool isReadyToFire() const;                          
    virtual bool setFakeFire(bool fake);                         
    virtual bool getFakeFire() const;                            
    virtual float getSoundSphereRadius() const;                  
    virtual int getProjectileMaterial() const;                   
    virtual float getReplenishRadius() const;                    
    virtual void setBotSkill(float skill, double since, float scale);    
    virtual world::IObject* getProjectile() const;               
    virtual bool setTarget(unsigned int targetId);               
    virtual bool hasTargetLocked() const;                        
    virtual IAIObject* getLockedTarget() const;                  
    virtual const std::string& getName() const;                  

     
    WeaponGuidingSystem targetSystemToWeaponGuidingSystem(world::TargetSystem system) const;
    int getCurrentMagSize() const;                               
    float calculateDeviation(float skill, double since);         
    bool checkIfInfoExists(unsigned int handle);

private:
      volatile int m_refCount;
      world::IWeaponObject* m_weaponObject;
      WeaponTemplate* m_template;
      unsigned int m_information[3];
      double m_timeOfFiring;
      world::IObject* m_object;
};

}  
}  
}  

#endif  
