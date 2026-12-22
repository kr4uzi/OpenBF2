/* RECON: partial */ #line 1 "Game/IGameLogic.h"
 
 
 

#ifndef GAME_IGAMELOGIC_H        
#define GAME_IGAMELOGIC_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../Core/WeakPtr.h"             

namespace dice {
namespace hfe {

 
class  EventNode;
struct TicketHistory;

#include "enumfwd/EventCategory.h"
              
                                         

#ifndef ENUMDEF_SpecialGameEventType
#define ENUMDEF_SpecialGameEventType
enum SpecialGameEventType { SGE_HitIndicator = 1 };
#endif


#ifndef ENUMDEF_BeginRoundState
#define ENUMDEF_BeginRoundState
enum BeginRoundState {};
#endif
    

 

#ifndef ENUMDEF_GameStatus
#define ENUMDEF_GameStatus
enum   GameStatus
{
    GameStatus_Playing      = 1,
    GameStatus_EndGame      = 2,
    GameStatus_PreGame      = 3,
    GameStatus_Paused       = 4,
    GameStatus_Restart      = 5,
    GameStatus_Disconnected = 6
};
#endif


namespace io { class PlayerInput; }

namespace world {
class  IArmorGLComp;
class  IObject;
class  IObjectTemplate;
class  IPlayer;
class  IProjectileObject;
class  StrategicObjectHolder;
class  CollisionFaceInfo;

#ifndef ENUMDEF_MaterialCollisionType
#define ENUMDEF_MaterialCollisionType
enum MaterialCollisionType {};
#endif
   

#ifndef ENUMDEF_TargetType
#define ENUMDEF_TargetType
enum TargetType {};
#endif
   
}

 struct Vec3; struct Vec4;      
typedef Vec3 Vec3;
typedef Vec4 Vec4;

class IGameLogic
{
public:
    virtual void  addRef() = 0;                              
    virtual int   getRef() = 0;                              
    virtual int   release() = 0;                             
    virtual void* queryInterface(unsigned int) const = 0;    

     

    virtual bool  init() = 0;                                
    virtual bool  load(const std::string& level) = 0;        
    virtual bool  unload() = 0;                              
    virtual bool  close() = 0;                               
    virtual void  update(float deltaTime) = 0;               
    virtual void  reset() = 0;                               
    virtual void  restartDemoPlayback() = 0;                 
    virtual void  runNextLevel() = 0;                        

     
     
    virtual void  setNextLevel(int) = 0;                                         
    virtual void  addPreStoredTemplate(unsigned int, unsigned int,
                                       unsigned int) = 0;                        
    virtual void  createPreStoredObjects() = 0;                                  
    virtual unsigned int getStartPreStoredNetID() const = 0;                     
    virtual unsigned int getEndPreStoredNetID() const = 0;                       
    virtual void  setTeamName(int team, const std::string&) = 0;                 
     
    virtual const std::string& getTeamName(int team) = 0;                        
    virtual int   getTeamFromName(const std::string&) = 0;                       
     
    virtual const std::string& getTeamDropVehicle(int team) const = 0;            
    virtual void  setNumDropVehiclesForTeam(int team, int n) = 0;                
    virtual int   getNumDropVehiclesForTeam(int team) = 0;                       
    virtual void  setDropVehicleDeviationRadius(int, int) = 0;                   
    virtual int   getDropVehicleDeviationRadius() = 0;                           
    virtual int   getDropVehicleDeviationMinRadius() = 0;                        
    virtual void  suicide() = 0;                                                 
     
    virtual bool  killPlayer(world::IPlayer*, bool, bool) = 0;                   
    virtual bool  reSpawnPlayer(world::IPlayer*) = 0;                            
    virtual bool  selectSpawnGroup(world::IPlayer*, int) = 0;                    
    virtual bool  selectTeam(world::IPlayer*, int) = 0;                          
    virtual bool  selectKitAndUnlockLevel(world::IPlayer*, int, int) = 0;        
    virtual bool  isLevelLoadedXP() = 0;                                         
    virtual bool  getNoVehiclesMode() = 0;                                       
    virtual void  setNoVehiclesMode(bool) = 0;                                   
    virtual void  setTicketState(unsigned int team, int) = 0;                    
    virtual int   getTicketState(unsigned int team) = 0;                         
    virtual void  setDefaultNumberOfTickets(unsigned int, unsigned int) = 0;     
    virtual unsigned int getDefaultNumberOfTickets(unsigned int) = 0;            
    virtual void  setDefaultNumberOfTicketsEx(unsigned int, unsigned int,
                                              unsigned int) = 0;                 
    virtual unsigned int getDefaultNumberOfTicketsEx(unsigned int,
                                                     unsigned int) = 0;          
    virtual void  setDefaultTimeToNextAIWave(float) = 0;                         
    virtual float getDefaultTimeToNextAIWave() = 0;                              
    virtual void  setTicketLossAtEndPerMin(float) = 0;                           
    virtual float getTicketLossAtEndPerMin() = 0;                                
    virtual void  setTicketLossPerMin(unsigned int team, float) = 0;             
    virtual float getTicketLossPerMin(unsigned int team) = 0;                    
    virtual void  setMaximumLevelViewDistance(float) = 0;                        
    virtual float getMaximumLevelViewDistance() const = 0;                       
    virtual void  setExtraUAVVehicleFlightHeight(float) = 0;                     
    virtual float getExtraUAVVehicleFlightHeight() const = 0;                    
    virtual void  setFogStartEndAndBase(const Vec4&) = 0;                        
    virtual const Vec4& getFogStartEndAndBase() const = 0;                       
    virtual void  setDefaultLevel(const std::string&) = 0;                       
    virtual const std::string& getDefaultLevel() const = 0;                      
    virtual void  refreshTriggerables() = 0;                                     
    virtual void  playEffect(Vec3, const world::IObjectTemplate*, Vec3) = 0;     
     
    virtual bool  giveDamage(world::IObject*, float, world::IPlayer*,
                             std::list<WeakPtr<world::IPlayer> >*,
                             world::IObject*, int, world::IObject*,
                             world::IObject*, Vec3, Vec3, int,
                             bool, bool, bool) = 0;                              
    virtual void  handleExplosion(Vec3, float, int, float, world::IPlayer*,
                                  world::IArmorGLComp*, int, world::IObject*,
                                  world::IObject*, float, world::IObject*,
                                  world::IObject*, float, bool, bool) = 0;       
    virtual void  handlePickup(world::IObject*, world::IPlayer*,
                               world::IObject*, bool) = 0;                       
    virtual void  handleDrop(world::IObject*, world::IPlayer*,
                             world::IObject*, bool) = 0;                         
     
     
    virtual bool  handleCollisionForProjectile(world::IObject*, world::IObject*,
                             const Vec3&, const Vec3&, const Vec3&, int, int,
                             world::CollisionFaceInfo*,
                             world::CollisionFaceInfo*) = 0;                     
    virtual bool  handleCollisionForReplenisher(bool, world::IObject*,
                             world::IObject*, const Vec3&, const Vec3&,
                             const Vec3&, int, int) = 0;                         
     
    virtual bool  handleCollisionForResurrecter(world::IObject*, world::IObject*,
                             float, float, const Vec3&, const Vec3&,
                             const Vec3&, int, int) = 0;                         
    virtual void  handleCollision(world::IObject*, world::IObject*,
                             const Vec3&, const Vec3&, const Vec3&, int, int,
                             world::CollisionFaceInfo*,
                             world::CollisionFaceInfo*) = 0;                     
     
    virtual bool  heal(world::IObject*, float, world::IPlayer*, int, int,
                       float*, bool, bool) = 0;                                  
    virtual bool  replenishAmmo(world::IObject*, float, world::IPlayer*,
                                int, int, float*, bool) = 0;                     
    virtual void  doImpact(int, int, world::MaterialCollisionType,
                           const Vec3&, const Vec3&, const Vec3&,
                           world::IObject*, world::IObject*,
                           world::IProjectileObject*,
                           world::CollisionFaceInfo*, Vec3, bool) = 0;           
     
    virtual void  playCollisionEffect(Vec3, const world::IObjectTemplate*,
                                      Vec3, Vec3) = 0;                           
     
     
    virtual const std::vector<world::IObject*>& spawnMultipleObjects(const world::IObjectTemplate*, int) = 0;  
    virtual world::IObject* spawnObject(const std::string&, Vec3, Vec3,
                                        int) = 0;                                
    virtual world::IObject* spawnObject(const world::IObjectTemplate*, Vec3,
                                        Vec3, int) = 0;                          
    virtual void  triggerSpecialGameEvent(SpecialGameEventType, void*) = 0;      
    virtual bool  remoteCommand(int, int, int, int, int) = 0;                    
    virtual void  setUseActiveCombatArea(bool) = 0;                              
    virtual bool  getUseActiveCombatArea() = 0;                                  
    virtual void  setActiveCombatArea(float, float, float, float) = 0;           
    virtual void  getActiveCombatArea(float*, float*, float*, float*) = 0;       
    virtual float getTimeUntilRestartMap() = 0;                                  

     
    virtual bool  isServer() const = 0;

    virtual void  setKit(int, int, const std::string&, const std::string&) = 0;  
    virtual world::IObjectTemplate* getKitTemplate(int, int) = 0;                
    virtual std::string getKitTemplateString(int, int) = 0;                      
    virtual std::string getSoldierSkin(int, int) = 0;                            
    virtual void* getKits() const = 0;                                           
    virtual void  checkPlayerTriggers(world::IPlayer*, world::IObject*,
                                      io::PlayerInput, bool) = 0;                

     
    virtual int   getGameStatus() = 0;

    virtual BeginRoundState getBeginRoundState() = 0;                            
    virtual void  setBeginRoundState(BeginRoundState) = 0;                       
    virtual unsigned int getNextStateChangeAtTick() = 0;                         
    virtual void  setNextStateChangeAtTick(unsigned int) = 0;                    
    virtual float getTimeToNextStateChange() = 0;                                
    virtual void  addControlPoint(world::IObject*, int) = 0;                     
     
     
    virtual std::map<unsigned int, world::IObject*>* getControlPointMap() const = 0;  
    virtual world::IObject* getControlPoint(unsigned int) = 0;                   
    virtual void  removeControlPoint(world::IObject*) = 0;                       
     
     
    virtual bool  getControlPointsInGroup(std::vector<world::IObject*>&,
                                          int group) = 0;                        
    virtual int   getNumberOfControlPointGroups() = 0;                           
    virtual void  addFlag(world::IObject*) = 0;                                  
    virtual void* getFlagMap() const = 0;                                        
    virtual void  removeFlag(world::IObject*) = 0;                               
    virtual void  addPco(world::IObject*) = 0;                                   
     
     
    virtual std::map<unsigned int, world::IObject*>* getPcoMap() const = 0;       
    virtual void  removePco(world::IObject*) = 0;                                
    virtual void  addStrategicObject(world::IObject*) = 0;                       
     
    virtual std::map<std::string, world::StrategicObjectHolder*>*
                  getStrategicObjectMap() = 0;                                   
    virtual void  removeStrategicObject(world::IObject*) = 0;                    
    virtual void  addTargetObject(world::IObject*) = 0;                          
    virtual void* getTargetObjectMap() const = 0;                                
    virtual void  removeTargetObject(world::IObject*) = 0;                       
    virtual world::IObject* getTargetObject(unsigned int) const = 0;             
    virtual world::IObject* findBestTargetObject(const Vec3&, const Vec3&,
                             world::TargetType, float, float, world::IObject*,
                             world::IObject*, float, const world::IObject*,
                             bool, bool, bool) = 0;                              
    virtual void  addRemoteControlledObject(world::IObject*) = 0;                
    virtual void* getRemoteControlledObjectMap() const = 0;                      
    virtual void  removeRemoteControlledObject(world::IObject*) = 0;             
    virtual world::IObject* getRemoteControlledObject(unsigned int) const = 0;   
    virtual void  addProjectile(world::IObject*) = 0;                            
    virtual void* getProjectileMap() const = 0;                                  
    virtual void  removeProjectile(world::IObject*) = 0;                         
    virtual void  addObjectSpawner(world::IObject*) = 0;                         
    virtual void* getObjectSpawnerMap() const = 0;                               
    virtual void  removeObjectSpawner(world::IObject*) = 0;                      
    virtual world::IObject* getObjectSpawner(unsigned int) const = 0;            
    virtual void  addSupplyDepot(world::IObject*) = 0;                           
    virtual void* getSupplyDepotMap() const = 0;                                 
    virtual void  removeSupplyDepot(world::IObject*) = 0;                        
    virtual void  setTeamLanguage(int, const std::string&) = 0;                  
     
    virtual const std::string& getTeamLanguage(int) const = 0;                   
    virtual void  setTeamFlag(int, const std::string&) = 0;                      
     
    virtual const std::string& getTeamFlag(int) const = 0;                       
    virtual void  toggleLocalFreeCamera() = 0;                                   
     
    virtual Vec3  getBeforeSpawnCameraPosition() const = 0;                      
    virtual Vec3  getBeforeSpawnCameraDirection() const = 0;                     
    virtual void  resetPlayerFreeCameraPosition(world::IPlayer*) = 0;            
     
    virtual void  togglePause() {}                                               
    virtual bool  isLevelLoaded() const = 0;                                     
    virtual void  setPause(bool) {}                                              
    virtual bool  getPause() const { return false; }                             
    virtual bool  isPrecaching() const = 0;                                      
    virtual bool  getEnableVoHelp() = 0;                                         
    virtual void  stopPlayingVoMessages() = 0;                                   
    virtual void  setSupplyDropHeight(float) = 0;                                
    virtual float getSupplyDropHeight() = 0;                                     
    virtual void  setVehicleDropHeight(float) = 0;                               
    virtual float getVehicleDropHeight() = 0;                                    
    virtual void  setSupplyDropNumSecsToLive(float) = 0;                         
    virtual float getSupplyDropNumSecsToLive() = 0;                              
    virtual void  setFeslEnvironment(int) = 0;                                   
    virtual int   getFeslEnvironment() = 0;                                      
    virtual void  storeVoipServerInfo(bool, unsigned long, unsigned short,
                                      unsigned short, int) = 0;                  
    virtual void  getVoipServerInfo(bool&, unsigned int&, unsigned short&,
                                    unsigned short&, int&) = 0;                  
    virtual void  startupVoipClient() = 0;                                       
    virtual bool  isVoipClientRunning() = 0;                                     
    virtual bool  getOutputPlayerStats() { return false; }                       
    virtual bool  getAirMouseInverted() = 0;                                     
    virtual void  setAirMouseSensitivity(float) = 0;                             
    virtual float getAirMouseSensitivity() = 0;                                  
    virtual bool  becomeSquadLeader(bool) = 0;                                   
     
     
    virtual TicketHistory& getTicketHistory() = 0;                               
    virtual void  setTicketHistory(const TicketHistory&) = 0;                    
    virtual void  setHitIndicationThreshold(float) = 0;                          
    virtual float getHitIndicationThreshold() = 0;                               
    virtual float getUAVActiveTime() const = 0;                                  
    virtual float getSatelliteScanActiveTime() const = 0;                        
    virtual float getUAVReloadTime() const = 0;                                  
    virtual float getUAVRadius() const = 0;                                      
    virtual float getSatelliteScanReloadTime() const = 0;                        
    virtual float getSatelliteScanVisibleTime() const = 0;                       
     
     
    virtual world::IObject* getGroundDecalObject() = 0;                          
     
     
    virtual void  noVehiclesOmit(std::string) = 0;                               
    virtual bool  isOmitted(std::string) = 0;                                    
    virtual void  AddInvalidDropVehicleObject(std::string, bool) = 0;            
    virtual std::list<std::pair<std::string, bool> >*
                  GetInvalidVehicleDropObjectList() = 0;                         
    virtual void  setDebugMissiles(int) = 0;                                     
    virtual int   getDebugMissiles() = 0;                                        
    virtual void  setDebugReplenish(int) = 0;                                    
    virtual int   getDebugReplenish() = 0;                                       

     
     
     
    virtual ~IGameLogic() /* RECON: unverified */ {}

    virtual void  setTeamDropVehicle(int, const std::string&) = 0;               
    virtual void  ClearDropVehicles() = 0;                                       
    virtual void  handleEvent(EventCategory, unsigned int, EventNode*,
                              void*) = 0;                                        
    virtual void  killAllPlayers() = 0;                                          
     
    virtual bool  preCacheSpawnedTemplates() = 0;                                
    virtual void  clearConsole() = 0;                                            
    virtual bool  loadUpdateComponents() = 0;                                    

     
    virtual bool  loadInitFile(const std::string&) = 0;                          
    virtual bool  loadAllConFiles(const std::string&) = 0;                       

    virtual void  loadVoiceMessages() = 0;                                       
    virtual bool  setCreatedOnLoadFlag() = 0;                                    
    virtual void  createSunTemplate() = 0;                                       
    virtual void  resetAllPlayers() = 0;                                         
    virtual void  resetAllObjects() = 0;                                         
     
     
};

 
extern IGameLogic* gameLogic;

 
 
IGameLogic* setGameLogic(unsigned int classId);

}  
}  

#endif  
