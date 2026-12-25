/* RECON: partial */ #line 1 "Physics/HeightmapRayArithmetic.h"
 
#pragma once
#include "DragArithmetic.h"

#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace heightmap_ray_arithmetic {

inline int increment(int value)
/* RECON: unverified */ {
    const uint32_t word=static_cast<uint32_t>(value)+1u;
    int result; std::memcpy(&result,&word,sizeof(result)); return result;
}

 
inline float midpointX(int cell,int span)
/* RECON: unverified */ { return ((float)((((((float)((((static_cast<float>(cell)))+((0.5f)))))))*((static_cast<float>(span)))))); }
inline float midpointZ(int cell,int span)
/* RECON: unverified */ { return (((((static_cast<float>(cell)))+((0.5f))))*((static_cast<float>(span)))); }
 
inline bool crossesAbove(float midpoint,float fromX,float fromZ,float slope,float splitZ)
/* RECON: unverified */ {
    const float z=(((((((midpoint))-((fromX))))*((slope))))+((fromZ)));
    const bool above=!((splitZ)>(z));
    (void)((float)(z));  
    return above;
}

 
 
inline void normalize(Vec3& normal,float nx,float nz,float& retained,float* other=0)
/* RECON: unverified */ {
    normal.x=((float)(nx)); normal.y=1; normal.z=((float)(nz));
    const float nn=((((((nx)*(nx)))+((1))))+(((nz)*(nz))));
    const float epsilon=(FLT_EPSILON);
    if (((epsilon)>(fabsf((((float)(((nn)-((1)))))))))) return;
    if (((epsilon)>(fabsf(nn)))) { normal=Vec3(0,0,0); return; }
    float r=sqrtf(nn);
    if (((r)!=(r))) {
        retained=(((float)(retained)));
        if (other) *other=(((float)(*other)));
        r=(::sqrtf(((float)(nn))));
    }
    const float inverse=(((1))/(r));
    normal.x=((float)((((normal.x))*(inverse))));
    normal.y=((float)((((normal.y))*(inverse))));
    normal.z=((float)(((inverse)*((normal.z)))));
}

 
 
inline bool plane(const Vec3& relative,const Vec3& normal,float& distance)
/* RECON: unverified */ {
    const float d=(((((((normal.x))*((relative.x))))+((((relative.y))*((normal.y))))))+((((relative.z))*((normal.z)))));
    distance=((float)(d));
    return (((0))>=(d));
}
 
inline bool project(const Vec3& from,const Vec3& to,const Vec3& normal,float distance,Vec3& point)
/* RECON: unverified */ {
    const float dx=(((to.x))-((from.x))),dy=(((to.y))-((from.y))),
        dz=(((to.z))-((from.z)));
    const float x=(((normal.x))*(dx)),y=(((normal.y))*(dy)),z=(((normal.z))*(dz));
    (void)((float)(dx)); (void)((float)(dy)); (void)((float)(dz));
    const float dot=((((x)+(y)))+(z));
    if (!(((distance))>(dot))) return false;
    const float fraction=(((distance))/(dot));
    const float px=((dx)*(fraction)),py=((dy)*(fraction)),pz=((dz)*(fraction));
    (void)((float)(px)); (void)((float)(py)); (void)((float)(pz));
    const float hx=(((to.x))-(px)),hy=(((to.y))-(py)),hz=(((to.z))-(pz));
    (void)((float)(hx)); (void)((float)(hy)); (void)((float)(hz));
    point.x=((float)(hx)); point.y=((float)(hy)); point.z=((float)(hz));
    return true;
}

inline void inside(Vec3& point,const Vec3& from,float height,int& insideCount)
/* RECON: unverified */ {
    point.x=from.x; point.y=((float)(height)); point.z=from.z;
    insideCount=increment(insideCount);
}

inline bool crossing(const Vec3& from,const Vec3& to,const Vec3& normal,float distance,
                     Vec3& point,int& crossingCount)
/* RECON: unverified */ {
    const bool hit=project(from,to,normal,distance,point);
    if (hit) crossingCount=increment(crossingCount);
    return hit;
}

inline bool leaf(int cellX,int cellZ,Vec3 from,Vec3 to,float scaleY,float inverseX,
                 int h00,int h10,int h11,int h01,Vec3& point,Vec3& normal,
                 float& distance,int& insideCount,int& crossingCount)
/* RECON: unverified */ {
    const float bx=static_cast<float>(cellX),bz=static_cast<float>(cellZ);
    const float fx=((float)((((from.x))-((bx))))),fz=((float)((((from.z))-((bz)))));
    const bool lower=(((1))>((((fx))+((fz)))));
    const float scale=(((inverseX))*((scaleY)));
    const float savedScale=((float)(scale));
    float a,b;
    float saved10,saved01;
    float nx,nz;
    if (lower) {
        a=(((static_cast<float>(h00)))*(scale));
        b=(((static_cast<float>(h10)))*(scale));
        saved10=((float)(b));
        saved01=((float)((((static_cast<float>(h01)))*(scale))));
        nx=((a)-(b)); nz=((a)-((saved01)));
    } else {
        saved10=((float)((((static_cast<float>(h10)))*(scale))));
        saved01=((float)((((static_cast<float>(h01)))*(scale))));
        a=(((static_cast<float>(h11)))*(scale));
        nx=(((saved01))-(a)); nz=(((saved10))-(a));
        b=nx;
    }
     
     
    from.y=((float)((((inverseX))*((from.y)))));
    const float endY=(((to.y))*((inverseX)));
    to.y=((float)(endY));
    const Vec3 relative(((float)((((to.x))-((static_cast<float>(increment(cellX))))))),
        ((float)(((endY)-(lower ? b : (saved10))))),((float)((((to.z))-((bz))))));
    const float savedNz=lower ? 0.0f : ((float)(nz));
    normalize(normal,nx,nz,a,&b);
    if (plane(relative,normal,distance)) {
        if (!crossing(from,to,normal,distance,point,crossingCount)) {
            if (lower)
                inside(point,from,((((((((b)-(a)))*((fx))))+(a)))+((((((saved01))-(a)))*((fz))))),insideCount);
            else
                inside(point,from,(((((((((1))-((fx))))*(b)))+(a)))+((((((1))-((fz))))*((savedNz))))),insideCount);
        }
        const float sum=(((((point.z))-((bz))))+((((point.x))-((bx)))));
        if (lower ? (((1))>=(sum)) : ((sum)>=((1)))) return true;
    }
    const float endSum=(((((to.x))-((bx))))+((((to.z))-((bz)))));
    if (lower ? !((endSum)>=((1))) : !((endSum)<((1)))) return false;

    if (lower) {
         
         
        a=(((static_cast<float>(h11)))*((savedScale)));
        const float dx=((float)((((saved01))-(a)))),dz=((float)(((b)-(a))));
        normalize(normal,(dx),(dz),a);
        if (!plane(relative,normal,distance)) return false;
        if (!crossing(from,to,normal,distance,point,crossingCount))
            inside(point,from,(((((((((1))-((fx))))*((dx))))+(a)))+((((((1))-((fz))))*((dz))))),insideCount);
    } else {
         
         
        a=(((static_cast<float>(h00)))*((savedScale)));
        nx=((a)-((saved10))); nz=((a)-((saved01)));
        normalize(normal,nx,nz,a);
        if (!plane(relative,normal,distance)) return false;
        if (!crossing(from,to,normal,distance,point,crossingCount)) {
            const float x=(((((((saved10))-(a)))*((fx))))+(a));
            (void)((float)(x));  
            inside(point,from,((x)+((((((saved01))-(a)))*((fz))))),insideCount);
        }
    }
    return true;
}
} } } }
#endif
