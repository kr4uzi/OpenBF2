/* RECON: partial 33:4170 */ #include <iostream>
#include "BFCollisionHandler.h"

namespace dice {
namespace hfe {
namespace ai {
void BFCollisionHandler::reset()
/* recon:slot_33_28707 */ {
    for (int id = 0; id < m_count; ++id)
        removeBotProjectile(id);
} /* end:slot_33_28707 */
}
}
}

namespace dice {
namespace hfe {
namespace ai {
void BFCollisionHandler::removeBotProjectile(int id)
/* recon:slot_33_21382 */ {
    m_projectiles[id]->m_active = false;
    m_projectiles[id]->m_passed = false;
} /* end:slot_33_21382 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
bool BFCollisionHandler::botProjectilePassedPoint(int id) const
/* recon:slot_33_36902 */ {
    return m_projectiles[id]->m_passed;
} /* end:slot_33_36902 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
void BFCollisionHandler::botProjectilePrePostPoints(int id, Vec3& pre, Vec3& post)
/* recon:slot_33_46643 */ {
    const float preX = m_projectiles[id]->m_prePoint.x;
    const float preY = m_projectiles[id]->m_prePoint.y;
    const float preZ = m_projectiles[id]->m_prePoint.z;
    pre.x = preX;
    pre.y = preY;
    pre.z = preZ;

    const float postX = m_projectiles[id]->m_postPoint.x;
    const float postY = m_projectiles[id]->m_postPoint.y;
    const float postZ = m_projectiles[id]->m_postPoint.z;
    post.x = postX;
    post.y = postY;
    post.z = postZ;
} /* end:slot_33_46643 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
const Vec3& BFCollisionHandler::botProjectilePrePoint(int id)
/* recon:slot_33_37733 */ {
    return m_projectiles[id]->m_prePoint;
} /* end:slot_33_37733 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
const Vec3& BFCollisionHandler::botProjectilePostPoint(int id)
/* recon:slot_33_26008 */ {
    return m_projectiles[id]->m_postPoint;
} /* end:slot_33_26008 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
const Vec3& BFCollisionHandler::botProjectileTargetPoint(int id)
/* recon:slot_33_26635 */ {
    return m_projectiles[id]->m_targetPoint;
} /* end:slot_33_26635 */
}
}
}
namespace dice {
namespace hfe {
namespace ai {
float BFCollisionHandler::botProjectileMaxHeight(int id)
/* recon:slot_33_39226 */ {
    return m_projectiles[id]->m_maxHeight;
} /* end:slot_33_39226 */
}
}
}
