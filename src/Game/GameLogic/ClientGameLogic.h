#line 1 "Game/GameLogic/ClientGameLogic.h"
 
 
 
#ifndef GAME_GAMELOGIC_CLIENTGAMELOGIC_H      
#define GAME_GAMELOGIC_CLIENTGAMELOGIC_H

#include <list>
#include <string>

#include "GameLogic.h"
#include "TicketHistory.h"                  
#include "../../Core/IBase.h"               
#include "../../Core/WeakPtr.h"             

namespace dice {
namespace hfe {

class ClientGameLogic : public GameLogic
{
public:
    ClientGameLogic();
    virtual ~ClientGameLogic();

     
    virtual void  addRef();                            
    virtual int   getRef();                            
    virtual int   release();                           
    virtual void* queryInterface(unsigned int) const;  

    static IBase* create(unsigned int iid, IBase* outer);    

     
    virtual bool  init();                              
    virtual bool  close();                             
    virtual void  update(float deltaTime);             
    virtual void  reset();                             
    virtual void  restartDemoPlayback();               
    virtual void  runNextLevel();                      
    virtual void  setNextLevel(int);                   

     
    virtual void  suicide();                                                 
    virtual bool  killPlayer(world::IPlayer*, bool, bool);                   
    virtual bool  reSpawnPlayer(world::IPlayer*);                            
    virtual bool  selectSpawnGroup(world::IPlayer*, int);                    
    virtual bool  selectTeam(world::IPlayer*, int);                          
    virtual bool  selectKitAndUnlockLevel(world::IPlayer*, int, int);        

     
    virtual void  setTicketState(unsigned int team, int);                    
    virtual int   getTicketState(unsigned int team);                         
    virtual void  setDefaultNumberOfTickets(unsigned int, unsigned int);     
    virtual unsigned int getDefaultNumberOfTickets(unsigned int);            
    virtual void  setDefaultNumberOfTicketsEx(unsigned int, unsigned int,
                                              unsigned int);                 
    virtual unsigned int getDefaultNumberOfTicketsEx(unsigned int,
                                                     unsigned int);          
    virtual void  setDefaultTimeToNextAIWave(float);                         
    virtual float getDefaultTimeToNextAIWave();                              
    virtual void  setTicketLossAtEndPerMin(float);                           
    virtual float getTicketLossAtEndPerMin();                                
    virtual void  setTicketLossPerMin(unsigned int team, float);             
    virtual float getTicketLossPerMin(unsigned int team);                    

     
    virtual void  playEffect(Vec3, const world::IObjectTemplate*, Vec3);     
    virtual bool  giveDamage(world::IObject*, float, world::IPlayer*,
                             std::list<WeakPtr<world::IPlayer> >*,
                             world::IObject*, int, world::IObject*,
                             world::IObject*, Vec3, Vec3, int,
                             bool, bool, bool);                              
    virtual void  handleExplosion(Vec3, float, int, float, world::IPlayer*,
                                  world::IArmorGLComp*, int, world::IObject*,
                                  world::IObject*, float, world::IObject*,
                                  world::IObject*, float, bool, bool);       
    virtual void  handlePickup(world::IObject*, world::IPlayer*,
                               world::IObject*, bool);                       
    virtual void  handleDrop(world::IObject*, world::IPlayer*,
                             world::IObject*, bool);                         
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
    virtual void  handleCollision(world::IObject*, world::IObject*,
                             const Vec3&, const Vec3&, const Vec3&, int, int,
                             world::CollisionFaceInfo*,
                             world::CollisionFaceInfo*);                     
    virtual const std::vector<world::IObject*>& spawnMultipleObjects(const world::IObjectTemplate*, int);  
    virtual world::IObject* spawnObject(const std::string&, Vec3, Vec3, int);            
    virtual world::IObject* spawnObject(const world::IObjectTemplate*, Vec3, Vec3, int);  

     
    virtual void  checkPlayerTriggers(world::IPlayer*, world::IObject*,
                                      io::PlayerInput, bool);                
    virtual void  toggleLocalFreeCamera();                                   
    virtual TicketHistory& getTicketHistory();                               
    virtual void  setTicketHistory(const TicketHistory&);                    
    virtual void  handleEvent(EventCategory, unsigned int, EventNode*, void*);    

     
     
    virtual bool  giveDamage(world::IObject*, float, world::IPlayer*,
                             std::list<WeakPtr<world::IPlayer> >*,
                             int, world::IObject*, world::IObject*,
                             Vec3, Vec3, int, bool, bool);                   
    virtual bool  getHasPendingExit();
    virtual void  clearPendingExit();

     
    void createObject(std::string);

private:
    int           m_unknown1A8[17];
    volatile int           m_refCount;                  
    int           m_dword1F0;                  
    int           m_dword1F4;                  
    int           m_dword1F8;                  
    int           m_dword1FC;                  
    int           m_dword200;                  
    int           m_dword204;                  
    TicketHistory m_ticketHistory;             
    int           m_pendingExitTick;           
                                               
    int           m_exitKeyDownTick;           
    int           m_lastExitClearedTick;       
};

}  
}  

#endif  
