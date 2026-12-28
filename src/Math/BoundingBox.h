/* RECON: partial */ #line 1 "Math/BoundingBox.h"
 
#ifndef MATH_BOUNDINGBOX_H
#define MATH_BOUNDINGBOX_H

#include "Vec3.h"

namespace dice {
namespace hfe {

struct LocalBoundingBox;
struct Mat4;
class Frustum;

class BoundingBox
{
public:
    BoundingBox() /* RECON: unverified */ {}

    BoundingBox(const LocalBoundingBox& box, const Mat4& matrix)
    /* RECON: unverified */ {
        initWithLocalBoundingBox(box);
        transform(matrix);
    }

    BoundingBox(const Mat4& matrix, const LocalBoundingBox& box)
    /* RECON: unverified */ {
        initWithLocalBoundingBox(box);
        transform(matrix);
    }
     
    void initWithLocalBoundingBox(const LocalBoundingBox& box);
    void transform(const Mat4& matrix);
     
    bool outside(const Frustum& frustum) const;
    bool inside(const Frustum& frustum) const;
    Vec3 getMax() const;
    Vec3 getMin() const;
     
    Vec3 getCentre() const;
     
    bool intersect(const BoundingBox& other) const;

    Vec3 m_corners[8];  
};



}  
}  

#endif  
