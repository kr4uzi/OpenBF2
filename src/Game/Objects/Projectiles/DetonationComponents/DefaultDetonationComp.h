#line 1 "Game/Objects/Projectiles/DetonationComponents/DefaultDetonationComp.h"
 
 
 
 

#ifndef GAME_OBJECTS_PROJECTILES_DETONATIONCOMPONENTS_DEFAULTDETONATIONCOMP_H
#define GAME_OBJECTS_PROJECTILES_DETONATIONCOMPONENTS_DEFAULTDETONATIONCOMP_H

#include "../GenericProjectile.h"       
#include "../../WeaponComp.h"           
#include "../../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
namespace world {

class DefaultDetonationCompTemplate;
class IObject;
class IObjectTemplate;

class DefaultDetonationComp : public ProjectileComp, public IProjectileDetonationComp
{
public:
    explicit DefaultDetonationComp(DefaultDetonationCompTemplate* objectTemplate);
    virtual ~DefaultDetonationComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool hasUpdate() const;
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual void activate();

    virtual void detonate(IObject* source, int collisionType, Vec3 position,
                          unsigned int tick, Vec3 normal,
                          CollisionFaceInfo* face);
    virtual void setTargetObject(IObject* target);
    virtual bool getDetonate() const;
    virtual void setDetonate(bool value);
    virtual bool getPlayMaterialEffectAtSurface() const;
    virtual bool hasExplosion() const;
    virtual int  getExplosionMaterial() const;
    virtual float getExplosionRadius() const;
    virtual float getExplosionInnerConeRadius() const;

     
     
     
    float getFlashbangRadiusWithNightVision() const;
    float getFlashbangBillboardMinAlpha() const;
    float getFlashbangBillboardMaxAlpha() const;
    float getFlashbangBillboardMaxRampTime() const;
    float getFlashbangBillboardMinHoldTime() const;
    float getFlashbangBillboardMaxHoldTime() const;
    float getFlashbangBillboardMinHealTime() const;
    float getFlashbangBillboardMaxHealTime() const;
    float getFlashbangAdditiveGlowMinAlpha() const;
    float getFlashbangAdditiveGlowMaxAlpha() const;
    float getFlashbangAdditiveGlowMaxRampTime() const;
    float getFlashbangAdditiveGlowMinHoldTime() const;
    float getFlashbangAdditiveGlowMaxHoldTime() const;
    float getFlashbangAdditiveGlowMinHealTime() const;
    float getFlashbangAdditiveGlowMaxHealTime() const;
    float getFlashbangMotionBlurMinAlpha() const;
    float getFlashbangMotionBlurMaxAlpha() const;
    float getFlashbangMotionBlurMaxRampTime() const;
    float getFlashbangMotionBlurMinHoldTime() const;
    float getFlashbangMotionBlurMaxHoldTime() const;
    float getFlashbangMotionBlurMinHealTime() const;
    float getFlashbangMotionBlurMaxHealTime() const;

    float getExplosionSoldierLineOfSight() const;
    float getExplosionSoldierLineOfSightTimer() const;
    float getExplosionSoldierLineOfSightHealRate() const;
    float getExplosionLineOfSightMinimumDamage() const;
    float getExplosionConeAngle() const;
    float getExplosionYMod() const;
    float getExplosionForce() const;
    float getExplosionDamage() const;
    float getDetectionRadius() const;
    bool  getShowMineIndicationIcon() const;
    int   getRadiusTriggerType() const;
    IObjectTemplate* getEndEffect() const;
     
     
    float getTimeUntilCanDetonate() const;

protected:
     
     
     
    virtual bool checkIfObjectCanTrigger(IObject* candidate);

private:
     
     
    void playDetonationEffect(IObjectTemplate* effect, Vec3 position, Vec3 rotation,
                              IPlayer* player, int material);

      volatile int m_refCount;
      DefaultDetonationCompTemplate* m_template;
      bool m_detonate;             
     
     
      WeakPtr<IObject> m_targetHandle;
     
     
     
      float m_pollTimer;
      float m_float28;             
      bool m_byte2C;               
      float m_timeUntilCanDetonate;    
};

}  
}  
}  

#endif  
