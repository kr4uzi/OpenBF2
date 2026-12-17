/* RECON: partial 33:952 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "CombatArea.h"
#include "../Objects/IPlayer.h"
#include "../Objects/IObject.h"
#include "../Objects/ObjectTemplate.h"
#include "../Objects/IPlayerControlObjectTemplate.h"
#include "../../Core/Ids.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
bool CombatArea::checkIfActiveToPlayer(world::IPlayer* player)
/* RECON: different 33:25328 */ /* recon:slot_33_25328 */ {
    if (!player)
        return false;

    world::IObject* vehicle = player->getVehicle();
    if (!vehicle)
        return false;
    if (!vehicle->queryInterface(world::IID_IPlayerControlObject))
        return false;

    const int playerTeam = player->getTeam();

    int vehicleCategory = 0;
    world::IObject* again = player->getVehicle();
    world::IPlayerControlObjectTemplate* pcoTemplate =
        static_cast<world::IPlayerControlObjectTemplate*>(
            again->getTemplate()->queryInterface(world::IID_IPlayerControlObjectTemplate));
    if (pcoTemplate)
        vehicleCategory = pcoTemplate->getVehicleCategory();

    if (playerTeam && m_team && playerTeam != m_team)
        return false;

    if (m_vehicleCategory == 4)
        return true;
    if (m_vehicleCategory == vehicleCategory)
        return true;

    if (m_vehicleCategory == 5 && static_cast<unsigned int>(vehicleCategory - 2) <= 1u)
        return true;
    return false;
} /* end:slot_33_25328 */

bool CombatArea::checkPositionPolygon(const Vec3& position) const
/* RECON: different 33:16638 */ /* recon:slot_33_16638 */ {
    bool inside = false;
    const int count = static_cast<int>(m_points.size());
    if (count <= 0)
        return false;

    for (int i = 0, next = 0; i < count; ++i)
    {
        const Vec2& cur = m_points[i];
        if (++next == count)
            next = 0;
        const Vec2& nxt = m_points[next];

        const bool curAbove = position.z > cur.y;
        const bool nxtAbove = position.z > nxt.y;
        if (curAbove == nxtAbove)
            continue;

        const float crossX = (position.z - cur.y) / (nxt.y - cur.y) * (nxt.x - cur.x) + cur.x;
        if (position.x > crossX)
            inside = !inside;
    }
    return inside;
} /* end:slot_33_16638 */

bool CombatArea::checkPositionRect(const Vec3& position) const
/* recon:slot_33_21924 */ {
    if (position.x < m_minX || m_maxX < position.x ||
        position.z < m_minZ || m_maxZ < position.z)
        return false;
    return true;
} /* end:slot_33_21924 */

bool CombatArea::isClockwise() const
/* RECON: different 33:14560 */ /* recon:slot_33_14560 */ {
    const float dx = m_points[1].x - m_points[0].x;
    const float dz = m_points[1].y - m_points[0].y;
    Vec3 position;
    position.x = -dz + (m_points[1].x + m_points[0].x) * 0.5f;
    position.y = 0.0f;
    position.z = dx + (m_points[1].y + m_points[0].y) * 0.5f;
    return !checkPositionPolygon(position);
} /* end:slot_33_14560 */
}
}
