#line 1 "Physics/GeomUtil.h"
 
 
 

#ifndef PHYSICS_GEOMUTIL_H      
#define PHYSICS_GEOMUTIL_H

#include <vector>

#include "../Math/Vec3.h"
#include "LiveScalar.h"

namespace dice {
namespace hfe {

struct Mat4;

namespace world {

 
float getClosestDistanceToLine(const Vec3& point, const Vec3* start, const Vec3* end);
 
void getClosestDistanceToLine(const Vec3& point, const Vec3* start, const Vec3* end, Vec3& direction);
 
 
LiveScalar getClosestDistanceToLine(const Vec3& point, const Vec3& start, const Vec3& end, float& along);

 
 
 
 
 
bool checkFaceAndEdgeCollision(const Vec3& v0, const Vec3& v1, const Vec3& v2, const Vec3& normal,
                               const Vec3& p0, const Vec3& p1, Vec3& outHit, float& outPlaneDist,
                               float& outAlong, bool twoSided, float unusedTolerance);

 
bool checkFaceAndEdgeCollisionDoubleSided(const Vec3& v0, const Vec3& v1, const Vec3& v2,
                                          const Vec3& normal, const Vec3& p0, const Vec3& p1,
                                          Vec3& outHit, float& outPlaneDist, float& outAlong);

 
 
LiveScalar getClosestDistanceBetweenLines(const Vec3&, const Vec3&, const Vec3&, const Vec3&,
                                     float&, float&);
void generateOrthonormalBasis(Vec3&, Vec3&, Vec3&, bool);
int getIntersectionOfCapsAndEdgeInternal(const Vec3&, const Vec3&, const Vec3&, const Vec3&,
                                         float, float*);
int getIntersectionOfCapsAndEdgeNew(const Vec3&, const Vec3&, const Vec3&, const Vec3&,
                                    float, float*, Vec3*);
unsigned int classifyPointToTriEdges(const Vec3**, const Vec3&, const Vec3&);
bool checkSphereLineCollision(const Vec3&, float, const Vec3*, const Vec3*, Vec3&, Vec3&,
                              float&, int&);
bool checkSpherePointCollision(const Vec3&, float, const Vec3*, Vec3&, Vec3&, float&);

 
 
void checkSphereAndEdgeCollision(const Vec3&, float, const Vec3&, const Vec3&, std::vector<float>&);
bool checkSweptSphereToSweptSphereCollision(const Vec3&, const Vec3&, const Vec3&, const Vec3&,
                                           float, float, float&, float&, float&);
bool capsuleVsCapsuleCollision(const Vec3&, const Vec3&, const Vec3&, const Vec3&, float,
                               Vec3&, Vec3&, float&);
bool checkFaceAndSphereCollision(const Vec3*, const Vec3*, const Vec3*, const Vec3&, const Vec3&,
                                 float, Vec3&, float&, float&, bool);
bool checkShiftedFaceCollision(const Vec3&, const Vec3&, const Vec3&, const Vec3&, const Vec3&,
                               const Vec3&, float, Vec3&, float&, float&, const Mat4&);
bool checkCapsuleEdgesCollision(const Vec3& v0, const Vec3& v1, const Vec3& v2,
                                const Vec3& faceNormal, const Vec3& start, const Vec3& end,
                                float radius, Vec3& outPosition, Vec3& outNormal,
                                float& outDistance);
bool checkSphereTriCollision(const Vec3**, const Vec3&, const Vec3&, float, Vec3&, Vec3&, float&);
bool checkExpandedEdgesCollision(unsigned int, const Vec3&, const Vec3&, const Vec3&, const Vec3&,
                                 const Vec3&, const Vec3&, float, Vec3&, Vec3&, float&, float&,
                                 const Mat4&);

}  
}  
}  

#endif  
