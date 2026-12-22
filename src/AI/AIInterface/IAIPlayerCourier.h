#line 1 "AI/AIInterface/IAIPlayerCourier.h"
 
 
 

#ifndef AI_AIINTERFACE_IAIPLAYERCOURIER_H      
#define AI_AIINTERFACE_IAIPLAYERCOURIER_H

namespace dice {
namespace hfe {
namespace world { class IObject; }
namespace ai {

class IAIPlayerCourier
{
public:
    virtual ~IAIPlayerCourier();                  

     
     
    virtual world::IObject* getRequestedVehicle(int playerId) = 0;
    virtual world::IObject* getFirstAbilityTarget(int playerId) = 0;           
    virtual world::IObject* getResurrectTarget(int playerId) = 0;              
    virtual unsigned int getSecondAbilityTargetGridId(int playerId) = 0;       
};

}  
}  
}  

#endif  
