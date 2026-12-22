#line 1 "Physics/CollisionMeshTemplate.h"
 
 
 
 
 

#ifndef PHYSICS_COLLISIONMESHTEMPLATE_H      
#define PHYSICS_COLLISIONMESHTEMPLATE_H

#include <string>
#include <vector>

#include "../Math/Mat4.h"
#include "../Math/Vec3.h"
#include "Bsp.h"

namespace dice {
namespace hfe {

namespace io { class IStream; class INonlinearStream; }
namespace geom {
class IGeometry;
 
struct DebugXMeshFaceColorInfo
{
    int firstIndex;
    int indexCount;
    Vec3 color;
};

}

 
 
template <typename T> struct VectorTraits3;
template <typename T, typename Traits> class BaseVector3;

namespace world {

class CollisionFaceInfo;
class IObjectTemplate;
struct CollisionGeom;
struct CollisionFace;

class CollisionMeshTemplate
{
public:
    struct Lod;
    CollisionMeshTemplate();

     
    virtual ~CollisionMeshTemplate();

     
     
    void createMaterialMapping(const IObjectTemplate* objectTemplate);

     
     
    bool load(io::INonlinearStream* stream, const IObjectTemplate* owner, bool fromFile);
    void setVersionToLoad(unsigned int major, unsigned int minor);   
    void addVertex(int geom, int lod, const Vec3& v);               
    void addFace(int geom, int lod, unsigned int a, unsigned int b, unsigned int c,
                 unsigned short material);
    Lod* getValidLod(int geom, int lod);                   
    const Lod* getValidLod(int geom, int lod) const;
    void verifyPivot() const;                                        
    void setUseCollisionAsFirstPerson();                             
     
    void giveVerticesMaterial();                                    
    void buildDebugMeshes(bool wreck);
    void destroyDebugMeshes(bool wreck);
    void buildDebugMesh(int geom, int lod, bool wreck);
    void createDebugMesh(geom::IGeometry** output, const std::string& name,
        int vertexCount, int faceCount, unsigned char* vertices, unsigned short* indices,
        std::vector<geom::DebugXMeshFaceColorInfo> colors);
    void extractAdjacencyFromDebugMesh(const std::string& name, int vertexCount, int faceCount,
        unsigned char* vertices, unsigned short* indices,
        std::vector<geom::DebugXMeshFaceColorInfo> colors, unsigned short** output);
    void debugInfoToLog(int level) const;
                                                                    

    bool isGeomValid(int geom) const;
    bool isLodValid(int geom, int lod) const;                        

     
    void buildEdgeInfo();                                           
    void addEdgeIndex(int geom, int lod, int index);                
    bool save(io::INonlinearStream* stream);                        
    bool verify() const;                                            
    unsigned int getVertexCount(int geom, int lod) const;
    const Vec3* getVertexVector(int geom, int lod) const;           
    int  getMaterialForVertex(int geom, int lod, int vertex) const; 
    int  getFaceCount(int geom, int lod) const;
    const CollisionFace* getFaceVector(int geom, int lod) const;    
    float getBoundingRadius(int geom, int lod) const;               
    const LocalBoundingBox* getBoundingBox(int geom, int lod) const;

     
     
     
    bool getDistance(int geom, int lod, bool noFacingFilter,
        const Mat4& objectToWorld, const Mat4& worldToObject,
        const Vec3& rayStart, const Vec3& rayEnd, Vec3& outNormal, Vec3& outPosition,
        float& outPlaneDist, float& outAlong, int* outMaterial, CollisionFaceInfo* faceInfo,
        bool frontFaces, bool firstHit) const;
     
     
    bool getDistanceToSphere(int geom, int lod, bool secondary,
        const Mat4& objectToWorld, const Mat4& worldToObject,
        const Vec3& center, const Vec3& velocity, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistancesA, std::vector<float>& outDistancesB,
        std::vector<int>* outMaterials) const;                
     
     
    bool getDistanceToCapsules(int geom, int lod,
        const Mat4& objectToWorld, const Mat4& worldToObject,
        const Vec3& p0, const Vec3& axis, float radius,
        std::vector<Vec3>& outNormals, std::vector<Vec3>& outPositions,
        std::vector<float>& outDistances) const;
    void drawDebugMesh(int geom, int lod, const Mat4& transform,
                       bool a, bool b, bool c);
    int  getEdgeIndexVectorSize(int geom, int lod) const;
    const unsigned short* getEdgeIndexVector(int geom, int lod) const;    
    const Lod* getValidLodRaw(int geom, int lod) const;    
    Lod* getValidLodRaw(int geom, int lod);
    float getMaxBoundingRadius() const;                             
    bool getBoundingBoxMinMax(Vec3& outMin, Vec3& outMax) const;    
    bool sameInstance(int geomA, int lodA, int geomB, int lodB) const;    
    bool getAdjacentCollisionFaceIndices(int geom, int lod, unsigned int face,
        BaseVector3<unsigned short, VectorTraits3<unsigned short> >& out) const;

     
     
    static std::vector<const BspNode::Face*> m_temporaryFaces;

     
    std::vector<CollisionGeom> m_lods;          
    int             m_field10;                  
    unsigned short* m_materialIndex;            
    int             m_materialCount;            
                                                
    int             m_field1C;                  
    std::string     m_directory;                
    std::string     m_name;                     
    IObjectTemplate* m_ownerTemplate;           
    unsigned char   m_loaded;                   
    unsigned char   m_loadRequested;            
    int             m_dataSize;                 
    short           m_versionToLoad;            
    short           m_versionToLoad2;           
};

typedef CollisionMeshTemplate::Lod CollisionLod;

}  
}  
}  

#include "CollisionGeometry.h"

#endif  
