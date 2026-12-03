// [TEMP] [CHOSEN, not recovered] Preserve the file-local production symbols.
#include "../../BF2/Game/Objects/Projectiles/PenetrateComponents/DefaultPenetrateComp.cpp"
#include "penetrate_random.h"
namespace retail_seam {
dice::hfe::world::DefaultPenetrateComp* makePenetrate(
    dice::hfe::world::DefaultPenetrateCompTemplate* objectTemplate, dice::hfe::world::IObject* owner)
{
    auto* object = new dice::hfe::world::DefaultPenetrateComp(objectTemplate);
    object->setObject(owner);
    object->init(owner); // ELF component +0x08 and +0x0C.
    return object;
}
void destroyPenetrate(dice::hfe::world::DefaultPenetrateComp* object) { delete object; }
int penetrateRandomStep(int seed) { return dice::hfe::world::penetrateRandomStep(seed); }
float penetrateRandomDeviation(int state, float scale) { return dice::hfe::world::penetrateRandomDeviation(state, scale); }
int penetrateRandomState() { return dice::hfe::world::g_penetrateRandomState; }
void setPenetrateRandomState(int state) { dice::hfe::world::g_penetrateRandomState = state; }
}
