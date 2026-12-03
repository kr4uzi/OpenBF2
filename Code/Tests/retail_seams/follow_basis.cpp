// [TEMP] [CHOSEN, not recovered] Drive the real follow frame arithmetic without object callbacks.
#include "../../BF2/Game/Objects/Projectiles/FollowComponents/DefaultFollowComp.cpp"
#include "component_state.h"

namespace retail_seam {
void followHorizontalBasis(dice::hfe::Mat4& frame)
{
    dice::hfe::world::makeHorizontalBasis(frame);
}
}
