/* RECON: partial */ #line 1 "Game/Objects/Projectiles/ProjectileCompTemplates.h"
 
 
 
 

#ifndef GAME_OBJECTS_PROJECTILECOMPTEMPLATES_H      
#define GAME_OBJECTS_PROJECTILECOMPTEMPLATES_H

#include <iosfwd>
#include <cmath>
#include <string>
#include "../../../Platform/X87Compat.h"

#include "../CompTemplateInterfaces.h"
#include "../IObjectTemplateComponent.h"
#include "../../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace io { class IStream; }
namespace world {

class IObject;
class Object;
class ObjectTemplate;
class IObjectTemplate;
class IObjectComponent;
class SimpleObjectTemplate;

#include "enumfwd/TargetType.h"


#include "enumfwd/ReplenishingType.h"

 

#ifndef ENUMDEF_RadiusTriggerType
#define ENUMDEF_RadiusTriggerType
enum RadiusTriggerType { MTYNone = 0, MTYPersonnel = 1, MTYVehicle = 2, MTYPco = 3 };
#endif

std::ostream& operator<<(std::ostream&, RadiusTriggerType);
std::istream& operator>>(std::istream&, RadiusTriggerType&);

 
 
std::ostream& operator<<(std::ostream&, TargetType);
std::istream& operator>>(std::istream&, TargetType&);
std::ostream& operator<<(std::ostream&, ReplenishingType);
std::istream& operator>>(std::istream&, ReplenishingType&);

 
#define BF2_PROJECTILE_COMP_TEMPLATE(cls)                                   \
    virtual void  addRef();                                                 \
    virtual int   getRef();                                                 \
    virtual int   release();                                                \
    virtual void* queryInterface(unsigned int) const;                       \
    virtual unsigned int getClassID() const;                                \
    virtual unsigned int getInterfaceID();                                  \
    virtual IObjectComponent* createComponent();                            \
    virtual void  objectCreated(IObject*);                                  \
    virtual void  objectDestroyed(IObject*);                                \
    virtual void  setTemplate(IObjectTemplate*);                            \
    virtual void* queryImplementation(unsigned int);                        \
    virtual bool  makeScript(io::IStream*)

 
 
 

 
 
 
class DefaultCollisionCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable      
{ public: BF2_PROJECTILE_COMP_TEMPLATE(DefaultCollisionCompTemplate);
          DefaultCollisionCompTemplate();
          virtual int getDefaultCollisionType() const;                       

           
           
           
           
          bool getHasCollisionEffect() const /* RECON: unverified */ { return m_hasCollisionEffect; }
          bool getIsBouncing() const         /* RECON: unverified */ { return m_isBouncing; }

           
           
           
           
           
           
           
          void setHasCollisionEffect(bool value) /* RECON: unverified */ { m_hasCollisionEffect = value; }
          void setIsBouncing(bool value)         /* RECON: unverified */ { m_isBouncing = value; }

  protected:
            volatile int  m_refCount;
            bool m_hasCollisionEffect;
            bool m_isBouncing;
};

class ReplenishCollisionCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable    
{ public: BF2_PROJECTILE_COMP_TEMPLATE(ReplenishCollisionCompTemplate);
          ReplenishCollisionCompTemplate();
          virtual int getReplenishCollisionType() const;                     

          bool getHasCollisionEffect() const /* RECON: unverified */ { return m_hasCollisionEffect; }
          bool getIsBouncing() const /* RECON: unverified */ { return m_isBouncing; }
          float getReplenishingStrength() const /* RECON: unverified */ { return m_replenishingStrength; }
          ReplenishingType getReplenishingType() const /* RECON: unverified */ { return m_replenishingType; }
          void setHasCollisionEffect(bool value) /* RECON: unverified */ { m_hasCollisionEffect = value; }
          void setIsBouncing(bool value) /* RECON: unverified */ { m_isBouncing = value; }
          void setReplenishingStrength(float value) /* RECON: unverified */ { m_replenishingStrength = value; }
          void setReplenishingType(ReplenishingType value) /* RECON: unverified */ { m_replenishingType = value; }

  protected:
            volatile int m_refCount;
            bool m_hasCollisionEffect;
            bool m_isBouncing;
            float m_replenishingStrength;
            ReplenishingType m_replenishingType;
};

class ResurrectCollisionCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable    
{ public: BF2_PROJECTILE_COMP_TEMPLATE(ResurrectCollisionCompTemplate);
          ResurrectCollisionCompTemplate();
          virtual int getResurrectCollisionType() const;                     

          bool getHasCollisionEffect() const /* RECON: unverified */ { return m_hasCollisionEffect; }
          bool getIsBouncing() const /* RECON: unverified */ { return m_isBouncing; }
          float getResurrectDamage() const /* RECON: unverified */ { return m_resurrectDamage; }
          float getRestoreHP() const /* RECON: unverified */ { return m_restoreHP; }
          void setHasCollisionEffect(bool value) /* RECON: unverified */ { m_hasCollisionEffect = value; }
          void setIsBouncing(bool value) /* RECON: unverified */ { m_isBouncing = value; }
          void setResurrectDamage(float value) /* RECON: unverified */ { m_resurrectDamage = value; }
          void setRestoreHP(float value) /* RECON: unverified */ { m_restoreHP = value; }

  protected:
            volatile int m_refCount;
            bool m_hasCollisionEffect;
            bool m_isBouncing;
            float m_resurrectDamage;
            float m_restoreHP;
};

 
 
class StickyCollisionCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable       
{ public: BF2_PROJECTILE_COMP_TEMPLATE(StickyCollisionCompTemplate);
          StickyCollisionCompTemplate();
          virtual int getDefaultCollisionType() const;                       

           
           
           
          void setMaxStickAngle(float degrees);

          bool  getHasCollisionEffect() const /* RECON: unverified */ { return m_hasCollisionEffect; }
          bool  getIsBouncing() const         /* RECON: unverified */ { return m_isBouncing; }
           
           
          float getMaxStickAngle() const      /* RECON: unverified */ { return m_maxStickAngle; }
          float getMaxStickAngleDegrees() const
          /* RECON: unverified */ {
              const float clamped = m_maxStickAngle < -1.0f ? -1.0f
                                  : m_maxStickAngle > 1.0f ? 1.0f
                                  : m_maxStickAngle;
#if DEDICATED && !defined(_MSC_VER)
              return ((float)(((acosf(clamped))*((57.2957763671875f)))));  
#else
              return std::acos(clamped) * 57.2957763671875f;
#endif
          }
          bool  getStickToTerrain() const     /* RECON: unverified */ { return m_stickToTerrain; }
          bool  getStickToStaticObjects() const     /* RECON: unverified */ { return m_stickToStaticObjects; }
          bool  getStickToVehicles() const    /* RECON: unverified */ { return m_stickToVehicles; }
          void  setHasCollisionEffect(bool value) /* RECON: unverified */ { m_hasCollisionEffect = value; }
          void  setIsBouncing(bool value) /* RECON: unverified */ { m_isBouncing = value; }
          void  setStickToTerrain(bool value) /* RECON: unverified */ { m_stickToTerrain = value; }
          void  setStickToStaticObjects(bool value) /* RECON: unverified */ { m_stickToStaticObjects = value; }
          void  setStickToVehicles(bool value) /* RECON: unverified */ { m_stickToVehicles = value; }

  protected:
           
           
           
            volatile int   m_refCount;
            bool  m_hasCollisionEffect;
            bool  m_isBouncing;
            float m_maxStickAngle;       
            bool  m_stickToTerrain;      
            bool  m_stickToStaticObjects;      
            bool  m_stickToVehicles;     
};

 
 
 
 
 
class DefaultDetonationCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable   
{ public: BF2_PROJECTILE_COMP_TEMPLATE(DefaultDetonationCompTemplate);
          friend class DefaultDetonationComp;
          DefaultDetonationCompTemplate();

           
          void setExplosionConeAngle(float degrees);
          void setTriggerAngle(float degrees);

           
           
           
           
           
           
          virtual void  setDetectionRadius(float);                           
          virtual float getDetectionRadius() const;                          
          virtual void  setShowMineIndicationIcon(bool);                     
          virtual bool  getShowMineIndicationIcon() const;                   

           
           
          void  setExplosionMaterial(int v) /* RECON: unverified */ { m_explosionMaterial = v; }
          void  setExplosionRadius(float v) /* RECON: unverified */ { m_explosionRadius = v; }
          void  setExplosionInnerConeRadius(float v) /* RECON: unverified */ { m_explosionInnerConeRadius = v; }
          void  setExplosionSoldierLineOfSight(float v) /* RECON: unverified */ { m_explosionSoldierLineOfSight = v; }
          void  setExplosionSoldierLineOfSightTimer(float v) /* RECON: unverified */ { m_explosionSoldierLineOfSightTimer = v; }
          void  setExplosionSoldierLineOfSightHealRate(float v) /* RECON: unverified */ { m_explosionSoldierLineOfSightHealRate = v; }
          void  setExplosionLineOfSightMinimumDamage(float v) /* RECON: unverified */ { m_explosionLineOfSightMinimumDamage = v; }
          void  setExplosionYMod(float v) /* RECON: unverified */ { m_explosionYMod = v; }
          void  setExplosionForce(float v) /* RECON: unverified */ { m_explosionForce = v; }
          void  setExplosionDamage(float v) /* RECON: unverified */ { m_explosionDamage = v; }
          void  setMaxDepthForExplosion(float v) /* RECON: unverified */ { m_maxDepthForExplosion = v; }
          void  setDetonateDistanceToTarget(float v) /* RECON: unverified */ { m_detonateDistanceToTarget = v; }
          void  setMinDetonationSpeed(float v) /* RECON: unverified */ { m_minDetonationSpeed = v; }
          float getMinDetonationSpeed() const /* RECON: unverified */ { return m_minDetonationSpeed; }
          void  setDetonateOnWaterCollision(bool v) /* RECON: unverified */ { m_detonateOnWaterCollision = v; }
          bool  getDetonateOnWaterCollision() const /* RECON: unverified */ { return m_detonateOnWaterCollision; }
          void  setUseMMOnEndEffect(bool v) /* RECON: unverified */ { m_useMMOnEndEffect = v; }
          void  setTriggerRadius(float v) /* RECON: unverified */ { m_triggerRadius = v; }
          void  setTriggerType(int v) /* RECON: unverified */ { m_radiusTriggerType = v; }
          int   getTriggerType() const /* RECON: unverified */ { return m_radiusTriggerType; }
          void  setTriggerVictimMinSpeed(float v) /* RECON: unverified */ { m_triggerVictimMinSpeed = v; }
          float getTriggerVictimMinSpeed() const /* RECON: unverified */ { return m_triggerVictimMinSpeed; }
          void  setRadiusDetonateWithAirVehicles(bool v) /* RECON: unverified */ { m_radiusDetonateWithAirVehicles = v; }
          bool  getRadiusDetonateWithAirVehicles() const /* RECON: unverified */ { return m_radiusDetonateWithAirVehicles; }
          void  setUseCollisionNormal(bool v) /* RECON: unverified */ { m_useCollisionNormal = v; }
          void  setPlayMaterialEffectAtSurface(bool v) /* RECON: unverified */ { m_playMaterialEffectAtSurface = v; }
          void  setTriggerTime(float v) /* RECON: unverified */ { m_triggerTime = v; }
          void  setAllowFriendlyFireDetonation(bool v) /* RECON: unverified */ { m_allowFriendlyFireDetonation = v; }
          bool  getAllowFriendlyFireDetonation() const /* RECON: unverified */ { return m_allowFriendlyFireDetonation; }
          void  setFlashbangRadiusWithNightVision(float v) /* RECON: unverified */ { m_flashbangRadiusWithNightVision = v; }
          void  setTimeUntilCanDetonate(float v) /* RECON: unverified */ { m_timeUntilCanDetonate = v; }

           
          void  setFlashbangBillboardMinAlpha(float v) /* RECON: unverified */ { m_flashbang[0] = v; }
          void  setFlashbangBillboardMaxAlpha(float v) /* RECON: unverified */ { m_flashbang[1] = v; }
          void  setFlashbangBillboardMaxRampTime(float v) /* RECON: unverified */ { m_flashbang[2] = v; }
          void  setFlashbangBillboardMinHoldTime(float v) /* RECON: unverified */ { m_flashbang[3] = v; }
          void  setFlashbangBillboardMaxHoldTime(float v) /* RECON: unverified */ { m_flashbang[4] = v; }
          void  setFlashbangBillboardMinHealTime(float v) /* RECON: unverified */ { m_flashbang[5] = v; }
          void  setFlashbangBillboardMaxHealTime(float v) /* RECON: unverified */ { m_flashbang[6] = v; }
          void  setFlashbangAdditiveGlowMinAlpha(float v) /* RECON: unverified */ { m_flashbang[7] = v; }
          void  setFlashbangAdditiveGlowMaxAlpha(float v) /* RECON: unverified */ { m_flashbang[8] = v; }
          void  setFlashbangAdditiveGlowMaxRampTime(float v) /* RECON: unverified */ { m_flashbang[9] = v; }
          void  setFlashbangAdditiveGlowMinHoldTime(float v) /* RECON: unverified */ { m_flashbang[10] = v; }
          void  setFlashbangAdditiveGlowMaxHoldTime(float v) /* RECON: unverified */ { m_flashbang[11] = v; }
          void  setFlashbangAdditiveGlowMinHealTime(float v) /* RECON: unverified */ { m_flashbang[12] = v; }
          void  setFlashbangAdditiveGlowMaxHealTime(float v) /* RECON: unverified */ { m_flashbang[13] = v; }
          void  setFlashbangMotionBlurMinAlpha(float v) /* RECON: unverified */ { m_flashbang[14] = v; }
          void  setFlashbangMotionBlurMaxAlpha(float v) /* RECON: unverified */ { m_flashbang[15] = v; }
          void  setFlashbangMotionBlurMaxRampTime(float v) /* RECON: unverified */ { m_flashbang[16] = v; }
          void  setFlashbangMotionBlurMinHoldTime(float v) /* RECON: unverified */ { m_flashbang[17] = v; }
          void  setFlashbangMotionBlurMaxHoldTime(float v) /* RECON: unverified */ { m_flashbang[18] = v; }
          void  setFlashbangMotionBlurMinHealTime(float v) /* RECON: unverified */ { m_flashbang[19] = v; }
          void  setFlashbangMotionBlurMaxHealTime(float v) /* RECON: unverified */ { m_flashbang[20] = v; }

           
           
          void setEndEffectName(const std::string& v)      /* RECON: unverified */ { m_endEffectName = v; }
          void setWaterEndEffectName(const std::string& v) /* RECON: unverified */ { m_waterEndEffectName = v; m_waterEndEffect = 0; }

           
          void setEffectRotation(float x, float y, float z)
          /* RECON: unverified */ { m_effectRotation[0] = x; m_effectRotation[1] = y; m_effectRotation[2] = z; }
#if !DEDICATED
          void setEffectRotation(const Vec3& value);
          Vec3 getEffectRotation() const;
#endif

           
           
          float getTriggerAngle() const /* RECON: unverified */ { return m_triggerAngle; }

           
           
           
           
           
           
           
          const std::string& getEndEffectName() const /* RECON: unverified */ { return m_endEffectName; }
          IObjectTemplate*   getEndEffect() const     /* RECON: unverified */ { return m_endEffect; }
          void setEndEffect(IObjectTemplate* t)       /* RECON: unverified */ { m_endEffect = t; }
          const std::string& getWaterEndEffectName() const /* RECON: unverified */ { return m_waterEndEffectName; }
          IObjectTemplate*   getWaterEndEffect() const  /* RECON: unverified */ { return m_waterEndEffect; }
          void setWaterEndEffect(IObjectTemplate* t)    /* RECON: unverified */ { m_waterEndEffect = t; }

          bool  getPlayMaterialEffectAtSurface() const /* RECON: unverified */ { return m_playMaterialEffectAtSurface; }
          int   getExplosionMaterial() const           /* RECON: unverified */ { return m_explosionMaterial; }
          float getExplosionForce() const              /* RECON: unverified */ { return m_explosionForce; }
          float getExplosionYMod() const               /* RECON: unverified */ { return m_explosionYMod; }
          float getExplosionRadius() const             /* RECON: unverified */ { return m_explosionRadius; }
          float getExplosionInnerConeRadius() const    /* RECON: unverified */ { return m_explosionInnerConeRadius; }
          float getFlashbangRadiusWithNightVision() const /* RECON: unverified */ { return m_flashbangRadiusWithNightVision; }
          float getExplosionSoldierLineOfSight() const /* RECON: unverified */ { return m_explosionSoldierLineOfSight; }
          float getExplosionSoldierLineOfSightTimer() const /* RECON: unverified */ { return m_explosionSoldierLineOfSightTimer; }
          float getExplosionSoldierLineOfSightHealRate() const /* RECON: unverified */ { return m_explosionSoldierLineOfSightHealRate; }
          float getExplosionLineOfSightMinimumDamage() const /* RECON: unverified */ { return m_explosionLineOfSightMinimumDamage; }
          float getExplosionConeAngle() const          /* RECON: unverified */ { return m_explosionConeAngle; }
          float getExplosionDamage() const             /* RECON: unverified */ { return m_explosionDamage; }
          int   getRadiusTriggerType() const           /* RECON: unverified */ { return m_radiusTriggerType; }
          float getTimeUntilCanDetonate() const        /* RECON: unverified */ { return m_timeUntilCanDetonate; }
          float getTriggerTime() const                     /* RECON: unverified */ { return m_triggerTime; }
          float getMaxDepthForExplosion() const        /* RECON: unverified */ { return m_maxDepthForExplosion; }
          float getTriggerRadius() const               /* RECON: unverified */ { return m_triggerRadius; }
          float getDetonateDistanceToTarget() const    /* RECON: unverified */ { return m_detonateDistanceToTarget; }
          bool  getUseMMOnEndEffect() const                      /* RECON: unverified */ { return m_useMMOnEndEffect; }
           
           
           
           
          bool  getUseCollisionNormal() const                      /* RECON: unverified */ { return m_useCollisionNormal; }
          float getEffectRotation(int i) const                  /* RECON: unverified */ { return m_effectRotation[i]; }

          float getFlashbangBillboardMinAlpha() const     /* RECON: unverified */ { return m_flashbang[0]; }
          float getFlashbangBillboardMaxAlpha() const     /* RECON: unverified */ { return m_flashbang[1]; }
          float getFlashbangBillboardMaxRampTime() const  /* RECON: unverified */ { return m_flashbang[2]; }
          float getFlashbangBillboardMinHoldTime() const  /* RECON: unverified */ { return m_flashbang[3]; }
          float getFlashbangBillboardMaxHoldTime() const  /* RECON: unverified */ { return m_flashbang[4]; }
          float getFlashbangBillboardMinHealTime() const  /* RECON: unverified */ { return m_flashbang[5]; }
          float getFlashbangBillboardMaxHealTime() const  /* RECON: unverified */ { return m_flashbang[6]; }
          float getFlashbangAdditiveGlowMinAlpha() const    /* RECON: unverified */ { return m_flashbang[7]; }
          float getFlashbangAdditiveGlowMaxAlpha() const    /* RECON: unverified */ { return m_flashbang[8]; }
          float getFlashbangAdditiveGlowMaxRampTime() const /* RECON: unverified */ { return m_flashbang[9]; }
          float getFlashbangAdditiveGlowMinHoldTime() const /* RECON: unverified */ { return m_flashbang[10]; }
          float getFlashbangAdditiveGlowMaxHoldTime() const /* RECON: unverified */ { return m_flashbang[11]; }
          float getFlashbangAdditiveGlowMinHealTime() const /* RECON: unverified */ { return m_flashbang[12]; }
          float getFlashbangAdditiveGlowMaxHealTime() const /* RECON: unverified */ { return m_flashbang[13]; }
          float getFlashbangMotionBlurMinAlpha() const    /* RECON: unverified */ { return m_flashbang[14]; }
          float getFlashbangMotionBlurMaxAlpha() const    /* RECON: unverified */ { return m_flashbang[15]; }
          float getFlashbangMotionBlurMaxRampTime() const /* RECON: unverified */ { return m_flashbang[16]; }
          float getFlashbangMotionBlurMinHoldTime() const /* RECON: unverified */ { return m_flashbang[17]; }
          float getFlashbangMotionBlurMaxHoldTime() const /* RECON: unverified */ { return m_flashbang[18]; }
          float getFlashbangMotionBlurMinHealTime() const /* RECON: unverified */ { return m_flashbang[19]; }
          float getFlashbangMotionBlurMaxHealTime() const /* RECON: unverified */ { return m_flashbang[20]; }

  protected:
            volatile int   m_refCount;                       
            std::string m_endEffectName;            
            IObjectTemplate* m_endEffect;           
            std::string m_waterEndEffectName;         
            IObjectTemplate* m_waterEndEffect;        
            bool  m_playMaterialEffectAtSurface;    
            int   m_explosionMaterial;              
            float m_explosionForce;                 
            float m_explosionYMod;                  
            float m_explosionRadius;                
            float m_explosionInnerConeRadius;       
            float m_flashbangRadiusWithNightVision; 
            float m_explosionSoldierLineOfSight;    
            float m_explosionSoldierLineOfSightTimer;     
            float m_explosionSoldierLineOfSightHealRate;  
            float m_explosionLineOfSightMinimumDamage;    
            float m_explosionConeAngle;             
            float m_explosionDamage;                
           
            float m_maxDepthForExplosion;           
            float m_triggerRadius;                  
            float m_detonateDistanceToTarget;       
            float m_minDetonationSpeed;             
            float m_detectionRadius;                
            bool  m_radiusDetonateWithAirVehicles;  
            bool  m_showMineIndicationIcon;         
            bool  m_useMMOnEndEffect;               
                                             
            float m_triggerVictimMinSpeed;  
            int   m_radiusTriggerType;              
                                             
            bool  m_detonateOnWaterCollision;       
            bool  m_useCollisionNormal;             
                                             
            float m_effectRotation[3];              
                                             
            float m_triggerAngle;  
            float m_triggerTime;  
           
           
            float m_flashbang[21];
           
           
            bool  m_allowFriendlyFireDetonation;  
            float m_timeUntilCanDetonate;           
};

 
 
 
class ReplenishDetonationCompTemplate : public DefaultDetonationCompTemplate
{ public:
    ReplenishDetonationCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int);
    virtual bool  makeScript(io::IStream*);

     
     
    void setReplenishingStrength(float value) /* RECON: unverified */ { m_replenishingStrength = value; }
    float getReplenishingStrength() const /* RECON: unverified */ { return m_replenishingStrength; }
    void setReplenishingType(ReplenishingType value) /* RECON: unverified */ { m_replenishingType = value; }
    ReplenishingType getReplenishingType() const /* RECON: unverified */ { return m_replenishingType; }

protected:
     
     
    volatile int m_refCount;
    float m_replenishingStrength;
    ReplenishingType m_replenishingType;
};

 
class DefaultFollowCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable         
{
public:
    BF2_PROJECTILE_COMP_TEMPLATE(DefaultFollowCompTemplate);
    DefaultFollowCompTemplate();

    void setMaxYaw(float value) /* RECON: unverified */ { m_maxYaw = value; }
    float getMaxYaw() const /* RECON: unverified */ { return m_maxYaw; }
    void setMaxPitch(float value) /* RECON: unverified */ { m_maxPitch = value; }
    float getMaxPitch() const /* RECON: unverified */ { return m_maxPitch; }
    void setChangeYaw(float value) /* RECON: unverified */ { m_changeYaw = value; }
    float getChangeYaw() const /* RECON: unverified */ { return m_changeYaw; }
    void setChangePitch(float value) /* RECON: unverified */ { m_changePitch = value; }
    float getChangePitch() const /* RECON: unverified */ { return m_changePitch; }
    void setMinDist(float value) /* RECON: unverified */ { m_minDist = value; }
    float getMinDist() const /* RECON: unverified */ { return m_minDist; }

private:
      volatile int m_refCount;
      float m_maxYaw;
      float m_maxPitch;
      float m_changeYaw;
      float m_changePitch;
      float m_minDist;
};

class DefaultPenetrateCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable      
{ public: BF2_PROJECTILE_COMP_TEMPLATE(DefaultPenetrateCompTemplate);
          DefaultPenetrateCompTemplate();

           
           
           
           
          bool getCanPenetrateSolid() const /* RECON: unverified */ { return m_canPenetrateSolid; }
          bool getCanPenetrateWater() const /* RECON: unverified */ { return m_canPenetrateWater; }

          void setAllowSolidPenetration(bool value) /* RECON: unverified */ { m_canPenetrateSolid = value; }
          bool getAllowSolidPenetration() const /* RECON: unverified */ { return m_canPenetrateSolid; }
          void setAllowLiquidPenetration(bool value) /* RECON: unverified */ { m_canPenetrateWater = value; }
          bool getAllowLiquidPenetration() const /* RECON: unverified */ { return m_canPenetrateWater; }

           
           
           
          void setNeverPenetrate(bool) /* RECON: unverified */ {}
          bool getNeverPenetrate() const /* RECON: unverified */ { return true; }

  protected:
            int  m_refCount;
            bool m_canPenetrateSolid;
            bool m_canPenetrateWater;
};

class DefaultProjectileSoundCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable   
{
public:
    BF2_PROJECTILE_COMP_TEMPLATE(DefaultProjectileSoundCompTemplate);
    DefaultProjectileSoundCompTemplate();

     
     
    void initTemplates(SimpleObjectTemplate*, unsigned int);

protected:
      volatile int m_refCount;
};

class DefaultRicochetCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable       
{ public: BF2_PROJECTILE_COMP_TEMPLATE(DefaultRicochetCompTemplate);
          DefaultRicochetCompTemplate();
           
           
           
  protected:
            volatile int m_refCount;
};

 
 
 
class FixedTargetCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable           
{
public:
    BF2_PROJECTILE_COMP_TEMPLATE(FixedTargetCompTemplate);
    FixedTargetCompTemplate();

    void setTrackingDelay(float seconds);

    TargetType getTargetType() const       /* RECON: unverified */ { return m_targetType; }
    float getTrackingDelay() const         /* RECON: unverified */ { return m_trackingDelay; }
    int getTrackingDelayTick() const       /* RECON: unverified */ { return m_trackingDelayTick; }

     
     
     
    void setTargetType(TargetType type)     /* RECON: unverified */ { m_targetType = type; }

private:
      volatile int        m_refCount;           
      TargetType m_targetType;         
      float      m_trackingDelay;      
      int        m_trackingDelayTick;  
};

 
 
class PreDestinedFollowCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable     
{
public:
    BF2_PROJECTILE_COMP_TEMPLATE(PreDestinedFollowCompTemplate);
    PreDestinedFollowCompTemplate();

private:
      volatile int m_refCount;
};

class SeekClosestTargetCompTemplate : public IProjectileCompTemplate, public io::IConsoleSaveable     
{
public:
    BF2_PROJECTILE_COMP_TEMPLATE(SeekClosestTargetCompTemplate);
    SeekClosestTargetCompTemplate();

    void setTrackingDelay(float seconds);
    void setReLockDelay(float seconds);
    void setMaxAngleLock(float degrees);

     
     
    float getMaxAngleLock() const;
     
    float getMaxTargetAngle() const /* RECON: unverified */ { return m_maxAngleLock; }

     
     
     
    float getMaxTargetDistance() const /* RECON: unverified */ { return m_maxTargetDistance; }
    TargetType getTargetType() const /* RECON: unverified */ { return m_targetType; }
    float getTrackingDelay() const /* RECON: unverified */ { return m_trackingDelay; }
    int getTrackingDelayTick() const /* RECON: unverified */ { return m_trackingDelayTick; }
    float getReLockDelay() const /* RECON: unverified */ { return m_reLockDelay; }
    int getReLockDelayTick() const /* RECON: unverified */ { return m_reLockDelayTick; }
    float getDirectionBonus() const /* RECON: unverified */ { return m_directionBonus; }

    void setMaxTargetDistance(float value) /* RECON: unverified */ { m_maxTargetDistance = value; }
    void setTargetType(TargetType value) /* RECON: unverified */ { m_targetType = value; }
    void setDirectionBonus(float value) /* RECON: unverified */ { m_directionBonus = value; }

private:
      volatile int m_refCount;
      float m_maxAngleLock;           
      float m_maxTargetDistance;
      TargetType m_targetType;
      float m_trackingDelay;
      int m_trackingDelayTick;        
      float m_reLockDelay;
      int m_reLockDelayTick;          
      float m_directionBonus;
};

}  
}  
}  

#endif  
