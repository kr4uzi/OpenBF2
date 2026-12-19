/* RECON: partial 33:4248 */ #include <iostream>
#include "AIObjectArmament.h"
#include "../../../Game/Objects/IItemObject.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"
#include "../../../Physics/IPhysicsNode.h"
#include "BFGame.h"
#include "IWeapon.h"
#include "../SingletonServer.h"
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/Debug.h"
#include "../../../Game/Objects/Game/Soldier.h"

namespace dice {
namespace hfe {
namespace ai {
bool AIObjectArmament::rearm(IWeapon* weapon, float amount, int side)
/* recon:slot_33_36102 */ {
    if (m_object->getSide() == side)
        return weapon->refillAmmo(amount);
    return false;
} /* end:slot_33_36102 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
bool AIObjectArmament::getProjectilePosition(Vec3& out) const
/* RECON: different 33:37099 */ /* recon:slot_33_37099 */ {
    IWeapon* const weapon = m_weapons[m_activeWeapon];
    if (!weapon)
        return false;
    world::IObject* const projectile = weapon->getProjectile();
    if (!projectile)
        return false;
    out = projectile->getAbsolutePosition();
    return true;
} /* end:slot_33_37099 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
bool AIObjectArmament::getProjectileSpeed(Vec3& out) const
/* RECON: different 33:42945 */ /* recon:slot_33_42945 */ {
    IWeapon* const weapon = m_weapons[m_activeWeapon];
    if (!weapon)
        return false;
    world::IObject* const projectile = weapon->getProjectile();
    if (!projectile)
        return false;
    out = static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(projectile))
              ->getPositionalSpeed();
    return true;
} /* end:slot_33_42945 */
}
}
}
