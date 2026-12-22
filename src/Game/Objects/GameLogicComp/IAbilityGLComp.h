/* RECON: partial */ #line 1 "Game/Objects/GameLogicComp/IAbilityGLComp.h"
 
 
 

#ifndef GAME_OBJECTS_GAMELOGICCOMP_IABILITYGLCOMP_H      
#define GAME_OBJECTS_GAMELOGICCOMP_IABILITYGLCOMP_H

#include "../IObjectComponent.h"
#include <cstdint>

namespace dice {
namespace hfe {
namespace world {

 
 
struct AbilityGLInfo
{
    bool hasHealingAbility;
    bool hasRepairingAbility;
    bool hasAmmoAbility;
    uint8_t padding;
    int radarRadius;
};


class IAbilityGLComp : public IObjectComponent
{
public:
    virtual AbilityGLInfo* getGLInfo() = 0;              

    virtual ~IAbilityGLComp() /* RECON: unverified */ {}                         
};

}  
}  
}  

#endif  
