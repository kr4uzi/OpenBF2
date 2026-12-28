/* RECON: partial 33:1685 */ #line 1 "Game/Objects/Game/TurnableRemoteControlledObject.cpp"
 
#include <iostream>
#include <string>
#include "TurnableRemoteControlledObject.h"
#include "../../../Platform/X87Compat.h"
#include "TraversalArithmetic.h"
#include "MissionArithmetic.h"
#include "../ObjectLayoutAccess.h"
#include "../WindArithmetic.h"

#include "../../../Core/Ids.h"
#include "../RemoteControlledObjectTemplate.h"
#include "../RotationalBundleTemplate.h"
#include "RotationalBundle.h"

#include <cfloat>
#include <cmath>

namespace dice {
namespace hfe {

const std::string defaultSquadNames[] = {
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

namespace world {

namespace {

float& component(Vec3& value, int axis)
/* RECON: unverified */ {
    return (&value.x)[axis];
}

const float& component(const Vec3& value, int axis)
/* RECON: unverified */ {
    return (&value.x)[axis];
}

float projectedAngle(const Vec3& a, const Vec3& b, int firstAxis, int secondAxis)
/* RECON: unverified */ {
    const float a0 = component(a, firstAxis);
    const float a1 = component(a, secondAxis);
    const float b0 = component(b, firstAxis);
    const float b1 = component(b, secondAxis);
    const float denominator = std::sqrt(a0 * a0 + a1 * a1) *
                              std::sqrt(b0 * b0 + b1 * b1);
    float angle = 0.0f;
    if (denominator != 0.0f)
    {
        float cosine = (a0 * b0 + a1 * b1) / denominator;
        if (cosine <= 1.0f)
        {
            if (cosine < -1.0f)
                cosine = -1.0f;
            angle = std::acos(cosine);
        }
    }
    return angle;
}

}  

 
 
TurnableRemoteControlledObject::TurnableRemoteControlledObject(const TurnableRemoteControlledObjectTemplate* objectTemplate)
    : RemoteControlledObject(objectTemplate)
    , m_refCount(1)                                                                   
    , m_template(objectTemplate)                                                      
    , m_targetDirection()
    , m_initialHostForward()
     
     
    , m_previousAngle(-1.0f)                                                          
    , m_lastRotation()
    , m_status(0)                                                                     
/* RECON: different 33:28731 33:52505 */ {
}

 
TurnableRemoteControlledObject::~TurnableRemoteControlledObject() {}                  

 
void TurnableRemoteControlledObject::addRef()  { ++m_refCount; }
int  TurnableRemoteControlledObject::getRef()  { return m_refCount; }
int  TurnableRemoteControlledObject::release()
{
    int left = m_refCount;
    --left;
    m_refCount = left;
    if (left == 0)
        delete this;                                                                  
    return left;
}

void* TurnableRemoteControlledObject::queryInterface(unsigned int iid) const
/* RECON: different 33:53654 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<TurnableRemoteControlledObject*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<TurnableRemoteControlledObject*>(this));    
    return 0;
}

 
 
void TurnableRemoteControlledObject::initMission(Vec3& target)
/* RECON: different 33:46238 */ {
    if (!m_owner)
        return;

#if DEDICATED && !defined(_MSC_VER)
    IObject* parent=object_detail::LayoutAccess::parent(m_owner);
#else
    IObject* parent = m_owner->getParent();
#endif
    if (parent)
    {
        Mat4 inverse;
        inverse.setInverse(parent->getAbsoluteTransformation());
        Vec3 local;
#if DEDICATED && !defined(_MSC_VER)
        local=wind_arithmetic::rotated(inverse.m,target);
#else
        local.x = inverse.m[0] * target.x + inverse.m[4] * target.y + inverse.m[8]  * target.z;
        local.y = inverse.m[1] * target.x + inverse.m[5] * target.y + inverse.m[9]  * target.z;
        local.z = inverse.m[2] * target.x + inverse.m[6] * target.y + inverse.m[10] * target.z;
#endif
        target = local;
    }
    m_targetDirection = target;

    const Mat4& hostTransform = m_owner->getRelativeTransformation();
    m_initialHostForward.x = hostTransform.m[8];
    m_initialHostForward.y = hostTransform.m[9];
    m_initialHostForward.z = hostTransform.m[10];

    if (m_template->rcType == 4)
    {
        m_projectionAxis = 1;
        m_rotationAxis = 0;
        m_fixedAxis = 2;
    }
    else if (m_template->rcType == 5)
    {
        m_projectionAxis = 0;
        m_rotationAxis = 1;
        m_fixedAxis = 2;
    }

#if DEDICATED && !defined(_MSC_VER)
    const bool positive=mission_arithmetic::positiveSide(component(m_targetDirection,m_fixedAxis),
        component(m_targetDirection,m_rotationAxis),component(m_initialHostForward,m_rotationAxis),
        component(m_initialHostForward,m_fixedAxis));
    m_turnDirection=positive ? 1 : -1;
    if (m_template->rcType==5) m_turnDirection=-m_turnDirection;
    m_targetAngle=((float)(fabsf(mission_arithmetic::angle(component(m_initialHostForward,m_rotationAxis),
        component(m_initialHostForward,m_fixedAxis),component(m_targetDirection,m_rotationAxis),
        component(m_targetDirection,m_fixedAxis)))));
#else
    const float side =
        -component(m_targetDirection, m_fixedAxis) * component(m_initialHostForward, m_rotationAxis) +
         component(m_targetDirection, m_rotationAxis) * component(m_initialHostForward, m_fixedAxis);
    m_turnDirection = side > 0.0f ? 1 : -1;
    if (m_template->rcType == 5)
        m_turnDirection = side > 0.0f ? -1 : 1;

    m_targetAngle = std::fabs(projectedAngle(m_targetDirection, m_initialHostForward,
                                             m_rotationAxis, m_fixedAxis));
#endif
    if (m_template->rcType == 5)
        m_targetAngle = -m_targetAngle;

    m_status = 1;
    m_previousAngle = -1.0f;
    m_lastRotation = Vec3::getZero();
}

 
 
int TurnableRemoteControlledObject::updateMission(float deltaTime)
/* RECON: different 33:18069 */ {
    if (!m_owner)
        return 3;
    if (m_status != 1)
        return m_status;

    const float turnRadians = deltaTime * m_template->turnVelocity;
    const Mat4& hostTransform = m_owner->getRelativeTransformation();
    Vec3 currentForward;
    currentForward.x = hostTransform.m[8];
    currentForward.y = hostTransform.m[9];
    currentForward.z = hostTransform.m[10];

#if DEDICATED && !defined(_MSC_VER)
    const float storedAngle=((float)(mission_arithmetic::angle(component(m_initialHostForward,m_rotationAxis),
        component(m_initialHostForward,m_fixedAxis),component(currentForward,m_rotationAxis),
        component(currentForward,m_fixedAxis),true)));
    const float angle=mission_arithmetic::wrapped(storedAngle,3.1415927f,-3.1415927f);
    if (!(((m_previousAngle))>=(angle)))
#else
    float angle = projectedAngle(m_initialHostForward, currentForward,
                                 m_rotationAxis, m_fixedAxis);
    const float pi = 3.1415927f;
    if (angle > pi)
        angle -= pi;
    if (angle < -pi)
        angle += pi;
    angle = std::fabs(angle);

    if (m_previousAngle < angle)
#endif
    {
#if DEDICATED && !defined(_MSC_VER)
        if (((fabsf((m_targetAngle)))>(angle)))
#else
        if (std::fabs(m_targetAngle) > angle)
#endif
        {
#if DEDICATED && !defined(_MSC_VER)
            m_previousAngle=((float)(angle));
#else
            m_previousAngle = angle;
#endif

            Vec3 step = Vec3::getZero();
#if DEDICATED && !defined(_MSC_VER)
            component(step,m_rotationAxis)=mission_arithmetic::step(m_turnDirection,turnRadians);
#else
            component(step, m_rotationAxis) =
                static_cast<float>(m_turnDirection) * turnRadians * 57.295776f;
#endif

            Mat4 rotation = Mat4::getIdentity();
            setRotationZXY(rotation, -step.z, -step.y, -step.x);
            Mat4 result;
#if DEDICATED && !defined(_MSC_VER)
            result.mult(rotation,m_owner->getRelativeTransformation());
#else
            result.mult(rotation, hostTransform);
#endif
            setHostObjectRelativeTransformation(result);
            return m_status;
        }

        m_status = 2;
        return m_status;
    }

    m_status = 3;
    return m_status;
}

 
 
void TurnableRemoteControlledObject::setHostObjectRelativeTransformation(Mat4& transform)
/* RECON: different 33:56256 */ {
    if (!m_owner)
        return;

#if DEDICATED && !defined(_MSC_VER)
     
    const IObjectTemplate* objectTemplate=object_detail::LayoutAccess::objectTemplate(m_owner);
    RotationalBundleTemplate* rotationalTemplate=static_cast<RotationalBundleTemplate*>(
        const_cast<IObjectTemplate*>(objectTemplate)->queryImplementation(CID_RotationalBundleTemplate));
#else
    const IObjectTemplate* objectTemplate = m_owner->getTemplate();
    RotationalBundleTemplate* rotationalTemplate = objectTemplate
        ? static_cast<RotationalBundleTemplate*>(
              const_cast<IObjectTemplate*>(objectTemplate)->queryImplementation(
                  CID_RotationalBundleTemplate))
        : 0;
#endif

    if (!rotationalTemplate)
    {
        m_owner->setRelativeTransformation(transform);
        return;
    }

#if DEDICATED && !defined(_MSC_VER)
     
    RotationalBundle* const host=static_cast<RotationalBundle*>(m_owner);
#endif
    float z;
    float x;
    float y;
    getRotationZXY(transform, z, x, y);
    Vec3 rotation;
    rotation.x = -y;
    rotation.y = -x;
    rotation.z = -z;

#if DEDICATED && !defined(_MSC_VER)
     
    rotationalTemplate=static_cast<RotationalBundleTemplate*>(const_cast<IObjectTemplate*>(
        object_detail::LayoutAccess::objectTemplate(host)));
    bool withinLimits=true;
#endif
    for (int axis = 0; axis < 3; ++axis)
    {
        const float minimum = component(rotationalTemplate->m_minRotation, axis);
        const float maximum = component(rotationalTemplate->m_maxRotation, axis);
        const float value = component(rotation, axis);
        if ((std::fabs(minimum) > FLT_EPSILON && value < minimum) ||
            (std::fabs(maximum) > FLT_EPSILON && value > maximum))
#if DEDICATED && !defined(_MSC_VER)
            withinLimits=false;
#else
            return;
#endif
    }
#if DEDICATED && !defined(_MSC_VER)
    if (!withinLimits) return;
#endif

#if !DEDICATED || defined(_MSC_VER)
    RotationalBundle* host = static_cast<RotationalBundle*>(m_owner);
#endif
    host->setCurrentRotation(rotation);

#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!(((FLT_EPSILON))>=(fabsf((m_lastRotation.x)))) ||
        !(((FLT_EPSILON))>=(fabsf((m_lastRotation.y)))) ||
        !(((FLT_EPSILON))>=(fabsf((m_lastRotation.z)))))
#else
    if (std::fabs(m_lastRotation.x) > FLT_EPSILON ||
        std::fabs(m_lastRotation.y) > FLT_EPSILON ||
        std::fabs(m_lastRotation.z) > FLT_EPSILON)
#endif
    {
        Vec3 speed;
#if DEDICATED && !defined(_MSC_VER)
        speed=traversal_arithmetic::rotationalSpeed(rotation,m_lastRotation);
#else
        speed.x = (rotation.x - m_lastRotation.x) * 0.033333335f;
        speed.y = (rotation.y - m_lastRotation.y) * 0.033333335f;
        speed.z = (rotation.z - m_lastRotation.z) * 0.033333335f;
#endif
        host->setCurrentRotationalSpeed(speed);
        m_lastRotation = rotation;
    }

    host->applyRotation(rotation);
}

int TurnableRemoteControlledObject::getStatus() const { return m_status; }

}  
}  
}  
/* RECON: missing 33:14669 _ZThn8_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate6getRefEv */
/* RECON: missing 33:19379 _ZThn48_NK4dice3hfe5world38TurnableRemoteControlledObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:22978 _ZThn356_NK4dice3hfe5world38TurnableRemoteControlledObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:24064 _ZThn8_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate6addRefEv */
/* RECON: missing 33:24168 dice::hfe::world::TurnableRemoteControlledObjectTemplate::addRef */
/* RECON: missing 33:28860 _ZThn356_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate6getRefEv */
/* RECON: missing 33:31120 dice::hfe::world::TurnableRemoteControlledObjectTemplate::release */
/* RECON: missing 33:35179 _ZThn48_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate6addRefEv */
/* RECON: missing 33:35656 _ZThn48_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate6getRefEv */
/* RECON: missing 33:44235 _ZThn356_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate7releaseEv */
/* RECON: missing 33:47562 _ZThn48_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate7releaseEv */
/* RECON: missing 33:48544 dice::hfe::world::TurnableRemoteControlledObjectTemplate::getRef */
/* RECON: missing 33:52717 _ZThn8_NK4dice3hfe5world38TurnableRemoteControlledObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:59263 dice::hfe::world::TurnableRemoteControlledObjectTemplate::queryInterface */
/* RECON: missing 33:61130 _ZThn8_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate7releaseEv */
/* RECON: missing 33:62210 _ZThn356_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate6addRefEv */
/* RECON: missing 33:64616 _ZThn8_N4dice3hfe5world38TurnableRemoteControlledObjectTemplate10makeScriptEPNS0_2io7IStreamE */
