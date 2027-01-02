/* RECON: partial 33:1216 */ #line 1 "Game/Objects/Game/AreaObject.cpp"
 
 
#include "AreaObject.h"
#include "../TemplateLeaves.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Platform/X87Compat.h"

#include <cmath>
#include "../../../Platform/X87Compat.h"

namespace dice { namespace hfe { namespace world {

static inline bool ge(const float& a, const float& b) // [CHOSEN, not recovered] helper and reference parameters, by trial
/* RECON: unverified */ {
    return a >= b;
}

static inline void setRow(float* row, float x, float y, float z, float w)
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

static inline Vec3 addPosition(const Vec3& position, const Vec3& offset)
/* RECON: unverified */ {
    const float* p = &position.x;
    return Vec3(offset.x + p[0],
                offset.y + p[1],
                offset.z + p[2]);
}

AreaObject::AreaObject(const AreaObjectTemplate* objectTemplate)
    : Bundle(objectTemplate)
{
    float* matrix = m_areaTransformation.m;
    float* row = matrix;
    for (int i = 3; i != -1; --i, row += 4)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
    }
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;

    updateFlags(0x2000, 0);
    updateFlags(0x800, 0);
    updateFlags(0x20000, 0);
    updateFlags(0x400, 0);
    updateFlags(2, 0);
    m_areaTemplate = objectTemplate;
    setRow(m_areaTransformation.m, 1.0f, 0.0f, 0.0f, 0.0f);
    setRow(m_areaTransformation.m + 4, 0.0f, 1.0f, 0.0f, 0.0f);
    setRow(m_areaTransformation.m + 8, 0.0f, 0.0f, 1.0f, 0.0f);
    setRow(m_areaTransformation.m + 12, 0.0f, 0.0f, 0.0f, 1.0f);
}
AreaObject::~AreaObject() {}
void AreaObject::init() { Bundle::init(); }

 
 
 
void AreaObject::handleFrameUpdate(float)
{
#if DEDICATED && !defined(_MSC_VER)
    int i; // [CHOSEN, not recovered] early declaration chosen from stack slot order
    const Mat4& transformation = getAbsoluteTransformation(); // [CHOSEN, not recovered] matrix reference kept as a local
    const Vec3& position = transformation.getTranslation(); // [CHOSEN, not recovered] accessor chosen by trial
    const Vec3 origin;
    const Vec2 position2(position.x, transformation.m[14]); // [CHOSEN, not recovered] read through the matrix, by trial
    const Vec2 origin2(origin.x, origin.z);
    Vec2 nearest(origin2);
    float nearestDistanceSquared = 6666666500.0f;

    const int count = static_cast<int>(m_areaTemplate->m_linePoints.size());
    if (count < 3) return;

    const Vec2 relative(origin2.x - position2.x, origin2.y - position2.y);
    const Vec3 local(relative.x, origin.y, relative.y);
    if (!(ge(local.x, m_areaTemplate->m_areaBounds.m_min.x) &&
          ge(local.y, m_areaTemplate->m_areaBounds.m_min.y) &&
          ge(local.z, m_areaTemplate->m_areaBounds.m_min.z) &&
          ge(m_areaTemplate->m_areaBounds.m_max.x, local.x) &&
          ge(m_areaTemplate->m_areaBounds.m_max.y, local.y) &&
          ge(m_areaTemplate->m_areaBounds.m_max.z, local.z)))
        return;
    i = 1; // [CHOSEN, not recovered] loop counter form chosen by trial
    if (count > 0) do // [CHOSEN, not recovered] loop form chosen from the entry test
    {
        const Vec2& a = m_areaTemplate->m_linePoints[i - 1];
        const Vec2 start(position2.x + a.x, position2.y + a.y);
        const Vec2& b = m_areaTemplate->m_linePoints[i % count];
        const Vec2 end(position2.x + b.x, position2.y + b.y);
         
         
        Vec2 direction(end.x - start.x, end.y - start.y);
        const Vec2 back(origin2.x - start.x, origin2.y - start.y);
        const float length = sqrtf(direction.x * direction.x +
                                   direction.y * direction.y);
        const float inverse = 1.0f / length;
        direction.x *= inverse;
        direction.y *= inverse;
        const float projection = direction.x * back.x + direction.y * back.y;
        Vec2 point;
        float distanceSquared;
        if (0.0f > projection)
        {
            distanceSquared = back.x * back.x + back.y * back.y;
            point = start; // [CHOSEN, not recovered] after the distance, like the next branch
        }
        else if (projection > length)
        {
            const Vec2 delta(origin2.x - end.x, origin2.y - end.y); // [CHOSEN, not recovered] order of statements chosen
            distanceSquared = delta.x * delta.x + delta.y * delta.y; // [CHOSEN, not recovered] order of statements chosen
            point = end;
        } else {
             
            const Vec2 projected(direction.x * projection + start.x,
                                 direction.y * projection + start.y);
            point = projected;
            const Vec2 delta(point.x - origin2.x, point.y - origin2.y);
            distanceSquared = delta.x * delta.x + delta.y * delta.y;
        }
        if (nearestDistanceSquared > distanceSquared)
        {
            nearestDistanceSquared = distanceSquared;
            nearest = point;
        }
        ++i; // [CHOSEN, not recovered] loop counter form chosen by trial
    } while (i <= count); // [CHOSEN, not recovered] loop form chosen from the entry test
    if (m_areaTemplate->m_triggerRadius * m_areaTemplate->m_triggerRadius >
        nearestDistanceSquared)
    {
        float* areaPosition = m_areaTransformation.m + 12; // [CHOSEN, not recovered] float pointer fits the store order
        const float height = position.y; // [CHOSEN, not recovered] height read first, by trial
        const Vec3 newPosition(nearest.x, height, nearest.y); // [CHOSEN, not recovered] named local instead of a temporary
        areaPosition[0] = newPosition.x; // [CHOSEN, not recovered] float pointer fits the store order
        areaPosition[1] = newPosition.y; // [CHOSEN, not recovered] float pointer fits the store order
        areaPosition[2] = newPosition.z; // [CHOSEN, not recovered] float pointer fits the store order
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
    const Vec3 origin;
    const Vec3& position = getAbsolutePosition();
    const Vec3 relative(origin.x - position.x,
                        origin.y - position.y,
                        origin.z - position.z);
    const_cast<AreaObjectTemplate*>(m_areaTemplate)->addLinePoint(
        Vec2(relative.x, relative.z));
    IObjectTemplate* arrowTemplate = objectTemplateManager->getTemplate("DirectionArrow");
    if (arrowTemplate)
    {
        IObject* arrow = arrowTemplate->createObject();
        arrow->init();
        arrow->setAbsolutePosition(
            addPosition(getAbsolutePosition(), Vec3(relative.x, 0.0f, relative.z)));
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
/* RECON: missing 33:27887 std::__uninitialized_copy_aux */
/* RECON: missing 33:37038 dice::hfe::world::AreaObjectTemplate::queryImplementation */
/* RECON: missing 33:37485 dice::hfe::world::BundleTemplate::queryInterface */
/* RECON: missing 33:37689 dice::hfe::world::AreaObjectTemplate::~AreaObjectTemplate */
/* RECON: missing 33:40214 _ZThn8_N4dice3hfe5world18AreaObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:44191 std::vector::_M_insert_aux */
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
