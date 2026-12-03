// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#include "../../BF2/Physics/ResponsePhysicsManager.cpp"
#include "collision_culler.h"

namespace retail_seam {
bool collisionCull(bool enabled, const dice::hfe::Vec3& camera, float radiusSquared,
                   dice::hfe::world::IObject* object, float radius)
{
    CollisionTestCuller culler = {enabled, camera, radiusSquared};
    return culler.cull(object, radius);
}
float& collisionCullMinRadius() { return dice::hfe::world::s_cullMinRadius; }
}
