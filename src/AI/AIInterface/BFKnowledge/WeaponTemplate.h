#line 1 "AI/AIInterface/BFKnowledge/WeaponTemplate.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_WEAPONTEMPLATE_H
#define AI_AIINTERFACE_BFKNOWLEDGE_WEAPONTEMPLATE_H

#include "SoldierPose.h"

#include "../../../IO/Input/Input.h"             

namespace dice {
namespace hfe {
namespace world { class IObject; }
namespace ai {

class IWeapon;

 
 
 
 
 
 
 
 

#ifndef ENUMDEF_WeaponType
#define ENUMDEF_WeaponType
enum WeaponType
{
    WTDefault     = 0,
    WTHeal        = 1,
    WTAmmo        = 2,
    WTResurrect   = 3,
    WTC4          = 4
};
#endif


 
 
 

#ifndef ENUMDEF_WeaponGuidingSystem
#define ENUMDEF_WeaponGuidingSystem
enum WeaponGuidingSystem
{
    WGSNone        = 0,
    WGSHeatSeeking = 1,
    WGSLaserGuided = 2,
    WGSWireGuided  = 3,
    WGSTVGuided    = 4
};
#endif


class WeaponTemplate
{
public:
     
     
    explicit WeaponTemplate(int strengthCount);
    ~WeaponTemplate();

     
     
    IWeapon* createWeapon(world::IObject* object);

    bool getIsThrown() const;                            
    void setIsThrown(bool thrown);

     
     
    bool init(float drag, float gravityModifier, float exitVelocity, int projectileMaterial,
              int maxAmmoInMag, int maxAmmo, io::PlayerInputMap weaponFire,
              io::PlayerInputMap weaponZoom, io::PlayerInputMap altFire, int itemIndex,
              WeaponType weaponType, float replenishRadius, WeaponGuidingSystem guidingSystem);
     
    void initActivate(int itemIndex);

      bool  m_indirect;
      bool  m_initialized;                     
      bool  m_isThrown;
      bool  m_useAimerOnly;
      int   m_projectileMaterial;              
      int   m_maxAmmo;                         
      int   m_maxAmmoInMag;                    
      int   m_fireRate;
      float m_drag;
      float m_minRange;
      float m_maxRange;
      float m_explosionRadius;
      float m_soundSphereRadius;
      float m_exitVelocity;
      float m_gravityModifier;                 
      float m_deviation;
      float m_deviationCorrectionTime;
      float m_deviationCorrectionRate;         
      int*  m_strengths;                       
      SoldierPose m_firingPose;
      float m_allowedDeviation;
      float m_optimalRangePercentage;
      bool  m_firesThroughTransparent;
      io::PlayerInputMap m_weaponActivate;     
      io::PlayerInputMap m_weaponFire;         
      io::PlayerInputMap m_weaponZoom;         
      io::PlayerInputMap m_altFire;            
      WeaponType m_weaponType;                 
      float m_replenishRadius;                 
      WeaponGuidingSystem m_weaponGuidingSystem;   
};

}  
}  
}  

#endif  
