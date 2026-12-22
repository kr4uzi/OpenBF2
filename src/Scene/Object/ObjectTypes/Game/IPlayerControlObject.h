/* RECON: partial */ #line 1 "Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
 
 
 
 
 

#ifndef SCENE_OBJECT_OBJECTTYPES_GAME_IPLAYERCONTROLOBJECT_H      
#define SCENE_OBJECT_OBJECTTYPES_GAME_IPLAYERCONTROLOBJECT_H

#include <map>
#include <string>        
#include <vector>

#include "../../../../Core/IBase.h"
#include "../../../../Math/Vec3.h"
#include "../../../../Math/Mat4.h"
#include "../../../../IO/Input/PlayerInput.h"       

namespace dice {
namespace hfe {


namespace world {

class IObject;
class IPlayer;
class ICameraObject;

 
 

#ifndef ENUMDEF_VehicleMod
#define ENUMDEF_VehicleMod
enum VehicleMod {   };
#endif


class IPlayerControlObject : public IBase
{
public:
    virtual IPlayer* getOccupingPlayer() const = 0;                               
    virtual IObject* getOccupingObject() const;                                   
    virtual bool isOccupied() const = 0;                                          
    virtual bool enter(IPlayer* player) = 0;                                      
    virtual void exit() = 0;                                                      
    virtual void exitPlayer() = 0;                                                
    virtual void onEnter(IObject*) = 0;                                           
    virtual void onExit() = 0;                                                    
    virtual int  getPcoId() const = 0;                                            
    virtual void setPcoId(int id) = 0;                                            
    virtual std::map<int, ICameraObject*>* getCameras() = 0;                      
    virtual std::map<int, ICameraObject*>* getOwnCameras() = 0;                   
    virtual void nextCamera() = 0;                                                
    virtual ICameraObject* getActiveCamera() = 0;                                 
    virtual void setActiveCamera(int) = 0;                                        
    virtual bool getExitPosition(Vec3& out);                                      
    virtual bool getAltExitPosition(Vec3& out);                                   
    virtual void addExternalCamera(ICameraObject* camera);                        
    virtual void removeExternalCamera(ICameraObject* camera);                     
    virtual bool canSpawn(const Mat4& transform);                                 
                                                                                  
    virtual std::map<int, IPlayerControlObject*>* getPcos() = 0;                  
    virtual const std::vector<int>* getPcoPosId() = 0;                           
    virtual void addWeapon(IObject* weapon) = 0;                                  
     
     
     
    virtual void* getWeapons() = 0;                                               
    virtual IObject* getActiveWeapon(int) const = 0;                              
     
     
     
    virtual void* getWeapons(int) = 0;                                             
    virtual void setActiveWeapon(IObject* weapon, int) = 0;                       
    virtual void toggleOnWeaponLock(IObject*) = 0;                                
    virtual int  getArtPos() = 0;                                                 
    virtual bool checkSpecialToggle(io::PlayerInput input);                       
    virtual bool checkSpecialToggleLastUpdate(io::PlayerInputMap map);            
                                                                                  
                                                                                  
                                                                                  
                                                                                  
    virtual void setTeam(int team) = 0;                                           
    virtual void setDefaultTeam(int team) = 0;                                    
    virtual int  getDefaultTeam();                                                
    virtual int  getTeam() = 0;                                                   
    virtual float getTimeToLiveUnused();                                          
    virtual void setTimeToLiveUnused(float t) = 0;                                
    virtual bool isAllowedToExit();                                               
    virtual void addPlayerInputObject(IObject*) = 0;                              
    virtual void removePlayerInputObject(IObject*) = 0;                           
    virtual void setTimeSpawned(float t);                                         
    virtual float getTimeSpawned() const;                                         
    virtual void setObjectSpawnerId(int id) = 0;                                  
    virtual int  getObjectSpawnerId() const = 0;                                  
    virtual void setObjectSpawnerHolding(bool holding) = 0;                       
    virtual bool getObjectSpawnerHolding() const = 0;                             
    virtual const Vec3& getNameTagOffset() = 0;                                   
    virtual const Vec3& getRidingWithOffset() = 0;                                
    virtual float getRidingWithDistMod() = 0;                                     
    virtual int  getVehicleCameraShake();                                         
    virtual float getVehicleFov();                                                
    virtual void addVehicleMod(VehicleMod mod) = 0;                               
    virtual void removeVehicleMod(VehicleMod mod) = 0;                            
    virtual int  getVehicleMod(VehicleMod mod) = 0;                               
    virtual const std::string& getSoundFilter() const = 0;  
    virtual int  getCockpitLod();                                                 
    virtual int  getCockpitSubGeom();                                             
    virtual float getShakeFactor() const = 0;                                     
    virtual bool getIsSprinting() const = 0;                                      
    virtual void setIsSprinting(bool);                                            
    virtual float getSprintStamina() const = 0;                                   
    virtual void setSprintStamina(float) = 0;                                     
    virtual void setSprintStaminaDissipationFactor(float) = 0;                    
    virtual float getSprintFactor() = 0;                                          
    virtual bool getIsUnderwater() const = 0;                                     
    virtual float getNormalizedUnderwaterTime() const = 0;                        
    virtual void setDriverDecalObject(IObject*);                                  
    virtual IObject* getDriverDecalObject() const;                                
    virtual void addDriverDecalTransformation(const Mat4&);                       
    virtual std::vector<Mat4>* getDriverDecalTransformations() const;             
                                                                                  
    virtual int  getSpecialToggleWeaponInput() const;                             
    virtual void setIsDucking(bool);                                              
    virtual bool getIsDucking();                                                  
    virtual bool getAutoUseAbility() const;                                       
    virtual bool applyCameraAnimation(const Mat4& in, Mat4& out);                 
                                                                                  
    virtual bool allowEnterOtherVehicle();                                        
                                                                                  
    virtual bool isChildSoldierActive() const;                                    
    virtual bool getNeverDrawAs1p() const;                                        
    virtual void removeChildVehicle(IObject*);                                    
    virtual int  getAmmoStatus();                                                 
    virtual void setAmmoStatus(int);                                              
    virtual void onFirstGhost();                                                  
    virtual void setGiveUnmannedInput(bool);                                      
    virtual void preHandlePlayerInput(io::PlayerInput& input, float dt) const;    

protected:
    ~IPlayerControlObject() /* RECON: unverified */ {}                        
};

}  
}  
}  

#endif  
