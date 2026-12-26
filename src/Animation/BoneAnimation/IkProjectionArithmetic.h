/* RECON: partial */ #line 1 "Animation/BoneAnimation/IkProjectionArithmetic.h"
 
#pragma once
#include "../../Platform/X87Compat.h"
#include "../../Math/Mat4.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace anim { namespace ik_projection_arithmetic {

using hfe::Vec3;
using hfe::Mat4;
 
 
inline Vec3 normalized(const Vec3& start,const Vec3& target,bool effector,float& length)
/* RECON: unverified */ {
    const float x=(((start.x))-((target.x))),y=(((start.y))-((target.y))),z=(((start.z))-((target.z)));
    const Vec3 saved(((float)(x)),((float)(y)),((float)(z)));
    const float xy=((((y)*(y)))+(((x)*(x))));
    const float square=effector?((((z)*(z)))+(xy)):((xy)+(((z)*(z))));
    float difference=((square)-((1)));if(effector)difference=(((float)(difference)));
    if((((FLT_EPSILON))>(fabsf(difference))))return saved;
    if((((FLT_EPSILON))>(fabsf(square))))return Vec3(0,0,0);
    float denominator=sqrtf(square);
    if(((denominator)!=(denominator)))
    {
         
         
        length=(((float)(length)));
        denominator=(std::sqrt(((float)(square))));  
    }
    const float inverse=(((1))/(denominator));
    return Vec3(((float)((((saved.x))*(inverse)))),((float)((((saved.y))*(inverse)))),((float)(((inverse)*((saved.z))))));
}
struct Projection {Vec3 handle,effector;};
 
 
inline Projection project(const Vec3& start,const Vec3& middle,const Vec3& end,
                          const Vec3& handle,const Vec3& effector)
/* RECON: unverified */ {
    const float x=(((end.x))-((middle.x))),y=(((end.y))-((middle.y))),z=(((end.z))-((middle.z)));
    ((float)(x));((float)(y));((float)(z));
    float length=sqrtf(((((((y)*(y)))+(((x)*(x)))))+(((z)*(z)))));  
    const Vec3 a=normalized(start,handle,false,length);
    const float ax=(((a.x))*(length)),ay=(((a.y))*(length)),az=(((a.z))*(length));
    ((float)(ax));((float)(ay));((float)(az));
    const Vec3 projectedHandle(((float)((((handle.x))+(ax)))),((float)(((ay)+((handle.y))))),((float)(((az)+((handle.z))))));
    const Vec3 b=normalized(start,effector,true,length);
    const float bx=(((b.x))*(length)),by=(((b.y))*(length)),bz=((length)*((b.z)));
    ((float)(bx));((float)(by));((float)(bz));
    const Vec3 projectedEffector(((float)((((effector.x))+(bx)))),((float)((((effector.y))+(by)))),((float)((((effector.z))+(bz)))));
    { Projection ret_={projectedHandle,projectedEffector}; return ret_; }
}
 
 
inline Mat4 matrixCopy(const Mat4& input)
/* RECON: unverified */ {
    Mat4 result=input;result.m[4]=((float)((input.m[4])));result.m[8]=((float)((input.m[8])));result.m[12]=((float)((input.m[12])));return result;
}
 
 
inline void translation(Mat4& output,const Mat4& local,const Mat4& parent)
/* RECON: unverified */ {
    const float x=(local.m[12]),y=(local.m[13]),z=(local.m[14]);
    const float px=(((((((((parent.m[4]))*(y)))+((((parent.m[0]))*(x)))))+((((parent.m[8]))*(z)))))+((parent.m[12])));
    const float py=(((((((parent.m[9]))*(z)))+((((((parent.m[5]))*(y)))+((((parent.m[1]))*(x)))))))+((parent.m[13])));
    const float pz=((((((z)*((parent.m[10]))))+(((((y)*((parent.m[6]))))+(((x)*((parent.m[2]))))))))+((parent.m[14])));
    output.m[12]=((float)(px));output.m[13]=((float)(py));output.m[14]=((float)(pz));
}
}}}
#endif
