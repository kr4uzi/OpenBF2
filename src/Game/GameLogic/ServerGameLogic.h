#line 1 "Game/GameLogic/ServerGameLogic.h"
 
 
 
 

#ifndef GAME_GAMELOGIC_SERVERGAMELOGIC_H      
#define GAME_GAMELOGIC_SERVERGAMELOGIC_H

#include <map>
#include <vector>

#include "GameLogic.h"
#include "TicketHistory.h"                  
#include "../../Core/IBase.h"    

namespace dice {
namespace hfe {

namespace world { class IProjectileObject; }
class GameEvent;

class ServerGameLogic : public GameLogic
{
public:
    ServerGameLogic();                                 

     
     
     
     
    virtual void  addRef();                            
    virtual int   getRef();                            
    virtual int   release();                           
    virtual void* queryInterface(unsigned int) const;  

     
    static IBase* create(unsigned int iid, IBase* outer);

     
     
    virtual bool init();
     
     
    virtual ~ServerGameLogic();
    virtual bool unload();

     
    virtual void  update(float deltaTime);             
    virtual void  reset();                             

    virtual void  playEffect(Vec3 position, const world::IObjectTemplate* effect, Vec3 direction);
    virtual const std::vector<world::IObject*>& spawnMultipleObjects(const world::IObjectTemplate* objectTemplate, int count);
    virtual world::IObject* spawnObject(const std::string& name, Vec3 position, Vec3 rotation, int team);
    virtual world::IObject* spawnObject(const world::IObjectTemplate* objectTemplate, Vec3 position,
                                        Vec3 rotation, int team);

     
     
     
     
    void createObject(std::string name);

     
    void moveLocalHumanPlayerToCamera();
     
    void printCameraCoordToConsole() const;

     
     
    virtual void  checkPlayerTriggers(world::IPlayer* player, world::IObject* vehicle,
                                      io::PlayerInput input, bool flag);

     
     
     
    static void checkSpecialForcesTriggers(world::IPlayer* player, world::IObject* soldier,
                                           const io::PlayerInput& input);

     
     
     
    void toggleEntryPoint(world::IPlayer* player, bool enter);
     
    bool pickUpClosestKit(world::IPlayer* player, world::IObject* soldier,
                          float radius);
     
    void getNewKit(world::IPlayer* player);

     
    void  setGameStatus(GameStatus status, bool, float delay);    
                                                       
                                                       
                                                       
    void  uPreGame(float deltaTime);
    void  uFirstPreGame();
     
     
    void  uPlayingSpawning(float deltaTime);
     
     
    virtual bool killPlayer(world::IPlayer* player, bool a, bool b);
    void  spawnPlayer(world::IPlayer* player,
                      std::pair<Vec3, Vec3>* at);
                       
    virtual void handleEvent(EventCategory category, unsigned int id,
                             EventNode* node, void* data);           

     
     
    int _createPlayer(world::IPlayer* player);         
                                                       
    int _createObject(world::IObject* object);         
     
    int _destroyObject(world::IObject* object);
    int _destroyPlayer(world::IPlayer* player);

    void  uPlayingInsideGameArea(float deltaTime);
    int   getTicketLimitReachedId(unsigned int teamIndex, int tickets);
    void  uPlayingTicketSystem(float deltaTime);
    void  uPlaying(float deltaTime);                   
     
    void uPlayingWinner();
     
    int handleGameEventManagerEvent(world::IPlayer* player, GameEvent* event);
    void  uFirstPlaying();                             
    void  uEndGame(float deltaTime);
    void  uFirstEndGame();
    void  restartMap();                                
    void  loadNextLevel();                             
    int   calcNextMapIndex() const;                    
     
     
    void  endGame(unsigned int winnerTeam, int victoryType);

     
    int getCurrentLevel() const;
    int getNextLevel() const;                          

     
     
    friend class StatusMonitor;
     
    friend struct GameLogicConsoleAccess;


     
     
    virtual bool  close();                               
    virtual unsigned int getDefaultNumberOfTickets(unsigned int);            
    virtual unsigned int getDefaultNumberOfTicketsEx(unsigned int,
                                                     unsigned int);          
    virtual float getDefaultTimeToNextAIWave();                              
    virtual float getHitIndicationThreshold();                               
    virtual bool  getOutputPlayerStats();                                    
    virtual bool  getPause() const;                                          
    virtual TicketHistory& getTicketHistory();                               
    virtual float getTicketLossAtEndPerMin();                                
    virtual float getTicketLossPerMin(unsigned int team);                    
    virtual int   getTicketState(unsigned int team);                         
    virtual bool  giveDamage(world::IObject*, float, world::IPlayer*,
                             std::list<WeakPtr<world::IPlayer> >*,
                             world::IObject*, int, world::IObject*,
                             world::IObject*, Vec3, Vec3, int,
                             bool, bool, bool);                              
                                                                             
    virtual void  handleCollision(world::IObject*, world::IObject*,
                             const Vec3&, const Vec3&, const Vec3&, int, int,
                             world::CollisionFaceInfo*,
                             world::CollisionFaceInfo*);                     
    virtual bool  handleCollisionForProjectile(world::IObject*, world::IObject*,
                             const Vec3&, const Vec3&, const Vec3&, int, int,
                             world::CollisionFaceInfo*,
                             world::CollisionFaceInfo*);                     
    virtual bool  handleCollisionForReplenisher(bool, world::IObject*,
                             world::IObject*, const Vec3&, const Vec3&,
                             const Vec3&, int, int);                         
    virtual bool  handleCollisionForResurrecter(world::IObject*, world::IObject*,
                             float, float, const Vec3&, const Vec3&,
                             const Vec3&, int, int);                         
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
    virtual bool  reSpawnPlayer(world::IPlayer*);                            
    virtual bool  replenishAmmo(world::IObject*, float, world::IPlayer*,
                                int, int, float*, bool);                     
    virtual void  runNextLevel();                        
    virtual bool  selectKitAndUnlockLevel(world::IPlayer*, int, int);        
    virtual bool  selectSpawnGroup(world::IPlayer*, int);                    
    virtual bool  selectTeam(world::IPlayer*, int);                          
    virtual void  setDefaultNumberOfTickets(unsigned int, unsigned int);     
    virtual void  setDefaultNumberOfTicketsEx(unsigned int, unsigned int,
                                              unsigned int);                 
    virtual void  setDefaultTimeToNextAIWave(float);                         
    virtual void  setHitIndicationThreshold(float);                          
    virtual void  setNextLevel(int);                                         
    virtual void  setOutputPlayerStats(bool);                                
    virtual void  setPause(bool);                                            
    virtual void  setTicketHistory(const TicketHistory&);                    
    virtual void  setTicketLossAtEndPerMin(float);                           
    virtual void  setTicketLossPerMin(unsigned int team, float);             
    virtual void  setTicketState(unsigned int team, int);                    

     
     
    void setNumberOfTickets(unsigned int team, unsigned int tickets);
    void setTicketLimit(unsigned int team, int id, int limit);
    void setTicketChangePerSecond(unsigned int team, float rate);
    void setUnlocks(world::IPlayer* player, std::map<int, int>* unlocks);
     
    void setUnlockAll(bool enabled);
     
     
    bool resurrect(world::IProjectileObject* projectile, world::IObject* object,
                   float amount, float resurrectDamage, float restoreHitPoints,
                   world::IPlayer* player, int materialA, int materialB);
     
    unsigned int getNumberOfTickets(unsigned int team) const;    
    int   getTicketLimit(unsigned int team, int key);            
    float getTicketChangePerSecond(unsigned int team);
    virtual void  suicide();                                                 
     
    void moveLocalHumanPlayerToPoint(const Vec3& position);
     
    void moveLocalHumanCameraToPoint(const Vec3& position);
    virtual void  toggleLocalFreeCamera();                                   
    void do_toggleFreeCamera(world::IPlayer*);           
    virtual void  togglePause();                                             
    virtual void  triggerSpecialGameEvent(SpecialGameEventType, void*);      

protected:
     
    int          m_unknown1A4[17];
    volatile int          m_refCount;                           
    bool         m_preGame;                            
    bool         m_firstPlaying;                       
    bool         m_firstEndGame;                       
    unsigned int m_roundStartTick;                     
    unsigned int m_tickCount;                          
    float        m_startDelay;                         
                                                       
    float        m_endOfRoundDelay;                    
                                                       
    int          m_dword204;                           
    float        m_defaultTimeToNextAIWave;            
    float        m_timeToNextAIWave;                   
    int          m_roundsPlayed;                       
    bool         m_roundGoing;                         
    float        m_ticketChangeRemainder[2];           
                                                       
    float        m_ticketChangePerSecond[2];           
    bool         m_byte228;                            
    bool         m_byte229;                            
    float        m_ticketLossPerMin[2];                
    float        m_ticketLossAtEndPerMin;              
    unsigned int m_defaultNumberOfTickets[2];          
    bool         m_byte240;                            
    bool         m_byte241;                            
    std::map<int, int> m_ticketLimits[2];              
    int          m_previousTicketCount[2];             
                                                       
    float        m_hitIndicationThreshold;             
    bool         m_byte268;                            
    bool         m_byte269;                            
    bool         m_unlockAll;                          
    bool         m_byte26B;                            
    int          m_statusBeforePause;                  
    bool         m_outputPlayerStats;                  
    float        m_spawnObjectSpeed;                  
    int          m_currentLevel;                       
    int          m_nextLevel;                          
    TicketHistory m_ticketHistory;                     
    bool         m_shouldUpdateTicketSystem;           
    bool         m_byte28D;                            
     
     
};

}  
}  

#endif  
