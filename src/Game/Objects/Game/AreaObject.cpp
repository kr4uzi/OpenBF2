#line 1 "Game/Objects/Game/AreaObject.cpp"
 
 
#include "AreaObject.h"
#include "../TemplateLeaves.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Platform/X87Compat.h"

#include <cmath>
#include "../../../Platform/X87Compat.h"

namespace dice { namespace hfe { namespace world {

static inline bool ge(float a, float b)
{
    return a >= b;
}

AreaObject::AreaObject(const AreaObjectTemplate* objectTemplate)
    : Bundle(objectTemplate), m_areaTransformation(Mat4::getIdentity())
{
    updateFlags(0x2000, 0);
    updateFlags(0x800, 0);
    updateFlags(0x20000, 0);
    updateFlags(0x400, 0);
    updateFlags(2, 0);
    m_areaTemplate = objectTemplate;
    m_areaTransformation = Mat4::getIdentity();
}
AreaObject::~AreaObject() {}
void AreaObject::init() { Bundle::init(); }

 
 
 
void AreaObject::handleFrameUpdate(float)
{
#if DEDICATED && !defined(_MSC_VER)
    
    const Mat4& absolute = getAbsoluteTransformation();
    const float x = absolute.m[12], z = absolute.m[14];
    const int count = static_cast<int>(m_areaTemplate->m_linePoints.size());
    if (count < 3) return;
    const LocalBoundingBox& bounds = m_areaTemplate->m_areaBounds;
    if (!(ge((-x),(bounds.m_min.x)) && ge((0),(bounds.m_min.y)) &&
          ge((-z),(bounds.m_min.z)) && ge((bounds.m_max.x),(-x)) &&
          ge((bounds.m_max.y),(0)) && ge((bounds.m_max.z),(-z)))) return;
    float nearestDistanceSquared = 6666666500.0f;
    Vec2 nearest(0,0);
    for (int i = 0; i < count; ++i) {
        const Vec2& a = m_areaTemplate->m_linePoints[i];
        const Vec2& b = m_areaTemplate->m_linePoints[(i+1)%count];
         
         
        const float ax = (((x))+((a.x))), az = (((z))+((a.y)));
        const Vec2 start(((float)(ax)),((float)(az)));
        const float bx = (((x))+((b.x))), bz = (((z))+((b.y)));
        const Vec2 end(((float)(bx)),((float)(bz)));
        const float dx = ((bx)-(ax)), dz = ((bz)-(az));
        const Vec2 direction(((float)(dx)),((float)(dz)));
        const float backX = ((float)((((0))-(ax))));
        const float backZ = ((float)((((0))-(az))));
        const float lengthSquared = ((((dx)*(dx)))+(((dz)*(dz))));
        float length = sqrtf(lengthSquared);
        if (((length)!=(length))) length = (::sqrtf(((float)(lengthSquared))));  
         
         
        const float inverse = (((1))/(length));
        const float ux = (((direction.x))*(inverse)), uz = (((direction.y))*(inverse));
        const float projection = ((((ux)*((backX))))+(((uz)*((backZ)))));
        Vec2 point;
        float distanceSquared;
        if ((((0))>(projection))) {
            point = start;
            distanceSquared = (((((backX))*((backX))))+((((backZ))*((backZ)))));
        } else if (((projection)>(length))) {
            point = end;
            const float ex = (((0))-((end.x))), ez = (((0))-((end.y)));
            distanceSquared = ((((ex)*(ex)))+(((ez)*(ez))));
        } else {
             
            const float px = ((((ux)*(projection)))+((start.x)));
            const float pz = ((((uz)*(projection)))+((start.y)));
            point = Vec2(((float)(px)),((float)(pz)));
            distanceSquared = ((((((px)-((0))))*(((px)-((0))))))+(((((pz)-((0))))*(((pz)-((0)))))));
        }
        if ((((nearestDistanceSquared))>(distanceSquared))) {
            nearestDistanceSquared = ((float)(distanceSquared));  
            nearest = point;
        }
    }
    if ((((((m_areaTemplate->m_triggerRadius))*((m_areaTemplate->m_triggerRadius))))>((nearestDistanceSquared)))) {
        m_areaTransformation.m[12] = nearest.x;
        m_areaTransformation.m[13] = absolute.m[13];
        m_areaTransformation.m[14] = nearest.y;
    }
#else
    const Mat4& absolute = getAbsoluteTransformation();
    const float x = absolute.m[12];
    const float z = absolute.m[14];
    const int count = static_cast<int>(m_areaTemplate->m_linePoints.size());
    if (count < 3) return;
    const Vec3 relative(-x, 0, -z);
    const LocalBoundingBox& bounds = m_areaTemplate->m_areaBounds;
    if (!(relative.x >= bounds.m_min.x && relative.y >= bounds.m_min.y &&
          relative.z >= bounds.m_min.z && relative.x <= bounds.m_max.x &&
          relative.y <= bounds.m_max.y && relative.z <= bounds.m_max.z))
        return;

    float nearestDistanceSquared = 6666666500.0f;  
    Vec2 nearest(0, 0);
    for (int i = 0; i < count; ++i)
    {
        const Vec2& a = m_areaTemplate->m_linePoints[i];
        const Vec2& b = m_areaTemplate->m_linePoints[(i + 1) % count];
        const Vec2 start(x + a.x, z + a.y);
        const Vec2 end(x + b.x, z + b.y);
        Vec2 direction(end.x - start.x, end.y - start.y);
        const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
        const float inverseLength = 1.0f / length;  
        direction.x *= inverseLength;
        direction.y *= inverseLength;
        const float projection = -start.x * direction.x - start.y * direction.y;
        Vec2 point;
        if (projection < 0.0f) point = start;
        else if (projection > length) point = end;
        else
        {
            point.x = start.x + direction.x * projection;
            point.y = start.y + direction.y * projection;
        }
        const float distanceSquared = point.x * point.x + point.y * point.y;
        if (distanceSquared < nearestDistanceSquared)
        {
            nearestDistanceSquared = distanceSquared;
            nearest = point;
        }
    }
    if (m_areaTemplate->m_triggerRadius * m_areaTemplate->m_triggerRadius > nearestDistanceSquared)
    {
        m_areaTransformation.m[12] = nearest.x;
        m_areaTransformation.m[13] = absolute.m[13];
        m_areaTransformation.m[14] = nearest.y;
    }
#endif
}

 
void AreaObject::addAbsolutePoint()
{
    const Vec3& position = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
     
    const Vec2 point(((float)((((0.0f))-((position.x))))),
                        ((float)((((0.0f))-((position.z))))));
    (void)((float)((((0.0f))-((position.y)))));
#else
    const Vec2 point(((float)(-(position.x))),
                        ((float)(-(position.z))));
#endif
    const_cast<AreaObjectTemplate*>(m_areaTemplate)->addLinePoint(point);
    IObjectTemplate* arrowTemplate = objectTemplateManager->getTemplate("DirectionArrow");
    if (arrowTemplate)
    {
        IObject* arrow = arrowTemplate->createObject();  
        arrow->init();
        const Vec3& updatedPosition = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 arrowPosition(
            ((float)((((point.x))+((updatedPosition.x))))),
            ((float)((((0.0f))+((updatedPosition.y))))),
            ((float)((((point.y))+((updatedPosition.z))))));
#else
        const Vec3 arrowPosition(point.x + updatedPosition.x,
                                    ((float)((updatedPosition.y))),
                                    point.y + updatedPosition.z);
#endif
        arrow->setAbsolutePosition(arrowPosition);
    }
}
 
void AreaObject::renderLines() {}

} } }
