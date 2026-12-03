// [TEMP] [CHOSEN, not recovered] The draw/deviation inputs inside penetration.
#pragma once
#include "../../BF2/Game/Objects/Projectiles/PenetrateComponents/DefaultPenetrateComp.h"
namespace retail_seam {
dice::hfe::world::DefaultPenetrateComp* makePenetrate(
    dice::hfe::world::DefaultPenetrateCompTemplate* objectTemplate, dice::hfe::world::IObject* owner);
void destroyPenetrate(dice::hfe::world::DefaultPenetrateComp* object);
int penetrateRandomStep(int seed);
float penetrateRandomDeviation(int state, float scale);
int penetrateRandomState(); // ELF static 0x08AB0700
void setPenetrateRandomState(int state); // penetrate reseeds from WorldPref tick before deviation.
}
