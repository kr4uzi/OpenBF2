/* RECON: partial 33:3846 */ #line 1 "Math/TriangleToAABBIntersection.cpp"
#include <iostream>
#include "TriangleToAABBIntersection.h"
#include "../Platform/X87Compat.h"
#include <cmath>

namespace dice { namespace hfe {
namespace {

#if DEDICATED && !defined(_MSC_VER)
 
float triangleNegative(float value)
/* RECON: unverified */ {
#if defined(BF2X87_SOFT_EXTENDED)
    return -value;
#else
     
    volatile float result=-value; return result;
#endif
}

float distanceAt(const float* normal, const float* corner, float distance)
/* RECON: unverified */ {
    return normal[0]*corner[0] + normal[1]*corner[1] + normal[2]*corner[2] + distance;
}
#endif

bool overlaps(float first, float second, float radius)
/* RECON: unverified */ {
    const bool ascending = first < second;
    const float minimum = ascending ? first : second, maximum = ascending ? second : first;
    return !(minimum > radius) && !(-radius > maximum);
}

 
 
int planeBoxOverlap(float* normal, float distance, float* halfSize)
/* RECON: different 33:45867 */ {
    float vmin[3], vmax[3];
    for (int axis = 0; axis < 3; ++axis) {
        if (normal[axis] > 0.0f) {
            vmin[axis] = -halfSize[axis];
            vmax[axis] = halfSize[axis];
        } else {
            vmin[axis] = halfSize[axis];
            vmax[axis] = -halfSize[axis];
        }
    }
     
     
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (distanceAt(normal, vmin, distance) > 0) return 0;
    return distanceAt(normal, vmax, distance) >= 0;
#elif defined(_WIN32)
    if (normal[0] * vmin[0] + normal[2] * vmin[2] + normal[1] * vmin[1] + distance > 0.0f)
        return 0;
    return normal[0] * vmax[0] + normal[2] * vmax[2] + normal[1] * vmax[1] + distance >= 0.0f;
#else
    if (normal[0] * vmin[0] + normal[1] * vmin[1] + normal[2] * vmin[2] + distance > 0.0f)
        return 0;
    return normal[0] * vmax[0] + normal[1] * vmax[1] + normal[2] * vmax[2] + distance >= 0.0f;
#endif
}

}  

bool triangleToAABBIntersection(float* center, float* halfSize, float (*triangle)[3])
/* RECON: different 33:49293 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
     
    float v[3][3],e[3][3]; float live[3][3];
    for (int point=0;point<3;++point)
        for (int axis=0;axis<3;++axis) {
            live[point][axis]=(((triangle[point][axis]))-((center[axis])));
            v[point][axis]=((float)(live[point][axis]));
        }
    for (int axis=0;axis<3;++axis) live[0][axis]=(v[0][axis]);
    float edgeY=((live[1][1])-(live[0][1])),edgeZ=((live[1][2])-(live[0][2]));
    for (int axis=0;axis<3;++axis) {
        e[0][axis]=((float)(((live[1][axis])-(live[0][axis]))));
        e[1][axis]=((float)(((live[2][axis])-(live[1][axis]))));
        e[2][axis]=((float)(((live[0][axis])-(live[2][axis]))));
    }
    float absZ=fabsf(edgeZ);
    const float absY=(std::fabs(e[0][1]));
    if (!overlaps((((((v[0][1]))*(edgeZ)))-((((v[0][2]))*(edgeY)))),
        ((((live[2][1])*(edgeZ)))-(((live[2][2])*(edgeY)))),
        ((((absZ)*((halfSize[1]))))+(((absY)*((halfSize[2]))))))) return false;
    for (int edge=0;edge<3;++edge) {
        const float ex=(e[edge][0]),ey=(e[edge][1]),ez=(e[edge][2]);
        const float ax=(std::fabs(e[edge][0])),ay=(std::fabs(e[edge][1])),az=(std::fabs(e[edge][2]));
        const int second=edge==2?1:2;
        if (edge && !overlaps(((((ez)*((v[0][1]))))-(((ey)*((v[0][2]))))),
            ((((ez)*((v[second][1]))))-(((ey)*((v[second][2]))))),
            ((((az)*((halfSize[1]))))+(((ay)*((halfSize[2]))))))) return false;
         
        if (!overlaps(((((triangleNegative(ez))*((v[0][0]))))+(((ex)*((v[0][2]))))),
            ((((ex)*((v[second][2]))))+(((triangleNegative(ez))*((v[second][0]))))),
            ((((edge==0?absZ:az)*((halfSize[0]))))+(((ax)*((halfSize[2]))))))) return false;
        const int firstZ=edge==1?0:2;
        if (!overlaps(((((ey)*((v[firstZ][0]))))-(((ex)*((v[firstZ][1]))))),
            ((((ey)*((v[1][0]))))-(((ex)*((v[1][1]))))),
            ((((ay)*((halfSize[0]))))+(((ax)*((halfSize[1]))))))) return false;
    }
    for (int axis=0;axis<3;++axis) {
        const float a=(v[0][axis]),b=(v[1][axis]),c=(v[2][axis]);
        float low=((a)>(b))?b:a,high=((b)>(a))?b:a;
        if (((low)>(c))) low=c;
        if (((c)>(high))) high=c;
        if (((low)>((halfSize[axis]))) || ((-(halfSize[axis]))>(high))) return false;
    }
    const float nx=(((((e[1][2]))*((e[0][1]))))-((((e[1][1]))*((e[0][2])))));
    const float ny=(((((e[1][0]))*((e[0][2]))))-((((e[1][2]))*((e[0][0])))));
    const float nz=(((((e[1][1]))*((e[0][0]))))-((((e[1][0]))*((e[0][1])))));
    float normal[]={((float)(nx)),((float)(ny)),((float)(nz))};
    const float distance=((float)(triangleNegative(((((((nx)*((v[0][0]))))+(((ny)*((v[0][1]))))))+(((nz)*((v[0][2]))))))));
    return planeBoxOverlap(normal,distance,halfSize)!=0;
#else
    float v0[3], v1[3], v2[3], e0[3], e1[3], e2[3];
    for (int axis = 0; axis < 3; ++axis) {
        v0[axis] = triangle[0][axis] - center[axis];
        v1[axis] = triangle[1][axis] - center[axis];
        v2[axis] = triangle[2][axis] - center[axis];
    }
    for (int axis = 0; axis < 3; ++axis) {
        e0[axis] = v1[axis] - v0[axis];
        e1[axis] = v2[axis] - v1[axis];
        e2[axis] = v0[axis] - v2[axis];
    }

     
     
    float fex = std::fabs(e0[0]);
    float fey = std::fabs(e0[1]);
    float fez = std::fabs(e0[2]);
    if (!overlaps(e0[2]*v0[1] - e0[1]*v0[2], e0[2]*v2[1] - e0[1]*v2[2],
                  fez*halfSize[1] + fey*halfSize[2])) return false;
    if (!overlaps(e0[0]*v0[2] - e0[2]*v0[0], e0[0]*v2[2] - e0[2]*v2[0],
                  fex*halfSize[2] + fez*halfSize[0])) return false;
    if (!overlaps(e0[1]*v2[0] - e0[0]*v2[1], e0[1]*v1[0] - e0[0]*v1[1],
                  fex*halfSize[1] + fey*halfSize[0])) return false;

    fex = std::fabs(e1[0]);
    fey = std::fabs(e1[1]);
    fez = std::fabs(e1[2]);
    if (!overlaps(e1[2]*v0[1] - e1[1]*v0[2], e1[2]*v2[1] - e1[1]*v2[2],
                  fez*halfSize[1] + fey*halfSize[2])) return false;
    if (!overlaps(e1[0]*v0[2] - e1[2]*v0[0], e1[0]*v2[2] - e1[2]*v2[0],
                  fex*halfSize[2] + fez*halfSize[0])) return false;
    if (!overlaps(e1[1]*v0[0] - e1[0]*v0[1], e1[1]*v1[0] - e1[0]*v1[1],
                  fex*halfSize[1] + fey*halfSize[0])) return false;

    fex = std::fabs(e2[0]);
    fey = std::fabs(e2[1]);
    fez = std::fabs(e2[2]);
    if (!overlaps(e2[2]*v0[1] - e2[1]*v0[2], e2[2]*v1[1] - e2[1]*v1[2],
                  fez*halfSize[1] + fey*halfSize[2])) return false;
    if (!overlaps(e2[0]*v0[2] - e2[2]*v0[0], e2[0]*v1[2] - e2[2]*v1[0],
                  fex*halfSize[2] + fez*halfSize[0])) return false;
    if (!overlaps(e2[1]*v2[0] - e2[0]*v2[1], e2[1]*v1[0] - e2[0]*v1[1],
                  fex*halfSize[1] + fey*halfSize[0])) return false;

    for (int axis = 0; axis < 3; ++axis) {
        float minimum = v0[axis], maximum = v0[axis];
        if (v1[axis] < minimum) minimum = v1[axis];
        if (v1[axis] > maximum) maximum = v1[axis];
        if (v2[axis] < minimum) minimum = v2[axis];
        if (v2[axis] > maximum) maximum = v2[axis];
        if (minimum > halfSize[axis] || -halfSize[axis] > maximum) return false;
    }

    float normal[3] = {
        e1[2]*e0[1] - e1[1]*e0[2],
        e1[0]*e0[2] - e1[2]*e0[0],
        e1[1]*e0[0] - e1[0]*e0[1]
    };
     
#if defined(_WIN32)
    const float distance = -(normal[2]*v0[2] + normal[1]*v0[1] + normal[0]*v0[0]);
#else
    const float distance = -(normal[0]*v0[0] + normal[1]*v0[1] + normal[2]*v0[2]);
#endif
    return planeBoxOverlap(normal, distance, halfSize) != 0;
#endif
}

bool triangleToAABBIntersection(const Vec3& boxMin, const Vec3& boxMax,
                                const Vec3& v0, const Vec3& v1, const Vec3& v2)
/* RECON: different 33:46416 */ {
    float triangle[3][3];
    triangle[0][0] = v0.x;
    triangle[0][1] = v0.y;
    triangle[0][2] = v0.z;
    triangle[1][0] = v1.x;
    triangle[1][1] = v1.y;
    triangle[1][2] = v1.z;
    triangle[2][0] = v2.x;
    triangle[2][1] = v2.y;
    triangle[2][2] = v2.z;
    Vec3 centerPoint((boxMin.x + boxMax.x) * 0.5f,
                     (boxMin.y + boxMax.y) * 0.5f,
                     (boxMin.z + boxMax.z) * 0.5f);
    Vec3 halfExtents((boxMax.x - boxMin.x) * 0.5f,
                     (boxMax.y - boxMin.y) * 0.5f,
                     (boxMax.z - boxMin.z) * 0.5f);
    float center[3], halfSize[3];
    center[0] = centerPoint.x;
    halfSize[0] = halfExtents.x;
    center[1] = centerPoint.y;
    halfSize[1] = halfExtents.y;
    center[2] = centerPoint.z;
    halfSize[2] = halfExtents.z;
    return triangleToAABBIntersection(center, halfSize, triangle);
}

} }  
