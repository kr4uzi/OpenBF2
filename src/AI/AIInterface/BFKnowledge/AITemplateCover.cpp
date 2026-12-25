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
        (Debug(static_cast<DebugType>(6), std::string("AI/AIDLL/AI/AIUtils/checkPointer.h"), 46,
               std::string("")) << "AI::Allocation failed");
    }
    return pointer;
}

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
/* RECON: different 33:25220 33:58359 */ {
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
IAIObjectPlugIn* AITemplateCover::createPlugIn(IAIObject* object, AITemplate*  )
{
    return checkAllocation(new AIObjectCover(object, this));
} 

void AITemplateCover::initFromObject(IAIObject* object)
/* RECON: different 33:42631 */ {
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
