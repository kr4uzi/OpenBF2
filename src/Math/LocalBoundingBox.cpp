/* RECON: partial 33:3804 */ #line 1 "Math/LocalBoundingBox.cpp"
 
 

#include "LocalBoundingBox.h"
#include "Ray3.h"
#include "BoundingBox.h"
#include "Frustum.h"
#include "Intersect.h"

#include <cfloat>
#include <cmath>
 
#include <iostream>

namespace dice {
namespace hfe {

namespace {

float s_rayFarDistance = FLT_MAX;

inline float planeDistance(const Plane3& plane, const Vec3& point)
/* RECON: unverified */ {
    return plane.normal.x * point.x + plane.normal.y * point.y
         + plane.normal.z * point.z + plane.d;
}

inline float dot(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float distanceBetween(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    const float x = a.x - b.x;
    const float y = a.y - b.y;
    const float z = a.z - b.z;
    return std::sqrt(x * x + y * y + z * z);
}

Vec3 transformPoint(const Mat4& transform, const Vec3& point)
/* RECON: unverified */ {
    Vec3 result;
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    for (int lane=0;lane<3;++lane)
        (&result.x)[lane]=((float)((((((((((transform.m[lane]))*((point.x))))+((((transform.m[lane+4]))*((point.y))))))+((((transform.m[lane+8]))*((point.z))))))+((transform.m[lane+12])))));
#else
    result.x = transform.m[0] * point.x + transform.m[4] * point.y
             + transform.m[8] * point.z + transform.m[12];
    result.y = transform.m[1] * point.x + transform.m[5] * point.y
             + transform.m[9] * point.z + transform.m[13];
    result.z = transform.m[2] * point.x + transform.m[6] * point.y
             + transform.m[10] * point.z + transform.m[14];
#endif
    return result;
}

float add(float x, float y)
/* RECON: unverified */ {
    return x + y;
}

float product(float x, float y)
/* RECON: unverified */ {
    return x * y;
}

float worldLane(const float* m, const float* c, int lane)
/* RECON: unverified */ {
    const float x = m[lane] * c[0];
    const float y = m[lane + 4] * c[1];
    const float z = m[lane + 8] * c[2];
    return (lane == 1 ? (x + y) + z : add(z, y + x)) + m[lane + 12];
}

float dotLane(const float* m, const float* d, int column)
/* RECON: unverified */ {
    return m[4 * column + 1] * d[1] + m[4 * column] * d[0] + m[4 * column + 2] * d[2];
}

float magnitude(float v, bool storedSigned)
/* RECON: unverified */ {
#if defined(BF2_IMAGE_AIDLL)
    if (!storedSigned) return fabsf(v);
#endif
    if (storedSigned) return (std::fabs(((float)(v))));
#if defined(BF2X87_SOFT_EXTENDED)
    const float absolute=fabsf(v);
#else
    volatile float absolute=fabsf(v);
#endif
    return (((float)(absolute)));
}

}  

 
void LocalBoundingBox::expand(const BoundingBox& box)
{
    expand(box.getMin());
    expand(box.getMax());
}

 
bool LocalBoundingBox::inside(const Frustum* frustum, const Mat4* transform, unsigned char mask) const
/* RECON: different 33:44342 */ {
    unsigned char common = mask;
    for (int i = 0; i < 8; ++i)
    {
        const Vec3 corner((i & 4) ? m_max.x : m_min.x,
                             (i & 2) ? m_max.y : m_min.y,
                             (i & 1) ? m_max.z : m_min.z);
        const Vec3 point = transformPoint(*transform, corner);
        common &= static_cast<unsigned char>(frustum->getOutcode(point)) & mask;
        if (common == 0)
            return true;
    }
    return false;
}

 
 
int LocalBoundingBox::getMajorAxis() const
/* RECON: different 33:42326 */ {
    if (m_derivedDataDirty)
        const_cast<LocalBoundingBox*>(this)->calcRadius();
    if (m_size.y > m_size.x)
        return m_size.z > m_size.y ? 2 : 1;
    return m_size.z > m_size.x ? 2 : 0;
}

 
 
bool LocalBoundingBox::inside(const Frustum& frustum) const
{
    return intersect(frustum, *this);
}

 
 
 
bool LocalBoundingBox::isInside(const Vec3& point, const Vec3& ownerPosition,
                               const Mat4& ownerInverse) const
/* RECON: different 33:59203 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float dx=(((point.x))-((ownerPosition.x)));
    const float dy=(((point.y))-((ownerPosition.y)));
    const float dz=(((point.z))-((ownerPosition.z)));
    const float* m=ownerInverse.m;
    const float x=(((((((m[4]))*(dy)))+((((m[0]))*(dx)))))+((((m[8]))*(dz))));
    const float y=(((((((m[5]))*(dy)))+((((m[1]))*(dx)))))+((((m[9]))*(dz))));
    const float z=(((((((m[6]))*(dy)))+((((m[2]))*(dx)))))+((((m[10]))*(dz))));
    ((float)(x)); ((float)(y)); ((float)(z));
    if (!((x)>=((m_min.x)))) return false;
    if (!(((m_max.x))>=(x))) return false;
    if (!((y)>=((m_min.y)))) return false;
    if (!(((m_max.y))>=(y))) return false;
    if (!((z)>=((m_min.z)))) return false;
    return (((m_max.z))>=(z));
#else
    const float dx = point.x - ownerPosition.x;
    const float dy = point.y - ownerPosition.y;
    const float dz = point.z - ownerPosition.z;
    const float* const m = ownerInverse.m;
    const float lx = m[4] * dy + m[0] * dx + m[8] * dz;
    const float ly = m[9] * dz + (m[5] * dy + m[1] * dx);
    const float lz = dz * m[10] + dy * m[6] + dx * m[2];
    if (!(lx >= m_min.x)) return false;
    if (!(m_max.x >= lx)) return false;
    if (!(ly >= m_min.y)) return false;
    if (!(m_max.y >= ly)) return false;
    if (!(lz >= m_min.z)) return false;
    return m_max.z >= lz;
#endif
}

 
 
 
bool LocalBoundingBox::intersectRay(const Ray3& ray, Vec3& position, Vec3* normal) const
{
    return intersectRay(ray, Mat4::getIdentity(), position, normal);
}

 
 
 
 
bool LocalBoundingBox::intersectRay(const Ray3& ray, const Mat4& transform,
                                    Vec3& position, Vec3* normal) const
/* RECON: different 33:58154 */ {
    float distance[2] = { 0.0f, 0.0f };
    bool behind[2] = { false, false };
    Plane3 planes[6];

    const Vec3& axisX = *reinterpret_cast<const Vec3*>(&transform.m[0]);
    const Vec3& axisY = *reinterpret_cast<const Vec3*>(&transform.m[4]);
    const Vec3& axisZ = *reinterpret_cast<const Vec3*>(&transform.m[8]);

    const Vec3 worldMin(
        transform.m[0] * m_min.x + transform.m[4] * m_min.y + transform.m[8] * m_min.z + transform.m[12],
        transform.m[1] * m_min.x + transform.m[5] * m_min.y + transform.m[9] * m_min.z + transform.m[13],
        transform.m[2] * m_min.x + transform.m[6] * m_min.y + transform.m[10] * m_min.z + transform.m[14]);
    const Vec3 worldMax(
        transform.m[0] * m_max.x + transform.m[4] * m_max.y + transform.m[8] * m_max.z + transform.m[12],
        transform.m[1] * m_max.x + transform.m[5] * m_max.y + transform.m[9] * m_max.z + transform.m[13],
        transform.m[2] * m_max.x + transform.m[6] * m_max.y + transform.m[10] * m_max.z + transform.m[14]);

    planes[0].normal = axisZ;
    planes[0].d = -dot(axisZ, worldMax);
    planes[1].normal.x = -transform.m[8];
    planes[1].normal.y = -transform.m[9];
    planes[1].normal.z = -transform.m[10];
    planes[1].d = -dot(planes[1].normal, worldMin);

    planes[2].normal = axisY;
    planes[2].d = -dot(axisY, worldMax);
    planes[3].normal.x = -transform.m[4];
    planes[3].normal.y = -transform.m[5];
    planes[3].normal.z = -transform.m[6];
    planes[3].d = -dot(planes[3].normal, worldMin);

    planes[4].normal = axisX;
    planes[4].d = -dot(axisX, worldMax);
    planes[5].normal.x = -transform.m[0];
    planes[5].normal.y = -transform.m[1];
    planes[5].normal.z = -transform.m[2];
    planes[5].d = -dot(planes[5].normal, worldMin);

    Vec3 entryPoint;
    Vec3 farPoint;
    float nearestExit = s_rayFarDistance;
    float nearestEntry = -nearestExit;
    int entryPlane = -1;

    for (int i = 0; i < 6; i += 2)
    {
        Vec3 hits[2];
        Vec3& positivePoint = hits[0];
        Vec3& negativePoint = hits[1];
        if (!findIntersection(planes[i], ray, positivePoint))
        {
            if (planeDistance(planes[i], ray.origin) >= 0.0f)
                return false;
            if (!(planeDistance(planes[i + 1], ray.origin) < 0.0f))
                return false;
            continue;
        }

        float& positiveDistance = distance[0];
        float& negativeDistance = distance[1];
        positiveDistance = distanceBetween(positivePoint, ray.origin);
        if (!findIntersection(planes[i + 1], ray, negativePoint))
            continue;
        negativeDistance = distanceBetween(negativePoint, ray.origin);

        Vec3 positiveDelta;
        positiveDelta.x = positivePoint.x - ray.origin.x;
        positiveDelta.y = positivePoint.y - ray.origin.y;
        positiveDelta.z = positivePoint.z - ray.origin.z;
        Vec3 negativeDelta;
        negativeDelta.x = negativePoint.x - ray.origin.x;
        negativeDelta.y = negativePoint.y - ray.origin.y;
        negativeDelta.z = negativePoint.z - ray.origin.z;
        bool& positiveBehind = behind[0];
        bool& negativeBehind = behind[1];
        positiveBehind = dot(positiveDelta, ray.direction) < 0.0f;
        negativeBehind = dot(negativeDelta, ray.direction) < 0.0f;
        if (positiveBehind && negativeBehind)
            return false;

        if (dot(planes[i].normal, ray.direction) < 0.0f)
        {
            if (positiveDistance <= negativeDistance)
            {
                if (positiveDistance > nearestEntry && !positiveBehind)
                {
                    nearestEntry = positiveDistance;
                    entryPoint = positivePoint;
                    entryPlane = i;
                }
                if (negativeDistance < nearestExit && !negativeBehind)
                {
                    nearestExit = negativeDistance;
                    farPoint = negativePoint;
                }
                continue;
            }
            if (planeDistance(planes[i], ray.origin) >= 0.0f)
                return false;
        }
        else
        {
            if (positiveDistance >= negativeDistance)
            {
                if (negativeDistance > nearestEntry && !negativeBehind)
                {
                    nearestEntry = negativeDistance;
                    entryPoint = negativePoint;
                    entryPlane = i + 1;
                }
                if (positiveDistance < nearestExit && !positiveBehind)
                {
                    nearestExit = positiveDistance;
                    farPoint = positivePoint;
                }
                continue;
            }
            if (planeDistance(planes[i + 1], ray.origin) >= 0.0f)
                return false;
        }
    }

    if (nearestEntry <= -s_rayFarDistance)
        return false;
    if (nearestExit <= nearestEntry)
        return false;

    position = entryPoint;
    if (normal)
        *normal = planes[entryPlane].normal;
    return true;
}

 
 
 
bool LocalBoundingBox::testIntersectWithOBB(const Mat4& thisTransform,
                                             const LocalBoundingBox& other,
                                             const Mat4& otherTransform,
                                             const Vec3& grow) const
/* RECON: different 33:11090 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
     
    if (m_derivedDataDirty) const_cast<LocalBoundingBox*>(this)->calcRadius();
    const float a[]={((float)((((m_size.x))*((0.5f))))),((float)((((m_size.y))*((0.5f))))),((float)((((m_size.z))*((0.5f)))))};
    if (other.m_derivedDataDirty) const_cast<LocalBoundingBox&>(other).calcRadius();
    const float b[]={((float)((((other.m_size.x))*((0.5f))))),((float)((((other.m_size.y))*((0.5f))))),((float)((((other.m_size.z))*((0.5f)))))};
    for (int i=0;i<3;++i) {
        const float bound=((((&grow.x)[i]))<((0)))?(&m_min.x)[i]:(&m_max.x)[i];
        ((float)(((((&grow.x)[i]))+((bound)))));
    }
    float ac[3],bc[3];
    for (int i=0;i<3;++i) {
        ac[i]=((((((&m_min.x)[i]))+(((&m_max.x)[i]))))*((0.5f)));
        bc[i]=((((((&other.m_min.x)[i]))+(((&other.m_max.x)[i]))))*((0.5f)));
    }
    const float* A=thisTransform.m; const float* B=otherTransform.m;
    float awx=((float)((((A[0]))*(ac[0]))));
    awx=((float)((((((A[4]))*(ac[1])))+((awx)))));
    awx=((float)((((((A[8]))*(ac[2])))+((awx)))));
    awx=((float)((((awx))+((A[12])))));
    const float awy=worldLane(A,ac,1),awz=worldLane(A,ac,2);
    const float d[]={((float)(((worldLane(B,bc,0))-((awx))))),((float)(((worldLane(B,bc,1))-(awy)))),((float)(((worldLane(B,bc,2))-(awz))))};
    float r[3][3],q[3][3],t[3]; float liveT2=(0);
    bool parallel=false;
    for (int i=0;i<3;++i) {
        for (int j=0;j<3;++j) {
            const float value=(((((((A[4*i+1]))*((B[4*j+1]))))+((((A[4*i]))*((B[4*j]))))))+((((A[4*i+2]))*((B[4*j+2])))));
            r[i][j]=((float)(value));
#if defined(BF2X87_SOFT_EXTENDED)
            const float absolute=fabsf(value);
#else
            volatile float absolute=fabsf(value);
#endif
            q[i][j]=((float)(absolute));
            if (((fabsf(value))>((0.999999f)))) parallel=true;
        }
        const float value=dotLane(A,d,i); t[i]=((float)(value));
        if (i==2) liveT2=value;
        const float radius=(((((((((q[i][0]))*((b[0]))))+((((q[i][1]))*((b[1]))))))+((((q[i][2]))*((b[2]))))))+((a[i])));
#if defined(BF2_IMAGE_AIDLL)
        if (((fabsf(value))>(radius))) return false;
#else
        if ((((std::fabs(t[i])))>(radius))) return false;
#endif
    }
    float bt0=(((((float)((((((B[0]))*((d[0]))))+((((B[1]))*((d[1])))))))))+((((B[2]))*((d[2])))));
    float bx=((float)((((B[4]))*((d[0])))));
    bx=((float)((((((B[5]))*((d[1]))))+((bx)))));
    float bt1=(((((B[6]))*((d[2]))))+((bx)));
    float bt2=(((((((d[0]))*((B[8]))))+((((d[1]))*((B[9]))))))+((((d[2]))*((B[10])))));
    for (int j=0;j<3;++j) {
        const float radius=(((((((((a[1]))*((q[1][j]))))+((((a[0]))*((q[0][j]))))))+((((q[2][j]))*((a[2]))))))+((b[j])));
        if (((magnitude(j==0?bt0:j==1?bt1:bt2,false))>(radius))) return false;
    }
    if (parallel) return true;
    for (int j=0;j<3;++j) {
        const int k=(j+1)%3,l=(j+2)%3;
        const float value=(((((r[1][j]))*(liveT2)))-(product(t[1],r[2][j])));
        const float radius=((((product(b[l],q[0][k]))+(product(b[k],q[0][l]))))+(((product(q[1][j],a[2]))+(product(a[1],q[2][j])))));
        if (((magnitude(value,false))>(radius))) return false;
    }
    for (int j=0;j<3;++j) {
        const int k=(j+1)%3,l=(j+2)%3;
        float first=product(t[0],r[2][j]);
        if (j==0) first=(((float)(first)));
#if defined(BF2_IMAGE_AIDLL)
        if (j==2) first=(((float)(first)));
#endif
        const float value=((first)-(((j==2?(t[2]):liveT2)*((r[0][j])))));
        const float radius=((((product(b[l],q[1][k]))+(product(b[k],q[1][l]))))+(((product(q[0][j],a[2]))+(product(a[0],q[2][j])))));
        if (((magnitude(value,false))>(radius))) return false;
    }
    for (int j=0;j<3;++j) {
        const int k=(j+1)%3,l=(j+2)%3;
        const float value=((product(t[1],r[0][j]))-(product(t[0],r[1][j])));
        float ar=((product(a[1],q[0][j]))+(product(a[0],q[1][j])));
        const float br=((product(b[k],q[2][l]))+(product(b[l],q[2][k])));
        if (j<2) ar=(((float)(ar)));
#if defined(BF2_IMAGE_AIDLL)
        if (j==2) ar=(((float)(ar)));
        const float radius=j==2?(((float)(((br)+(ar))))):add(br,ar);
        if (j==2) return !(((std::fabs(((float)(value)))))>(radius));
#else
        const float radius=(((float)(((ar)+(br)))));
        if (j==2) return !((magnitude(value,false))>(radius));
#endif
        if (((magnitude(value,false))>(radius))) return false;
    }
    return true;
#else
    if (m_derivedDataDirty)
        const_cast<LocalBoundingBox*>(this)->calcRadius();

    const float a0 = m_size.x * 0.5f;
    const float a1 = m_size.y * 0.5f;
    const float a2 = m_size.z * 0.5f;

    if (other.m_derivedDataDirty)
        const_cast<LocalBoundingBox&>(other).calcRadius();

    const float b0 = other.m_size.x * 0.5f;
    const float b1 = other.m_size.y * 0.5f;
    const float b2 = other.m_size.z * 0.5f;

    float amin0 = m_min.x;
    float amin1 = m_min.y;
    float amin2 = m_min.z;
    float amax0 = m_max.x;
    float amax1 = m_max.y;
    float amax2 = m_max.z;

#if defined(_WIN32)
    (void)grow;
#else
    if (grow.x >= 0.0f) amax0 += grow.x; else amin0 += grow.x;
    if (grow.y >= 0.0f) amax1 += grow.y; else amin1 += grow.y;
    if (grow.z >= 0.0f) amax2 += grow.z; else amin2 += grow.z;
#endif

    const float ac0 = (amin0 + amax0) * 0.5f;
    const float ac1 = (amin1 + amax1) * 0.5f;
    const float ac2 = (amin2 + amax2) * 0.5f;
    const float aw0 = thisTransform.m[0] * ac0 + thisTransform.m[4] * ac1
                    + thisTransform.m[8] * ac2 + thisTransform.m[12];
    const float aw1 = thisTransform.m[1] * ac0 + thisTransform.m[5] * ac1
                    + thisTransform.m[9] * ac2 + thisTransform.m[13];
    const float aw2 = thisTransform.m[2] * ac0 + thisTransform.m[6] * ac1
                    + thisTransform.m[10] * ac2 + thisTransform.m[14];

    const float bc0 = (other.m_min.x + other.m_max.x) * 0.5f;
    const float bc1 = (other.m_min.y + other.m_max.y) * 0.5f;
    const float bc2 = (other.m_min.z + other.m_max.z) * 0.5f;
    const float bw0 = otherTransform.m[0] * bc0 + otherTransform.m[4] * bc1
                    + otherTransform.m[8] * bc2 + otherTransform.m[12];
    const float bw1 = otherTransform.m[1] * bc0 + otherTransform.m[5] * bc1
                    + otherTransform.m[9] * bc2 + otherTransform.m[13];
    const float bw2 = otherTransform.m[2] * bc0 + otherTransform.m[6] * bc1
                    + otherTransform.m[10] * bc2 + otherTransform.m[14];

    const float d0 = bw0 - aw0;
    const float d1 = bw1 - aw1;
    const float d2 = bw2 - aw2;

    const float r00 = thisTransform.m[0] * otherTransform.m[0]
                    + thisTransform.m[1] * otherTransform.m[1]
                    + thisTransform.m[2] * otherTransform.m[2];
    const float ar00 = std::fabs(r00);
    bool parallelPair = ar00 > 0.999999f;
    const float r01 = thisTransform.m[0] * otherTransform.m[4]
                    + thisTransform.m[1] * otherTransform.m[5]
                    + thisTransform.m[2] * otherTransform.m[6];
    const float ar01 = std::fabs(r01);
    if (ar01 > 0.999999f) parallelPair = true;
    const float r02 = thisTransform.m[0] * otherTransform.m[8]
                    + thisTransform.m[1] * otherTransform.m[9]
                    + thisTransform.m[2] * otherTransform.m[10];
    const float ar02 = std::fabs(r02);
    if (ar02 > 0.999999f) parallelPair = true;

    const float t0 = d0 * thisTransform.m[0] + d1 * thisTransform.m[1]
                   + d2 * thisTransform.m[2];
    if (std::fabs(t0) > a0 + b0 * ar00 + b1 * ar01 + b2 * ar02)
        return false;

    const float r10 = thisTransform.m[4] * otherTransform.m[0]
                    + thisTransform.m[5] * otherTransform.m[1]
                    + thisTransform.m[6] * otherTransform.m[2];
    const float ar10 = std::fabs(r10);
    if (ar10 > 0.999999f) parallelPair = true;
    const float r11 = thisTransform.m[4] * otherTransform.m[4]
                    + thisTransform.m[5] * otherTransform.m[5]
                    + thisTransform.m[6] * otherTransform.m[6];
    const float ar11 = std::fabs(r11);
    if (ar11 > 0.999999f) parallelPair = true;
    const float r12 = thisTransform.m[4] * otherTransform.m[8]
                    + thisTransform.m[5] * otherTransform.m[9]
                    + thisTransform.m[6] * otherTransform.m[10];
    const float ar12 = std::fabs(r12);
    if (ar12 > 0.999999f) parallelPair = true;

    const float t1 = d0 * thisTransform.m[4] + d1 * thisTransform.m[5]
                   + d2 * thisTransform.m[6];
    if (std::fabs(t1) > a1 + b0 * ar10 + b1 * ar11 + b2 * ar12)
        return false;

    const float r20 = thisTransform.m[8] * otherTransform.m[0]
                    + thisTransform.m[9] * otherTransform.m[1]
                    + thisTransform.m[10] * otherTransform.m[2];
    const float ar20 = std::fabs(r20);
    if (ar20 > 0.999999f) parallelPair = true;
    const float r21 = thisTransform.m[8] * otherTransform.m[4]
                    + thisTransform.m[9] * otherTransform.m[5]
                    + thisTransform.m[10] * otherTransform.m[6];
    const float ar21 = std::fabs(r21);
    if (ar21 > 0.999999f) parallelPair = true;
    const float r22 = thisTransform.m[8] * otherTransform.m[8]
                    + thisTransform.m[9] * otherTransform.m[9]
                    + thisTransform.m[10] * otherTransform.m[10];
    const float ar22 = std::fabs(r22);
    if (ar22 > 0.999999f) parallelPair = true;

    const float t2 = d0 * thisTransform.m[8] + d1 * thisTransform.m[9]
                   + d2 * thisTransform.m[10];
    if (std::fabs(t2) > a2 + b0 * ar20 + b1 * ar21 + b2 * ar22)
        return false;

     
    if (std::fabs(d0 * otherTransform.m[0] + d1 * otherTransform.m[1]
                + d2 * otherTransform.m[2]) > b0 + a0 * ar00 + a1 * ar10 + a2 * ar20)
        return false;
    if (std::fabs(d0 * otherTransform.m[4] + d1 * otherTransform.m[5]
                + d2 * otherTransform.m[6]) > b1 + a0 * ar01 + a1 * ar11 + a2 * ar21)
        return false;
    if (std::fabs(d0 * otherTransform.m[8] + d1 * otherTransform.m[9]
                + d2 * otherTransform.m[10]) > b2 + a0 * ar02 + a1 * ar12 + a2 * ar22)
        return false;

     
     
     
    if (parallelPair)
        return true;

    if (std::fabs(t2 * r10 - t1 * r20) >
        a1 * ar20 + a2 * ar10 + b1 * ar02 + b2 * ar01)
        return false;
    if (std::fabs(t2 * r11 - t1 * r21) >
        a1 * ar21 + a2 * ar11 + b0 * ar02 + b2 * ar00)
        return false;
    if (std::fabs(t2 * r12 - t1 * r22) >
        a1 * ar22 + a2 * ar12 + b0 * ar01 + b1 * ar00)
        return false;

    if (std::fabs(t0 * r20 - t2 * r00) >
        a0 * ar20 + a2 * ar00 + b1 * ar12 + b2 * ar11)
        return false;
    if (std::fabs(t0 * r21 - t2 * r01) >
        a0 * ar21 + a2 * ar01 + b0 * ar12 + b2 * ar10)
        return false;
    if (std::fabs(t0 * r22 - t2 * r02) >
        a0 * ar22 + a2 * ar02 + b0 * ar11 + b1 * ar10)
        return false;

    if (std::fabs(t1 * r00 - t0 * r10) >
        a0 * ar10 + a1 * ar00 + b1 * ar22 + b2 * ar21)
        return false;
    if (std::fabs(t1 * r01 - t0 * r11) >
        a0 * ar11 + a1 * ar01 + b0 * ar22 + b2 * ar20)
        return false;
    if (std::fabs(t1 * r02 - t0 * r12) >
        a0 * ar12 + a1 * ar02 + b0 * ar21 + b1 * ar20)
        return false;

    return true;
#endif
}

}  
}  
/* RECON: missing 33:68233 dice::hfe::Frustum::getOutcode */
