#line 1 "Game/GameLogic/SquadManager/ClientSquadManager.h"
 
 
 
#ifndef GAME_GAMELOGIC_SQUADMANAGER_CLIENTSQUADMANAGER_H      
#define GAME_GAMELOGIC_SQUADMANAGER_CLIENTSQUADMANAGER_H

#include <string>

#include "SquadManager.h"
#include "../../../Core/IBase.h"

namespace dice {
namespace hfe {

class ClientSquadManager : public SquadManager
{
public:
    ClientSquadManager();
    virtual ~ClientSquadManager();

     
    virtual void  addRef();                            
    virtual int   getRef();                            
    virtual int   release();                           
    virtual void* queryInterface(unsigned int) const;  

    static IBase* create(unsigned int iid, IBase* outer);    

     
    virtual bool setSquadName(int team, int squadId, int playerId, const std::string& name, bool local);   
    virtual void setIsPrivate(int team, int squadId, bool isPrivate, bool local);                         
    virtual bool setIsAccepted(int team, int squadId, bool accepted, OrderType orderType,
                               SquadOrderType squadOrderType, bool local);                                
    virtual void inviteToSquad(int team, int squadId, int playerId, bool invited, bool suppress);         
    virtual bool addToSquad(int team, int squadId, int playerId);                                         
    virtual void removeFromSquad(int team, int squadId, int playerId, bool clearInvite);                  
    virtual bool setSquadLeader(int team, int squadId, int playerId, bool local);                         
    virtual int  getFirstUnusedSquad(int team) const;                                                     
    virtual void issueSquadOrder(int team, int squadId, SquadOrder& order, bool local);                   
    virtual void issueCommanderOrder(int team, int squadId, SquadOrder& order, bool local);               
    virtual void issueRequest(int team, int squadId, SquadOrder& order, bool local);                      
    virtual void applyForCommander(int team, int playerId);                                               
    virtual int  popNextCommanderApplicant(int team);                                                     
    virtual void acceptCommander(int team, int playerId);                                                 
    virtual void declineCommander(int team, int playerId);                                                
    virtual void resignCommander(int team);                                                               
    virtual void setCommander(int team, int playerId);                                                    
    virtual int  getCommander(int team);                                                                  
    virtual void setCommanderToSoldierMode(int playerId);                                                 
    virtual void setCommanderToOverheadCamMode(int playerId);                                             
    virtual void setCommanderOverheadCamZoomMode(int playerId, bool zoom);                                

private:
      volatile int m_refCount;                
      int m_commanderPlayerId[2];    
                                               
                                               
};

}  
}  

#endif  
