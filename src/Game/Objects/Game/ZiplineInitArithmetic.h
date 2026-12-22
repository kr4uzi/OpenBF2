/* RECON: partial */ #line 1 "Game/Objects/Game/ZiplineInitArithmetic.h"
 
#pragma once
#include "../../../Physics/DragArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace zipline_init_arithmetic {

typedef drag_arithmetic::Vector Vector;
inline Vector load(const Vec3& v) /* RECON: unverified */ { { Vector ret_={(v.x),(v.y),(v.z)}; return ret_; } }
inline Vec3 stored(const Vector& v) /* RECON: unverified */ { return Vec3(((float)(v.x)),((float)(v.y)),((float)(v.z))); }
inline Vector difference(const Vec3& a,const Vector& b)
/* RECON: unverified */ { { Vector ret_={(((a.x))-(b.x)),(((a.y))-(b.y)),(((a.z))-(b.z))}; return ret_; } }
inline float squared(const Vector& v)
/* RECON: unverified */ { return ((((((v.y)*(v.y)))+(((v.x)*(v.x)))))+(((v.z)*(v.z)))); }
inline float endpointSquared(const Vec3& v)
/* RECON: unverified */ { return ((((-(v.z))*(-(v.z))))+(((((-(v.y))*(-(v.y))))+(((-(v.x))*(-(v.x))))))); }
 
 
inline Vec3 normalised(Vec3 saved,float sq,float* across=0)
/* RECON: unverified */ {
    const float epsilon=(0.00000011920929f);
    if (((epsilon)>(fabsf((((float)(((sq)-((1)))))))))) return saved;
    if (((epsilon)>(fabsf(sq)))) return Vec3(0,0,0);
    float root=sqrtf(sq);
    if (((root)!=(root))) {
        if (across) *across=(((float)(*across)));
        root=(::sqrtf(((float)(sq))));
    }
    const float inverse=(((1))/(root));
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),
        ((float)(((inverse)*((saved.z))))));
}
inline Vec3 direction(const Vec3& endpoint,const Vec3& origin)
/* RECON: unverified */ {
    const Vector delta=difference(endpoint,load(origin));
    return normalised(stored(delta),zipline_init_arithmetic::squared(delta));
}
 
inline Vector start(const Vec3& translation)
/* RECON: unverified */ { { Vector ret_={(((translation.x))+((0))),(((1.6f))+((translation.y))),(((0))+((translation.z)))}; return ret_; } }
 
 
inline Vec3 midpoint(const Vec3& endpoint,const Vector& liveStart,const Vec3& savedStart,Vec3& axis)
/* RECON: unverified */ {
    const Vector span=difference(endpoint,liveStart);
    float length=drag_arithmetic::root(zipline_init_arithmetic::squared(span));
    const Vec3 saved=stored(span);
    axis=normalised(saved,zipline_init_arithmetic::squared(load(saved)),&length);
    const float half=((length)*((0.5f)));
    return Vec3(((float)(((((half)*((axis.x))))+((savedStart.x))))),
        ((float)((((((axis.y))*(half)))+((savedStart.y))))),
        ((float)(((((half)*((axis.z))))+((savedStart.z))))));
}
 
inline float scaleLength(const Vec3& endpoint,const Vec3& start)
/* RECON: unverified */ {
    const Vector delta=difference(endpoint,load(start));
    const float length=((float)(drag_arithmetic::root(zipline_init_arithmetic::squared(delta))));
    const Vec3 saved=stored(delta);
    normalised(saved,zipline_init_arithmetic::squared(load(saved)));
    return length;
}
 
inline Vec3 scaleAxis(const Vec3& axis,float length,float scale,float& savedScale)
/* RECON: unverified */ {
    const float live=(((length))*((scale)));
    savedScale=((float)(live));
    return Vec3(((float)(((live)*((axis.x))))),((float)(((live)*((axis.y))))),
        ((float)((((savedScale))*((axis.z))))));
}
} } } }
#endif
