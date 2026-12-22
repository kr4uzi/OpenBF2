#line 1 "Physics/CollisionMesh.h"
 
 
 

#ifndef PHYSICS_COLLISIONMESH_H      
#define PHYSICS_COLLISIONMESH_H

#include "ICollisionMesh.h"
#include "CollisionMeshTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class CollisionMesh : public ICollisionMesh
{
public:
     
    explicit CollisionMesh(CollisionMeshTemplate* meshTemplate);

     
     
     
    CollisionMesh();

    virtual ~CollisionMesh();                         

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                          
    virtual void* queryInterface(unsigned int iid) const;    

    virtual void reset();                             
     
    virtual CollisionMeshTemplate* getTemplate() const;
    virtual std::string getPathAndName() const;       
    virtual void createMaterialMapping(const IObjectTemplate* objectTemplate);   
                                                      
    virtual bool hasLod(int lod);
    virtual bool hasWreckGeom() const;
    virtual bool setGeometry(bool wreckGeom);         
    virtual void executeSetGeometry(bool);            
    virtual bool getAdjacentCollisionFaceIndices(int geometry, int lod, unsigned int face,
        BaseVector3<unsigned short, VectorTraits3<unsigned short> >&) const;     
    virtual unsigned int getVertexCount(int lod);
    virtual const void* getVertexVector(int lod);
    virtual int getMaterialForVertex(int lod, int vertex);
    virtual int getFaceCount(int lod);
    virtual const void* getFaceVector(int lod);
    virtual float getBoundingRadius(int lod);
    virtual const LocalBoundingBox* getBoundingBox(int lod);
     
    virtual bool getDistance(int lod, bool noFacingFilter, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& rayStart, const Vec3& rayEnd,
        Vec3& outNormal, Vec3& outPosition, float& outPlaneDist, float& outAlong,
        int* outMaterial, CollisionFaceInfo* faceInfo,
        bool frontFaces, bool firstHit) const;        
    virtual bool getDistancePeek(int lod, bool noFacingFilter, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& rayStart, const Vec3& rayEnd,
        Vec3& outNormal, Vec3& outPosition, float& outPlaneDist, float& outAlong,
        int* outMaterial, CollisionFaceInfo* faceInfo,
        bool frontFaces, bool firstHit) const;        
    virtual bool getDistanceToSphere(int lod, bool secondary, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& center, const Vec3& velocity, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistancesA, std::vector<float>& outDistancesB,
        std::vector<int>* outMaterials) const;        
    virtual bool getDistanceToCapsules(int lod, const Mat4& objectToWorld,
        const Mat4& worldToObject, const Vec3& p0, const Vec3& axis, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistances) const;      
    virtual void drawDebugMesh(bool wreckGeom, int lod, const Mat4& transform,
                               bool a, bool b, bool c);
    virtual int getEdgeIndexVectorSize(int lod) const;
    virtual const void* getEdgeIndexVector(int lod) const;
    virtual float getMaxBoundingRadius() const;
    virtual bool getBoundingBoxMinMax(Vec3& outMin, Vec3& outMax) const;
    virtual bool sameInstance(int, int, int, int) const;      

     
    int getGeometryCount() const;

private:
     
     
      volatile int   m_refCount;                      
      CollisionMeshTemplate* m_template;     
                                                      
      unsigned char m_geometrySelectionPending;   
      char  _pad11[3];
      int   m_geometry;                      
      unsigned char m_geometryChangeQueued;  
      char  _pad19[3];
      int   m_requestedGeometry;             
      unsigned char m_inPostFrameUpdateList; 
      char  _pad21[3];
};

}  
}  
}  

#endif  
