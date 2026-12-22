#line 1 "AI/AIInterface/BFKnowledge/PlanePolygon.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_PLANEPOLYGON_H
#define AI_AIINTERFACE_BFKNOWLEDGE_PLANEPOLYGON_H

#include <list>

#include "../../../Math/Mat4.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

class BoundingBox;

class IPlanePolygon
{
public:
     
    virtual ~IPlanePolygon() {}                                                  

     
    virtual IPlanePolygon* fromTransform(const Mat4& transformation) const = 0;  
    virtual void setVertices(std::list<Vec2>& vertices) = 0;                     
    virtual const std::list<Vec2>& getVertices() const = 0;                      
    virtual void getScaledVertices(std::list<Vec2>& out, const Vec2& scale) const = 0;    
    virtual bool intersects(const Vec2& a, const Vec2& b) const = 0;             
    virtual bool isInside(const Vec2& a, const Vec2& b) const = 0;               
};

class PlanePolygon : public IPlanePolygon
{
public:
    PlanePolygon();
    explicit PlanePolygon(const std::list<Vec2>& vertices);
    PlanePolygon(BoundingBox* box, const Mat4& transformation);
    PlanePolygon(const Vec3& direction, BoundingBox* box);
    virtual ~PlanePolygon();

    virtual IPlanePolygon* fromTransform(const Mat4& transformation) const;
    virtual void setVertices(std::list<Vec2>& vertices);
    virtual const std::list<Vec2>& getVertices() const;
    virtual void getScaledVertices(std::list<Vec2>& out, const Vec2& scale) const;
    virtual bool intersects(const Vec2& a, const Vec2& b) const;
    virtual bool isInside(const Vec2& a, const Vec2& b) const;

private:
      std::list<Vec2> m_vertices;
};

}  
}  

#endif  
