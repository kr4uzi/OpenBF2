#ifndef GAME_OBJECTS_GAMELOGICCOMP_IABILITYGLCOMP_H
#define GAME_OBJECTS_GAMELOGICCOMP_IABILITYGLCOMP_H

#include "../IObjectComponent.h"
#include <stdint.h>

namespace dice {
namespace hfe {
namespace world {

struct AbilityGLInfo
{
    bool hasHealingAbility;
    bool hasRepairingAbility;
    bool hasAmmoAbility;
    ::uint8_t padding;
    int radarRadius;
};
typedef char check_sizeof_AbilityGLInfo_____8[(sizeof(AbilityGLInfo) == 8) ? 1 : -1];

class IAbilityGLComp : public IObjectComponent
{
public:
    virtual AbilityGLInfo* getGLInfo() = 0;

    virtual ~IAbilityGLComp() {}
};

}
}
}

#endif
