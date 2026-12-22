/* RECON: partial */ #line 1 "Game/Objects/IControlPoint.h"
 
 

#ifndef GAME_OBJECTS_ICONTROLPOINT_H      
#define GAME_OBJECTS_ICONTROLPOINT_H

#include <vector>

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

struct SupplyGroup;                                   

class IControlPoint : public IBase
{
public:
    virtual unsigned int getAreaValueTeam1() = 0;                             
    virtual unsigned int getAreaValueTeam2() = 0;                             
    virtual void  setTeam(unsigned int team) = 0;                             
    virtual int   getTeam() = 0;                                              
    virtual void  setPlayer(int playerId) = 0;                                
    virtual int   getPlayer() = 0;                                            
    virtual void  reset() = 0;                                                
    virtual bool  getAllowCaptureByTeam(int team) = 0;                        
    virtual void  setAllowCaptureByTeam(int team, bool allow) = 0;            
    virtual float getTimeUntilTakeOver() = 0;                                 
    virtual bool  getShowOnMinimap() = 0;                                     
    virtual void  setTakeOverChangePerSecond(float rate) = 0;                 
    virtual float getTakeOverChangePerSecond() const = 0;                     
    virtual bool  getSupplyGroupsNeeded(int team, std::vector<SupplyGroup>& out) = 0;    
    virtual void  refreshFlags() = 0;                                         
    virtual void  setFlag(int team, bool) = 0;                                
    virtual int   getFlag() const = 0;                                        
    virtual void  setCapturingState(int state) = 0;                           
    virtual int   getCapturingState() const = 0;                              
    virtual float getTakeOverCounter() = 0;                                   

protected:
    ~IControlPoint() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
