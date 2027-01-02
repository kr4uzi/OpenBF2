/* RECON: partial 33:1471 */ #line 1 "Game/Objects/Game/RopeLink.cpp"
 
 
 
#include <iostream> // [CHOSEN, not recovered] retained include from existing source
#include "RopeLink.h" // [CHOSEN, not recovered] retained include from existing source

#include "GrapplingHookRope.h" // [CHOSEN, not recovered] retained include from existing source
#include "ZiplineCollisionArithmetic.h" // [CHOSEN, not recovered] retained include from existing source
#include "ObjectMotionArithmetic.h" // [CHOSEN, not recovered] retained include from existing source
#include "../TemplateLeaves.h" // [CHOSEN, not recovered] retained include from existing source
#include "../../../Core/Ids.h" // [CHOSEN, not recovered] retained include from existing source
#include "../../../Physics/MomentArithmetic.h" // [CHOSEN, not recovered] retained include from existing source

#include <cmath> // [CHOSEN, not recovered] retained include from existing source

namespace dice {
namespace hfe {
namespace world {

 
 
const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

RopeLink::RopeLink(const RopeLinkTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
    , m_refCount(1)
    , m_rope(0)
    , m_startParticle(0)
    , m_endParticle(0)
    , m_climbDirection(0)
{
}

 
 
RopeLink::~RopeLink()
{
}

 
Vec3 RopeLink::getMidpoint()
{
    const Vec3 difference(
        m_endParticle->m_position.x - m_startParticle->m_position.x,
        m_endParticle->m_position.y - m_startParticle->m_position.y,
        m_endParticle->m_position.z - m_startParticle->m_position.z);
    const Vec3& start = m_startParticle->m_position;
    const Vec3 half = vec3Scaled(difference, 0.5f);
    return vec3Sum(start, half);
}

 
 
 
static inline void scaleDirection(Vec3& direction, const float& scale) // [CHOSEN, not recovered] inferred scaling helper and reference argument
/* RECON: unverified */ { // [CHOSEN, not recovered] inferred in-place scaling helper
    direction.x *= scale; // [CHOSEN, not recovered] inferred component scaling form
    direction.y *= scale; // [CHOSEN, not recovered] inferred component scaling form
    direction.z *= scale; // [CHOSEN, not recovered] inferred component scaling form
} // [CHOSEN, not recovered] inferred in-place scaling helper

void RopeLink::setTransformation()
/* RECON: different 33:16508 */ {
    const Vec3 start = m_startParticle->m_position; // [CHOSEN, not recovered] copy syntax inferred from stores
    const Vec3 end = m_endParticle->m_position; // [CHOSEN, not recovered] copy syntax inferred from stores
    const Vec3 rawDirection(end.x - start.x, end.y - start.y, end.z - start.z); // [CHOSEN, not recovered] constructor form inferred from differences
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained original platform split
    (void)::sqrtf(rawDirection.x * rawDirection.x + rawDirection.y * rawDirection.y + rawDirection.z * rawDirection.z); // [CHOSEN, not recovered] first root result is discarded
    Vec3 direction = rawDirection; // [CHOSEN, not recovered] copy syntax inferred from reloads
    Vec3& normal = direction; // [CHOSEN, not recovered] inferred reference for in-place normalization
    const float lengthSquared = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z; // [CHOSEN, not recovered] inferred inline length calculation
    const float epsilon = FLT_EPSILON; // [CHOSEN, not recovered] tolerance retained from existing implementation
    if (!(std::fabs(lengthSquared - 1.0f) < epsilon)) // [CHOSEN, not recovered] inferred unit test and tolerance
    {
        if (std::fabs(lengthSquared) < epsilon) // [CHOSEN, not recovered] inferred zero test and tolerance
        {
            normal.z = normal.y = normal.x = 0.0f; // [CHOSEN, not recovered] inferred order of zero assignments
        }
        else
        {
            scaleDirection(normal, 1.0f / ::sqrtf(lengthSquared)); // [CHOSEN, not recovered] inferred helper for shared reciprocal
        }
    }
#else
    Vec3 direction = rawDirection; // [CHOSEN, not recovered] retained alternate path outside listing
    const float lengthSquared = direction.x * direction.x + // [CHOSEN, not recovered] retained alternate path outside listing
                                direction.y * direction.y + // [CHOSEN, not recovered] retained alternate path outside listing
                                direction.z * direction.z; // [CHOSEN, not recovered] retained alternate path outside listing
    const float epsilon = 1.1920929e-7f; // [CHOSEN, not recovered] retained alternate path outside listing
    if (std::fabs(lengthSquared - 1.0f) >= epsilon) // [CHOSEN, not recovered] retained alternate path outside listing
    {
        if (std::fabs(lengthSquared) >= epsilon) // [CHOSEN, not recovered] retained alternate path outside listing
        {
            const float inverseLength = 1.0f / std::sqrt(lengthSquared); // [CHOSEN, not recovered] retained alternate path outside listing
            direction.x *= inverseLength; // [CHOSEN, not recovered] retained alternate path outside listing
            direction.y *= inverseLength; // [CHOSEN, not recovered] retained alternate path outside listing
            direction.z *= inverseLength; // [CHOSEN, not recovered] retained alternate path outside listing
        }
        else // [CHOSEN, not recovered] retained alternate path outside listing
        {
            direction.x = direction.y = direction.z = 0.0f; // [CHOSEN, not recovered] retained alternate path outside listing
        }
    }
#endif

    Mat4 transformation; // [CHOSEN, not recovered] identity copy dropped, unproven
    float* elements = transformation.m; // [CHOSEN, not recovered] inferred pointer for diagonal stores
    float* row = elements; // [CHOSEN, not recovered] inferred pointer for row stride
    for (int i = 4; i--; row += 4) // [CHOSEN, not recovered] inferred countdown with ascending addresses
    {
        row[3] = row[2] = row[1] = row[0] = 0.0f; // [CHOSEN, not recovered] chained stores inferred from loop
    }
    elements[0] = elements[5] = elements[10] = elements[15] = 1.0f; // [CHOSEN, not recovered] chained diagonal assignments inferred
    Vec3& position = *reinterpret_cast<Vec3*>(&transformation.m[12]); // [CHOSEN, not recovered] inferred translation row access
    if (getTemplate()->getClassID() == CID_HookLinkTemplate)
    {
        static float percent = 0.6f; // [CHOSEN, not recovered] retained fraction and inferred mutability
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained original platform split
        const Vec3 point = vec3Sum(start, rawDirection.scaledBy(percent)); // [CHOSEN, not recovered] vector expressions inferred from temporaries
        position.set(&point.x); // [CHOSEN, not recovered] setter inferred from floating stores
#else
        transformation.m[12] = start.x + rawDirection.x * percent; // [CHOSEN, not recovered] retained alternate path outside listing
        transformation.m[13] = start.y + rawDirection.y * percent; // [CHOSEN, not recovered] retained alternate path outside listing
        transformation.m[14] = start.z + rawDirection.z * percent; // [CHOSEN, not recovered] retained alternate path outside listing
#endif
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained original platform split
        const Vec3 point = vec3Sum(start, vec3Scaled(rawDirection, 0.5f)); // [CHOSEN, not recovered] midpoint factor inferred from sibling
        position.set(&point.x); // [CHOSEN, not recovered] setter inferred from floating stores
#else
        transformation.m[12] = start.x + rawDirection.x * 0.5f; // [CHOSEN, not recovered] retained alternate path outside listing
        transformation.m[13] = start.y + rawDirection.y * 0.5f; // [CHOSEN, not recovered] retained alternate path outside listing
        transformation.m[14] = start.z + rawDirection.z * 0.5f; // [CHOSEN, not recovered] retained alternate path outside listing
#endif
        scaleDirection(direction, -1.0f); // [CHOSEN, not recovered] inferred helper with unconfirmed factor
    }

    transformation.m[13] += 0.05f; // [CHOSEN, not recovered] retained unconfirmed vertical offset
    Vec3 up(0.0f, 0.0f, 1.0f); // [CHOSEN, not recovered] constructor inferred from up stores
    if (std::fabs(direction.x) < 0.1f && std::fabs(direction.y) < 0.1f) // [CHOSEN, not recovered] retained unconfirmed axis tolerance
    {
        up.y = 1.0f;
        up.z = 0.0f;
    }
    Vec3& firstRow = *reinterpret_cast<Vec3*>(&transformation.m[0]); // [CHOSEN, not recovered] inferred matrix row reference
    Vec3& secondRow = *reinterpret_cast<Vec3*>(&transformation.m[4]); // [CHOSEN, not recovered] inferred matrix row reference
    Vec3& thirdRow = *reinterpret_cast<Vec3*>(&transformation.m[8]); // [CHOSEN, not recovered] inferred matrix row reference
    secondRow = up; // [CHOSEN, not recovered] vector assignment inferred from stores
    thirdRow.set(&direction.x); // [CHOSEN, not recovered] setter inferred from floating stores
    firstRow.makeOrthonormalBasis(secondRow, thirdRow);

    const Vec3 forward = thirdRow; // [CHOSEN, not recovered] inferred temporary for basis swap
    thirdRow = firstRow; // [CHOSEN, not recovered] inferred basis row assignment
    {
        const Vec3 right(-forward.x, -forward.y, -forward.z); // [CHOSEN, not recovered] temporary inferred from sign changes
        firstRow.set(&right.x); // [CHOSEN, not recovered] setter inferred from duplicated stores
    }

    float scale = 1.0f; // [CHOSEN, not recovered] inferred initialization before template check
    if (getTemplate()->getClassID() == CID_HookLinkTemplate) // [CHOSEN, not recovered] conditional assignment form inferred
        scale = 2.5f; // [CHOSEN, not recovered] retained unconfirmed hook scale
    *reinterpret_cast<Vec3*>(&transformation.m[0]) = rawDirection; // [CHOSEN, not recovered] inferred vector assignment before scaling
    transformation.rotScale(Vec3(scale, scale, scale)); // [CHOSEN, not recovered] temporary inferred from shared components

    setAbsoluteTransformation(transformation);
}

 
 
void RopeLink::setAwake()
{
    m_rope->setAwake();
}

void RopeLink::addRef() { ++m_refCount; }
int RopeLink::getRef() { return m_refCount; }
int RopeLink::release()
{
    int left = m_refCount; --left; m_refCount = left;
    if (left == 0)
        delete this;
    return left;
}

 
void* RopeLink::queryInterface(unsigned int iid) const
{
    RopeLink* self = const_cast<RopeLink*>(this);
    if (iid == IID_IBase)
        return self;
    return (iid == IID_IObject) ? self : 0;
}

 
void RopeLink::initNetworkableComp()
{
}

}  
}  
}  
/* RECON: missing 33:14868 _ZThn8_N4dice3hfe5world16HookLinkTemplate7releaseEv */
/* RECON: missing 33:16457 _ZThn48_N4dice3hfe5world16HookLinkTemplate7releaseEv */
/* RECON: missing 33:18202 _ZThn8_N4dice3hfe5world16RopeLinkTemplate6addRefEv */
/* RECON: missing 33:19185 _ZThn48_N4dice3hfe5world16HookLinkTemplate6getRefEv */
/* RECON: missing 33:19350 _ZThn8_NK4dice3hfe5world16RopeLinkTemplate14queryInterfaceEj */
/* RECON: missing 33:21645 dice::hfe::world::HookLinkTemplate::~HookLinkTemplate */
/* RECON: missing 33:21852 dice::hfe::world::RopeLinkTemplate::release */
/* RECON: missing 33:22572 dice::hfe::world::HookLinkTemplate::queryImplementation */
/* RECON: missing 33:22725 dice::hfe::world::RopeLinkTemplate::createObject */
/* RECON: missing 33:25234 _ZThn8_N4dice3hfe5world16HookLinkTemplate6addRefEv */
/* RECON: missing 33:26059 _ZThn8_N4dice3hfe5world16RopeLinkTemplate6getRefEv */
/* RECON: missing 33:26183 dice::hfe::world::RopeLinkTemplate::addRef */
/* RECON: missing 33:28212 dice::hfe::world::RopeLinkTemplate::queryInterface */
/* RECON: missing 33:28560 dice::hfe::world::HookLinkTemplate::addRef */
/* RECON: missing 33:28977 dice::hfe::world::RopeLinkTemplate::getClassID */
/* RECON: missing 33:30488 dice::hfe::world::HookLinkTemplate::release */
/* RECON: missing 33:32867 _ZThn48_NK4dice3hfe5world16HookLinkTemplate14queryInterfaceEj */
/* RECON: missing 33:33710 _ZThn8_N4dice3hfe5world16RopeLinkTemplate7releaseEv */
/* RECON: missing 33:38351 _ZThn48_N4dice3hfe5world16RopeLinkTemplate6addRefEv */
/* RECON: missing 33:40167 _ZThn48_N4dice3hfe5world16HookLinkTemplate6addRefEv */
/* RECON: missing 33:40661 _ZThn8_N4dice3hfe5world16HookLinkTemplate6getRefEv */
/* RECON: missing 33:43375 dice::hfe::world::HookLinkTemplate::createObject */
/* RECON: missing 33:43456 _ZThn48_N4dice3hfe5world16RopeLinkTemplate6getRefEv */
/* RECON: missing 33:49335 dice::hfe::world::HookLinkTemplate::queryInterface */
/* RECON: missing 33:54330 _ZThn48_N4dice3hfe5world16RopeLinkTemplate7releaseEv */
/* RECON: missing 33:59190 dice::hfe::world::RopeLinkTemplate::queryImplementation */
/* RECON: missing 33:59831 dice::hfe::world::HookLinkTemplate::~HookLinkTemplate */
/* RECON: missing 33:60166 dice::hfe::world::HookLinkTemplate::getRef */
/* RECON: missing 33:62842 dice::hfe::world::RopeLinkTemplate::~RopeLinkTemplate */
/* RECON: missing 33:63472 dice::hfe::world::HookLinkTemplate::getClassID */
/* RECON: missing 33:64449 dice::hfe::world::RopeLinkTemplate::~RopeLinkTemplate */
/* RECON: missing 33:64725 _ZThn48_NK4dice3hfe5world16RopeLinkTemplate14queryInterfaceEj */
/* RECON: missing 33:65618 _ZThn8_NK4dice3hfe5world16HookLinkTemplate14queryInterfaceEj */
/* RECON: missing 33:66911 dice::hfe::world::RopeLinkTemplate::getRef */
