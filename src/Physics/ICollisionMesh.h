#line 1 "Physics/ICollisionMesh.h"
 
 
 

#ifndef PHYSICS_ICOLLISIONMESH_H      
#define PHYSICS_ICOLLISIONMESH_H

#include <string>
#include <vector>

#include "../Core/IBase.h"
#include "../Core/WeakPtr.h"
#include "../Math/Mat4.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

struct LocalBoundingBox;

 
template <typename T> struct VectorTraits3;
template <typename T, typename Traits> class BaseVector3;

namespace world {

class CollisionFaceInfo;                  
class CollisionMeshTemplate;
class IObjectTemplate;

 
 
 
 

 
class ICollisionMesh : public IBase
{
public:
    ICollisionMesh();                                     
    virtual ~ICollisionMesh();                            

    virtual void reset()                                                    = 0;    
    virtual WeakPtr<ICollisionMesh> getWeakPtr();         
                                                          
                                                          
                                                          
    virtual CollisionMeshTemplate* getTemplate() const                      = 0;    
    virtual std::string getPathAndName() const                              = 0;    
                                                          
    virtual void createMaterialMapping(const IObjectTemplate* objectTemplate) = 0;  
                                                          
                                                          
                                                          
                                                          
    virtual bool hasLod(int lod)                                            = 0;    
    virtual bool hasWreckGeom() const                                       = 0;    
                                                          
    virtual bool setGeometry(bool wreckGeom)                                = 0;    
                                                          
    virtual void executeSetGeometry(bool)                                   = 0;    
     
     
    virtual bool getAdjacentCollisionFaceIndices(int geometry, int lod, unsigned int face,
        BaseVector3<unsigned short, VectorTraits3<unsigned short> >& out) const = 0;    
    virtual unsigned int getVertexCount(int lod)                            = 0;    
    virtual const void* getVertexVector(int lod)                            = 0;    
                                                          
                                                          
    virtual int getMaterialForVertex(int lod, int vertex)                   = 0;    
    virtual int getFaceCount(int lod)                                       = 0;    
    virtual const void* getFaceVector(int lod)                              = 0;    
    virtual float getBoundingRadius(int lod)                                = 0;    
     
     
    virtual const LocalBoundingBox* getBoundingBox(int lod)                 = 0;    

     
     
     
     
     
     
     
    virtual bool getDistance(int lod, bool noFacingFilter, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& rayStart, const Vec3& rayEnd,
        Vec3& outNormal, Vec3& outPosition, float& outPlaneDist, float& outAlong,
        int* outMaterial, CollisionFaceInfo* faceInfo,
        bool frontFaces, bool firstHit) const                               = 0;    
                                                          
                                                          
    virtual bool getDistancePeek(int lod, bool noFacingFilter, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& rayStart, const Vec3& rayEnd,
        Vec3& outNormal, Vec3& outPosition, float& outPlaneDist, float& outAlong,
        int* outMaterial, CollisionFaceInfo* faceInfo,
        bool frontFaces, bool firstHit) const                               = 0;    
     
     
    virtual bool getDistanceToSphere(int lod, bool secondary, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& center, const Vec3& velocity, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistancesA, std::vector<float>& outDistancesB,
        std::vector<int>* outMaterials) const                               = 0;    
    virtual bool getDistanceToCapsules(int lod, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& p0, const Vec3& axis, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistances) const                             = 0;    

    virtual void drawDebugMesh(bool wreckGeom, int lod, const Mat4& transform,
                               bool a, bool b, bool c)                      = 0;    
    virtual int getEdgeIndexVectorSize(int lod) const                       = 0;    
    virtual const void* getEdgeIndexVector(int lod) const                   = 0;    
    virtual float getMaxBoundingRadius() const                              = 0;    
     
    virtual bool getBoundingBoxMinMax(Vec3& outMin, Vec3& outMax) const     = 0;    
    virtual bool sameInstance(int, int, int, int) const                     = 0;    
                                                          

protected:
     
     
    WeakPtr<ICollisionMesh>::Ctrl* m_weakControl;
};

}  
}  
}  

#endif  
