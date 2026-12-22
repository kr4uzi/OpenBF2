/* RECON: partial */ #line 1 "Game/GameLogic/SquadManager/ISquadManager.h"
 
 
 

#ifndef GAME_GAMELOGIC_SQUADMANAGER_ISQUADMANAGER_H    
#define GAME_GAMELOGIC_SQUADMANAGER_ISQUADMANAGER_H

#include <string>

#include "../../../Core/IBase.h"
#include "ISquadInfo.h"

namespace dice {
namespace hfe {

namespace world { class IPlayer; }

class ISquadManager : public IBase
{
public:
     
    virtual void reset()                                                          = 0;  
    virtual void reAddDynamicSpawnGroups()                                        = 0;  
    virtual void sendSquadManagerState(int)                                       = 0;  
    virtual bool setSquadName(int, int, int, const std::string&, bool)            = 0;  
    virtual void setIsPrivate(int, int, bool, bool)                               = 0;  
    virtual bool setIsAccepted(int, int, bool, OrderType, SquadOrderType, bool)   = 0;  
    virtual ISquadInfo* getSquadInfo(int, int)                                    = 0;  
    virtual void inviteToSquad(int, int, int, bool, bool)                         = 0;  
    virtual bool addToSquad(int, int, int)                                        = 0;  
    virtual void removeFromSquad(int, int, int, bool)                             = 0;  
    virtual bool setSquadLeader(int, int, int, bool)                              = 0;  
    virtual int  getSquadLeader(int, int)                                         = 0;  
    virtual int  getFirstUnusedSquad(int) const                                   = 0;  
    virtual void issueSquadOrder(int, int, SquadOrder&, bool)                     = 0;  
    virtual void issueCommanderOrder(int, int, SquadOrder&, bool)                 = 0;  
    virtual void issueRequest(int, int, SquadOrder&, bool)                        = 0;  
    virtual void resetSquad(int, int)                                             = 0;  
    virtual bool findNewSquadLeader(int, int, int)                                = 0;  
    virtual void applyForCommander(int, int)                                      = 0;  
    virtual int  popNextCommanderApplicant(int)                                   = 0;  
    virtual void acceptCommander(int, int)                                        = 0;  
    virtual void declineCommander(int, int)                                       = 0;  
    virtual void resignCommander(int)                                             = 0;  
    virtual void setCommander(int, int)                                           = 0;  
    virtual int  getCommander(int)                                                = 0;  
    virtual void* getCommanderCam(int)                                            = 0;  
    virtual void setCommanderToSoldierMode(int)                                   = 0;  
    virtual void setCommanderToOverheadCamMode(int)                               = 0;  
    virtual void setCommanderOverheadCamZoomMode(int, bool)                       = 0;  
    virtual void removeCommanderApplicant(int, int)                               = 0;  
    virtual void addOrderMarker(int, SquadOrder&)                                 = 0;  
    virtual void removeAllOrderMarkers()                                          = 0;  
    virtual void removeOrderMarker(int)                                           = 0;  
    virtual void updateOrderMarkers(world::IPlayer*)                              = 0;  

protected:
     
     
    ~ISquadManager() /* RECON: unverified */ {}
};

}  
}  

#endif  
