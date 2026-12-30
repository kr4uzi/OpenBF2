/* RECON: partial */ #line 1 "Game/Objects/Projectiles/GenericProjectile.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_PROJECTILES_GENERICPROJECTILE_H      
#define GAME_OBJECTS_PROJECTILES_GENERICPROJECTILE_H

#include <list>
#include "../../../Platform/X87Compat.h"

#include "../Base/Bundle.h"
#include "IProjectileObject.h"
#include "../../../Sound/ISoundNode.h"
#include "../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {

class GenericProjectileNetworkable;    

namespace world {

class GenericProjectileTemplate;
class SimpleObjectTemplate;
class IObjectTemplateComponent;
class IObjectTemplate;
class IPlayer;
class ICameraObject;

#include "enumfwd/TargetType.h"


 
 
 
 
 
class IProjectileComp : public IBase
{
public:
    virtual bool hasUpdate() const = 0;                     
    virtual void updateComponent(float, unsigned int) = 0;  
    virtual void activate() = 0;                            

protected:
    virtual ~IProjectileComp() /* RECON: unverified */ {}                           
};

 
 
class IProjectileCollisionComp : public IProjectileComp
{
public:
    virtual void resetProjectile(bool) = 0;                  
    virtual void preResetProjectile(bool) = 0;               
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, int,
                                 CollisionFaceInfo*, CollisionFaceInfo*) = 0;
                                                             
    virtual int  getDefaultCollisionType(int) const = 0;     
    virtual void stick(IObject*, const Mat4&) = 0;           
    virtual void stickAbsolute(const Mat4&) = 0;             
    virtual IObject* getHostObject() const = 0;              
    virtual const Mat4& getStickTransformation() const = 0;  
    virtual bool hasCollisionEffect() const = 0;             
    virtual bool getIsBouncing() const = 0;                  
     
     
    virtual float getHealEffect(Vec3&) const = 0;            
};

 
 
 
 
class IProjectileDetonationComp : public IProjectileComp
{
public:
    virtual void detonate(IObject*, int, Vec3, unsigned int, Vec3,
                          CollisionFaceInfo*) = 0;            
    virtual void setTargetObject(IObject*) = 0;
    virtual bool getDetonate() const = 0;
    virtual void setDetonate(bool) = 0;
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
    virtual float getDetectionRadius() const = 0;
    virtual bool getShowMineIndicationIcon() const = 0;
    virtual int getRadiusTriggerType() const = 0;
    virtual IObjectTemplate* getEndEffect() const = 0;
    virtual float getTimeUntilCanDetonate() const = 0;
};

class IProjectileSoundComp : public IProjectileComp
{
public:
    virtual void initSoundComp(const SimpleObjectTemplate*) = 0;  
    virtual void reset() = 0;                                 
};

 
 
 
class IProjectileRicochetComp : public IProjectileComp
{
public:
    virtual bool ricochet(const Vec3& impactOffset,
                          const Vec3& incomingVelocity,
                          const Vec3& surfaceNormal,
                          float retainedFraction,
                          float baseProjectileDamage,
                          float sampledLifetime,
                          float& lastRicochetTime,
                          Vec3& ricochetWorldPosition,
                          float& currentDamage) = 0;           
};

 
 
 
 
class IProjectilePenetrateComp : public IProjectileComp
{
public:
    virtual bool penetrate(IObject*, const Vec3&, int, int,
                           float, float, float,
                           float&, Vec3&, float&) = 0;         
};

 
 
 
 
 
 
 
class IProjectileFollowComp : public IProjectileComp
{
public:
    virtual void setTargetObject(IObject*) = 0;               
    virtual void setDelayTick(unsigned int) = 0;              
};

 
 
 
class IProjectileSeekComp : public IProjectileComp
{
public:
    virtual void setTargetObject(IObject*, bool) = 0;         
    virtual IObject* getTargetObject() const = 0;             
    virtual int getTrackingDelayTick() const = 0;             
    virtual float getMaxTargetDistance() const = 0;           
    virtual float getMaxTargetAngle() const = 0;              
    virtual TargetType getTargetType() const = 0;             
};

// A vector member that is cleared through its components when it is constructed.
struct ClearedVec3 : public Vec3
{
    ClearedVec3() /* RECON: unverified */ { clear(&x); }

    using Vec3::operator=;

private:
    static void clear(float* v)
    /* RECON: unverified */ {
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 0.0f;
    }
};

class GenericProjectile : public Bundle,
                          public IProjectileObject,
                          public ISoundNode
{
     
     
     
     
     
    friend class ::dice::hfe::GenericProjectileNetworkable;

     
     
     
    friend class GenericProjectileTemplate;

     
     
     
    friend class FixedTargetComp;
    friend class SeekClosestTargetComp;
    friend class ReplenishCollisionComp;

public:
    explicit GenericProjectile(const GenericProjectileTemplate* objectTemplate);
                                                      
    virtual ~GenericProjectile();
     
     
    using IObject::getWeakPtr;

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

     
    virtual void init();                              
    virtual void disableCachedObject();               
    virtual void enableCachedObject();                
    virtual void destroy(bool force);                 
     
     
     
    virtual void handleVisualUpdate(float, float);    
     
     
    virtual void handleUpdate(float, unsigned int);   
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
                                                      
    virtual void initNetworkableComp();               

     
     
     
     
     
     
    virtual void initComponents();                    
     
     
    virtual void detonate(bool);                      
    virtual void resetProjectile(bool);               
     
     
    virtual void activate();                          
    virtual void initOnLaunch();                      
    virtual void postInit();                          
    virtual void useProjectileCamera();               
    virtual bool isInProjectileCamera();              
    virtual void disableProjectileCamera();           
    virtual bool getIsActive() const;                 
    virtual void setPlayer(IPlayer*);                 
     
     
     
     
    virtual IPlayer* getPlayer() const;               
    virtual void setAssistPlayers(std::list<WeakPtr<IPlayer> >);
                                                      
    virtual std::list<WeakPtr<IPlayer> >* getAssistPlayers();
                                                      
    virtual void setTeam(int);                        
    virtual int  getTeam();                           
    virtual void setLauncherWeapon(IObject*);         
    virtual IObject* getLauncherWeapon() const;       
    virtual void setLauncherVehicle(IObject*);        
    virtual IObject* getLauncherVehicle() const;      
    virtual void setStartPos(Vec3);                   
    virtual Vec3 getStartPos();                       
    virtual float getMaxTargetDistance() const;       
    virtual float getMaxTargetAngle() const;          
    virtual void setTargetObject(IObject*);           
    virtual IObject* getTargetObject();               
    virtual bool canTK();                             
    virtual bool hasCollisionEffect() const;          
    virtual float getHealEffect(Vec3&) const;         
    virtual bool hasExplosion() const;                
    virtual int  getExplosionMaterial() const;        
    virtual float getExplosionRadius() const;         
    virtual float getExplosionInnerConeRadius() const;           
    virtual float getFlashbangRadiusWithNightVision() const;     
    virtual float getExplosionSoldierLineOfSight() const;        
    virtual float getExplosionSoldierLineOfSightTimer() const;   
    virtual float getExplosionSoldierLineOfSightHealRate() const;    
    virtual float getExplosionLineOfSightMinimumDamage() const;  
    virtual float getExplosionConeAngle() const;      
    virtual float getExplosionYMod() const;           
    virtual float getExplosionForce() const;          
    virtual float getExplosionDamage() const;         
    virtual int  getExplosionType() const;            
    virtual bool getDamageMandownSoldiers() const;    
    virtual float getDamage(Vec3);                    
     
     
     
     
     
     
    virtual float getTimeToLive();                    
#if DEDICATED && !defined(_MSC_VER)
     
    float getTimeToLiveExtended();
#endif
    virtual const Mat4& getTransform();               
    virtual const Vec3* getVelocity();          
    virtual int  getTracerInterval() const;           
    virtual bool hasTracer() const;                   
    virtual void turnIntoTracer(bool);                
    virtual void setAssociatedTracer(IProjectileObject*);        
    virtual int  getDefaultCollisionType(int) const;  
     
     
    virtual bool ricochet(const Vec3&, const Vec3&, const Vec3&, float);
                                                      
    virtual float getMinDetonationSpeed() const;      
     
    virtual bool penetrate(IObject*, const Vec3&, int, int, float);
                                                      
    virtual void setUnderWater(float);                
    virtual float getUnderWater();                    
    virtual bool getPlayMaterialEffectAtSurface() const;         
    virtual float getWaterVelocityDecreaseMod() const;           
    virtual void setLastCountedHitAtTick(unsigned int);          
    virtual unsigned int getLastCountedHitAtTick();   
    virtual void setCountHit(bool);                   
    virtual bool getCountHit();                       
    virtual void setLocalPredict(bool);               
    virtual bool getLocalPredict() const;             
    virtual void setLocalPredictedProjectile(IObject*);          
    virtual IObject* getLocalPredictedProjectile() const;        
    virtual unsigned int getPlayedImpactEffectAtTick() const;    
    virtual void setPlayedImpactEffectAtTick(unsigned int);      
     
    virtual float getFlashbangBillboardMinAlpha() const;         
    virtual float getFlashbangBillboardMaxAlpha() const;         
    virtual float getFlashbangBillboardMaxRampTime() const;      
    virtual float getFlashbangBillboardMinHoldTime() const;      
    virtual float getFlashbangBillboardMaxHoldTime() const;      
    virtual float getFlashbangBillboardMinHealTime() const;      
    virtual float getFlashbangBillboardMaxHealTime() const;      
    virtual float getFlashbangAdditiveGlowMinAlpha() const;      
    virtual float getFlashbangAdditiveGlowMaxAlpha() const;      
    virtual float getFlashbangAdditiveGlowMaxRampTime() const;   
    virtual float getFlashbangAdditiveGlowMinHoldTime() const;   
    virtual float getFlashbangAdditiveGlowMaxHoldTime() const;   
    virtual float getFlashbangAdditiveGlowMinHealTime() const;   
    virtual float getFlashbangAdditiveGlowMaxHealTime() const;   
    virtual float getFlashbangMotionBlurMinAlpha() const;        
    virtual float getFlashbangMotionBlurMaxAlpha() const;        
    virtual float getFlashbangMotionBlurMaxRampTime() const;     
    virtual float getFlashbangMotionBlurMinHoldTime() const;     
    virtual float getFlashbangMotionBlurMaxHoldTime() const;     
    virtual float getFlashbangMotionBlurMinHealTime() const;     
    virtual float getFlashbangMotionBlurMaxHealTime() const;     
    virtual bool isCreatedByLocalPlayer() const;      

     
    void determineExplosionType();                    
    bool getDetonate() const;                         
    void setDetonate(bool);                           
    void updateTracer();
    void stopEffects();
    void destroyTrailEffect();
    void playTrailEffect();                           
    void startStartEffect();
    void hideProjectile();
    void sendMissileInitEvent();
    void enableProjectileCamera();
    void reduceVelocityUnderwater();
    void stick(IObject*, const Mat4&);
    void stickAbsolute(const Mat4&);
    IObject* getStickOnParent() const;
    const Mat4& getStickTransformation() const;
    bool getDetonateAfterProjectileStopped() const;
    float getDetonateAfterProjectileStoppedMinSpeed() const;
     
    float getProjectileDamage() const;
    int getTemplatePhysicsType() const;

     
     
    float getWorldLaunchTime() const /* RECON: unverified */ { return m_worldLaunchTime; }
     
     
    virtual float getVisualBoundingRadius() const;
    bool getIsTracer() const;

private:
     
     
     
     
     
     
      volatile int   m_refCount;                    
      const GenericProjectileTemplate* m_template;
     
     
     
      IProjectileCollisionComp* m_collisionComp;
      IProjectileDetonationComp* m_detonationComp;
      IProjectileSeekComp* m_seekComp;
      IProjectileFollowComp* m_followComp;
      IProjectileRicochetComp* m_ricochetComp;
      IProjectilePenetrateComp* m_penetrateComp;
      IProjectileSoundComp* m_soundComp;
      std::list<WeakPtr<IPlayer> > m_assistPlayers;    
     
      WeakPtr<IObject> m_launcherWeapon;   
      WeakPtr<IPlayer> m_player;           
      WeakPtr<IObject> m_launcherVehicle;  
      int   m_team;                        
      bool  m_isActive;                    
      bool  m_byte181;                     
      int   m_dword184;                    
      int   m_dword188;                    
      float m_exactLaunchTime;              
      float m_worldLaunchTime;              
      int   m_dword194;                    
      int   m_dword198;                    
      ClearedVec3 m_vec19C;                     
      ClearedVec3 m_startPos;                   
      float m_dword1B4;                    
      int   m_dword1B8;                    
      int   m_dword1BC;                    
      float m_damage;                      
      int   m_dword1C4;                    
      int   m_tick1C8;                     
      ClearedVec3 m_vector1CC;                  
      ClearedVec3 m_vec1D8;                     
      void* m_targetObjectWeak;            
                                                      
      ICameraObject* m_projectileCamera;   
      int   m_dword1EC;                    
      void* m_associatedTracerWeak;        
      void* m_localPredictedWeak;          
                                                      
                                                      
                                                      
      void* m_interpolationProxyWeak;      
      bool  m_byte1FC;                     
      bool  m_byte1FD;                     
      int   m_dword200;                    
      bool  m_countHit;                    
      bool  m_localPredict;                
                                                      
      bool  m_byte206;                     
                                                      
                                                      
                                                      
      unsigned int m_playedImpactEffectAtTick;
      bool  m_byte20C;                     
      ClearedVec3 m_vec210;                     
      IObject* m_trailEffectObject;         
      int   m_explosionType;               
                                                      
                                                      
      IBase* m_geometrySwap224;            
      IBase* m_geometrySwap228;            
      ClearedVec3 m_vec22C;                     

     
     
};

}  
}  
}  

#endif  
