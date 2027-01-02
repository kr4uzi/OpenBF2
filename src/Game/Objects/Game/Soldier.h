/* RECON: partial */ #line 1 "Game/Objects/Game/Soldier.h"
 
 

#ifndef GAME_OBJECTS_GAME_SOLDIER_H      
#define GAME_OBJECTS_GAME_SOLDIER_H
#include "../../../Platform/X87Compat.h"

#include <list>
#include <map>
#include <string>
#include <vector>

#include "../Base/Bundle.h"
#include "../ISoldier.h"
#include "../IItemContainerObject.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "PlayerControlObject.h"     

namespace dice {

 
 
 
namespace anim { class IAnimationSystem; class RagDoll; class Skeleton; }

namespace hfe {

class Player;
class ServerGameLogic;
class SoldierSound;           
class ISound;
class SoldierNetworkable;     
namespace geom { class NametagManager; }    

namespace world {

class SoldierTemplate;
class ICameraObject;


class Soldier : public Bundle,
                public IPlayerControlObject,
                public IItemContainerObject,
                public ISoldier
{
public:
    explicit Soldier(const SoldierTemplate* objectTemplate);
    virtual ~Soldier();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

     
    virtual void init();                                        
    virtual void disableCachedObject();                         
    virtual void enableCachedObject();                          
    virtual void destroy(bool force);                           
    virtual void handleVisualUpdate(float, float);              
    virtual void handleFrameUpdate(float);  
    virtual void handleUpdate(float, unsigned int);             
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual void removeChild(IObject* child);                   
     
     
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
     
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
                                                                
    virtual void initNetworkableComp();                         

     
    virtual IPlayer* getOccupingPlayer() const;       
    virtual bool isOccupied() const;                  
     
    virtual bool enter(IPlayer* player);              
    virtual void exit();                              
    virtual void exitPlayer();                        
    virtual void onEnter(IObject* entering);          
    virtual void onExit();                            
    virtual int  getPcoId() const;                    
    virtual void setPcoId(int);                       
    virtual std::map<int, ICameraObject*>* getCameras();         
    virtual std::map<int, ICameraObject*>* getOwnCameras();      
    virtual void nextCamera();                        
    virtual ICameraObject* getActiveCamera();         
    virtual void setActiveCamera(int);                
    virtual std::map<int, IPlayerControlObject*>* getPcos();     
    virtual const std::vector<int>* getPcoPosId();    
    virtual void addWeapon(IObject* weapon);          
    virtual void* getWeapons();                       
    virtual void setActiveWeapon(IObject*, int);      
    virtual IObject* getActiveWeapon(int) const;      
    virtual void* getWeapons(int);                    
    virtual IObject* getUsedVehicle() const;          
    virtual int  getActiveItemIndex();                
    virtual void toggleOnWeaponLock(IObject*);        
    virtual int  getSubPos();                         
    virtual int  getSonarPos();                       
    virtual int  getArtPos();                         
    virtual void setTeam(int team);                   
    virtual int  getTeam();                           
    virtual void setDefaultTeam(int);                 
    virtual void addPlayerInputObject(IObject*);      
    virtual void removePlayerInputObject(IObject*);   
    virtual void setTimeToLiveUnused(float);          
    virtual void setObjectSpawnerId(int);             
    virtual int  getObjectSpawnerId() const;          
    virtual void setObjectSpawnerHolding(bool);       
    virtual bool getObjectSpawnerHolding() const;     
    virtual const Vec3& getNameTagOffset();           
    virtual const Vec3& getRidingWithOffset();        
    virtual float getRidingWithDistMod();             
    virtual void addVehicleMod(VehicleMod);           
    virtual void removeVehicleMod(VehicleMod);        
    virtual int  getVehicleMod(VehicleMod);           
    virtual const std::string& getSoundFilter() const;           
    virtual float getShakeFactor() const;             
    virtual bool getIsSprinting() const;              
    virtual void setIsSprinting(bool);                
    virtual float getSprintStamina() const;           
    virtual void setSprintStamina(float);             
    virtual void setSprintStaminaDissipationFactor(float);       
    virtual float getSprintFactor();                  
    virtual void increaseSoldierCameraTransformation(float, float);   
    virtual int  getAmmoStatus();                     
    virtual void setAmmoStatus(int);                  
    virtual bool addItem(IObject* item, int index);   
    virtual IObject* getItem(int index);              
    virtual IObject* removeItem(int index);           
    virtual IObject* removeItem(IObject* item);       
    virtual int  getItemContainerType() const;        
    virtual void handlePickupOnItem(IPlayer*, IObject*);         
    virtual void handleDropOnItem(IPlayer*, IObject*);           
    virtual bool testIfValidTransformation(SoldierPose, const Mat4&, bool);   
    virtual SoldierPose getPose() const;              
    virtual SoldierPose getRequestedPose() const;     
    virtual void setRequestedPose(SoldierPose);       
    virtual void executePoseChange();                 
    virtual bool getIsNewPoseRequested() const;       
    virtual const Vec3& getPoseCameraPosition(int) const;        
    virtual bool enableItem(char index);              
    virtual void disableItem(char index);             
    virtual bool isNotFireingOrHaveRecoil();          
    virtual int addItem(const std::string&, int);     
    virtual Kit* getKit();                            
    virtual int  getKitType() const;                  
    virtual int  getLastContactMaterial() const;      
    virtual void bulletFlyBy(IObject*, const Vec3&, const Vec3&);     
    virtual bool getIsUnderwater() const;             
    virtual bool getIsSwimming() const;               
    virtual float getNormalizedUnderwaterTime() const;           
    virtual float getSoldierRadius() const;           
    virtual float getStandingHeight() const;          
    virtual Vec3 getLowestVisiblePosition() const;               
    virtual void setLadderId(unsigned int);           
    virtual unsigned int getLadderId() const;         
    virtual void setZiplineId(unsigned int);          
    virtual unsigned int getZiplineId() const;        
    virtual void setGrapplingHookId(unsigned int);    
    virtual unsigned int getGrapplingHookId() const;  
    virtual void setReadyToClimbTime(float);          
    virtual bool applyCameraAnimation(const Mat4&, Mat4&);       
    virtual bool getIsSkyDiving() const;              
    virtual void dropWeaponFx(bool, Vec3&, int);      
    virtual float getCurrentAbility() const;          
    virtual void setCurrentAbility(float);            
    virtual bool taxAbility(float);                   
    virtual float getFireDelayAfterJump() const;      
    virtual bool getCanFireWeapon() const;            

     
    void  resetInstance();
     
     
    void  initAnimation();
    void  releaseAnimation();
    void  resetHeadMovements();
    void  disableInverseKinematic(bool);
    void  updateCameraTransformation();
    void  updateWeaponIsActiveState();
    void  updateTransformation();
    void  setLookUpDownAngle(float);
    void  setLookLeftRightAngle(float);
    ICameraObject* getSoldierCamera();
    const Mat4& getMovementMatrix();
    bool  hasHandWeaponActive();
    void  setIsSkyDiving(bool);
    IObject* getPreviousWeapon() const;
    IObject* getWeaponFromIndex(int) const;
    void  sendMessageToItem(int, TemplateMessage, IPlayer*, bool);
    void  setHitByVehicleSpeed(const Vec3&);
    void  applyExplosionForce(const Vec3&);                    
    void  wakeUpRagdoll();                                     
    void  dropHelmetFx();
    void  stopDrowningSound();
     
    void  triggerFootStepEffect(int material, int footMaterial);
    void  updateHoldBreathUnderwaterTime(float);               
    void  removeFromLadder();                                  
     
    void  handleManDownActions(TemplateMessage, IPlayer*);

    float getYawRecoil();
    float getPitchRecoil();
#if DEDICATED && !defined(_MSC_VER)
     
    float getRecoilExtended(bool pitch);
#endif
    void  setCharacterMode(int mode);
    float getSoldierSpeed(int speedState) const;
    void  resetWeaponAnimations();
     
     
    bool  pickupKit(IPlayer*, IObject*);
     
    bool  dropKit();
    void  updateSoldierPose(bool prone, bool crouch);
    void  updateSpeedState();
    void  updateSoldierSpeed(bool inAir, float forwardInput, const Vec3& forwardAxis,
                             float strafeInput, const Vec3& strafeAxis, float dt);
    void  updateSoldierSpawnPoint(SoldierPose);
    bool  soldierCanGoProne();
     
    float soldierInAirAction(const Vec3&);                     
    float getMouseSpeedMod();
     
     
    int   calcAmmoStatus();
     
    bool  isWalking() const;
    void  stopTinnitus();
    void  startManDownEffect();
    void  stopManDownEffect();
    void  removeWeapon(IObject*);
     
     
    void  say(ISound* sound, int priority);
    SoldierSound* getSoldierSound() const /* RECON: unverified */ { return m_soldierSound; }
     
     
     
    
#ifndef ENUMDEF_SkeletonRayTestPoint
#define ENUMDEF_SkeletonRayTestPoint
enum SkeletonRayTestPoint
    {
        SkeletonRayTestPointHead  = 0,                          
        SkeletonRayTestPointTorso = 1,                          
        SkeletonRayTestPointFeet  = 2                           
    };
#endif


    anim::Skeleton* getCollisionSkeleton(int);
    Vec3 getSkeletonRayTestPoint(SkeletonRayTestPoint);
    void  enableRagDoll();                                     
    bool  hasRagdollLanded() const;
    void  triggerDieAnimation();                               
    void  playDamageAnimations();
    void  reviveAnimations();
    void  updateThirdPersonAnimations(float, bool);            
    void  updateFirstPersonAnimations(float);                  
    void  updateAnimationSystems(float);                       
    void  applyAnimationsOnSkeleton(float, bool);              
    void  getPlayingAnimationInfo(float&, float&);
     
     
    void  findInverseKinamaticObject();

private:
     
      volatile int    m_refCount;                   
      const SoldierTemplate* m_soldierTemplate;       
    friend class ::dice::hfe::Player;                 
    friend class ::dice::hfe::ServerGameLogic;        
     
    void setOccupyingPlayerWeak(void* block);
     
    anim::IAnimationSystem* getAnimationSystem(int mode) const
    /* RECON: unverified */ {
        return (&m_animationSystem1P)[mode * 2];
    }

      WeakPtr<IPlayer> m_occupyingPlayerWeak; // [CHOSEN, not recovered] one pointer releases after player control map
      std::map<int, IPlayerControlObject*> m_playerControlObjects;    
      std::vector<IObject*> m_weaponVec;              
      std::vector<IObject*> m_weapons[3];             
      IObject* m_activeWeapons[3];         
      IObject* m_weapon1;                  
      IObject* m_weapon2;                  
      std::map<int, ICameraObject*> m_ownCameras;     
      bool   m_isOccupied;
      int    m_team;
      int    m_activeItemIndex;            
      std::list<IObject*> m_playerInputs;             
      Kit*   m_kit;
     
      IObject* m_kitBeingPickedUp;
     
      std::vector<IObject*> m_itemObjects;
      void*  m_usedVehicleWeak;            
     
      void*  m_refBlock1D8;
      Vec3   m_hitByVehicleSpeed;          
      unsigned int m_hitByVehicleSpeedTicks;    
      int    m_dword1EC;                   
     
     
      float  m_facingDegrees;              
     
    friend void disablePhysicsOnSoldier(IObject* object);
     
    friend class dice::hfe::SoldierNetworkable;
     
     
     
    friend class ZiplineTemplate;
     
     
    friend class Parachute;
     
     
    friend class PlayerControlObject;
     
     
    friend class Ladder;
     
     
    friend class GrapplingHookRope;
     
     
    friend class GrapplingHookRopeContainer;
     
     
    friend class GenericFireArm;
     
     
    friend class ::dice::hfe::geom::NametagManager;
     
     
    friend class ZiplineContainer;
      float  m_smoothedStrafe;             
      float  m_smoothedForward;            
      int    m_pose;                       
      int    m_requestedPose;              
      float  m_lookUpDownAngle;
      float  m_cameraPitch;                
      float  m_lookLeftRightAngle;
      float  m_cameraYaw;                  
     
      float  m_float214;                   
     
      int    m_poseInputLatch;
     
     
      ISound* m_voiceSound;                
      anim::RagDoll* m_ragDoll;            
      int    m_dword224;                   
     
      float  m_timeToEnableWeapon;         
     
      float  m_helmetTime;                 
      float  m_float230;                   
      Vec3   m_headPosition;               
      float  m_soldierLookIdleTime;
      Vec3   m_explosionForce;             
     
      float  m_explosionForceTime;         
      void*  m_animSkeleton;               
     
      anim::IAnimationSystem* m_animationSystem1P;
     
     
      anim::Skeleton* m_collisionSkeleton;
     
     
     
      anim::IAnimationSystem* m_animationSystem3P;
     
      IObject*                  m_ikObject;
      IObjectTemplateComponent* m_ikTemplateComponent;
      int    m_dword26C;                   
      int    m_dword270;                   
     
      float  m_float274;
      float  m_float278;
      bool   m_byte27C;                    
      bool   m_byte27D;                    
      bool   m_inverseKinematicDisabled;   
      bool   m_byte27F[5];                 
      int    m_characterMode;              
     
      Vec3   m_cameraSpringDisplacement;   
      float  m_yawDeltaThisTick;           
      float  m_pitchDeltaThisTick;         
      int    m_dword29C;                   
      bool   m_isSwimming;                 
     
      int    m_soldierSpeedIndex;          
     
      float  m_poseChangeProgress;         
     
      float  m_poseChangeDuration;         
      float  m_soldierSpeed;
     
     
      int    m_isManDown;
      SoldierSound* m_soldierSound;        
      bool   m_isSkyDiving;
      int    m_lastContactMaterial;
     
      int    m_medicCalled;
      float    m_float2C8;                   
                                                      
      float  m_currentAbility;             
     
     
      int    m_dword2D0;
      int    m_dword2D4;
      int    m_dword2D8;                   
      int    m_dword2DC;                   
      int    m_dword2E0;                   
      unsigned int m_ladderId;
      unsigned int m_ziplineId;            
      unsigned int m_grapplingHookId;      
      float  m_readyToClimbTime;           
     
      FireButtonState m_fireButtonState[2];    
      SprintState m_sprintState;               
     
     
      bool   m_thirdSpeedOnce;                 
      bool   m_byte315;                        
     
     
      float    m_float318;                   
      float    m_float31C[2];                
      float    m_float324;                   
      float    m_float328[2];                
      float  m_float330;                   
      float    m_float334[2];                
      Mat4   m_mat33C;                     
      bool   m_byte37C;                    
     
      bool   m_deployAnimationActive;      
      float  m_deployAnimationTimer;       
      bool   m_byte384;                    
      bool   m_byte385;                    
      int    m_dword388;                   
     
      bool   m_weaponStowed;               
      bool   m_byte38D;                    
      int    m_ammoStatus;
     
      float  m_inputSuppressTimer;         
      bool   m_byte398;                    
      bool   m_byte399;                    
      float  m_fireDelayAfterJump;         
     
     
      float  m_poseTimers[5];              
      float  m_float3B4;                   
};

 
void hackSetFov(IObject* object, float fov, bool once);

}  
}  
}  

#endif  
