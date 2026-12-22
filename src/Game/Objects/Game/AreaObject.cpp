/* RECON: partial 33:1216 */ #line 1 "Game/Objects/Game/AreaObject.cpp"
 
 
#include "AreaObject.h"
#include "../TemplateLeaves.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Platform/X87Compat.h"

#include <cmath>
#include "../../../Platform/X87Compat.h"

namespace dice { namespace hfe { namespace world {

static inline bool ge(float a, float b)
/* RECON: unverified */ {
    return a >= b;
}

AreaObject::AreaObject(const AreaObjectTemplate* objectTemplate)
    : Bundle(objectTemplate), m_areaTransformation(Mat4::getIdentity())
/* RECON: different 33:10480 33:27639 */ {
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
/* RECON: different 33:52612 */ {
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
/* RECON: different 33:50668 */ {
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
/* RECON: missing 33:10733 dice::hfe::world::AreaObjectTemplate::createObject */
/* RECON: missing 33:13711 _ZThn356_N4dice3hfe5world14BundleTemplate7releaseEv */
/* RECON: missing 33:15016 _ZThn128_N4dice3hfe5world6Object6getRefEv */
/* RECON: missing 33:16027 _ZThn356_NK4dice3hfe5world14BundleTemplate14queryInterfaceEj */
/* RECON: missing 33:16633 dice::hfe::world::BundleTemplate::release */
/* RECON: missing 33:16774 _ZThn48_N4dice3hfe5world14BundleTemplate6addRefEv */
/* RECON: missing 33:17361 dice::hfe::world::Object::release */
/* RECON: missing 33:17783 _ZThn8_N4dice3hfe5world14BundleTemplate6addRefEv */
/* RECON: missing 33:19158 dice::hfe::world::Object::addRef */
/* RECON: missing 33:19950 _ZThn48_N4dice3hfe5world14BundleTemplate6getRefEv */
/* RECON: missing 33:21174 dice::hfe::world::BundleTemplate::getRef */
/* RECON: missing 33:22642 dice::hfe::LocalBoundingBox::expand */
/* RECON: missing 33:23876 dice::hfe::world::AreaObjectTemplate::~AreaObjectTemplate */
/* RECON: missing 33:27887 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe4Vec2ESt6vectorIS4_SaIS4_EEEES9_ET0_T_SB_SA_12__false_type */
/* RECON: missing 33:37038 dice::hfe::world::AreaObjectTemplate::queryImplementation */
/* RECON: missing 33:37485 dice::hfe::world::BundleTemplate::queryInterface */
/* RECON: missing 33:37689 dice::hfe::world::AreaObjectTemplate::~AreaObjectTemplate */
/* RECON: missing 33:40214 _ZThn8_N4dice3hfe5world18AreaObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:44191 _ZNSt6vectorIN4dice3hfe4Vec2ESaIS2_EE13_M_insert_auxEN9__gnu_cxx17__normal_iteratorIPS2_S4_EERKS2_ */
/* RECON: missing 33:44575 dice::hfe::world::BundleTemplate::addRef */
/* RECON: missing 33:46360 _ZThn128_N4dice3hfe5world6Object6addRefEv */
/* RECON: missing 33:47584 _ZThn48_NK4dice3hfe5world14BundleTemplate14queryInterfaceEj */
/* RECON: missing 33:50480 _ZThn356_N4dice3hfe5world14BundleTemplate6getRefEv */
/* RECON: missing 33:50553 _ZThn356_N4dice3hfe5world14BundleTemplate6addRefEv */
/* RECON: missing 33:51604 _ZThn8_N4dice3hfe5world14BundleTemplate6getRefEv */
/* RECON: missing 33:53462 dice::hfe::world::Object::getRef */
/* RECON: missing 33:54591 _ZThn48_N4dice3hfe5world14BundleTemplate7releaseEv */
/* RECON: missing 33:55216 _ZThn128_N4dice3hfe5world6Object7releaseEv */
/* RECON: missing 33:56356 dice::hfe::world::Object::queryInterface */
/* RECON: missing 33:56522 dice::hfe::LocalBoundingBox::expand */
/* RECON: missing 33:57740 _ZThn8_N4dice3hfe5world14BundleTemplate7releaseEv */
/* RECON: missing 33:64218 _ZThn8_NK4dice3hfe5world14BundleTemplate14queryInterfaceEj */
/* RECON: missing 33:64304 _ZThn128_NK4dice3hfe5world6Object14queryInterfaceEj */
/* RECON: missing 33:65851 dice::hfe::world::AreaObjectTemplate::getClassID */
