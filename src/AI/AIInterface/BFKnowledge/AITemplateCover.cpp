/* RECON: partial 33:4284 */ #include "../../../IO/Input/Input.h"
#include <iostream>
#include "../../../Core/Debug.h"

#include "AITemplateCover.h"

#include <list>

#include "AIObjectCover.h"
#include "BFGame.h"
#include "IAIObject.h"
#include "PlanePolygon.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace ai {
AITemplateCover::AITemplateCover(float coverValue)
    : m_polygon(0), m_coverValue(coverValue), m_height(0.0f), m_initialized(false),
      m_transparency(0.0f), m_portals(0), m_pathfindingPlaneCount(0), m_pathfindingPlaneCorners(0)
{
}

AITemplateCover::AITemplateCover(float coverValue, IPlanePolygon* polygon)
    : m_polygon(polygon), m_coverValue(coverValue), m_height(0.0f), m_initialized(false),
      m_transparency(0.0f), m_portals(0), m_pathfindingPlaneCount(0), m_pathfindingPlaneCorners(0)
{
}

AITemplateCover::AITemplateCover(float coverValue, BoundingBox* box, Mat4& transformation)
    : m_polygon(0), m_coverValue(coverValue), m_height(0.0f), m_initialized(false),
      m_transparency(0.0f), m_portals(0), m_pathfindingPlaneCount(0), m_pathfindingPlaneCorners(0)
{
    m_polygon = checkPointer(new PlanePolygon(box, transformation));
}

AITemplateCover::AITemplateCover()
    : m_polygon(0), m_coverValue(1.0f), m_height(0.0f), m_initialized(false), m_transparency(0.0f),
      m_portals(0), m_pathfindingPlaneCount(0), m_pathfindingPlaneCorners(0)
{
}

AITemplateCover::~AITemplateCover()
{
    delete m_polygon;
    if (m_portals)
    {
        delete[] m_portals->m_xzExtentR;
        delete[] m_portals->m_xzExtentL;
        delete[] m_portals->m_centers;
        delete[] m_portals->m_normals;
        delete m_portals;
    }
    delete[] m_pathfindingPlaneCorners;
}
/* RECON_SIMILAR 33:55621 -> 33:47379 dice::hfe::ai::AITemplateControlInfo::createPlugIn(dice::hfe::ai::IAIObject*, dice::hfe::ai::AITemplate*) [67/75] */
IAIObjectPlugIn* AITemplateCover::createPlugIn(IAIObject* object, AITemplate*  )
/* RECON: different 33:55621 */ /* recon:slot_33_55621 */ {
    return checkPointer(new AIObjectCover(object, this));
} /* end:slot_33_55621 */

void AITemplateCover::initFromObject(IAIObject* object)
/* RECON: different 33:42631 */ /* recon:slot_33_42631 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())
        return;

    delete m_polygon;
    std::list<Vec2> corners;
    Vec2 origin;
    origin.x = 0.0f;
    origin.y = 0.0f;
    corners.push_back(origin);
    m_polygon = checkPointer(new PlanePolygon(corners));
    object->getObject();
    m_initialized = true;
} /* end:slot_33_42631 */

const Vec3& AITemplateCover::getPortalCenter(unsigned int portal) const
/* recon:slot_33_49291 */ {
    BF_ASSERT(m_portals); // BF2_r.exe line 365
    return m_portals->m_centers[portal];
} /* end:slot_33_49291 */

const Vec3& AITemplateCover::getPortalNormal(unsigned int portal) const
/* recon:slot_33_53136 */ {
    BF_ASSERT(m_portals); // BF2_r.exe line 372
    return m_portals->m_normals[portal];
} /* end:slot_33_53136 */

float AITemplateCover::getPortalXZExtentR(unsigned int portal) const
/* recon:slot_33_64687 */ {
    BF_ASSERT(m_portals); // BF2_r.exe line 379
    return m_portals->m_xzExtentR[portal];
} /* end:slot_33_64687 */

float AITemplateCover::getPortalXZExtentL(unsigned int portal) const
/* recon:slot_33_51561 */ {
    BF_ASSERT(m_portals); // BF2_r.exe line 386
    return m_portals->m_xzExtentL[portal];
} /* end:slot_33_51561 */

const Vec3& AITemplateCover::getPathfindingPlaneCorner(int plane, int corner) const
/* recon:slot_33_42179 */ {
    return *(m_pathfindingPlaneCorners + plane * 3 + corner);
} /* end:slot_33_42179 */
}
}
}
