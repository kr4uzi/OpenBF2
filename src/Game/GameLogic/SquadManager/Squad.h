#line 1 "Game/GameLogic/SquadManager/Squad.h"
 
 
 

#ifndef GAME_GAMELOGIC_SQUADMANAGER_SQUAD_H           
#define GAME_GAMELOGIC_SQUADMANAGER_SQUAD_H

#include <set>
#include <string>

#include "ISquadInfo.h"
#include "SquadOrder.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

class Team;
namespace world { class IPlayer; }

 
 
 

class Squad : public ISquadInfo
{
public:
    explicit Squad(Team* team);
    virtual ~Squad();

     
     
    virtual const std::string& getSquadName();                    
    virtual bool  getIsPrivate();                                 
    virtual bool  getIsAccepted(SquadOrderType, OrderType);       
    virtual int   getSquadId();                                   
    virtual SquadOrder* getSquadOrders();                         
    virtual SquadOrder* getCommanderOrders();                     
    virtual SquadOrder* getRequest(SquadOrderType);               
    virtual int   getSpawnGroupId();                              
    virtual void  addSquadLeaderSpawnPoint(world::IPlayer*);      
    virtual void  removeSquadLeaderSpawnPoint(world::IPlayer*);   

     
    bool setSquadName(const std::string& name);
    bool setSquadLeader(int playerId);

    void reset(bool full);
    void setIsAccepted(bool, OrderType, SquadOrderType);

    bool addToSquad(int playerId);
    bool removeFromSquad(int playerId, bool, bool);
    bool setSquadLeader(int, int);
    void issueSquadOrder(SquadOrder&);
    void issueCommanderOrder(SquadOrder&);
    void issueRequest(SquadOrder&);

public:
      std::string   m_squadName;
      int           m_squadId;               
      int           m_leaderPlayerId;        
      bool          m_isPrivate;             
      bool          m_hasSquadOrders;        
      bool          m_hasCommanderOrders;    
      bool          m_hasRequest[4];         
      SquadOrder    m_squadOrders;
      SquadOrder    m_requests[4];
      SquadOrder    m_commanderOrders;
      int           m_spawnGroupId;          
      Team*         m_team;                  
      std::set<int> m_members;               
};

}  
}  

#endif  
