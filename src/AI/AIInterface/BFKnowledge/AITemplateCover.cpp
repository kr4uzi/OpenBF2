/* RECON: partial 33:4284 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateCover.cpp"
#include "../../../IO/Input/Input.h"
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
template <class T>
inline T* checkAllocation(T* pointer)
/* RECON: unverified */ {
    if (!pointer)
    {
        Debug(DebugTypeError, std::string("AI/AIDLL/AI/AIUtils/checkPointer.h"), 46,
              std::string("")).getStream() << "AI::Allocation failed";
    }
    return pointer;
}
static int stub_1(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }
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

void AITemplateCover::initFromObject(IAIObject* object) // [CHOSEN, not recovered] place in file chosen for registers
/* RECON: different 33:42631 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())
        return;

    delete m_polygon;

    {
        std::list<Vec2> corners; // [CHOSEN, not recovered] local name is a guess
        corners.push_back(Vec2(0.0f, 0.0f)); // [CHOSEN, not recovered] Vec2() would give the same zeros
        m_polygon = checkPointer(new PlanePolygon(corners)); // [CHOSEN, not recovered] checker name guessed, function not exact
    }
    object->getObject();
    m_initialized = true;
}

AITemplateCover::AITemplateCover(float coverValue, BoundingBox* box, Mat4& transformation)
    : m_polygon(0), m_coverValue(coverValue), m_height(0.0f), m_initialized(false),
      m_transparency(0.0f), m_portals(0), m_pathfindingPlaneCount(0), m_pathfindingPlaneCorners(0)
{
    m_polygon = checkAllocation(new PlanePolygon(box, transformation));
}

AITemplateCover::AITemplateCover()
    : m_polygon(0), m_coverValue(1.0f), m_height(0.0f), m_initialized(false), m_transparency(0.0f),
      m_portals(0), m_pathfindingPlaneCount(0), m_pathfindingPlaneCorners(0)
{
}

AITemplateCover::~AITemplateCover()
/* RECON: different 33:33073 33:57134 33:66242 */ {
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
static int stub_6(int*) /* RECON: stub 33:66242 */ { int a[40]; a[0] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; } IAIObjectPlugIn* AITemplateCover::createPlugIn(IAIObject* object, AITemplate*  )
{
    return checkAllocation(new AIObjectCover(object, this));
} 

const Vec3& AITemplateCover::getPortalCenter(unsigned int portal) const
{
    BF_ASSERT(m_portals); // BF2_r.exe line 365
    return m_portals->m_centers[portal];
} 

const Vec3& AITemplateCover::getPortalNormal(unsigned int portal) const
{
    BF_ASSERT(m_portals); // BF2_r.exe line 372
    return m_portals->m_normals[portal];
} 

float AITemplateCover::getPortalXZExtentR(unsigned int portal) const
{
    BF_ASSERT(m_portals); // BF2_r.exe line 379
    return m_portals->m_xzExtentR[portal];
} 

float AITemplateCover::getPortalXZExtentL(unsigned int portal) const
{
    BF_ASSERT(m_portals); // BF2_r.exe line 386
    return m_portals->m_xzExtentL[portal];
} 

const Vec3& AITemplateCover::getPathfindingPlaneCorner(int plane, int corner) const
{
    return *(m_pathfindingPlaneCorners + plane * 3 + corner);
}
}
}
}
