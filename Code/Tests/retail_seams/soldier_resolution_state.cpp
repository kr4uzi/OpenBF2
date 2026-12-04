// [TEMP] [CHOSEN, not recovered] Access to the real manager's replay state.
#include "../../BF2/Physics/ResponsePhysicsManager.cpp"
#include "soldier_resolution_state.h"
namespace retail_seam {
std::vector<dice::hfe::world::IObject*>& soldierResolutionCandidates()
{ return dice::hfe::world::s_soldierCandidates; }
std::vector<dice::hfe::world::IObject*>& soldierResolutionObjects()
{ return dice::hfe::world::s_collisionObjects; }
int exchangeSoldierBoxPrefilter(int value)
{
    const int previous=dice::hfe::world::s_useBoxPrefilter;
    dice::hfe::world::s_useBoxPrefilter=value;
    return previous;
}
}
