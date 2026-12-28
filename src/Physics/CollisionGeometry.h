/* RECON: partial */ #line 1 "Physics/CollisionGeometry.h"
 
 
 
 

#ifndef PHYSICS_COLLISIONGEOMETRY_H      
#define PHYSICS_COLLISIONGEOMETRY_H

#include <vector>

#include "../Core/IBase.h"
#include "../Math/LocalBoundingBox.h"
#include "../Math/Vec3.h"
#include "Bsp.h"                                  
#include "CollisionMeshTemplate.h"

namespace dice {
namespace hfe {

namespace io { class IStream; class INonlinearStream; }
namespace geom { class IGeometry; }

namespace world {

 
 
struct CollisionFace
{
    short v0, v1, v2;
    unsigned short material;

    CollisionFace() : v0(0), v1(0), v2(0), material(0) /* RECON: unverified */ {}
    CollisionFace(short a, short b, short c, unsigned short m)
        : v0(a), v1(b), v2(c), material(m) /* RECON: unverified */ {}
    CollisionFace(const CollisionFace& other)
        : v0(other.v0), v1(other.v1), v2(other.v2), material(other.material) /* RECON: unverified */ {}
};

 
struct CollisionMeshTemplate::Lod
{
      std::vector<CollisionFace> faces;          
      std::vector<Vec3> vertices;                
                                                          
                                                          
      Bsp bsp;                                   
      LocalBoundingBox boundingBox;              
                                                          
                                                          
                                                          
      float maxBoundingRadius;                   
 
 
      geom::IGeometry* debugMesh;               
      geom::IGeometry* dwordB0;
      geom::IGeometry* dwordB4;                 
      unsigned short* faceAdjacency;             
                                                          
                                                          
                                                          
                                                          
                                                          
                                                          
                                                          
      std::vector<unsigned short> materials;     
                                                          
      std::vector<unsigned short> edgeIndices;   
                                                          
                                                          
                                                          
     
    Lod()
    /* RECON: unverified */ {
        debugMesh = dwordB0 = dwordB4 = 0;
        faceAdjacency = 0;
    }
     
     
     
    ~Lod() /* RECON: unverified */ { delete[] faceAdjacency; }
};

 
struct CollisionGeom
{
      std::vector<CollisionLod*> lods;
      int colRemap[5];                           
};

}  
}  
}  

#endif  
