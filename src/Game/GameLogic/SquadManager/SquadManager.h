#line 1 "Game/GameLogic/SquadManager/SquadManager.h"
 
 
 

#ifndef GAME_GAMELOGIC_SQUADMANAGER_SQUADMANAGER_H     
#define GAME_GAMELOGIC_SQUADMANAGER_SQUADMANAGER_H

#include <map>
#include <string>

#include "ISquadManager.h"
#include "Team.h"

namespace dice {
namespace hfe {

namespace world { class OrderMarker; }


class Squad;                                          

class SquadManager : public ISquadManager
{
public:
     
     
    static IBase* create(unsigned int iid, IBase* outer);

    SquadManager();
    virtual ~SquadManager();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual void reset();
    virtual void reAddDynamicSpawnGroups();
    virtual void sendSquadManagerState(int);
    virtual bool setSquadName(int, int, int, const std::string&, bool);
    virtual void setIsPrivate(int, int, bool, bool);
    virtual bool setIsAccepted(int, int, bool, OrderType, SquadOrderType, bool);
    virtual ISquadInfo* getSquadInfo(int, int);
    virtual void inviteToSquad(int, int, int, bool, bool);
    virtual bool addToSquad(int, int, int);
    virtual void removeFromSquad(int, int, int, bool);
    virtual bool setSquadLeader(int, int, int, bool);
    virtual int  getSquadLeader(int, int);
    virtual int  getFirstUnusedSquad(int) const;
    virtual void issueSquadOrder(int, int, SquadOrder&, bool);
    virtual void issueCommanderOrder(int, int, SquadOrder&, bool);
    virtual void issueRequest(int, int, SquadOrder&, bool);             
    virtual void resetSquad(int, int);
    virtual bool findNewSquadLeader(int, int, int);
    virtual void applyForCommander(int, int);
    virtual int  popNextCommanderApplicant(int);
    virtual void acceptCommander(int, int);
    virtual void declineCommander(int, int);
    virtual void resignCommander(int);
    virtual void setCommander(int, int);
    virtual int  getCommander(int);
    virtual void* getCommanderCam(int);
    virtual void setCommanderToSoldierMode(int);
    virtual void setCommanderToOverheadCamMode(int);
    virtual void setCommanderOverheadCamZoomMode(int, bool);
    virtual void removeCommanderApplicant(int, int);
    virtual void addOrderMarker(int, SquadOrder&);
    virtual void removeAllOrderMarkers();
    virtual void removeOrderMarker(int);
    virtual void updateOrderMarkers(world::IPlayer*);

     
    int   create(int team, const std::string& name);
    Team* getTeam(int team);
    const Team* getTeam(int team) const;
    void  removeAllSquads();
    void  remove(int, int);
    bool  addToSquad(int unused, int squadId, int playerId, int teamId);
    Squad* getSquad(int teamId, int squadId);
                                                                        
    float getFirstCommanderSelectDelay() const;
    void  setFirstCommanderSelectDelay(float);
    float getCommanderSelectDelay() const;
    void  setCommanderSelectDelay(float);

public:
      int                m_refCount;                  
      std::map<int, Team> m_teams;                    
      float              m_firstCommanderSelectDelay; 
      float              m_commanderSelectDelay;      
      float              m_field1C;                   
      world::OrderMarker* m_orderMarker1;              
      world::OrderMarker* m_orderMarker2;              
};

}  
}  

#endif  
