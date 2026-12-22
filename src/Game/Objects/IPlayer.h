#line 1 "Game/Objects/IPlayer.h"
 
 
 

#ifndef GAME_OBJECTS_IPLAYER_H      
#define GAME_OBJECTS_IPLAYER_H

#include <map>
#include <string>
#include <vector>

#include "../../Core/IBase.h"
#include "../../Core/WeakPtr.h"
#include "../../Core/Flag32Bits.h"
#include "../../Math/Vec3.h"
#include "../../IO/Input/PlayerInput.h"       

namespace dice {
namespace hfe {

class ActionBuffer;                                   
namespace io {
    class PlayerInput;                                
    class BitStream;
    class INetworkable;
}

namespace world {

class IObject;
class IObjectTemplate;
class ICameraObject;
class PlayerScoreData;                                

#include "enumfwd/UpdateFreqencyType.h"
                        

#ifndef ENUMFWD_PlayerVotingStatus
#define ENUMFWD_PlayerVotingStatus
enum PlayerVotingStatus {};
#endif
                        

class IPlayer : public IBase
{
public:
    IPlayer();                                        
     
    virtual unsigned int getClassID() const = 0;                                     
    virtual ~IPlayer();                                                              
    virtual WeakPtr<IPlayer> getWeakPtr();                                           
    virtual void  setName(const std::string& name) = 0;                              
    virtual const std::string& getName() const = 0;                                  
    virtual void  setFlags(const Flag32Bits<IPlayer>& flags) = 0;                    
    virtual bool  testFlags(const Flag32Bits<IPlayer>& flags) const = 0;             
    virtual void  handleUpdate(float dt, unsigned int) = 0;                          
    virtual void  handleFrameUpdate(float dt) = 0;                                   
    virtual UpdateFreqencyType getUpdateFrequencyType() const = 0;                   
    virtual void  setUpdateFrequencyType(UpdateFreqencyType type) = 0;               
    virtual void  handleInput(io::PlayerInput& input, float dt, unsigned int) = 0;   
    virtual void  getAutoInput(io::PlayerInput& out, bool) = 0;                      
    virtual IObject* getVehicle() const = 0;                                         
     
    virtual bool  setVehicle(IObject* vehicle, int seat) = 0;                        
    virtual int   getInputId() const = 0;                                            
    virtual int   getId() const = 0;                                                 
    virtual void  setIsRemote(bool remote);                                          
    virtual bool  getIsRemote() const;                                               
    virtual void  setIsAIPlayer(bool ai);                                            
    virtual bool  getIsAIPlayer() const;                                             
    virtual void  setIsAlive(bool alive) = 0;                                        
    virtual bool  getIsAlive() const = 0;                                            
    virtual void  setSuicide(bool) = 0;                                              
    virtual bool  getSuicide() const = 0;                                            
    virtual bool  getIsConnected() const = 0;                                        
    virtual void  setIsConnected(bool) = 0;                                          
    virtual float getCrossHairFadeValue() const = 0;                                 
    virtual void  setViewDistance(float) = 0;                                        
    virtual float getViewDistance() const = 0;                                       
    virtual void  setFov(float fov, float time) = 0;                                 
    virtual float getFov() const = 0;                                                
    virtual float getEndFov() const = 0;                                             
    virtual ActionBuffer* getActionBuffer() = 0;                                     
     
    virtual void* getAIPlayerInput() const = 0;                                      
    virtual void  setDefaultVehicle(IObject*) = 0;                                   
    virtual IObject* getDefaultVehicle() = 0;                                        
    virtual IObject* getFreeCamera() const = 0;                                      
    virtual void  setFreeCameraEnabled(bool) = 0;                                    
    virtual bool  getFreeCameraEnabled() const = 0;                                  
    virtual void  toggleFreeCameraEnabled() = 0;                                     
    virtual void  setOverheadCameraEnabled(bool) = 0;                                
    virtual bool  getOverheadCameraEnabled() const = 0;                              
    virtual void  setOverheadCameraTopDownView(bool) = 0;                            
    virtual bool  getOverheadCameraTopDownView() const = 0;                          
    virtual void  setCommanderCamOverhead(bool) = 0;                                 
    virtual bool  getCommanderCamOverhead() const = 0;                               
    virtual int   getTickCount() const = 0;                                          
    virtual void  addTick() = 0;                                                     
    virtual void  subTick() = 0;                                                     
    virtual void  resetTickCounter() = 0;                                            
    virtual float getTimeOutSideWorld() const = 0;                                   
    virtual void  setTeam(int team, bool) = 0;                                       
    virtual int   getTeam() const = 0;                                               
    virtual unsigned int getSpawnAtTick() const = 0;                                 
    virtual void  setSpawnAtTick(unsigned int tick) = 0;                             
    virtual float getTimeToSpawn() const = 0;                                        
    virtual float getManDownTimeLeft() const = 0;                                    
    virtual void  setIsManDown(bool) = 0;                                            
    virtual bool  getIsManDown() = 0;                                                
    virtual unsigned int getManDownAtTick() = 0;                                     
    virtual void  setSquadId(unsigned int id) = 0;                                   
    virtual int   getSquadId() const = 0;                                            
    virtual void  setIsCommander(bool) = 0;                                          
    virtual bool  getIsCommander() const = 0;                                        
    virtual void  setUAVIsReady(bool) = 0;                                           
    virtual bool  getUAVIsReady() const = 0;                                         
    virtual void  setSatelliteIsReady(bool) = 0;                                     
    virtual bool  getSatelliteIsReady() const = 0;                                   
    virtual void  setLastTimeCommander(double t) = 0;                                
    virtual double getLastTimeCommander() const = 0;                                 
    virtual void  setCommanderReapplyWaitTime(double t) = 0;                         
    virtual double getCommanderReapplyWaitTime() const = 0;                          
    virtual void  setIsSquadLeader(bool) = 0;                                        
    virtual bool  getIsSquadLeader() const = 0;                                      
    virtual bool  getIsGassed() = 0;                                                 
    virtual void  setIsInsideCP(bool) = 0;                                           
    virtual bool  getIsInsideCP() = 0;                                               
    virtual void  setHasSimulatedFrame(bool) = 0;                                    
    virtual bool  getHasSimulatedFrame() const = 0;                                  
    virtual void  setSpawnGroup(int group) = 0;                                      
    virtual int   getSpawnGroup() const = 0;                                         
    virtual void  setInterpolationTime(unsigned int ms) = 0;                         
    virtual unsigned int getInterpolationTime() const = 0;                           
    virtual void  setPing(unsigned int ping) = 0;                                    
    virtual unsigned int getPing() const = 0;                                        
    virtual void  setKit(int kit) = 0;                                               
    virtual int   getKit() const = 0;                                                
    virtual PlayerScoreData* getScoreData() = 0;                                     
    virtual void  setFlagHolder(bool) = 0;                                           
    virtual bool  getFlagHolder() const = 0;                                         
    virtual ICameraObject* getCamera() const = 0;                                    
    virtual void  setCamera(ICameraObject* camera) = 0;                              
    virtual bool  hasFirstPersonView() const = 0;                                    
    virtual double getTimeConnected() const = 0;                                     
    virtual io::INetworkable* getNetworkable() = 0;                                  
    virtual bool  getStateSync(io::BitStream* stream, IObject* object) = 0;          
    virtual bool  setStateSync(io::BitStream* stream, IObject* object, double) = 0;  
    virtual void  reset() = 0;                                                       
    virtual void  setFiringState(bool) = 0;                                          
    virtual bool  getFiringState() const = 0;                                        
    virtual void  setAltFiringState(bool) = 0;                                       
    virtual bool  getAltFiringState() const = 0;                                     
    virtual void  setFlareFiringState(bool) = 0;                                     
    virtual bool  getFlareFiringState() const = 0;                                   
    virtual void  setSprintState(bool) = 0;                                          
    virtual bool  getSprintState() const = 0;                                        
    virtual void  setSprintStateLastTick(bool) = 0;                                  
    virtual bool  getSprintStateLastTick() const = 0;                                
    virtual void  setReloadState() = 0;                                              
    virtual bool  getAndResetReloadState() = 0;                                      
    virtual void  updateFiringState(unsigned int, IObject*) = 0;                     
    virtual void  updateGhostFiringState() = 0;                                      
    virtual void  setHitIndicator(bool) = 0;                                         
    virtual bool  getHitIndicator() const = 0;                                       
     
    virtual float updateHitFromDirection(const Vec3& direction) = 0;
    virtual float getHitFromDirection() const = 0;                                   
    virtual void  updateCameraShake(float amount) = 0;                               
    virtual float getCameraShake() const = 0;                                        
    virtual unsigned int getSquadInviteMask() const = 0;                             
    virtual void  setSquadInviteMask(unsigned int mask) = 0;                         
    virtual bool  getIsInvitedToSquad(int squad) const = 0;                          
    virtual void  setKitTimeStamp(double t) = 0;                                     
    virtual double getKitTimeStamp() const = 0;                                      
     
    virtual void  setCurrentFiringButton(io::PlayerInputMap button) = 0;             
    virtual io::PlayerInputMap getCurrentFiringButton() const = 0;                   
    virtual void  setPersonalDecalTemplate(const IObjectTemplate* decal) = 0;        
    virtual const IObjectTemplate* getPersonalDecalTemplate() const = 0;             
    virtual void  enableVOHelp(bool) = 0;                                            
    virtual void  enableVOHelpMessage(int) = 0;                                      
    virtual void  disableVOHelpMessage(int) = 0;                                     
    virtual bool  getVOHelpMessagePlayed(int) = 0;                                   
    virtual void  doAddTouchItem(IPlayer* other) = 0;                                
    virtual void  setHealRepairedAtTick(unsigned int tick, bool giving, bool repairing) = 0;    
    virtual unsigned int getHealRepairedAtTick() const = 0;                          
    virtual void  setGaveAmmoAtTick(unsigned int tick, bool giving) = 0;             
    virtual unsigned int getGaveAmmoAtTick() const = 0;                              
    virtual void  setFailedExitAtTick(unsigned int tick) = 0;                        
    virtual unsigned int getFailedExitAtTick() const = 0;                            
    virtual bool  getIsGivingAbility() const = 0;                                    
    virtual bool  getIsRepairing() const = 0;                                        
    virtual bool  getIsGivingReplenish() const = 0;                                  
    virtual int   getChosenUnlockLevel(int kit, int slot) const = 0;                 
    virtual void  setChosenUnlockLevel(int kit, int slot, int level) = 0;            
    virtual bool  isUnlocked(int kit, int slot, int level) = 0;                      
    virtual int   getUnlockLevel(int kit, int slot) = 0;                             
    virtual void  setUnlocks(std::map<int, int>* unlocks) = 0;                       
    virtual std::map<int, int>* getUnlocks() = 0;                                    
    virtual void  setPeerAddress(const std::string& address) = 0;                    
    virtual const std::string& getPeerAddress() const = 0;                           
    virtual bool  getVoipEnabled() = 0;                                              
    virtual unsigned short getVoipSessionId() = 0;                                   
    virtual void  setVoipSessionId(unsigned short id) = 0;                           
    virtual bool  getIsMuted() = 0;                                                  
    virtual bool  getIsTalking() = 0;                                                
    virtual double getLastTalkTime() = 0;                                            
    virtual double getStopTalkingThreshold() = 0;                                    
    virtual void  setIsMuted(bool) = 0;                                              
    virtual void  setIsTalking(bool) = 0;                                            
    virtual void  setVoipEnabled(bool) = 0;                                          
    virtual void  setVotingStatus(PlayerVotingStatus status) = 0;                    
    virtual PlayerVotingStatus getVotingStatus() = 0;                                
    virtual void  setParticipateInVoting(bool) = 0;                                  
    virtual bool  getParticipateInVoting() = 0;                                      
    virtual void  setTargetOfVote(bool) = 0;                                         
    virtual bool  getTargetOfVote() = 0;                                             
    virtual int   getProfileId() = 0;                                                
    virtual void  setProfileId(int id) = 0;                                          
    virtual void  setBlurryVision(float, float, float) = 0;                          
    virtual float getBlurValue() const = 0;                                          
    virtual bool  getIsNearGasCloud() const = 0;                                     
    virtual bool  getIsGasMaskOn() const = 0;                                        
    virtual void  setIsGasMaskOn(bool, bool) = 0;                                    
    virtual void  setGasMaskHudItem(bool) = 0;                                       
    virtual float getPlayerGasMaskChangeTimer() const = 0;                           
    virtual float getPlayerNightVisionChangeTimer() const = 0;                       
    virtual bool  getIsUnderwater() const = 0;                                       
    virtual float getNormalizedNightVisionPower() = 0;                               
    virtual void  setNightVision(bool, bool) = 0;                                    
    virtual void  rechargeNightVision() = 0;                                         
    virtual void  setVisualNightVision(bool) = 0;                                    
    virtual bool  getNightVision() const = 0;                                        
    virtual void  disableFlashBangEffect() = 0;                                      
    virtual void  disableBlurryVision() = 0;                                         
    virtual io::PlayerInput getPlayerInput() = 0;                                    
    virtual void  resetOnDeath() = 0;                                                
    virtual bool  isPlayerInNightMap() const = 0;                                    
    virtual void  setTracePlayerId(int id) = 0;                                      
    virtual int   getTracePlayerId() = 0;                                            
    virtual void  allocateFreeCamera() = 0;                                          
    virtual bool  getIsThisASpam(bool) = 0;                                          
    virtual void  setRadioSpamFlagCount(int) = 0;                                    
    virtual int   getRadioSpamFlagCount() = 0;                                       
    virtual void  setRadioSpamBlockedFlagCount(int) = 0;                             
    virtual int   getRadioSpamBlockedFlagCount() = 0;                                
    virtual void  setRadioSpamFilterFlagTimer(float) = 0;                            
    virtual float getRadioSpamFilterFlagTimer() = 0;                                 
    virtual void  resetSpamFilter() = 0;                                             
    virtual void  getCloseMines(std::vector<IObject*>& out) const = 0;               
    virtual bool  getAutoReload() const = 0;                                         
    virtual void  setAutoReload(bool) = 0;                                           
    virtual void  updateClientSettings() = 0;                                        
     
     

protected:
      WeakPtr<IPlayer>::Ctrl* m_weakControl;    
};

}  

 
extern Flag32Bits<world::IPlayer> g_playerFlagBit0;       
extern Flag32Bits<world::IPlayer> g_playerFlagBit1;       
extern Flag32Bits<world::IPlayer> g_playerFlagBit2;       
extern Flag32Bits<world::IPlayer> g_playerFlagBit3;       
                                                          
                                                          

}  
}  

#endif  
