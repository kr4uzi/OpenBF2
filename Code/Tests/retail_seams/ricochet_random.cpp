// [TEMP] [CHOSEN, not recovered] Preserve the file-local production symbols.
#include "../../BF2/Game/Objects/Projectiles/RicochetComponents/DefaultRicochetComp.cpp"
#include "ricochet_random.h"
namespace retail_seam {
dice::hfe::world::DefaultRicochetComp* makeRicochet(
    dice::hfe::world::DefaultRicochetCompTemplate* objectTemplate, dice::hfe::world::IObject* owner)
{
    auto* object = new dice::hfe::world::DefaultRicochetComp(objectTemplate);
    object->setObject(owner);
    object->init(owner); // ELF component +0x08 and +0x0C are distinct owner fields.
    return object;
}
void destroyRicochet(dice::hfe::world::DefaultRicochetComp* object) { delete object; }
int ricochetRandomStep(int seed) { return dice::hfe::world::ricochetRandomStep(seed); }
float ricochetRandomDeviation(int state) { return dice::hfe::world::ricochetRandomDeviation(state); }
int ricochetRandomState() { return dice::hfe::world::g_ricochetRandomState; }
void setRicochetRandomState(int state) { dice::hfe::world::g_ricochetRandomState = state; }
}
