// [TEMP] [CHOSEN, not recovered] The two draw inputs and outputs inside ricochet.
#pragma once
#include "../../BF2/Game/Objects/Projectiles/RicochetComponents/DefaultRicochetComp.h"
namespace retail_seam {
dice::hfe::world::DefaultRicochetComp* makeRicochet(
    dice::hfe::world::DefaultRicochetCompTemplate* objectTemplate, dice::hfe::world::IObject* owner);
void destroyRicochet(dice::hfe::world::DefaultRicochetComp* object);
int ricochetRandomStep(int seed);
float ricochetRandomDeviation(int state);
int ricochetRandomState(); // ELF static 0x08AB0660
void setRicochetRandomState(int state); // ricochet itself reseeds from WorldPref tick on every call.
}
