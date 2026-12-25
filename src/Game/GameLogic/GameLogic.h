/* RECON: partial */ #line 1 "Game/GameLogic/GameLogic.h"
 
 
 
#ifndef GAME_GAMELOGIC_GAMELOGIC_H      
#define GAME_GAMELOGIC_GAMELOGIC_H

#include <list>
#include <map>
#include <set>
#include <string>
#include "../IGameLogic.h"
#include "../../Core/Ids.h"
#include "../../Math/Vec3.h"       
#include "../IEventListener.h"      
#include "../../IO/File/IFileSystem.h"    

namespace dice {
namespace hfe {

namespace world { class ObjectSpawnerTemplate; }    
namespace world { class IPlayerControlObject; }     
namespace world { class StrategicObjectHolder; }    
class VoiceMessages;
class GameEvent;

 
 
 
class GameLogic : public IGameLogic, public IEventListener
{
public:
     
    virtual void addRef() /* RECON: different 33:30800 */ { ++m_baseRefCount; }
    virtual int getRef() /* RECON: different 33:28771 */ { return m_baseRefCount; }
    virtual int release()
    /* RECON: different 33:19577 */ {
        int refs = m_baseRefCount; --refs; m_baseRefCount = refs;
        if (refs == 0)
            delete this;
        return refs;
    }
    virtual void* queryInterface(unsigned int iid) const
    /* RECON: different 33:43185 */ {
        if (iid == IID_IBase || iid == IID_IGameLogic)
            return static_cast<IGameLogic*>(const_cast<GameLogic*>(this));
        return 0;
    }
     
     
     
     
    virtual ~GameLogic();
     
     
    VoiceMessages* getVoiceMessages() const;

     
    GameLogic();

     
     
    virtual bool init();

     
    virtual bool load(const std::string& levelPath);
    virtual bool unload();                                     

     
    virtual bool loadInitFile(const std::string& path);
    virtual bool loadAllConFiles(const std::string& path);

     
    virtual void addControlPoint(world::IObject* cp, int group);
    virtual void removeControlPoint(world::IObject* cp);

     
    virtual bool isPrecaching() const;

    virtual void playEffect(Vec3 position, const world::IObjectTemplate* effect, Vec3 direction);
    virtual const std::vector<world::IObject*>& spawnMultipleObjects(const world::IObjectTemplate*, int);
     
    int reportMapEntitlement(const char*, const char*, int);
    virtual void checkPlayerTriggers(world::IPlayer* player, world::IObject* object,
                                     io::PlayerInput input, bool flag);
    using IGameLogic::spawnObject;
    world::IObject* spawnObject(const std::string& name, Vec3 position, Vec3 direction);
    world::IObject* spawnObject(const world::IObjectTemplate* objectTemplate,
                                Vec3 position, Vec3 direction);
    int handleGameEventManagerEvent(world::IPlayer* player, GameEvent* event);

     
     
    void setEnableVoHelp(bool enable);
     
    void setAirMouseInverted(bool inverted);

     
     
     
     
    virtual void addPco(world::IObject* pco);
    virtual std::map<unsigned int, world::IObject*>* getPcoMap() const;  
    virtual void removePco(world::IObject* pco);

     
     
    virtual void  addStrategicObject(world::IObject* object);
    virtual std::map<std::string, world::StrategicObjectHolder*>*
                  getStrategicObjectMap();
    virtual void  removeStrategicObject(world::IObject* object);

     
    virtual void addObjectSpawner(world::IObject* spawner);
    virtual void* getObjectSpawnerMap() const;
    virtual void removeObjectSpawner(world::IObject* spawner);
    virtual world::IObject* getObjectSpawner(unsigned int id) const;

     
    virtual void removeTargetObject(world::IObject* target);           

     
    virtual const std::string& getTeamFlag(int team) const;

     
     
    virtual void  storeVoipServerInfo(bool enabled, unsigned long address, unsigned short serverPort,
                                      unsigned short bfClientPort, int quality);
    virtual void  getVoipServerInfo(bool& enabled, unsigned int& address, unsigned short& serverPort,
                                    unsigned short& bfClientPort, int& quality);

     
    virtual bool  isVoipClientRunning();                        

     
     
    virtual void  update(float deltaTime);                     
    virtual void  reset();
    virtual void  setUseActiveCombatArea(bool use);
    virtual bool  getUseActiveCombatArea();
    virtual void  setActiveCombatArea(float a, float b, float c, float d);
    virtual void  getActiveCombatArea(float* a, float* b, float* c, float* d);
    virtual bool  isServer() const;
    virtual int   getGameStatus();
    virtual BeginRoundState getBeginRoundState();
    virtual void  setBeginRoundState(BeginRoundState state);
    virtual unsigned int getNextStateChangeAtTick();           
    virtual void  setNextStateChangeAtTick(unsigned int tick);  
    virtual void  addRemoteControlledObject(world::IObject* object);
    virtual void* getRemoteControlledObjectMap() const;                     
    virtual void  removeRemoteControlledObject(world::IObject* object);
    virtual world::IObject* getRemoteControlledObject(unsigned int id) const;
    virtual void  addProjectile(world::IObject* projectile);
    virtual void* getProjectileMap() const;                    
    virtual void  removeProjectile(world::IObject* projectile);
    virtual void  addSupplyDepot(world::IObject* depot);
    virtual void* getSupplyDepotMap() const;                   
    virtual void  removeSupplyDepot(world::IObject* depot);
    virtual Vec3  getBeforeSpawnCameraPosition() const;
    virtual Vec3  getBeforeSpawnCameraDirection() const;
    virtual void  resetPlayerFreeCameraPosition(world::IPlayer* player);
    virtual bool  isLevelLoaded() const;
    virtual void  killAllPlayers();
    virtual void  resetAllPlayers();
    virtual void  resetAllObjects();
    void          dropAllKits();                               
    void          destroyAllControlPoints();                   
     
     
    void          setBeforeSpawnCamera(Vec3 position, Vec3 direction);

     
     
    virtual bool  setCreatedOnLoadFlag();
    virtual bool  loadUpdateComponents();
     
    virtual void  createSunTemplate();

     
     
    virtual void handleEvent(EventCategory category, unsigned int id,
                             EventNode* node, void* data);

     
    virtual const std::string& getTeamName(int team);          
    virtual void  createPreStoredObjects();
    void          endLoadStats();

     
    static bool getIsSprintRequested(io::PlayerInput input, world::IObject* vehicle);

     
    void selectWeapon(world::IPlayer* player, world::IObject* vehicle,
                      io::PlayerInput input, bool flag);

     
    bool switchToWeaponFromIndex(world::IPlayerControlObject* pco, world::IPlayer* player,
                                 world::IObject* vehicle, bool flag,
                                 int itemIndex);

     
    void beginLoadStats(const std::string& levelPath);
    bool convertDynamicObjects();                              
                                                               
    typedef std::map<int, world::ObjectSpawnerTemplate*> SpawnerTemplateMap;
    void convertOneDynamicObject(world::IObject* object, SpawnerTemplateMap& spawners);

public:
     
     
    int         m_targetObjectIdCounter;    

     
     
      std::map<int, std::string> m_soldierSkins;    
      std::map<int, std::string> m_kits;            
     
     
     
      std::map<int, const world::IObjectTemplate*> m_kitTemplates;

    friend class ServerGameLogic;    

public:
     
    virtual void setKit(int team, int kit,
                        const std::string& kitTemplate,
                        const std::string& soldierTemplate);               
    virtual world::IObjectTemplate* getKitTemplate(int team, int kit);     
    virtual std::string getKitTemplateString(int team, int kit);           
    virtual std::string getSoldierSkin(int team, int kit);                 
    virtual void* getKits() const;                                         


     
     
    virtual void  AddInvalidDropVehicleObject(std::string, bool);            
    virtual void  ClearDropVehicles();                                       
    virtual std::list<std::pair<std::string, bool> >*
                  GetInvalidVehicleDropObjectList();                         
    virtual void  addFlag(world::IObject*);                                  
    virtual void  addPreStoredTemplate(unsigned int, unsigned int,
                                       unsigned int);                        
    virtual void  addTargetObject(world::IObject*);                          
    virtual bool  becomeSquadLeader(bool);                                   
    virtual void  clearConsole();                                            
    virtual bool  close();                               
    virtual void  doImpact(int, int, world::MaterialCollisionType,
                           const Vec3&, const Vec3&, const Vec3&,
                           world::IObject*, world::IObject*,
                           world::IProjectileObject*,
                           world::CollisionFaceInfo*, Vec3, bool);           
    virtual world::IObject* findBestTargetObject(const Vec3&, const Vec3&,
                             world::TargetType, float, float, world::IObject*,
                             world::IObject*, float, const world::IObject*,
                             bool, bool, bool);                              
    virtual bool  getAirMouseInverted();                                     
    virtual float getAirMouseSensitivity();                                  
    virtual world::IObject* getControlPoint(unsigned int);                   
    virtual std::map<unsigned int, world::IObject*>* getControlPointMap() const;  
    virtual bool  getControlPointsInGroup(std::vector<world::IObject*>&,
                                          int group);                        
    virtual int   getDebugMissiles();                                        
    virtual int   getDebugReplenish();                                       
    virtual const std::string& getDefaultLevel() const;                      
    virtual int   getDropVehicleDeviationMinRadius();                        
    virtual int   getDropVehicleDeviationRadius();                           
    virtual bool  getEnableVoHelp();                                         
    virtual unsigned int getEndPreStoredNetID() const;                       
    virtual float getExtraUAVVehicleFlightHeight() const;                    
    virtual int   getFeslEnvironment();                                      
    virtual void* getFlagMap() const;                                        
    virtual const Vec4& getFogStartEndAndBase() const;                       
    virtual world::IObject* getGroundDecalObject();                          
    virtual float getHitIndicationThreshold();                               
    virtual float getMaximumLevelViewDistance() const;                       
    virtual bool  getNoVehiclesMode();                                       
    virtual int   getNumDropVehiclesForTeam(int team);                       
    virtual int   getNumberOfControlPointGroups();                           
    virtual float getSatelliteScanActiveTime() const;                        
    virtual float getSatelliteScanReloadTime() const;                        
    virtual float getSatelliteScanVisibleTime() const;                       
    virtual unsigned int getStartPreStoredNetID() const;                     
    virtual float getSupplyDropHeight();                                     
    virtual float getSupplyDropNumSecsToLive();                              
    virtual world::IObject* getTargetObject(unsigned int) const;             
    virtual void* getTargetObjectMap() const;                                
     
     
     
     
    virtual const std::string& getTeamDropVehicle(int team) const;            
    virtual int   getTeamFromName(const std::string&);                       
     
     
    virtual const std::string& getTeamLanguage(int) const;                   
    virtual float getTimeToNextStateChange();                                
    virtual float getTimeUntilRestartMap();                                  
    virtual float getUAVActiveTime() const;                                  
    virtual float getUAVRadius() const;                                      
    virtual float getUAVReloadTime() const;                                  
    virtual float getVehicleDropHeight();                                    
    virtual bool  giveDamage(world::IObject*, float, world::IPlayer*,
                             std::list<WeakPtr<world::IPlayer> >*,
                             world::IObject*, int, world::IObject*,
                             world::IObject*, Vec3, Vec3, int,
                             bool, bool, bool);                              
    virtual void  handleDrop(world::IObject*, world::IPlayer*,
                             world::IObject*, bool);                         
    virtual void  handleExplosion(Vec3, float, int, float, world::IPlayer*,
                                  world::IArmorGLComp*, int, world::IObject*,
                                  world::IObject*, float, world::IObject*,
                                  world::IObject*, float, bool, bool);       
    virtual void  handlePickup(world::IObject*, world::IPlayer*,
                               world::IObject*, bool);                       
    virtual bool  heal(world::IObject*, float, world::IPlayer*, int, int,
                       float*, bool, bool);                                  
    virtual bool  isLevelLoadedXP();                                         
    virtual bool  isOmitted(std::string);                                    
    virtual void  loadVoiceMessages();                                       
    virtual void  noVehiclesOmit(std::string);                               
    virtual void  playCollisionEffect(Vec3, const world::IObjectTemplate*,
                                      Vec3, Vec3);                           
    virtual bool  preCacheSpawnedTemplates();                                
    virtual bool  killPlayer(world::IPlayer*, bool, bool);    
    virtual bool  reSpawnPlayer(world::IPlayer*);                            
    virtual void  refreshTriggerables();                                     
    virtual bool  remoteCommand(int, int, int, int, int);                    
    virtual void  removeFlag(world::IObject*);                               
    virtual bool  replenishAmmo(world::IObject*, float, world::IPlayer*,
                                int, int, float*, bool);                     
    virtual void  restartDemoPlayback();                 
    virtual bool  selectSpawnGroup(world::IPlayer*, int);                    
    virtual bool  selectTeam(world::IPlayer*, int);                          
    virtual void  setAirMouseSensitivity(float);                             
    virtual void  setDebugMissiles(int);                                     
    virtual void  setDebugReplenish(int);                                    
    virtual void  setDefaultLevel(const std::string&);                       
    virtual void  setDropVehicleDeviationRadius(int, int);                   
    virtual void  setExtraUAVVehicleFlightHeight(float);                     
    virtual void  setFeslEnvironment(int);                                   
    virtual void  setFogStartEndAndBase(const Vec4&);                        
    virtual void  setHitIndicationThreshold(float);                          
    virtual void  setMaximumLevelViewDistance(float);                        
    virtual void  setNoVehiclesMode(bool);                                   
    virtual void  setNumDropVehiclesForTeam(int team, int n);                
    virtual void  setSupplyDropHeight(float);                                
    virtual void  setSupplyDropNumSecsToLive(float);                         
    virtual void  setTeamDropVehicle(int, const std::string&);               
    virtual void  setTeamFlag(int, const std::string&);                      
    virtual void  setTeamLanguage(int, const std::string&);                  
    virtual void  setTeamName(int team, const std::string&);                 
    virtual void  setVehicleDropHeight(float);                               
    virtual void  startupVoipClient();                                       
    virtual void  stopPlayingVoMessages();                                   
    virtual void  suicide();                                                 
    virtual void  triggerSpecialGameEvent(SpecialGameEventType, void*);      

protected:
    volatile int m_baseRefCount;           
     
    bool        m_isLevelLoaded;       
     
     
     
     
    bool        m_isLevelLoadedXP;     
    bool        m_isPrecaching;        
                                       
    bool        m_enableVoHelp;        
     
     
     
    bool           m_voipEnabled;        
    unsigned int   m_voipServerAddress;      
    unsigned short m_voipServerPort;         
    unsigned short m_voipBFClientPort;       
     
    bool           m_isVoipClientRunning;    
    int            m_voipQuality;            
    std::string m_levelPath;           
                                       
     
     
    bool m_airMouseInverted;
    float m_airMouseSensitivity;
    int m_feslEnvironment;             
     
    std::string m_teamLanguage[2];     

     
    std::list<std::string> m_noVehiclesOmitList;    

     
     
     
    std::string m_teamFlag[3];         

     
     
    std::string m_teamDropVehicle[2];           
    int         m_numDropVehiclesForTeam[2];    
    int         m_dropVehicleDeviationRadius;   
                                                
    int         m_dropVehicleDeviationMinRadius;  

     
     
     
    float m_supplyDropHeight;
    float m_supplyDropNumSecsToLive;
    float m_vehicleDropHeight;

     
     
     
     
    std::list<std::pair<std::string, bool> > m_invalidVehicleDropObjects;

     
    VoiceMessages* m_voiceMessages;             

     
     
     
    std::map<std::string, int, NoCaseStringCompare> m_teamNameMap;  
    std::map<int, std::string> m_teamNames;                          

     
     
    std::map<unsigned int, unsigned int> m_preStoredObjects;    
     
     
     
    void* m_groundDecalObject;                        
    unsigned int m_startPreStoredNetID;     
    unsigned int m_endPreStoredNetID;     

     
     
     
    std::map<unsigned int, world::IObject*> m_controlPointMap;     
    std::map<int, std::set<int> >           m_controlPointGroups;  
     
     
    std::map<unsigned int, world::IObject*> m_flagMap;             

     
     
     
     
    std::map<unsigned int, world::IObject*> m_playerControlObjectMap;    
     
     
     
    std::map<unsigned int, world::IObject*> m_objectSpawnerMap;          
     
    std::map<unsigned int, world::IObject*> m_supplyDepotMap;            
    std::map<unsigned int, world::IObject*> m_projectileMap;             
    std::map<unsigned int, world::IObject*> m_targetObjectMap;            
     
     
    std::map<unsigned int, world::IObject*> m_remoteControlledObjectMap;    
     
    std::map<std::string, world::StrategicObjectHolder*> m_strategicObjectMap;    

     
     
    int          m_gameStatus;                  
    bool         m_isServer;                
    int          m_beginRoundState;             
    unsigned int m_nextStateChangeAtTick;       
                                                    
                                                    
                                                    
                                                    
    Vec3         m_beforeSpawnCameraPosition;   
    Vec3         m_beforeSpawnCameraDirection;    
    bool         m_useActiveCombatArea;     
    float        m_activeCombatArea1;        
    float        m_activeCombatArea2;        
    float        m_activeCombatArea3;     
    float        m_activeCombatArea4;     
     
    std::string  m_defaultLevel;                    
    bool         m_noVehiclesMode;                  
                                                    
                                                    
    bool m_byte1B0;                    

     
     
    float m_uavActiveTime;
    float m_uavReloadTime;
    float m_uavRadius;

     
     
     
    float m_extraUAVVehicleFlightHeight;

    float m_satelliteScanActiveTime;
    float m_satelliteScanReloadTime;
    float m_satelliteScanVisibleTime;
};


 
 
void sendFireMessages(unsigned int fireMask, world::IPlayer* player, world::IObject* vehicle,
                      bool flag);

}  
}  

#endif  
