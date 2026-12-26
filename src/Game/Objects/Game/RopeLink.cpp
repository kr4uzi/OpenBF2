/* RECON: partial 33:1471 */ #line 1 "Game/Objects/Game/RopeLink.cpp"
 
 
 
#include <iostream>
#include "RopeLink.h"

#include "GrapplingHookRope.h"
#include "ZiplineCollisionArithmetic.h"
#include "ObjectMotionArithmetic.h"
#include "../TemplateLeaves.h"
#include "../../../Core/Ids.h"
#include "../../../Physics/MomentArithmetic.h"

#include <cmath>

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
/* RECON: different 33:66518 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    return moment_arithmetic::ropeMidpoint(m_startParticle->m_position,m_endParticle->m_position);
#else
    Vec3 midpoint;
    midpoint.x = (m_endParticle->m_position.x - m_startParticle->m_position.x) * 0.5f
               + m_startParticle->m_position.x;
    midpoint.y = (m_endParticle->m_position.y - m_startParticle->m_position.y) * 0.5f
               + m_startParticle->m_position.y;
    midpoint.z = (m_endParticle->m_position.z - m_startParticle->m_position.z) * 0.5f
               + m_startParticle->m_position.z;
    return midpoint;
#endif
}

 
 
 
void RopeLink::setTransformation()
/* RECON: different 33:16508 */ {
    const Vec3 start = m_startParticle->m_position;
    const Vec3 end = m_endParticle->m_position;
    const Vec3 rawDirection(
        end.x - start.x,
        end.y - start.y,
        end.z - start.z
    );
    Vec3 direction = rawDirection;
#if DEDICATED && !defined(_MSC_VER)
     
    (void)traversal_arithmetic::root(object_motion_arithmetic::squaredDifference(end,start));  
    direction=zipline_collision_arithmetic::normal(direction);  
#else
    const float lengthSquared = direction.x * direction.x +
                                direction.y * direction.y +
                                direction.z * direction.z;
    const float epsilon = 1.1920929e-7f;
    if (std::fabs(lengthSquared - 1.0f) >= epsilon)
    {
        if (std::fabs(lengthSquared) >= epsilon)
        {
            const float inverseLength = 1.0f / std::sqrt(lengthSquared);
            direction.x *= inverseLength;
            direction.y *= inverseLength;
            direction.z *= inverseLength;
        }
        else
        {
            direction.x = direction.y = direction.z = 0.0f;
        }
    }
#endif

    Mat4 transformation = Mat4::getIdentity();
    if (getTemplate()->getClassID() == CID_HookLinkTemplate)
    {
        static const float percent = 0.6f;  
#if DEDICATED && !defined(_MSC_VER)
        
        transformation.m[12]=((float)((((((rawDirection.x))*((percent))))+((start.x)))));
        transformation.m[13]=((float)((((((rawDirection.y))*((percent))))+((start.y)))));
        transformation.m[14]=((float)((((((percent))*((rawDirection.z))))+((start.z)))));
#else
        transformation.m[12] = start.x + rawDirection.x * percent;
        transformation.m[13] = start.y + rawDirection.y * percent;
        transformation.m[14] = start.z + rawDirection.z * percent;
#endif
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER)
        
        transformation.m[12]=((float)((((((rawDirection.x))*((0.5f))))+((start.x)))));
        transformation.m[13]=((float)((((((rawDirection.y))*((0.5f))))+((start.y)))));
        transformation.m[14]=((float)((((((0.5f))*((rawDirection.z))))+((start.z)))));
#else
        transformation.m[12] = start.x + rawDirection.x * 0.5f;
        transformation.m[13] = start.y + rawDirection.y * 0.5f;
        transformation.m[14] = start.z + rawDirection.z * 0.5f;
#endif
        direction.x *= -1.0f;
        direction.y *= -1.0f;
        direction.z *= -1.0f;
    }

    transformation.m[13] += 0.05f;
    Vec3 up( 0.0f, 0.0f, 1.0f );
    if (std::fabs(direction.x) < 0.1f && std::fabs(direction.y) < 0.1f)
    {
        up.y = 1.0f;
        up.z = 0.0f;
    }
    transformation.m[8] = direction.x;
    transformation.m[9] = direction.y;
    transformation.m[10] = direction.z;
    transformation.m[4] = up.x;
    transformation.m[5] = up.y;
    transformation.m[6] = up.z;
    reinterpret_cast<Vec3*>(&transformation.m[0])->makeOrthonormalBasis(
        *reinterpret_cast<Vec3*>(&transformation.m[4]),
        *reinterpret_cast<Vec3*>(&transformation.m[8]));

    const Vec3 firstRow(
        transformation.m[0], transformation.m[1], transformation.m[2]
    );
    const Vec3 thirdRow(
        transformation.m[8], transformation.m[9], transformation.m[10]
    );
    transformation.m[0] = -thirdRow.x;
    transformation.m[1] = -thirdRow.y;
    transformation.m[2] = -thirdRow.z;
    transformation.m[8] = firstRow.x;
    transformation.m[9] = firstRow.y;
    transformation.m[10] = firstRow.z;

    const float scale = getTemplate()->getClassID() == CID_HookLinkTemplate ? 2.5f : 1.0f;
    transformation.m[0] *= scale;
    transformation.m[1] *= scale;
    transformation.m[2] *= scale;
    transformation.m[4] *= scale;
    transformation.m[5] *= scale;
    transformation.m[6] *= scale;
    transformation.m[8] *= scale;
    transformation.m[9] *= scale;
    transformation.m[10] *= scale;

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
