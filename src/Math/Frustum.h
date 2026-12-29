/* RECON: partial */ #line 1 "Math/Frustum.h"
 
 
 
 

#ifndef MATH_FRUSTUM_H      
#define MATH_FRUSTUM_H

#include "Plane3.h"
#include "Mat4.h"
#include "LocalBoundingBox.h"

namespace dice {
namespace hfe {


#ifndef ENUMDEF_FrustumPlane
#define ENUMDEF_FrustumPlane
enum FrustumPlane {};
#endif
       

struct FrustumMatrix : public Mat4
{
    FrustumMatrix()
    /* RECON: unverified */ {
        float* row = m;
        for (int i = 3; i != -1; --i)
        {
            row[0] = 0.0f;
            row[1] = 0.0f;
            row[2] = 0.0f;
            row[3] = 0.0f;
            row += 4;
        }
        m[15] = 1.0f;
        m[10] = 1.0f;
        m[5] = 1.0f;
        m[0] = 1.0f;
    }

    FrustumMatrix& operator=(const Mat4& other)
    /* RECON: unverified */ {
        Vec4* rows = reinterpret_cast<Vec4*>(m);
        const Vec4* source = reinterpret_cast<const Vec4*>(other.m);
        vec4Assign(rows[0], source[0]);
        vec4Assign(rows[1], source[1]);
        vec4Assign(rows[2], source[2]);
        vec4Assign(rows[3], source[3]);
        return *this;
    }
};

class Frustum
{
public:
    Frustum();
    Frustum& operator=(const Frustum& other);

    void setPerspective(float fov, float aspect, float nearDist, float farDist, const Mat4& m);
    void setOrtho(float, float, float, float, const Mat4& m);
    void updateSecondarySizes();
    void recalcCorners();
    void getPerspProjection(Mat4&) const /* RECON: unverified */ {}                                       
    void getOrthoProjection(Mat4&) const /* RECON: unverified */ {}                                       
    void getViewMatrix(Mat4&) const /* RECON: unverified */ {}                                            
    void expandToEncapsulate(const Frustum& other);
    void reSetup();
    void transform(const Mat4& m);
    const Vec3& getCenter() const /* RECON: unverified */ { return m_center; }
    float getBoundingRadius() const /* RECON: unverified */ { return m_boundingRadius; }
    float getFov() /* RECON: unverified */ { return m_fov; }                   
    void  setFov(float fov);
    float getNearDist() const /* RECON: unverified */ { return m_nearDist; }
    void  setNearDist(float d);
    float getFarDist() const /* RECON: unverified */ { return m_farDist; }     
    void  setFarDist(float d);
     
    const Vec3& getCornerForPlane(unsigned int corner, FrustumPlane plane) const;
    bool inside(const Vec3& p) const;
    bool inside(const Vec3& p, float radius) const;
    bool inside(const Vec3& p, float radius, bool& fullyInside) const;
     
    unsigned int getOutcode(const Vec3& p) const;

      Plane3 m_planes[6];
      Vec3   m_corners[8];
      Vec3   m_prevCorners[8];
      LocalBoundingBox m_boundingBox;
      int    m_planeOutcodes[6];
      FrustumMatrix m_transformation;
      Vec3   m_center;
      float  m_boundingRadius;
      float  m_boundingRadiusSq;
      bool   m_cornersDirty;
      float  m_fov;
      float  m_aspect;
      float  m_dword1D4;
      float  m_dword1D8;
      float  m_nearDist;
      float  m_farDist;
      int    m_type;
};

}  
}  

#endif  
