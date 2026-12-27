/* RECON: partial */ #line 1 "Game/Objects/Game/PlayerControlObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_PLAYERCONTROLOBJECT_H      
#define GAME_OBJECTS_GAME_PLAYERCONTROLOBJECT_H

#include <list>
#include <map>
#include <vector>

#include "../Base/Bundle.h"
#include "../PlayerControlObjectTemplate.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../IAnimatedBundle.h"  
#include "../../../IO/Input/PlayerInput.h"       

namespace dice {
namespace anim { class IAnimationSystem; }
namespace hfe {

 
 
struct FireButtonState
{
    FireButtonState() /* RECON: unverified */ { reset(); }

    void reset() /* RECON: unverified */ { m_count = 0; }

     
    int translateMessage(int message)
    /* RECON: unverified */ {
        if (message != 6)
            return message;
        const bool wasFiring = m_count > 0;
        m_count = 2;
        return wasFiring ? 8 : 7;
    }

     
    int handleUpdate()
    /* RECON: unverified */ {
        return (m_count-- == 1) ? 9 : 71;
    }

      int m_count;                          
};

struct SprintState
{
    SprintState();
    void reset();
    void setStamina(float stamina);
    void setConstants(float a, float b, float c);
    void handleTMSprint(bool arg);
    int  handleUpdate(bool disable, float sprintFactor, float dt);    
                                                      
                                                      

      float m_constant0;                    
      float m_constant1;                    
      float m_constant2;                    
      float m_staminaDissipationFactor;     
      float m_stamina;                      
      bool  m_sprintRequested;              
      bool  _byte15;                        
      bool  m_isSprinting;                  
      bool  _pad17;
};

namespace world {

class ICameraObject;
class GroundContactSound;
class Ladder;                                         

 
 

 
class PlayerControlObject : public Bundle, public IPlayerControlObject, public IAnimatedBundle
{
public:
     
    
#ifndef ENUMDEF_ExitPositionType
#define ENUMDEF_ExitPositionType
enum ExitPositionType {   };
#endif


    explicit PlayerControlObject(const PlayerControlObjectTemplate* objectTemplate);
                                                      
    virtual ~PlayerControlObject();                   

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

     
    virtual void init();                              
                                                      
                                                      
    virtual void disableCachedObject();               
    virtual void enableCachedObject();                
    virtual void destroy(bool force);                 
                                                      
    virtual float getBoundingRadiusModifier() const;  
    virtual void handleUpdate(float, unsigned int);   
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
                                                      
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);    
    virtual void initNetworkableComp();               

     
     
     
    virtual void setActiveAnimationSystem(int);               
    virtual void* getActiveAnimationSystem();                 
    virtual IPlayer* getOccupingPlayer() const;               
    virtual IObject* getOccupingObject() const;               
    virtual bool isOccupied() const;                          
    virtual bool enter(IPlayer*);                             
    virtual void exit();                                      
    virtual void exitPlayer();                                
    virtual void onEnter(IObject*);                           
    virtual void onExit();                                    
     
    void internalExit(bool byPlayer);
    virtual int  getPcoId() const;                            
    virtual void setPcoId(int);                               
    virtual std::map<int, ICameraObject*>* getCameras();      
    virtual std::map<int, ICameraObject*>* getOwnCameras();   
    virtual void nextCamera();                                
    virtual ICameraObject* getActiveCamera();                 
    ICameraObject* getNonCommanderCamera();                   
    virtual void setActiveCamera(int);                        
    virtual void addExternalCamera(ICameraObject*);           
    virtual void removeExternalCamera(ICameraObject*);        
    virtual std::map<int, IPlayerControlObject*>* getPcos();  
    virtual const std::vector<int>* getPcoPosId();            
    virtual void addPlayerInputObject(IObject*);              
    virtual void removePlayerInputObject(IObject*);           
    virtual void addWeapon(IObject*);                         
    virtual void* getWeapons();  
    virtual IObject* getActiveWeapon(int) const;              
                                                              
    virtual void* getWeapons(int);  
    virtual void setActiveWeapon(IObject*, int);              
    virtual void toggleOnWeaponLock(IObject*);                
    virtual bool checkSpecialToggle(io::PlayerInput);         
    virtual bool checkSpecialToggleLastUpdate(io::PlayerInputMap);    
    virtual bool getExitPosition(Vec3&);                      
    virtual bool _getExitPosition(Vec3&, ExitPositionType);   
    virtual bool getAltExitPosition(Vec3&);                   
    virtual int  getArtPos();                                 
                                                              
    virtual void setTeam(int);                                
    virtual int  getTeam();                                   
    virtual void setDefaultTeam(int);                         
    virtual int  getDefaultTeam();                            
    virtual void setTimeToLiveUnused(float);                  
    virtual float getTimeToLiveUnused();                      
    virtual void setObjectSpawnerId(int);                     
    virtual int  getObjectSpawnerId() const;                  
    virtual void setTimeSpawned(float);                       
    virtual float getTimeSpawned() const;                     
    virtual const Vec3& getNameTagOffset();                   
    virtual const Vec3& getRidingWithOffset();                
    virtual float getRidingWithDistMod();                     
    virtual void setObjectSpawnerHolding(bool);               
    virtual bool getObjectSpawnerHolding() const;             
    virtual bool isAllowedToExit();                           
    virtual int  getVehicleCameraShake();                     
                                                              
    virtual float getVehicleFov();                            
    virtual void addVehicleMod(VehicleMod);                   
    virtual void removeVehicleMod(VehicleMod);                
    virtual int  getVehicleMod(VehicleMod);                   
    virtual const std::string& getSoundFilter() const;        
     
    int getContactMaterial() const;
    virtual int  getCockpitLod();                             
    virtual int  getCockpitSubGeom();                         
    virtual float getShakeFactor() const;                     
    virtual bool getIsSprinting() const;                      
    virtual void setIsSprinting(bool);                        
    virtual float getSprintStamina() const;                   
    virtual void setSprintStamina(float);                     
    virtual void setSprintStaminaDissipationFactor(float);    
    virtual float getSprintFactor();                          
    virtual bool getIsUnderwater() const;                     
    virtual float getNormalizedUnderwaterTime() const;        
    virtual void setDriverDecalObject(IObject*);              
    virtual IObject* getDriverDecalObject() const;            
    virtual void addDriverDecalTransformation(const Mat4&);   
    virtual std::vector<Mat4>* getDriverDecalTransformation() const;    
    virtual int  getSpecialToggleWeaponInput() const;         
    virtual void setIsDucking(bool);                          
    virtual bool getIsDucking();                              
    virtual bool getAutoUseAbility() const;                   
    virtual bool isChildSoldierActive() const;                
    virtual bool getNeverDrawAs1p() const;                    
    virtual void removeChildVehicle(IObject*);                
    virtual int  getAmmoStatus();                             
    virtual void setAmmoStatus(int);                          
    virtual void setGiveUnmannedInput(bool);                  
    virtual void onFirstGhost();                              
                                                              
    virtual void preHandlePlayerInput(io::PlayerInput&, float) const;    
    virtual Vec3* getExitRotation();                          

     
    void reset();                                     
    void disableWeapons();                            
    void regulateInput(io::PlayerInput& input, float deltaTime) const;
    Vec3 getExitPosRayTestStart(const Vec3& exitPosition);
     
    int  calcAmmoStatus();                            
                                                      
                                                      
    void getUnmannedInput(io::PlayerInput& input);    
    void setProperKitGeometry();
    void updateAmbientSound();
    bool vehicleIsUsed() const;                       
    void enableHandleUpdate(bool enable);             
    void updateTeam();                                
    void snapWheel(IObject* object);                  
                                                      
                                                      
    void updateTimeToLiveUnused();
     
    void setPlayerOnWeapons(IPlayer* player);         
                                                      
                                                      
    void enableSpawnPoints(bool enable);              
                                                      
                                                      
    bool setListenerEnvironment(bool enable);
     
     
     
     
     
     
    void enableTargetNametags(bool enable);           
                                                      
                                                      
    void enablePlayerDecal(IPlayer* player, bool enable);    

protected:
     
      volatile int   m_refCount;                     
      const PlayerControlObjectTemplate* m_template;
      float m_handleUpdateTimeout;  
     
      bool  m_entered;  
     
      int   m_pcoId;                        
                                                      
      int*  m_occupyingPlayer;              
      int*  m_occupyingObject;              
     
     
      std::map<int, ICameraObject*> m_ownCameras;    
      int   _dword16C;                      
     
      ICameraObject* m_activeCamera;        
     
      std::map<int, IPlayerControlObject*> m_pcos;   
                                                               
                                                               
      std::map<int, IPlayerControlObject*> _map180;   
                                                               
                                                               
                                                               
      std::list<IObject*> m_playerInputObjects;      
      std::list<unsigned int> m_playerInputIds;      
      std::vector<IObject*> m_weapons;      
     
      std::vector<IObject*> m_slotWeapons[3];
      IObject* m_activeWeapons[3];          
                                                      
                                                      
      std::vector<IObject*> m_spawnPoints;  
                                                      
                                                      
      int   m_spawnGroupId;                 
      int   _dword1E0;                      
      int   m_team;                         
                                                      
      int   m_defaultTeam;                  
      float m_timeToLiveUnused;             
      float m_timeToLiveUnusedReset;  
      float m_timeSpawned;                  
      int   m_objectSpawnerId;              
      bool  m_objectSpawnerHolding;         
      float m_altExitPosition[3];           
      bool  _byte20C;                       
      int _dword210;                       
      IObject* m_seatParentObject;          
                                                      
      anim::IAnimationSystem* m_activeAnimationSystem;  
      int   _dword21C;
      int   m_vehicleMods[8];
      IObject* m_driverDecalObject;         
      std::vector<Mat4> m_driverDecalTransformations;   
     
      std::vector<unsigned int> m_driverDecalIds;
     
      bool  m_specialTogglePressed;         
      SprintState m_sprintState;            
      int   _dword278;                      
      void* m_ambientSoundFromTemplate2;    
      void* m_ambientSoundFromTemplate;     
      void* m_ambientDamagedSoundFromTemplate;    
      float m_listener3DObstruction;        
      GroundContactSound* m_groundContactSound;  
     
      bool m_isDucking;                     
      unsigned char m_unresolved291;        
      int   m_ammoStatus;  
     
      WeakPtr<world::IObject> m_driveWheelFirst;    
      WeakPtr<world::IObject> m_driveWheelSecond;   
      unsigned int m_unmannedInputTick;     
                                                      
     
     
     
     
      io::PlayerInput m_unmannedInput;
      bool m_giveUnmannedInput;             
      bool  _byte3B9;                       
      bool  m_firstGhost;                   
      char  _pad3BB;
};

 
void debug(IObject* object);
 
void damageAllAttachedSoldiers(IObject* object, float damage);

}  
}  
}  

#endif  
