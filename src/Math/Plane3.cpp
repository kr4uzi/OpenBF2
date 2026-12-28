/* RECON: partial 33:3830 */ #line 1 "Math/Plane3.cpp"
 

#include "Plane3.h"
#include "Mat4.h"
#include "../Physics/ResponseArithmetic.h"

 
#include <iostream>

namespace dice {
namespace hfe {

 
 
 
 
Plane3 Plane3::transform(const Plane3& plane, const Mat4& m)
/* RECON: different 33:46768 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace world::response_arithmetic;
    const float distance=(plane.d);
    const Vec3 point(((float)(((-(plane.normal.x))*(distance)))),
        ((float)(((-(plane.normal.y))*(distance)))),((float)(((-(plane.normal.z))*(distance)))));
    Plane3 result;
    result.normal=stored(rotate(m,plane.normal));
    const Vector transformed=world::response_arithmetic::transform(m,point);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile float offset=-dot(transformed,load(result.normal));
#else
    const float offset=-dot(transformed,load(result.normal));
#endif
    result.d=((float)(offset));
    return result;
#else
    const float nx = plane.normal.x, ny = plane.normal.y, nz = plane.normal.z;
    const float px = -nx * plane.d, py = -ny * plane.d, pz = -nz * plane.d;    
    Plane3 r;
    r.normal.x = m.m[4] * ny + m.m[0] * nx + m.m[8] * nz;
    r.normal.y = m.m[9] * nz + (m.m[5] * ny + m.m[1] * nx);
    r.normal.z = nz * m.m[10] + (ny * m.m[6] + nx * m.m[2]);
    r.d = -((pz * m.m[10] + py * m.m[6] + px * m.m[2] + m.m[14]) * r.normal.z
          + (m.m[9] * pz + m.m[5] * py + m.m[1] * px + m.m[13]) * r.normal.y
          + (m.m[4] * py + m.m[0] * px + m.m[8] * pz + m.m[12]) * r.normal.x);
    return r;
#endif
}

 
void Plane3::projectVector(const Vec3& v, Vec3& out)
/* RECON: different 33:67802 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float nx=(normal.x),ny=(normal.y),nz=(normal.z);
    const float xx=(((float)(((nx)*(nx))))),yy=((ny)*(ny)),zz=((nz)*(nz));
    const float diagonalX=(((float)(((yy)+(zz))))),diagonalY=((zz)+(xx));
    const float diagonalZ=(((float)(((yy)+(xx)))));
    const float xy=((-nx)*(ny)),xz=((-nx)*(nz)),yz=((-ny)*(nz));
    const float vx=(v.x),vy=(v.y),vz=(v.z);
    const float first=((float)(((diagonalX)*(vx))));
    const float second=((float)(((((xy)*(vy)))+((first)))));
    const float x=((float)(((((xz)*(vz)))+((second)))));
    const float y=((((yz)*(vz)))+(((((diagonalY)*(vy)))+(((xy)*(vx))))));
    const float last=((vz)*(diagonalZ));
    const float z=((((((vy)*(yz)))+(((vx)*(xz)))))+(last));
    ((float)(last));
    out.x=x;
    out.y=((float)(y));
    out.z=((float)(z));
#else
    const float nx = normal.x, ny = normal.y, nz = normal.z;
    const float xx = nx * nx, yy = ny * ny, zz = nz * nz;
    const float xy = -nx * ny, xz = -nx * nz, yz = -ny * nz;
    const float vx = v.x, vy = v.y, vz = v.z;
     
    const float x = vx * (yy + zz) + vy * xy + vz * xz;
    const float y = xy * vx + vy * (zz + xx) + vz * yz;
    const float z = xz * vx + vy * yz + vz * (xx + yy);
    out.x = x;
    out.y = y;
    out.z = z;
#endif
}

 
 
 
 
bool Plane3::intersectLine(const Vec3& a, const Vec3& b, Vec3& out, bool& insideSegment)
/* RECON: different 33:20507 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    const Vec3 point(-d * normal.x, -d * normal.y, -d * normal.z);
    const Vec3 delta(b.x - a.x, b.y - a.y, b.z - a.z);
    const float denominator = normal.y * delta.y + normal.x * delta.x
                            + normal.z * delta.z;
    if (denominator == 0.0f)
        return false;

    const Vec3 offset(point.x - a.x, point.y - a.y, point.z - a.z);
    const float amount = (normal.y * offset.y + normal.x * offset.x
                        + normal.z * offset.z) / denominator;
    insideSegment = amount >= 0.0f && amount <= 1.0f;

    const Vec3 direction(b.x - a.x, b.y - a.y, b.z - a.z);
    const Vec3 step(direction.x * amount, direction.y * amount,
                    direction.z * amount);
    const Vec3 result(a.x + step.x, a.y + step.y, a.z + step.z);
    out = result;
    return true;
#else
    Vec3 pointOnPlane;
    pointOnPlane.x = -d * normal.x;
    pointOnPlane.y = -d * normal.y;
    pointOnPlane.z = -d * normal.z;

    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float dz = b.z - a.z;
    const float denominator = dx * normal.x + dz * normal.z + dy * normal.y;
    if (denominator == 0.0f)
        return false;

    const float amount = ((pointOnPlane.x - a.x) * normal.x
                        + (pointOnPlane.z - a.z) * normal.z
                        + (pointOnPlane.y - a.y) * normal.y) / denominator;
    insideSegment = amount >= 0.0f && amount <= 1.0f;
    out.x = a.x + dx * amount;
    out.y = a.y + dy * amount;
    out.z = a.z + dz * amount;
    return true;
#endif
}

 
Vec3 intersect(const Plane3& p1, const Plane3& p2, const Plane3& p3)
/* RECON: different 33:46394 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float n1x=(p1.normal.x),n1y=(p1.normal.y),n1z=(p1.normal.z);
    const float n2x=(p2.normal.x),n2y=(p2.normal.y),n2z=(p2.normal.z);
    const float n3x=(p3.normal.x),n3y=(p3.normal.y),n3z=(p3.normal.z);
    const float d1=-(p1.d),d2=-(p2.d),d3=-(p3.d);
    const float c1=((((n3z)*(n2y)))-(((n3y)*(n2z))));
    const float c2=((((n3x)*(n2z)))-(((n3z)*(n2x))));
    const float c3=((((n3y)*(n2x)))-(((n3x)*(n2y))));
    const float x=((((((((n1z)*(n3y)))-(((n1y)*(n3z)))))*(d2)))+(((c1)*(d1))));
    const float y=((((((((n1x)*(n3z)))-(((n1z)*(n3x)))))*(d2)))+(((c2)*(d1))));
    const float z=((((((((n1y)*(n3x)))-(((n1x)*(n3y)))))*(d2)))+(((d1)*(c3))));
    const float nx=((((((((n2z)*(n1y)))-(((n2y)*(n1z)))))*(d3)))+(x));
    const float ny=((((((((n2x)*(n1z)))-(((n2z)*(n1x)))))*(d3)))+(y));
    const float nz=((z)+(((((((n2y)*(n1x)))-(((n2x)*(n1y)))))*(d3))));
    const float determinantX=((((n3z)*(n2y)))-(((n3y)*(n2z))));
    const float determinantY=((((n3x)*(n2z)))-(((n3z)*(n2x))));
    const float determinantZ=((((n3y)*(n2x)))-(((n3x)*(n2y))));
    const float inverse=(((1))/(((((((determinantY)*(n1y)))+(((determinantX)*(n1x)))))+(((determinantZ)*(n1z))))));
    return Vec3(((float)(((nx)*(inverse)))),((float)(((ny)*(inverse)))),((float)(((nz)*(inverse)))));
#else
    const float n1x = p1.normal.x, n1y = p1.normal.y, n1z = p1.normal.z;
    const float n2x = p2.normal.x, n2y = p2.normal.y, n2z = p2.normal.z;
    const float n3x = p3.normal.x, n3y = p3.normal.y, n3z = p3.normal.z;
    const float md1 = -p1.d, md2 = -p2.d, md3 = -p3.d;
    const float v9  = (n1z * n3y - n1y * n3z) * md2 + (n3z * n2y - n3y * n2z) * md1;
    const float v10 = (n1x * n3z - n1z * n3x) * md2 + (n3x * n2z - n3z * n2x) * md1;
    const float v11 = (n1y * n3x - n1x * n3y) * md2 + md1 * (n3y * n2x - n3x * n2y);
    const float inv = 1.0f / ((n3x * n2z - n3z * n2x) * n1y
                            + (n3z * n2y - n3y * n2z) * n1x
                            + (n3y * n2x - n3x * n2y) * n1z);
    Vec3 r;
    r.x = ((n2z * n1y - n2y * n1z) * md3 + v9) * inv;
    r.y = ((n2x * n1z - n2z * n1x) * md3 + v10) * inv;
    r.z = (v11 + (n2y * n1x - n2x * n1y) * md3) * inv;
    return r;
#endif
}

}  
}  
