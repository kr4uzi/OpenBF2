// [TEMP] [CHOSEN, not recovered] Test-only retail replay access; production linkage is unchanged.
#pragma once
#include "../../BF2/Math/Vec3.h"
namespace dice { namespace hfe { namespace world { class IObject; } } }
namespace retail_seam {
bool collisionCull(bool enabled, const dice::hfe::Vec3& camera, float radiusSquared,
                   dice::hfe::world::IObject* object, float radius);
float& collisionCullMinRadius();
}
