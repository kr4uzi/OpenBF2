#line 1 "AI/AIInterface/BFKnowledge/AIObjectCover.cpp"
 

#include "AIObjectCover.h"

#include "AITemplateCover.h"
#include "PlanePolygon.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"         

#include "../../../Game/Objects/IObject.h"
#include "../../../Scene/Object/ObjectUtil.h"                 

namespace dice {
namespace hfe {
namespace ai {

namespace {

geom::IPortalMesh* portalMesh(IAIObject* object)
{
    return static_cast<geom::IPortalMesh*>(world::getPortalMesh(object->getObject(), 0));
}

}  

AIObjectCover::AIObjectCover(IAIObject* object, AITemplateCover* aiTemplate)
    : IAIObjectCover(object), m_template(aiTemplate)
{
}

AIObjectCover::~AIObjectCover()
{
}

int AIObjectCover::getId() const
{
    return AIOFCover;
}

void AIObjectCover::createInformationPlugIn(unsigned int handle, bool real)
{
    static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory)
        ->requestInformationPlugin(handle, getId(), real);                          
}

 
 
void AIObjectCover::init()
{
    if (!m_template->m_initialized)
        m_template->initFromObject(m_object);
    world::getPortalMesh(m_object->getObject(), 0);
}

 
void AIObjectCover::update()
{
}

 
 
IPlanePolygon* AIObjectCover::getObjectOutline(Mat4& transformation)
{
    return m_template->m_polygon->fromTransform(transformation);                    
}

IPlanePolygon* AIObjectCover::getObjectOutline()
{
    IPlanePolygon* const polygon = m_template->m_polygon;
    return polygon->fromTransform(m_object->getTransformation());
}

 
IPlanePolygon* AIObjectCover::getLocalObjectOutline()
{
    return m_template->m_polygon;
}

float AIObjectCover::getCoverValue() const
{
    return m_template->m_coverValue;
}

float AIObjectCover::getHeight() const
{
    return m_template->m_height;
}

float AIObjectCover::getTransparency() const
{
    return m_template->m_transparency;
}

int AIObjectCover::getPathfindingPlaneCount() const
{
    return m_template->m_pathfindingPlaneCount;
}

const Vec3& AIObjectCover::getPathfindingPlaneCorner(int plane, int corner) const
{
    return m_template->getPathfindingPlaneCorner(plane, corner);
}

 
unsigned int AIObjectCover::getPortalCount() const
{
    geom::IPortalMesh* const mesh = portalMesh(m_object);
    if (mesh)
        return mesh->getPortalCount();                                               
    return 0;
}

 
unsigned int AIObjectCover::getPortalVertexCount(unsigned int portal) const
{
    return portalMesh(m_object)->getPortalVertexCount(portal);                       
}

const Vec3& AIObjectCover::getPortalVertex(unsigned int portal, unsigned int vertex) const
{
    return portalMesh(m_object)->getPortalVertex(portal, vertex);                    
}

void AIObjectCover::getPortal(unsigned int portal, std::vector<Vec3>& out) const
{
    portalMesh(m_object)->getPortal(portal, out);                                    
}

 
const Vec3& AIObjectCover::getPortalNormal(unsigned int portal) const
{
    return m_template->getPortalNormal(portal);
}

const Vec3& AIObjectCover::getPortalCenter(unsigned int portal) const
{
    return m_template->getPortalCenter(portal);
}

float AIObjectCover::getPortalXZExtentR(unsigned int portal) const
{
    return m_template->getPortalXZExtentR(portal);
}

float AIObjectCover::getPortalXZExtentL(unsigned int portal) const
{
    return m_template->getPortalXZExtentL(portal);
}

}  
}  
}  
