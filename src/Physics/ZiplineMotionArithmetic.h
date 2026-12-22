/* RECON: partial */ #line 1 "Physics/ZiplineMotionArithmetic.h"
 
#pragma once
#include "SoldierPoseArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace zipline_motion_arithmetic {

inline float square(float x,float y,float z) /* RECON: unverified */ { return ((((z)*(z)))+(((((y)*(y)))+(((x)*(x)))))); }
 
inline Vec3 searchDirection(const Vec3& basis,int radius)
/* RECON: unverified */ {
    const float n=(((radius))+((1)));
    const float x=(((basis.x))*((.4f))),y=(((basis.y))*((.4f))),z=(((.4f))*((basis.z)));
    ((float)(x));((float)(y));((float)(z));
    const float dx=((x)*(n)),dy=((y)*(n)),dz=((n)*(z));
    ((float)(dx));((float)(dy));((float)(dz));
    return Vec3(((float)(dx)),((float)(dy)),((float)(dz)));
}
 
inline Vec3 searchPosition(const Vec3& shelf,const Vec3& direction,bool lift)
/* RECON: unverified */ {
    float y=(((direction.y))+((shelf.y)));
    const float x=(((direction.x))+((shelf.x))),z=(((direction.z))+((shelf.z)));
    if(!lift)return Vec3(((float)(x)),((float)(y)),((float)(z)));
    ((float)(y));y=((y)+((.9f)));((float)(x));((float)(z));
    const float savedX=((float)(x)),savedZ=((float)(z)),savedY=((float)(y));
    return Vec3(savedX,savedY,savedZ);
}
 
inline bool besideLadder(const Vec3& shelf,const Vec3& direction,const Vec3& ladder)
/* RECON: unverified */ {
    const float x=(((direction.x))+((shelf.x))),y=(((direction.y))+((shelf.y))),z=(((direction.z))+((shelf.z)));
    ((float)(x));((float)(y));((float)(z));
    const float dx=((x)-((ladder.x))),dy=((y)-(y)),dz=((z)-((ladder.z)));
    ((float)(dx));((float)(dy));((float)(dz));
    return (((.6f))>(drag_arithmetic::root(square(dx,dy,dz))));  
}
 
inline bool reversed(const Vec3& origin,const Vec3& end,const Vec3& soldier)
/* RECON: unverified */ {
    return ((square((((origin.x))-((soldier.x))),(((origin.y))-((soldier.y))),(((origin.z))-((soldier.z)))))>(square((((end.x))-((soldier.x))),(((end.y))-((soldier.y))),(((end.z))-((soldier.z))))));
}
 
inline Vec3 attachment(Vec3& start,float startY,const Vec3& end,const Vec3& soldier,float& delta)
/* RECON: unverified */ {
    float radial=drag_arithmetic::root(square((((start.x))-((soldier.x))),((startY)-((soldier.y))),(((start.z))-((soldier.z)))));
    start.y=((float)(startY));
    const float x=(((end.x))-((start.x))),y=(((end.y))-((start.y))),z=(((end.z))-((start.z)));
    Vec3 direction(((float)(x)),((float)(y)),((float)(z)));
    const float sq=square(x,y,z),epsilon=(0.00000011920929f);
    if (!((epsilon)>(fabsf(((sq)-((1))))))) {
        if (((epsilon)>(fabsf(sq)))) direction=Vec3(0,0,0);
        else {
            float root=sqrtf(sq);
            if (((root)!=(root))) { radial=(((float)(radial)));root=(::sqrtf(((float)(sq)))); }
            const float inv=(((1))/(root));
            direction=Vec3(((float)((((direction.x))*(inv)))),((float)((((direction.y))*(inv)))),((float)((((direction.z))*(inv)))));
        }
    }
    const float cy=(((((direction.y))*(radial)))+((start.y)));
    delta=((cy)-((end.y)));
    return Vec3(((float)((((((direction.x))*(radial)))+((start.x))))),((float)(cy)),((float)((((((direction.z))*(radial)))+((start.z))))));
}
 
inline float lineLength(Vec3& direction,const Vec3& start,const Vec3& end)
/* RECON: unverified */ {
    const float x=(((end.x))-((start.x))),y=(((end.y))-((start.y))),z=(((end.z))-((start.z)));
    direction=Vec3(((float)(x)),((float)(y)),((float)(z)));
    return ((float)(drag_arithmetic::root(square(x,y,z))));
}
 
 
inline Vec3 detached(Vec3& candidate,Vec3 direction,const Vec3& relative,const Vec3& start,float length)
/* RECON: unverified */ {
    float x=(direction.x),y=(direction.y),z=(direction.z);
    const float sq=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z)))),epsilon=(0.00000011920929f);
    if (!((epsilon)>(fabsf((((float)(((sq)-((1)))))))))) {
        if (((epsilon)>(fabsf(sq)))) x=y=z=(0);
        else {
            const float inv=(((1))/(drag_arithmetic::root(sq)));
            x=(((float)(((x)*(inv)))));y=((y)*(inv));z=((z)*(inv));
        }
    }
    float p=((((((y)*((relative.y))))+(((x)*((relative.x))))))+(((z)*((relative.z)))));
    if (((p)>((length)))) p=(length);
    x=((((x)*(p)))+((start.x)));y=((((y)*(p)))+((start.y)));z=((((z)*(p)))+((start.z)));
    candidate=Vec3(((float)(x)),((float)(y)),((float)(z)));
    return Vec3(((float)(((x)+((0))))),((float)(((y)+((-1.5f))))),((float)(((z)+((0))))));
}
} } } }
#endif
