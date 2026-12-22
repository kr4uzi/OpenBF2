/* RECON: partial */ #line 1 "Physics/WingArithmetic.h"
 
#pragma once
#include "MomentArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace world { namespace wing_arithmetic {
using namespace moment_arithmetic;
typedef float (*AsinAnswer)(float);
inline float libraryAsin(float value) /* RECON: unverified */ { return asinf(value); }  
 
inline float flapDeflection(float rotation,float flap,float wing,float offset)
/* RECON: unverified */ {
    float angle=(((((((rotation))*((flap))))/((((flap))+((wing))))))-((offset)));
    if (((angle)<((-360)))) angle=(-360);
    else if (((angle)>((360)))) angle=(360);
    return ((float)(angle));
}
 
inline float storedDirectionDot(const Vec3& normal,const Vec3& saved)
/* RECON: unverified */ {
    return (((((((normal.y))*((saved.y))))+((((normal.x))*((saved.x))))))+((((normal.z))*((saved.z)))));
}
 
inline float lift(const Vec3& airflow,const Vec3& normal,float scale,AsinAnswer asinAnswer=libraryAsin)
/* RECON: unverified */ {
    float speed=root(squaredXYZ(load(airflow)));
    if (speed==(0)) return (0);
    const float inverse=(((1))/(speed));
    const Vector direction={(((airflow.x))*(inverse)),(((airflow.y))*(inverse)),(((airflow.z))*(inverse))};
    const Vec3 saved=stored(direction);
    float dot=((((((direction.x)*((normal.x))))+(((direction.y)*((normal.y))))))+(((direction.z)*((normal.z)))));
    float curve=(0);
    if (dot!=(0)) {
        speed=(((float)(speed)));  
        if (((dot)>((1)))) dot=(1);
        if (((dot)<((-1)))) dot=(-1);
        if (((dot)>((1)))) dot=(1);
        const float degrees=((asinAnswer(((float)(dot))))*((57.295776f)));
        if (((fabsf((((float)(degrees)))))<((45)))) {
            const float fold=((degrees)<((0))) ? (((45))+(degrees)) : (((45))-(degrees));
            curve=((((degrees)*(fold)))/((506.25f)));
        }
    }
    const float storedDot=storedDirectionDot(normal,saved);
    const float coefficient=((((curve)*((0.75f))))+(((storedDot)*((0.25f)))));
    return ((((((((coefficient)*(speed)))*(speed)))*((scale))))*((0.0024999999f)));
}
} } } }
#endif
