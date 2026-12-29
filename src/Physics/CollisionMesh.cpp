/* RECON: partial 33:3732 */ #line 1 "Physics/CollisionMesh.cpp"
 
 
#include <cstdio>
#include <iostream>
#include "CollisionMesh.h"

#include "../Core/Debug.h"
#include "../Core/Ids.h"
#include "CollisionManager.h"                  

namespace dice {
namespace hfe {
namespace world {

extern ICollisionManager* collisionManager;    

static const bool debugGeometryChanges = false;

 
 
ICollisionMesh::ICollisionMesh()
{
    m_weakControl = 0;
}

 
 
 
 
ICollisionMesh::~ICollisionMesh()
{
    if (m_weakControl)
    {
        m_weakControl->target = 0;
        WeakPtr<ICollisionMesh>::Ctrl* ctrl = m_weakControl;
        if (--ctrl->refCount == 0)
            ::operator delete(ctrl);
    }
}

 
 
 
 
WeakPtr<ICollisionMesh> ICollisionMesh::getWeakPtr()
/* RECON: different 33:65245 */ {
    if (!m_weakControl)
    {
        m_weakControl = static_cast<WeakPtr<ICollisionMesh>::Ctrl*>(
            ::operator new(sizeof(WeakPtr<ICollisionMesh>::Ctrl)));
        m_weakControl->refCount = 1;
        m_weakControl->target = this;
    }
    WeakPtr<ICollisionMesh> handle;
    handle.m_ctrl = m_weakControl;
    ++m_weakControl->refCount;
    return handle;
}

 
 
CollisionMesh::CollisionMesh()
/* RECON: different 33:60000 */ {
    m_refCount = 1;
    Debug(DEBUGTYPE_6, "Physics/CollisionMesh.cpp", 31)
        << "Need collsion mesh template as argument";
}

 
 
 
CollisionMesh::CollisionMesh(CollisionMeshTemplate* meshTemplate)
{
    m_refCount = 1;                               
    m_template = meshTemplate;                    
    m_geometrySelectionPending = 1;               
    m_geometry = 0;                               
    m_geometryChangeQueued = 0;                   
    m_requestedGeometry = 0;                      
    m_inPostFrameUpdateList = 0;                  
}

CollisionMesh::~CollisionMesh() {}

void CollisionMesh::reset()
{
    m_geometrySelectionPending = 1;
    setGeometry(false);
}
bool CollisionMesh::setGeometry(bool wreckGeom)
{
    char message[320];

    if (!m_template->m_loaded)
        return true;

    if (getGeometryCount() <= 1 && wreckGeom == true)
    {
        if (debugGeometryChanges)
            sprintf(message, "%s%s has no wreck geometry (%d, %d)",
                    m_template->m_directory.c_str(), m_template->m_name.c_str(),
                    m_geometry, m_requestedGeometry);
        return false;
    }

    const int geometry = (wreckGeom == true);
    if (geometry == m_requestedGeometry)
    {
        m_geometrySelectionPending = 0;
    }
    else
    {
        m_geometryChangeQueued = 1;
        m_requestedGeometry = geometry;
        if (m_geometrySelectionPending == 1)
        {
            executeSetGeometry(true);             
        }
        else if (!m_inPostFrameUpdateList)
        {
            collisionManager->addToPostFrameUpdate(this);    
            m_inPostFrameUpdateList = 1;
        }
    }
    return true;
}
void CollisionMesh::executeSetGeometry(bool)
/* RECON: different 33:50086 */ {
    if (m_geometryChangeQueued)
    {
        m_geometryChangeQueued = 0;
        m_geometry = m_requestedGeometry;
        m_geometrySelectionPending = 0;
        m_inPostFrameUpdateList = 0;
    }
}

int CollisionMesh::getGeometryCount() const
{
    return static_cast<int>(m_template->m_lods.size());
}

 
 
bool CollisionMesh::hasLod(int lod)
{
    if (!m_template->m_loaded)
        return false;
    if (m_geometrySelectionPending == 1)
        setGeometry(false);                       
    return m_template->isLodValid(m_geometry, lod);
}

unsigned int CollisionMesh::getVertexCount(int lod)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return m_template->getVertexCount(m_geometry, lod);
}

 
const void* CollisionMesh::getVertexVector(int lod)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return m_template->getVertexVector(m_geometry, lod);
}

 
int CollisionMesh::getMaterialForVertex(int lod, int vertex)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return (unsigned short)m_template->getMaterialForVertex(m_geometry, lod, vertex);
}

 
int CollisionMesh::getFaceCount(int lod)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return m_template->getFaceCount(m_geometry, lod);
}

const void* CollisionMesh::getFaceVector(int lod)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return m_template->getFaceVector(m_geometry, lod);
}

 
 
float CollisionMesh::getBoundingRadius(int lod)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return m_template->getBoundingRadius(m_geometry, lod);
}

 
const LocalBoundingBox* CollisionMesh::getBoundingBox(int lod)
{
    if (m_geometrySelectionPending == 1) setGeometry(false);
    return m_template->getBoundingBox(m_geometry, lod);
}

 
void CollisionMesh::drawDebugMesh(bool wreckGeom, int lod, const Mat4& transform,
                                  bool a, bool b, bool c)
/* RECON: different 33:52069 */ {
    if (getGeometryCount() > 1 || wreckGeom != true)
    {
        const int geometry = (wreckGeom == true);
        m_template->drawDebugMesh(geometry, lod, transform, a, b, c);
    }
}

 
bool CollisionMesh::getAdjacentCollisionFaceIndices(int geometry, int lod, unsigned int face,
    BaseVector3<unsigned short, VectorTraits3<unsigned short> >& out) const
{
    return m_template->getAdjacentCollisionFaceIndices(geometry, lod, face, out);
}

void CollisionMesh::addRef()  { ++m_refCount; }

int  CollisionMesh::getRef()  { return m_refCount; }

int  CollisionMesh::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

void* CollisionMesh::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)           return const_cast<CollisionMesh*>(this);
    if (iid == IID_ICollisionMesh)  return const_cast<CollisionMesh*>(this);
    return 0;
}

CollisionMeshTemplate* CollisionMesh::getTemplate() const { return m_template; }

std::string CollisionMesh::getPathAndName() const
{
    CollisionMeshTemplate* tmpl = m_template;
    return tmpl->m_directory + tmpl->m_name;
}

 
 
void CollisionMesh::createMaterialMapping(const IObjectTemplate* objectTemplate)
{
    m_template->createMaterialMapping(objectTemplate);
}

 
 
bool CollisionMesh::hasWreckGeom() const
{
    return getGeometryCount() > 1;
}

bool CollisionMesh::getDistance(int lod, bool noFacingFilter, const Mat4& objectToWorld,
    const Mat4& worldToObject, const Vec3& rayStart, const Vec3& rayEnd,
    Vec3& outNormal, Vec3& outPosition, float& outPlaneDist, float& outAlong,
    int* outMaterial, CollisionFaceInfo* faceInfo, bool frontFaces, bool firstHit) const
{
    const bool hit = m_template->getDistance(m_geometry, lod, noFacingFilter, objectToWorld,
                                             worldToObject, rayStart, rayEnd, outNormal,
                                             outPosition, outPlaneDist, outAlong, outMaterial,
                                             faceInfo, frontFaces, firstHit);
    if (faceInfo)
    {
        reinterpret_cast<unsigned char*>(faceInfo)[0] = static_cast<unsigned char>(lod);
        reinterpret_cast<unsigned char*>(faceInfo)[1] = static_cast<unsigned char>(m_geometry);
    }
    return hit;
}

bool CollisionMesh::getDistancePeek(int lod, bool noFacingFilter, const Mat4& objectToWorld,
    const Mat4& worldToObject, const Vec3& rayStart, const Vec3& rayEnd,
    Vec3& outNormal, Vec3& outPosition, float& outPlaneDist, float& outAlong,
    int* outMaterial, CollisionFaceInfo* faceInfo, bool frontFaces, bool firstHit) const
/* RECON: different 33:51594 */ {
    if (!m_template->isLodValid(m_requestedGeometry, lod))
        return false;

    const bool hit = m_template->getDistance(m_requestedGeometry, lod, noFacingFilter,
                                             objectToWorld, worldToObject, rayStart, rayEnd,
                                             outNormal, outPosition, outPlaneDist, outAlong,
                                             outMaterial, faceInfo, frontFaces, firstHit);
    if (faceInfo)
    {
        reinterpret_cast<unsigned char*>(faceInfo)[0] = static_cast<unsigned char>(lod);
        reinterpret_cast<unsigned char*>(faceInfo)[1] = static_cast<unsigned char>(m_geometry);
    }
    return hit;
}

 
 
bool CollisionMesh::getDistanceToSphere(int lod, bool secondary, const Mat4& objectToWorld,
    const Mat4& worldToObject, const Vec3& center, const Vec3& velocity, float radius,
    std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
    std::vector<float>& outDistancesA, std::vector<float>& outDistancesB,
    std::vector<int>* outMaterials) const
{
    return m_template->getDistanceToSphere(m_geometry, lod, secondary, objectToWorld,
                                           worldToObject, center, velocity, radius, outNormals,
                                           outPositions, outDistancesA, outDistancesB,
                                           outMaterials);
}

bool CollisionMesh::getDistanceToCapsules(int lod, const Mat4& objectToWorld,
    const Mat4& worldToObject, const Vec3& p0, const Vec3& axis, float radius,
    std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
    std::vector<float>& outDistances) const
{
    return m_template->getDistanceToCapsules(m_geometry, lod, objectToWorld, worldToObject,
                                             p0, axis, radius, outNormals, outPositions,
                                             outDistances);
}

int CollisionMesh::getEdgeIndexVectorSize(int lod) const
{
    return m_template->getEdgeIndexVectorSize(m_geometry, lod);
}

const void* CollisionMesh::getEdgeIndexVector(int lod) const
{
    return m_template->getEdgeIndexVector(m_geometry, lod);
}

float CollisionMesh::getMaxBoundingRadius() const
{
    return m_template->getMaxBoundingRadius();
}

 
 
bool CollisionMesh::getBoundingBoxMinMax(Vec3& outMin, Vec3& outMax) const
{
    return m_template->getBoundingBoxMinMax(outMin, outMax);
}

 
bool CollisionMesh::sameInstance(int a, int b, int c, int d) const
{
    return this->sameInstance(a, b, c, d);        
}

}  
}  
}  
