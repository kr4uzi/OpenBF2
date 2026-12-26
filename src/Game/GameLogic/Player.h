/* RECON: partial */ #line 1 "Game/GameLogic/Player.h"
 
 
 
 

#ifndef GAME_GAMELOGIC_PLAYER_H      
#define GAME_GAMELOGIC_PLAYER_H

#include "../Objects/IPlayer.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../IO/Network/NetworkableBase.h"
#include "../../IO/Input/PlayerInput.h"    

#include <string>
#include <list>
#include <map>

namespace dice {
namespace hfe {

struct PlayerVOHelp;  

namespace world { class CPersistentExplosionEffectManager; class GrapplingHookRope; class Zipline; }

 
 
namespace world { class ICameraObject; class IPlayer;
                  ICameraObject* getCommanderCameraForPlayer(const IPlayer* player); }
namespace world { class IPlayerControlObject; }    
namespace world { class GameLogicDamage; }         

 

const int kNetUpdateSlots    = 4;
const int kNetUpdateSlotSize = 0xBC;    

 
 
struct NetUpdateSlot                              
{
    int           someVal;                        
    unsigned char unk04;                          
    unsigned char isAlive;                        
    unsigned char unk06[2];                       
    int           someScore2;                     
    unsigned char buff[176];                      
};

class Player : public world::IPlayer, public io::IConsoleSaveable, public io::NetworkableBase
{
public:
     
    typedef world::IObject            IObject;
    typedef world::IObjectTemplate    IObjectTemplate;
    typedef world::ICameraObject      ICameraObject;
    typedef world::PlayerScoreData    PlayerScoreData;
    typedef world::UpdateFreqencyType UpdateFreqencyType;
    typedef world::PlayerVotingStatus PlayerVotingStatus;
    typedef io::IStream               IStream;       

     
     
    struct ItemStatus
    {
        ItemStatus() : m_status(0) /* RECON: unverified */ {}
        int m_status;                                  
    };

     
     
    Player(int index, world::CPersistentExplosionEffectManager* explosionEffects);
    virtual ~Player();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                              
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;              

     
     

    virtual void  setName(const std::string& name);    
    virtual const std::string& getName() const;    
    virtual void  setFlags(const Flag32Bits<IPlayer>& flags);    
    virtual bool  testFlags(const Flag32Bits<IPlayer>& flags) const;    
    virtual void  handleUpdate(float dt, unsigned int);    
    virtual void  handleFrameUpdate(float dt);    
    virtual UpdateFreqencyType getUpdateFrequencyType() const;    
    virtual void  setUpdateFrequencyType(UpdateFreqencyType type);    
    virtual void  handleInput(io::PlayerInput& input, float dt, unsigned int);    
    virtual void  getAutoInput(io::PlayerInput& out, bool);    
    virtual IObject* getVehicle() const;    
    virtual bool  setVehicle(IObject* vehicle, int seat);    
    virtual int   getInputId() const;    
    virtual int   getId() const;    
     
     
    virtual void  setIsRemote(bool remote);    
    virtual bool  getIsRemote() const;    
    virtual void  setIsAIPlayer(bool ai);    
     
    virtual void  setIsAlive(bool alive);    
    virtual bool  getIsAlive() const;    
    virtual void  setSuicide(bool);    
    virtual bool  getSuicide() const;    
     
    virtual bool  getIsAIPlayer() const;    
    virtual bool  getIsConnected() const;    
    virtual void  setIsConnected(bool);    
    virtual float getCrossHairFadeValue() const;    
    virtual void  setViewDistance(float);    
    virtual float getViewDistance() const;    
    virtual void  setFov(float fov, float time);    
    virtual float getFov() const;    
    virtual float getEndFov() const;    
    virtual ActionBuffer* getActionBuffer();    
     
     
     
    virtual void* getAIPlayerInput() const;    
    virtual void  setDefaultVehicle(IObject*);    
    virtual IObject* getDefaultVehicle();    
    virtual IObject* getFreeCamera() const;    
     
     
     
    virtual void  setFreeCameraEnabled(bool);    
    virtual bool  getFreeCameraEnabled() const;    
    virtual void  toggleFreeCameraEnabled();    
    virtual void  setOverheadCameraEnabled(bool);    
    virtual bool  getOverheadCameraEnabled() const;    
    virtual void  setOverheadCameraTopDownView(bool);    
    virtual bool  getOverheadCameraTopDownView() const;    
    virtual void  setCommanderCamOverhead(bool);    
    virtual bool  getCommanderCamOverhead() const;    
    virtual int   getTickCount() const;    
    virtual void  addTick();    
    virtual void  subTick();    
    virtual void  resetTickCounter();    
    virtual float getTimeOutSideWorld() const;    
    virtual void  setTeam(int team, bool keepVerifyPending);    
    virtual int   getTeam() const;    
    virtual unsigned int getSpawnAtTick() const;    
    virtual void  setSpawnAtTick(unsigned int tick);    
    virtual float getTimeToSpawn() const;    
    virtual float getManDownTimeLeft() const;    
     
     
     
    virtual void  setIsManDown(bool);    
    virtual bool  getIsManDown();    
    virtual unsigned int getManDownAtTick();    
    virtual void  setSquadId(unsigned int id);    
    virtual int   getSquadId() const;    
    virtual void  setIsCommander(bool);    
    virtual bool  getIsCommander() const;    
    virtual void  setUAVIsReady(bool);    
    virtual bool  getUAVIsReady() const;    
    virtual void  setSatelliteIsReady(bool);    
    virtual bool  getSatelliteIsReady() const;    
    virtual void  setLastTimeCommander(double t);    
    virtual double getLastTimeCommander() const;    
    virtual void  setCommanderReapplyWaitTime(double t);    
    virtual double getCommanderReapplyWaitTime() const;    
    virtual void  setIsSquadLeader(bool);    
    virtual bool  getIsSquadLeader() const;    
    virtual bool  getIsGassed();    
    virtual void  setIsInsideCP(bool);    
    virtual bool  getIsInsideCP();    
    virtual void  setHasSimulatedFrame(bool);    
    virtual bool  getHasSimulatedFrame() const;    
    virtual void  setSpawnGroup(int group);    
    virtual int   getSpawnGroup() const;    
    virtual void  setInterpolationTime(unsigned int ms);    
    virtual unsigned int getInterpolationTime() const;    
    virtual void  setPing(unsigned int ping);    
    virtual unsigned int getPing() const;    
    virtual void  setKit(int kit);    
    virtual int   getKit() const;    
    virtual PlayerScoreData* getScoreData();    
    virtual void  setFlagHolder(bool);    
    virtual bool  getFlagHolder() const;    
     
     
    virtual ICameraObject* getCamera() const;    
    virtual void  setCamera(ICameraObject* camera);    
    virtual bool  hasFirstPersonView() const;    
    virtual double getTimeConnected() const;    
    virtual io::INetworkable* getNetworkable();    
    virtual bool  getStateSync(io::BitStream* stream, IObject* object);    
     
     
    virtual bool  setStateSync(io::BitStream* stream, IObject* object, double);
    virtual void  reset();    
    virtual void  setFiringState(bool);    
    virtual bool  getFiringState() const;    
    virtual void  setAltFiringState(bool);    
    virtual bool  getAltFiringState() const;    
    virtual void  setFlareFiringState(bool);    
    virtual bool  getFlareFiringState() const;    
    virtual void  setSprintState(bool);    
    virtual bool  getSprintState() const;    
    virtual void  setSprintStateLastTick(bool);    
    virtual bool  getSprintStateLastTick() const;    
    virtual void  setReloadState();    
    virtual bool  getAndResetReloadState();    
    virtual void  updateFiringState(unsigned int, IObject*);    
    virtual void  updateGhostFiringState();    
    virtual void  setHitIndicator(bool);    
    virtual bool  getHitIndicator() const;    
     
    virtual float updateHitFromDirection(const Vec3& direction);
    virtual float getHitFromDirection() const;    
     
    virtual void  updateCameraShake(float amount);
    virtual float getCameraShake() const;    
    virtual unsigned int getSquadInviteMask() const;    
    virtual void  setSquadInviteMask(unsigned int mask);    
    virtual bool  getIsInvitedToSquad(int squad) const;    
    virtual void  setKitTimeStamp(double t);    
    virtual double getKitTimeStamp() const;    
     
    virtual void  setCurrentFiringButton(io::PlayerInputMap button);
    virtual io::PlayerInputMap getCurrentFiringButton() const;
    virtual void  setPersonalDecalTemplate(const IObjectTemplate* decal);    
    virtual const IObjectTemplate* getPersonalDecalTemplate() const;    
    virtual void  enableVOHelp(bool);    
    virtual void  enableVOHelpMessage(int);    
    virtual void  disableVOHelpMessage(int);    
    virtual bool  getVOHelpMessagePlayed(int);    
    virtual void  doAddTouchItem(IPlayer* other);    
    virtual void  setHealRepairedAtTick(unsigned int tick, bool giving, bool repairing);    
    virtual unsigned int getHealRepairedAtTick() const;    
    virtual void  setGaveAmmoAtTick(unsigned int tick, bool giving);    
    virtual unsigned int getGaveAmmoAtTick() const;    
    virtual void  setFailedExitAtTick(unsigned int tick);    
    virtual unsigned int getFailedExitAtTick() const;    
    virtual bool  getIsGivingAbility() const;    
    virtual bool  getIsRepairing() const;    
    virtual bool  getIsGivingReplenish() const;    
    virtual int   getChosenUnlockLevel(int kit, int slot) const;    
    virtual void  setChosenUnlockLevel(int kit, int slot, int level);    
    virtual bool  isUnlocked(int kit, int slot, int level);    
    virtual int   getUnlockLevel(int kit, int slot);    
    virtual void  setUnlocks(std::map<int, int>* unlocks);    
    virtual std::map<int, int>* getUnlocks();    
    virtual void  setPeerAddress(const std::string& address);    
    virtual const std::string& getPeerAddress() const;    
    virtual bool  getVoipEnabled();    
    virtual unsigned short getVoipSessionId();    
    virtual void  setVoipSessionId(unsigned short id);    
    virtual bool  getIsMuted();    
    virtual bool  getIsTalking();    
    virtual double getLastTalkTime();    
    virtual double getStopTalkingThreshold();    
    virtual void  setIsMuted(bool);    
    virtual void  setIsTalking(bool);    
    virtual void  setVoipEnabled(bool);    
    virtual void  setVotingStatus(PlayerVotingStatus status);    
    virtual PlayerVotingStatus getVotingStatus();    
    virtual void  setParticipateInVoting(bool);    
    virtual bool  getParticipateInVoting();    
    virtual void  setTargetOfVote(bool);    
    virtual bool  getTargetOfVote();    
    virtual int   getProfileId();    
    virtual void  setProfileId(int id);    
    virtual void  setBlurryVision(float, float, float);    
    virtual float getBlurValue() const;    
    virtual bool  getIsNearGasCloud() const;    
    virtual bool  getIsGasMaskOn() const;    
    virtual void  setIsGasMaskOn(bool, bool);    
    virtual void  setGasMaskHudItem(bool);    
    virtual float getPlayerGasMaskChangeTimer() const;    
    virtual float getPlayerNightVisionChangeTimer() const;    
    virtual bool  getIsUnderwater() const;    
    virtual float getNormalizedNightVisionPower();    
    virtual void  setNightVision(bool, bool);    
    virtual void  rechargeNightVision();    
    virtual void  setVisualNightVision(bool);    
    virtual bool  getNightVision() const;    
     
    void toggleNightVision();
     
    void setCallForEngineer(bool enabled);
    virtual void  disableFlashBangEffect();    
    virtual void  disableBlurryVision();    
    virtual io::PlayerInput getPlayerInput();    
    virtual void  resetOnDeath();    
    virtual bool  isPlayerInNightMap() const;    
     
    virtual void  setTracePlayerId(int id);    
    virtual int   getTracePlayerId();    
    virtual void  allocateFreeCamera();    
    virtual bool  getIsThisASpam(bool);    
    virtual void  setRadioSpamFlagCount(int);    
    virtual int   getRadioSpamFlagCount();    
    virtual void  setRadioSpamBlockedFlagCount(int);    
    virtual int   getRadioSpamBlockedFlagCount();    
    virtual void  setRadioSpamFilterFlagTimer(float);    
    virtual float getRadioSpamFilterFlagTimer();    
    virtual void  resetSpamFilter();    
    virtual void  getCloseMines(std::vector<IObject*>& out) const;    
    virtual bool  getAutoReload() const;    
    virtual void  setAutoReload(bool);    
    virtual void  updateClientSettings();    

     
     
     
    virtual bool init(void*);                                          
    virtual void updateStateMask(unsigned int*);                       
    virtual bool getNetUpdate(io::BitStream&, io::BaseLineData*,
                              unsigned int stateMask, int precision);  
    virtual void setNetUpdate(io::BitStream&, float updateTime, bool ghostActive,
                              io::BaseLineData*, int precision);       

     

    virtual bool makeScript(IStream*);

     
     
    virtual unsigned int getMinimumBitSize() const;    
    virtual std::string  moveTo(const Vec3& position);

     
    void pickup(std::string templateName);

     
     
     
    void update(float deltaTime);
     
    void updateAbility(float deltaTime);
    void updateIsCloseToMine(float deltaTime);
     
    void postMineEvent(unsigned int eventId);

     
    void emptyMineMap();
    void updateCommanderStatus();
     
    bool _setVehicle(world::IObject* vehicle, int seat);

     
     
    void clearObjectList();
    void buildObjectList(world::IObject* object, int seat);

     
    unsigned char getKitAndUnlockLevelNetworkValue() const;
    int           getMaskSetting() const;
     
    void          setMaskSetting(unsigned int setting);

     
     
    void          setCallForMedic(bool state);

     
     
     
    world::IPlayerControlObject* getWeaponVehicle();

     
    void          forceSetRemoteClientAmmo(unsigned int firedMask);

     
     
     
     
     
     
    const Vec3&   getTearGasPosition() const /* RECON: unverified */ { return m_tearGasPosition; }

private:
     
     
    void forceSetClientAmmo(unsigned int slotMask);
    void updateWeaponLimits(world::IObject* object);
    void setSquadId(unsigned short id);
    void setIsCommander(int commander);
    void setIsSquadLeader(int leader);
    bool hasGasCloudImmunity() const;
    void handleGasClouds(float deltaTime);
    void handleBlurryVision(float deltaTime);
    void handleNightVision(float deltaTime);
    void setNightVisionHudItem(bool enabled);                   
    void setNightVisionMaskOverlay(bool enabled);               
     
    bool playerInHelicopter();
     
    void resetStats();
     
    unsigned int updateFlags(unsigned int word, const Flag32Bits<IPlayer>& flags);
                                                             
                                                             
    friend class ServerGameLogic;
    friend class GameLogic;                 
    friend class world::GameLogicDamage;    
    friend class world::GrapplingHookRope;  
     
     
    friend class world::Zipline;
     
     
    friend class GameClient;

protected:

     
     
     
      volatile int    m_refs;                       
     
      double m_kitTimestamp;               
      int    m_kit;                        
      int    m_flags;                      
      std::string m_playerName;            
      int    m_field60;                    
     
     
      void*  m_vehicleWeak;                
     
      world::ICameraObject* m_camera;      
      void*  m_freeCameraWeak;             
                                                      
                                                      
      bool   m_freeCameraEnabled;          
      bool   m_overheadCameraEnabled;      
      bool   m_overheadCameraTopDownView;  
      bool   m_commanderCamOverhead;       
     
      Vec4   m_savedCommanderFog;          
      float  m_savedCommanderRendererDistance;  
      float  m_savedCommanderRoadDistance;  
      float  m_savedCommanderRoadBias;      
      bool   m_savedCommanderDynamicShadows;  
      bool   m_savedCommanderTerrainFlag;   
      int    m_savedCommanderViewDistance;  
      int    m_inputId;                    
      int    m_playerId;                   
      int    m_updateFrequencyType;        
     
      float  m_endFov;                     
      float  m_fov;                        
      float  m_fovRate;                    
     
      void*  m_defaultVehicleWeak;         
      int    m_fieldB4;                    
      bool   m_isAI;                       
      bool   m_isAlive;                    
      bool   m_suicide;                    
      int    m_team;                       
     
      int    m_verifyTeamSendCount;        
      bool   m_verifyTeamPending;          
      int    m_spawnAtTick;                
      bool   m_isManDown;                  
      int    m_manDownAtTick;              
      int    m_spawnGroup;                 
      bool   m_fieldD8;                    
      unsigned int m_ping;                 
      unsigned int m_interpolationTime;    
      float  m_worldTime;                  
      bool   m_fieldE8;                    
      world::PlayerScoreData* m_scoreData; 
      int    m_squadId;                    
      bool   m_isCommander;                
      bool   m_isSquadLeader;              
      bool   m_uavIsReady;                 
      bool   m_satelliteIsReady;           
     
     
     
      bool   m_fieldF8;
      bool   m_fieldF9;
      bool   m_fieldFA;
      int    m_fieldFC;
      int    m_field100;
      int    m_field104;
      bool   m_isInsideCP;                 
      double m_lastTimeCommander;          
     
      double m_commanderReapplyWaitTime;   
      unsigned int m_squadInviteMask;      
      int    m_field120;                   
     
      bool   m_flagHolder;                 
      unsigned int m_healRepairedAtTick;   
      unsigned int m_gaveAmmoAtTick;       
      unsigned int m_failedExitAtTick;     
      bool   m_isGivingAbility;            
      bool   m_isRepairing;                
      bool   m_isGivingReplenish;          
     
     
      std::map<WeakPtr<world::IObject>, ItemStatus> m_closeMines;    
                                                      
      float  m_closeMineCheckTimer;        
      int    m_radioSpamFlagCount;         
      int    m_radioSpamBlockedFlagCount;  
      float  m_radioSpamFilterFlagTimer;   
     
     
      std::list<WeakPtr<world::IObject> > m_objectList;    
                                                      
      ActionBuffer* m_actionBuffer;        
     
      io::PlayerInput* m_aiPlayerInput;    
     
     
      bool   m_field160[8];                
                                                      
      double m_field168;                   
      bool   m_field170;                   
      double m_field174;                   
      bool   m_isConnected;                
      double m_timeConnected;              
     
     
      float  m_hitFromDirection;           
      int    m_someHitCounter;             
      float  m_cameraShake;                
      int    m_field194;                   
                                                      
      bool   m_weaponSlotActive[3];        
       
     
     
     
      int    m_ammoCountWeap1[3];
      int    m_magSizeWeap1[3];
      int    m_array1B4[3];
      int    m_array1C0[3];
      int    m_currNbMagsWeap1[3];
      int    m_maxNrOfMagsWeap1[3];
      float  m_weaponHeat[3];
      int    m_array1F0[3];
      io::PlayerInputMap m_currentFiringButton;  
     
      const world::IObjectTemplate* m_personalDecalTemplate;    
      bool   m_field204;                   
     
      int    m_firePressCount;             
     
     
     
      int           m_ghostFire20C[3];     
      int           m_ghostFire218[3];     
      unsigned char m_ghostFire224[3];     
      float         m_ghostFire228[3];     
      int           m_ghostFire234[3];     
      NetUpdateSlot* m_netUpdateBuffer;     
      bool   m_reloadState;                
      int    m_tickCount;                  
      float  m_timeOutSideWorld;           
      int    m_field250;                   
      int    m_field254;                   
      int    m_field258;                   
      float  m_crossHairFadeValue;         
     
      mutable unsigned char m_hitIndicator;    
      int    m_field264;                   
      int    m_field268;                   
      int    m_field26C;                   
      io::INetworkable* m_networkable;     
      PlayerVOHelp* m_voHelp;             
     
     
     
      std::map<int,int> m_unlockMaps[4];   
      bool   m_field2A8;                   
      std::string m_peerAddress;           
      bool   m_voipEnabled;                
      unsigned short m_voipSessionId;      
      bool   m_isMuted;                    
      double m_lastTalkTime;               
      double m_stopTalkingThreshold;       
      int    m_votingStatus;               
      bool   m_participateInVoting;        
      bool   m_targetOfVote;               
      int    m_field2D0;                   
      bool   m_checkVoip;                  
      int    m_profileId;                  
      int    m_field2DC;                   
      float  m_field2E0;                   
      float  m_field2E4;                   
     
     
     
     
      Vec3   m_tearGasPosition;            
      float  m_field2F4;                   
      float  m_field2F8;                   
      float  m_gasDamage;                  
      float  m_blurValue;                  
      bool   m_isGasMaskOn;                
      bool   m_isNearGasCloud;             
     
     
     
      float  m_playerGasMaskChangeTimer;        
      float  m_playerNightVisionChangeTimer;    
      float  m_nightVisionVisualTransitionTimer;  
      int    m_tracePlayerId;              
      bool   m_autoReload;                 
      float  m_field31C;                   
      bool   m_nightVision;                
      bool   m_byte321;                    
      float  m_field324;                   
      bool   m_byte328;                    
      bool   m_byte329;                    
      bool   m_byte32A;                    
      bool   m_byte32B;                    
      bool   m_byte32C;                    
      bool   m_byte32D;                    
      bool   m_byte32E;                    
      bool   m_isInTearGas;                
      bool   m_byte330;                    
      bool   m_byte331;                    
      world::CPersistentExplosionEffectManager* m_explosionEffects;    
     
      io::PlayerInput m_playerInput;       
};


 
world::IPlayer* getPlayer(world::IPlayer* player);

}  
}  

#endif  
