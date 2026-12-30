/* RECON: partial 33:2579 */ #line 1 "Game/Objects/Projectiles/FollowComponents/DefaultFollowComp.cpp"
 
#include <iostream>
#include "DefaultFollowComp.h"

#include <cfloat>
#include <cmath>
#include <new>
#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../ProjectileFrame.h"
#include "../../Base/BundleTemplate.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../Utility/Vars.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Platform/X87Compat.h"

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

float* const g_predictionFactor =
    Vars::getFloat("follow-component-prediction-factor", 0.1f);
 
float* const g_targetYOffset = Vars::getFloat("targetYOffset", 0.0f);
float* const g_maxDistKillMissile = Vars::getFloat("maxDistKillMissile", 15.0f);

namespace {

#if DEDICATED && !defined(_MSC_VER)
struct FollowVector { float x, y, z; };
FollowVector followLoad(const Vec3& v)
/* RECON: unverified */ { { FollowVector ret_={(v.x), (v.y), (v.z)}; return ret_; } }
Vec3 followStore(const FollowVector& v)
/* RECON: unverified */ { return Vec3(((float)(v.x)), ((float)(v.y)), ((float)(v.z))); }
float followDot(const FollowVector& a, const FollowVector& b)
/* RECON: unverified */ {
    return ((((((a.x)*(b.x)))+(((a.y)*(b.y)))))+(((a.z)*(b.z))));
}
float followRoot(float squared)
/* RECON: unverified */ {
    __typeof__(sqrtf(squared)) root = sqrtf(squared);
    if (((root)!=(root)))
        root = (std::sqrt(((float)(squared))));
    return root;
}
float followLength(const Vec3& v)
/* RECON: unverified */ { const __typeof__(followLoad(v)) a = followLoad(v); return followRoot(followDot(a,a)); }
float followArrivalTime(const Vec3& direction, const Vec3& velocity)
/* RECON: unverified */ {
     
    __typeof__(followLength(velocity)) speedRoot = followLength(velocity);
    const __typeof__(followLoad(direction)) d = followLoad(direction);
    const __typeof__(followDot(d,d)) squared = followDot(d,d);
    __typeof__(sqrtf(squared)) distanceRoot = sqrtf(squared);
    if (((distanceRoot)!=(distanceRoot))) {
        speedRoot=(((float)(speedRoot)));
        distanceRoot=(std::sqrt(((float)(squared))));
    }
    return ((float)(((distanceRoot)/(speedRoot))));
}
struct FollowPrediction { Vec3 position, direction; };
FollowPrediction followPrediction(const Vec3& origin, const Vec3& target,
                                  const Vec3& velocity, float arrival, float factor)
/* RECON: unverified */ {
     
     
    
    const FollowVector prediction={
        (((((((arrival))*((velocity.x))))*((factor))))+((target.x))),
        (((((((arrival))*((velocity.y))))*((factor))))+((target.y))),
        (((((((arrival))*((velocity.z))))*((factor))))+((target.z)))};
    const FollowVector offset={((prediction.x)-((origin.x))),
        ((prediction.y)-((origin.y))),((prediction.z)-((origin.z)))};
    { FollowPrediction ret_={followStore(prediction),followStore(offset)}; return ret_; }
}
#endif

float length(const Vec3& value)
/* RECON: unverified */ {
    return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
}

float dot(const Vec3& lhs, const Vec3& rhs)
/* RECON: unverified */ {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}

Vec3 cross(const Vec3& lhs, const Vec3& rhs)
/* RECON: unverified */ {
    const Vec3 result(
        lhs.y * rhs.z - lhs.z * rhs.y,
        lhs.z * rhs.x - lhs.x * rhs.z,
        lhs.x * rhs.y - lhs.y * rhs.x
    );
    return result;
}

 
 
void normalize(Vec3& value)
/* RECON: unverified */ {
    const float lengthSquared =
        value.x * value.x + value.y * value.y + value.z * value.z;
    if (std::fabs(lengthSquared - 1.0f) >= FLT_EPSILON)
    {
        if (std::fabs(lengthSquared) < FLT_EPSILON)
        {
            value.x = 0.0f;
            value.y = 0.0f;
            value.z = 0.0f;
        }
        else
        {
            const float inverseLength = 1.0f / std::sqrt(lengthSquared);
            value.x *= inverseLength;
            value.y *= inverseLength;
            value.z *= inverseLength;
        }
    }
}

float clampUnit(float value)
/* RECON: unverified */ {
    if (value < -1.0f)
        return -1.0f;
    if (value > 1.0f)
        return 1.0f;
    return value;
}

 
 
 
void rotateObject(IObject* object, float degrees, unsigned int axisOffset)
/* RECON: unverified */ {
    const bool hasParent = object_detail::LayoutAccess::parent(object) != 0;
    Mat4 transformation = hasParent
        ? object->getRelativeTransformation()
        : object->getAbsoluteTransformation();

    if (std::fabs(degrees) > FLT_EPSILON)
    {
        const Vec3 axis(
            transformation.m[axisOffset],
            transformation.m[axisOffset + 1],
            transformation.m[axisOffset + 2]
        );
        Mat4 adjustment = Mat4::getIdentity();
        setRotateAboutLine(adjustment, degrees, axis);
        const Mat4 original = transformation;
        transformation.rotMult(original, adjustment);
    }

     
     
     
    if (object_detail::LayoutAccess::parent(object))
        object->setRelativeTransformation(transformation);
    else
        object->setAbsoluteTransformation(transformation);
}

 
 
void makeHorizontalBasis(Mat4& transformation)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    const FollowVector forward = {transformation.m[8], transformation.m[9],
                                  transformation.m[10]};
    const __typeof__((0)) zero = (0);
    const __typeof__((1)) one = (1);
    const __typeof__((FLT_EPSILON)) epsilon = (FLT_EPSILON);
    const FollowVector right = {
        ((forward.z)-(((forward.y)*(zero)))),
        ((((forward.x)*(zero)))-(((zero)*(forward.z)))),
        ((((forward.y)*(zero)))-(forward.x))
    };
    Vec3 storedRight = followStore(right);
    const __typeof__(((((((right.y)*(right.y)))+(((right.x)*(right.x)))))+(((right.z)*(right.z))))) rightSquared = ((((((right.y)*(right.y)))+(((right.x)*(right.x)))))+(((right.z)*(right.z))));
    if (!((fabsf(((rightSquared)-(one))))<(epsilon)))
    {
        if (((fabsf(rightSquared))<(epsilon)))
            storedRight=Vec3(0.0f, 0.0f, 0.0f);
        else
        {
            const __typeof__(((one)/(followRoot(rightSquared)))) inverse = ((one)/(followRoot(rightSquared)));
            const __typeof__(followLoad(storedRight)) stored = followLoad(storedRight);
            const FollowVector scaled = {((stored.x)*(inverse)),
                                         ((stored.y)*(inverse)),
                                         ((stored.z)*(inverse))};
            storedRight = followStore(scaled);
        }
    }

     
     
    const __typeof__(followLoad(storedRight)) r = followLoad(storedRight);
    const FollowVector up = {
        ((((r.z)*(forward.y)))-(((r.y)*(forward.z)))),
        ((((r.x)*(forward.z)))-(((forward.x)*(r.z)))),
        ((((forward.x)*(r.y)))-(((forward.y)*(r.x))))
    };
    Vec3 storedUp = followStore(up);
    const __typeof__(((((up.z)*(up.z)))+(((((up.x)*(up.x)))+(((up.y)*(up.y))))))) upSquared = ((((up.z)*(up.z)))+(((((up.x)*(up.x)))+(((up.y)*(up.y))))));
    const float difference = ((float)(((upSquared)-(one))));
    if (!(((std::fabs(difference)))<(epsilon)))
    {
        if (((fabsf(upSquared))<(epsilon)))
            storedUp=Vec3(0.0f, 0.0f, 0.0f);
        else
        {
            const __typeof__(((one)/(followRoot(upSquared)))) inverse = ((one)/(followRoot(upSquared)));
            const __typeof__(followLoad(storedUp)) stored = followLoad(storedUp);
            const FollowVector scaled = {((stored.x)*(inverse)),
                                         ((stored.y)*(inverse)),
                                         ((stored.z)*(inverse))};
            storedUp = followStore(scaled);
        }
    }
    transformation.m[0] = storedRight.x;
    transformation.m[1] = storedRight.y;
    transformation.m[2] = storedRight.z;
    transformation.m[4] = storedUp.x;
    transformation.m[5] = storedUp.y;
    transformation.m[6] = storedUp.z;
#else
    Vec3 forward(
        transformation.m[8], transformation.m[9], transformation.m[10]
    );
    const Vec3 up( 0.0f, 1.0f, 0.0f );
    Vec3 right = cross(up, forward);
    normalize(right);
    Vec3 correctedUp = cross(forward, right);
    normalize(correctedUp);

    transformation.m[0] = right.x;
    transformation.m[1] = right.y;
    transformation.m[2] = right.z;
    transformation.m[4] = correctedUp.x;
    transformation.m[5] = correctedUp.y;
    transformation.m[6] = correctedUp.z;
#endif
}

void makeDownwardBasis(Mat4& transformation)
/* RECON: unverified */ {
    const Vec3 forward( 0.0f, -1.0f, 0.0f );
    Vec3 right( 1.0f, 0.0f, 0.0f );
#if DEDICATED && !defined(_MSC_VER)
     
    const Vec3 up(-0.0f, 0.0f, 1.0f);
#else
    Vec3 up = cross(forward, right);
    normalize(up);
    right = cross(up, forward);
    normalize(right);
#endif

    transformation.m[0] = right.x;
    transformation.m[1] = right.y;
    transformation.m[2] = right.z;
    transformation.m[4] = up.x;
    transformation.m[5] = up.y;
    transformation.m[6] = up.z;
    transformation.m[8] = forward.x;
    transformation.m[9] = forward.y;
    transformation.m[10] = forward.z;
}

}  

DefaultFollowComp::DefaultFollowComp(DefaultFollowCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_yawTurn(0.0f)
    , m_pitchTurn(0.0f)
    , m_targetObject()
    , m_delayTick(0)
    , m_initialSpeedMagnitude(0.0f)
    , m_firstFollow(true)
    , m_previousSpeed()
    , m_terminal(false)
    , m_killDistanceReached(false)
/* RECON: different 33:19054 33:61731 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
}

 
DefaultFollowComp::~DefaultFollowComp() /* RECON: different 33:43577 33:58464 33:67322 */ {}

void DefaultFollowComp::activate()
{
    m_targetObject = WeakPtr<IObject>();
    m_terminal = false;
    float* const previousSpeed = &m_previousSpeed.x;
    previousSpeed[0] = 0.0f;
    previousSpeed[1] = 0.0f;
    previousSpeed[2] = 0.0f;
    m_firstFollow = true;
    m_initialSpeedMagnitude = 0.0f;
}
void DefaultFollowComp::updateComponent(float, unsigned int)
{
    if (m_targetObject.get() && m_delayTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
        (void)followTarget(m_targetObject.get());
}

void DefaultFollowComp::setTargetObject(IObject* target)
{
    if (target)
        m_targetObject = target->getWeakPtr();
    else
        m_targetObject = WeakPtr<IObject>();
}

void DefaultFollowComp::setDelayTick(unsigned int tick)
{
    m_delayTick = tick;
}

void DefaultFollowComp::addRef() { ++m_refCount; }

 
 
int DefaultFollowComp::getRef() { return m_refCount; }

int DefaultFollowComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
 
void* DefaultFollowComp::queryInterface(unsigned int iid) const
/* RECON: different 33:44264 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<DefaultFollowComp*>(this));
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileComp*>(const_cast<DefaultFollowComp*>(this));
    return iid == IID_IProjectileFollowComp
        ? static_cast<IProjectileFollowComp*>(const_cast<DefaultFollowComp*>(this)) : 0;
}

unsigned int DefaultFollowComp::getInterfaceID() const
{
    return IID_IProjectileFollowComp;
}

bool DefaultFollowComp::hasUpdate() const
{
    return false;
}

bool DefaultFollowComp::followTarget(IObject* target)
/* RECON: different 33:47198 */ {
    if (!target)
        return false;
    if (m_terminal)
        return true;

     
     
    const bool wasKillDistanceReached = m_killDistanceReached;

     
     
    IObject* const targetParent = object_detail::LayoutAccess::parent(target);
    if (targetParent)
    {
        const IObjectTemplate* const parentTemplate =
            object_detail::LayoutAccess::objectTemplate(targetParent);
         
         
        BundleTemplate* const bundleTemplate = static_cast<BundleTemplate*>(
            const_cast<IObjectTemplate*>(parentTemplate)->queryImplementation(CID_BundleTemplate));
        if (bundleTemplate && bundleTemplate->getKillHeatSeekingMissile())
        {
             
             
            const Vec3 projectilePosition = m_initObject->getAbsolutePosition();
            const Vec3& targetPosition = targetParent->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
            const FollowVector separation={
                (((targetPosition.x))-((projectilePosition.x))),
                (((targetPosition.y))-((projectilePosition.y))),
                (((targetPosition.z))-((projectilePosition.z)))};
            if ((((*g_maxDistKillMissile))>(followRoot(followDot(separation,separation)))))
#else
            const Vec3 separation(
                targetPosition.x - projectilePosition.x,
                targetPosition.y - projectilePosition.y,
                targetPosition.z - projectilePosition.z
            );
            if (length(separation) < *g_maxDistKillMissile)
#endif
                m_killDistanceReached = true;
        }
    }

    if (wasKillDistanceReached)
    {
        IPhysicsNode* const node = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(m_initObject));
        if (node)
        {
#if DEDICATED && !defined(_MSC_VER)
             
            const float speed = ((float)(followLength(node->getPositionalSpeed())));
#else
            const float speed = length(node->getPositionalSpeed());
#endif
            const Mat4& transformation = m_initObject->getAbsoluteTransformation();
            const Vec3 redirected(
                transformation.m[8] * speed,
                transformation.m[9] * speed,
                transformation.m[10] * speed
            );
            node->setPositionalSpeed(redirected);
        }
        return true;
    }

    const Vec3& projectilePositionRef = m_initObject->getAbsolutePosition();
    const Vec3 projectilePosition = projectilePositionRef;
    const Vec3& firstTargetPosition = target->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
     
    const FollowVector initialOffset = {
        (((firstTargetPosition.x))-((projectilePosition.x))),
        (((firstTargetPosition.y))-((projectilePosition.y))),
        (((firstTargetPosition.z))-((projectilePosition.z)))};
    Vec3 direction = followStore(initialOffset);
#else
    Vec3 direction(
        firstTargetPosition.x - projectilePosition.x,
        firstTargetPosition.y - projectilePosition.y,
        firstTargetPosition.z - projectilePosition.z
    );
#endif

    IObject* const targetRoot = getRootParent(target);
    IPhysicsNode* const targetNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(targetRoot));
    if (targetNode)
    {
        const Vec3& targetVelocity = targetNode->getAbsolutePositionalSpeed();
        const Vec3* const projectileVelocity =
            static_cast<GenericProjectile*>(m_initObject)->getVelocity();
#if DEDICATED && !defined(_MSC_VER)
        const float arrivalTime=followArrivalTime(direction,*projectileVelocity);
#else
         
         
        using namespace projectile_frame;
        const __typeof__(load(direction)) d = load(direction);
        const __typeof__(load(*projectileVelocity)) v = load(*projectileVelocity);
        const __typeof__(((sqrtf(((((((d.x)*(d.x)))+(((d.z)*(d.z)))))+(((d.y)*(d.y))))))/(sqrtf(((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z)))))))) arrivalTime = ((sqrtf(((((((d.x)*(d.x)))+(((d.z)*(d.z)))))+(((d.y)*(d.y))))))/(sqrtf(((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z)))))));
        const __typeof__(((arrivalTime)*(float(targetVelocity.x)))) predictedX = ((arrivalTime)*(float(targetVelocity.x)));
        const float predictedY = ((float)(((arrivalTime)*(float(targetVelocity.y)))));
        const float predictedZ = ((float)(((arrivalTime)*(float(targetVelocity.z)))));
        const Vec3 prediction(((float)(((predictedX)*(float(*g_predictionFactor))))),
            ((float)(((float(predictedY))*(float(*g_predictionFactor))))),
            ((float)(((float(predictedZ))*(float(*g_predictionFactor))))));
#endif

         
         
        const Vec3& targetPosition = target->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        direction=followPrediction(projectilePosition,targetPosition,targetVelocity,
                                   arrivalTime,*g_predictionFactor).direction;
#else
        const Vec3 predictedPosition(
            targetPosition.x + prediction.x,
            targetPosition.y + prediction.y,
            targetPosition.z + prediction.z
        );
        direction.x = predictedPosition.x - projectilePosition.x;
        direction.y = predictedPosition.y - projectilePosition.y;
        direction.z = predictedPosition.z - projectilePosition.z;
#endif
    }

#if DEDICATED && !defined(_MSC_VER)
     
    const float distance=((float)(followLength(direction)));
#else
    const __typeof__(projectile_frame::load(direction)) d = projectile_frame::load(direction);
    const float distance = projectile_frame::store(projectile_frame::squareRoot(
        projectile_frame::add(projectile_frame::add(projectile_frame::mul(d.x,d.x),
            projectile_frame::mul(d.z,d.z)),projectile_frame::mul(d.y,d.y))));
#endif
    const Mat4& transformation = m_initObject->getAbsoluteTransformation();

     
     
#if DEDICATED && !defined(_MSC_VER)
     
    const FollowVector dirVec = followLoad(direction);
    const FollowVector row0 = {(transformation.m[0]),(transformation.m[1]),(transformation.m[2])};
    const FollowVector row1 = {(transformation.m[4]),(transformation.m[5]),(transformation.m[6])};
    const FollowVector row2 = {(transformation.m[8]),(transformation.m[9]),(transformation.m[10])};
    FollowVector local={followDot(row0,dirVec),followDot(row1,dirVec),followDot(row2,dirVec)};
    Vec3 localDirection=followStore(local);
    if (distance != 0.0f) {
        const __typeof__((((1))/((distance)))) inverse = (((1))/((distance)));
        const FollowVector scaledLocal = {((local.x)*(inverse)),((local.y)*(inverse)),
                                          ((local.z)*(inverse))};
        localDirection=followStore(scaledLocal);
    }
     
     
     
     
    const float yawAngle=((float)((((asinf(clampUnit(localDirection.x))))*((57.2957763671875f)))));  
    const float pitchAngle=std::fabs(((float)((((asinf(clampUnit(localDirection.y))))*((57.2957763671875f))))));  
     
    if (!(localDirection.z > 0.0f))
#else
    Vec3 localDirection(
        transformation.m[0] * direction.x
            + transformation.m[1] * direction.y
            + transformation.m[2] * direction.z,
        transformation.m[4] * direction.x
            + transformation.m[5] * direction.y
            + transformation.m[6] * direction.z,
        transformation.m[8] * direction.x
            + transformation.m[9] * direction.y
            + transformation.m[10] * direction.z
    );
    if (distance != 0.0f)
    {
        const float inverseDistance = 1.0f / distance;
        localDirection.x *= inverseDistance;
        localDirection.y *= inverseDistance;
        localDirection.z *= inverseDistance;
    }

    const float yawAngle =
        std::asin(clampUnit(localDirection.x)) * 57.2957763671875f;
    const float pitchAngle =
        std::fabs(std::asin(clampUnit(localDirection.y)) * 57.2957763671875f);

     
    if (!((localDirection.z)>(0.0f)))
#endif
    {
        m_yawTurn = 0.0f;
        m_pitchTurn = 0.0f;
    }
    else
    {
        float yaw = m_template->getMaxYaw();
        const float absoluteYaw = std::fabs(yawAngle);
        if (yaw > absoluteYaw)
            yaw = absoluteYaw;
        m_yawTurn = localDirection.x < 0.0f ? -yaw : yaw;

        float pitch = m_template->getMaxPitch();
        if (pitch > pitchAngle)
            pitch = pitchAngle;
        m_pitchTurn = localDirection.y > 0.0f ? -pitch : pitch;
    }

    if (m_pitchTurn == 0.0f && m_yawTurn == 0.0f)
        return false;

     
    rotateObject(m_initObject, m_pitchTurn, 0);
    rotateObject(m_initObject, m_yawTurn, 4);

    Mat4 alignedTransformation = m_initObject->getAbsoluteTransformation();
    IPhysicsNode* const projectileNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(m_initObject));

    if (projectileNode)
    {
         
         
        const Vec3& currentSpeed = projectileNode->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
        const __typeof__(followLength(projectileNode->getPositionalSpeed())) currentMagnitude = followLength(projectileNode->getPositionalSpeed());
#else
        const float currentMagnitude = length(projectileNode->getPositionalSpeed());
#endif
        if (m_firstFollow)
        {
#if DEDICATED && !defined(_MSC_VER)
            m_initialSpeedMagnitude = ((float)(currentMagnitude));
#else
            m_initialSpeedMagnitude = currentMagnitude;
#endif
            m_firstFollow = false;
            m_previousSpeed = currentSpeed;
        }
#if DEDICATED && !defined(_MSC_VER)
         
        else if (((followDot(followLoad(currentSpeed),followLoad(m_previousSpeed)))<((0))))
#else
        else if (dot(currentSpeed, m_previousSpeed) < 0.0f)
#endif
        {
            m_terminal = true;
            const Vec3 fallingSpeed( 0.0f, -1.0f, 0.0f );
            projectileNode->setPositionalSpeed(fallingSpeed);
            m_initObject->updateFlags(0, 0x1000u);

            makeDownwardBasis(alignedTransformation);
            m_initObject->setAbsoluteTransformation(alignedTransformation);
            m_initObject->handleMessage(static_cast<TemplateMessage>(5), 0, false);
            return true;
        }
        else
        {
             
            m_previousSpeed = currentSpeed;
        }
    }

    makeHorizontalBasis(alignedTransformation);
    m_initObject->setAbsoluteTransformation(alignedTransformation);

    if (projectileNode)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        const float speed=((float)(followLength(projectileNode->getPositionalSpeed())));
#else
        const float speed = length(projectileNode->getPositionalSpeed());
#endif
        const Mat4& finalTransformation = m_initObject->getAbsoluteTransformation();
        const Vec3 redirected(
            finalTransformation.m[8] * speed,
            finalTransformation.m[9] * speed,
            finalTransformation.m[10] * speed
        );
        projectileNode->setPositionalSpeed(redirected);
    }
    return true;
}

static int stub_28(int*) /* RECON: stub 33:47198 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_28(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_28(a); } return x+y+z; }  
DefaultFollowCompTemplate::DefaultFollowCompTemplate()
    : m_refCount(1)
    , m_maxYaw(1.0f)
    , m_maxPitch(1.0f)
    , m_changeYaw(0.1f)
    , m_changePitch(0.1f)
    , m_minDist(50.0f)
{
}

IObjectComponent* DefaultFollowCompTemplate::createComponent()
{
    return new DefaultFollowComp(this);
}
bool DefaultFollowCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    script << "ObjectTemplate.follow.maxYaw " << m_maxYaw << std::endl;
    script << "ObjectTemplate.follow.maxPitch " << m_maxPitch << std::endl;
    script << "ObjectTemplate.follow.changePitch " << m_changePitch << std::endl;
    script << "ObjectTemplate.follow.changeYaw " << m_changeYaw << std::endl;
    script << "ObjectTemplate.follow.minDist " << m_minDist << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void DefaultFollowCompTemplate::addRef() { ++m_refCount; }

int DefaultFollowCompTemplate::getRef() { return m_refCount; }

int DefaultFollowCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* DefaultFollowCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:53809 */ {
    if (iid == IID_IBase
        || iid == IID_IObjectTemplateComponent
        || iid == IID_IProjectileCompTemplate)
    {
        return static_cast<IObjectTemplateComponent*>(const_cast<DefaultFollowCompTemplate*>(this));
    }
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<DefaultFollowCompTemplate*>(this)) : 0;
}

unsigned int DefaultFollowCompTemplate::getInterfaceID()
{
    return IID_IProjectileFollowCompTemplate;
}

void DefaultFollowCompTemplate::objectCreated(IObject*) {}
void DefaultFollowCompTemplate::objectDestroyed(IObject*) {}
void DefaultFollowCompTemplate::setTemplate(IObjectTemplate*) {}

unsigned int DefaultFollowCompTemplate::getClassID() const
{
    return CID_DefaultFollowCompTemplate;
}

void* DefaultFollowCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

}  
}  
}  
/* RECON: missing 33:16390 dice::hfe::world::IProjectileFollowComp::~IProjectileFollowComp */
/* RECON: missing 33:54846 dice::hfe::world::IProjectileFollowComp::~IProjectileFollowComp */
