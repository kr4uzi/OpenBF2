/* RECON: partial */ #line 1 "Game/Objects/Projectiles/IProjectileObject.h"
 
 
 
 
#ifndef GAME_OBJECTS_PROJECTILES_IPROJECTILEOBJECT_H
#define GAME_OBJECTS_PROJECTILES_IPROJECTILEOBJECT_H

#include "../../../Core/IBase.h"
#include "../../../Core/WeakPtr.h"
#include "../../../Core/Debug.h"
#include "../../../Math/Vec3.h"
#include <list>

namespace dice { namespace hfe { namespace world {
class IObject;
class IPlayer;

class IProjectileObject : public IBase
{
public:
    IProjectileObject();
    virtual ~IProjectileObject();                           
    WeakPtr<IProjectileObject> getWeakPtr();                 

    virtual void detonate(bool) = 0;                        
    virtual void resetProjectile(bool) = 0;
    virtual void activate() = 0;
    virtual void initOnLaunch() = 0;
    virtual void postInit() = 0;
    virtual bool getIsActive() const = 0;
     
    virtual void setLauncherWeapon(IObject*);
    virtual IObject* getLauncherWeapon() const;
    virtual void useProjectileCamera() = 0;                  
    virtual bool isInProjectileCamera() = 0;
    virtual void disableProjectileCamera() = 0;
    virtual bool isCreatedByLocalPlayer() const = 0;
    virtual void setLauncherVehicle(IObject*) = 0;
    virtual IObject* getLauncherVehicle() const = 0;
    virtual void setPlayer(IPlayer*) = 0;
    virtual IPlayer* getPlayer() const = 0;
    virtual void setAssistPlayers(std::list<WeakPtr<IPlayer> >) = 0;
    virtual std::list<WeakPtr<IPlayer> >* getAssistPlayers() = 0;
    virtual void setTeam(int) = 0;
    virtual int getTeam() = 0;
    virtual void setStartPos(Vec3) = 0;
    virtual Vec3 getStartPos() = 0;
    virtual bool canTK() = 0;
    virtual bool hasCollisionEffect() const = 0;
    virtual float getHealEffect(Vec3&) const = 0;
    virtual bool getPlayMaterialEffectAtSurface() const = 0;
    virtual bool hasExplosion() const = 0;                   
    virtual int getExplosionMaterial() const = 0;
    virtual float getExplosionRadius() const = 0;
    virtual float getExplosionInnerConeRadius() const = 0;
    virtual float getFlashbangRadiusWithNightVision() const = 0;
    virtual float getExplosionSoldierLineOfSight() const = 0;
    virtual float getExplosionSoldierLineOfSightTimer() const = 0;
    virtual float getExplosionSoldierLineOfSightHealRate() const = 0;
    virtual float getExplosionLineOfSightMinimumDamage() const = 0;
    virtual float getExplosionConeAngle() const = 0;
    virtual float getExplosionYMod() const = 0;
    virtual float getExplosionForce() const = 0;
    virtual float getExplosionDamage() const = 0;
    virtual int getExplosionType() const = 0;
    virtual float getTimeToLive() = 0;
    virtual float getDamage(Vec3) = 0;
    virtual bool getDamageMandownSoldiers() const = 0;
    virtual void setTargetObject(IObject*) = 0;
    virtual IObject* getTargetObject() = 0;
     
    virtual float getDecalSizeModifier() const { return 1.0f; }  
    virtual int getTracerInterval() const = 0;
    virtual bool hasTracer() const = 0;
    virtual void turnIntoTracer(bool) = 0;
     
    virtual void setAssociatedTracer(IProjectileObject*);
    virtual float getMaxTargetDistance() const;
    virtual float getMaxTargetAngle() const;
    virtual int getDefaultCollisionType(int) const = 0;       
    virtual bool ricochet(const Vec3&, const Vec3&, const Vec3&, float) = 0;
    virtual float getMinDetonationSpeed() const = 0;
    virtual bool penetrate(IObject*, const Vec3&, int, int, float) = 0;
    virtual float getUnderWater() = 0;
    virtual void setLastCountedHitAtTick(unsigned int) = 0;
    virtual unsigned int getLastCountedHitAtTick() = 0;
    virtual void setCountHit(bool) = 0;
    virtual bool getCountHit() = 0;
    virtual void setLocalPredict(bool) = 0;
    virtual bool getLocalPredict() const = 0;
    virtual void setLocalPredictedProjectile(IObject*) = 0;
    virtual IObject* getLocalPredictedProjectile() const = 0;
     
    virtual unsigned int getPlayedImpactEffectAtTick() const { return 0; }  
    virtual void setPlayedImpactEffectAtTick(unsigned int) {}
    virtual void setUnderWater(float) = 0;
    virtual float getWaterVelocityDecreaseMod() const = 0;
    virtual float getFlashbangBillboardMinAlpha() const = 0;
    virtual float getFlashbangBillboardMaxAlpha() const = 0;
    virtual float getFlashbangBillboardMaxRampTime() const = 0;
    virtual float getFlashbangBillboardMinHoldTime() const = 0;
    virtual float getFlashbangBillboardMaxHoldTime() const = 0;
    virtual float getFlashbangBillboardMinHealTime() const = 0;
    virtual float getFlashbangBillboardMaxHealTime() const = 0;
    virtual float getFlashbangAdditiveGlowMinAlpha() const = 0;
    virtual float getFlashbangAdditiveGlowMaxAlpha() const = 0;
    virtual float getFlashbangAdditiveGlowMaxRampTime() const = 0;
    virtual float getFlashbangAdditiveGlowMinHoldTime() const = 0;
    virtual float getFlashbangAdditiveGlowMaxHoldTime() const = 0;
    virtual float getFlashbangAdditiveGlowMinHealTime() const = 0;
    virtual float getFlashbangAdditiveGlowMaxHealTime() const = 0;
    virtual float getFlashbangMotionBlurMinAlpha() const = 0;
    virtual float getFlashbangMotionBlurMaxAlpha() const = 0;
    virtual float getFlashbangMotionBlurMaxRampTime() const = 0;
    virtual float getFlashbangMotionBlurMinHoldTime() const = 0;
    virtual float getFlashbangMotionBlurMaxHoldTime() const = 0;
    virtual float getFlashbangMotionBlurMinHealTime() const = 0;
    virtual float getFlashbangMotionBlurMaxHealTime() const = 0;  

      WeakPtr<IProjectileObject>::Ctrl* m_weakControl;
};

inline float IProjectileObject::getMaxTargetAngle() const
{
    Debug(DebugTypeError, "Scene/Object/ObjectTypes/Game/Weapons/IProjectileObject.h", 147, "") << "Virtual impl";
    return 0.0f;
}

inline float IProjectileObject::getMaxTargetDistance() const
/* RECON: different 33:15908 */ {
    Debug(DebugTypeError, "Scene/Object/ObjectTypes/Game/Weapons/IProjectileObject.h", 146, "") << "Virtual impl";
    return 0.0f;
}

inline void IProjectileObject::setAssociatedTracer(IProjectileObject*)
/* RECON: different 33:43228 */ {
    Debug(DebugTypeError, "Scene/Object/ObjectTypes/Game/Weapons/IProjectileObject.h", 144, "") << "Virtual impl";
}

inline IObject* IProjectileObject::getLauncherWeapon() const
/* RECON: different 33:28765 */ {
    Debug(DebugTypeError, "Scene/Object/ObjectTypes/Game/Weapons/IProjectileObject.h", 87, "") << "Virtual impl";
    return 0;
}

inline void IProjectileObject::setLauncherWeapon(IObject*)
{
    Debug(DebugTypeError, "Scene/Object/ObjectTypes/Game/Weapons/IProjectileObject.h", 86, "") << "Virtual impl";
}
} } }
#endif
