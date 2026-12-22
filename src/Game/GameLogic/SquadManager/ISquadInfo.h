/* RECON: partial */ #line 1 "Game/GameLogic/SquadManager/ISquadInfo.h"
 
 

#ifndef GAME_GAMELOGIC_SQUADMANAGER_ISQUADINFO_H
#define GAME_GAMELOGIC_SQUADMANAGER_ISQUADINFO_H

#include <string>

namespace dice {
namespace hfe {

namespace world { class IPlayer; }


#include "enumfwd/OrderType.h"
        

#ifndef ENUMFWD_SquadOrderType
#define ENUMFWD_SquadOrderType
enum SquadOrderType {};
#endif
   
struct SquadOrder;

class ISquadInfo
{
public:
    virtual const std::string& getSquadName() = 0;                        
    virtual bool getIsPrivate() = 0;                                      
    virtual bool getIsAccepted(SquadOrderType, OrderType) = 0;            
    virtual int getSquadId() = 0;                                         
    virtual SquadOrder* getSquadOrders() = 0;                             
    virtual SquadOrder* getCommanderOrders() = 0;                         
    virtual SquadOrder* getRequest(SquadOrderType) = 0;                   
    virtual int getSpawnGroupId() = 0;                                    
    virtual void addSquadLeaderSpawnPoint(world::IPlayer*) = 0;           
    virtual void removeSquadLeaderSpawnPoint(world::IPlayer*) = 0;        

protected:
    ~ISquadInfo() /* RECON: unverified */ {}
};

}  
}  

#endif  
