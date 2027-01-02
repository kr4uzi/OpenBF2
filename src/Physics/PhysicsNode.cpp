/* RECON: partial 33:3374 */ #line 1 "Physics/PhysicsNode.cpp"
 
#include <iostream>
#include "PhysicsNode.h"
#include "../Platform/X87Compat.h"
#include "DragArithmetic.h"
#include "MomentArithmetic.h"

#include <math.h>

#include "../Core/Ids.h"
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/ObjectLayoutAccess.h"
#include "../Game/Objects/IObjectTemplate.h"           
#include "../Math/LocalBoundingBox.h"                   
#include "BasicPhysicsSystem.h"                         
#include "ICollisionMesh.h"                             
#include "../Core/Debug.h"                              
#include "../Game/Objects/Base/SimpleObjectTemplate.h"  
#include "../Game/Objects/Fx/ParticleTemplate.h"        
#include "../Math/Mat4.h"                               
#include "ResponsePhysics.h"                            

namespace dice {
namespace hfe {
namespace world {

extern IBase* basicPhysicsSystem;                              

typedef object_detail::LayoutAccess L;

static const float EPS = 0.000001f;

static inline void snapSmall(Vec3& v)
/* RECON: unverified */ {
    if (fabsf(v.x) < EPS) v.x = 0.0f;
    if (fabsf(v.y) < EPS) v.y = 0.0f;
    if (fabsf(v.z) < EPS) v.z = 0.0f;
}

static inline void addVec3(Vec3& dst, const Vec3& src)
/* RECON: unverified */ {
    dst.x = src.x + dst.x;
    dst.y = src.y + dst.y;
    dst.z = src.z + dst.z;
}

static inline Vec3 copyOf(const Vec3& v)
/* RECON: unverified */ {
    return Vec3(v.x, v.y, v.z);
}

static inline Vec3 offsetBetween(const Vec3& to, const Vec3& from)
/* RECON: unverified */ {
    Vec3 result;
    result.x = to.x - from.x;
    result.y = to.y - from.y;
    result.z = to.z - from.z;
    return result;
}

static inline Vec3 momentOf(const Vec3& arm, const Vec3& force)
/* RECON: unverified */ {
    return Vec3(arm.y * force.z - arm.z * force.y,
                arm.z * force.x - arm.x * force.z,
                arm.x * force.y - arm.y * force.x);
}

static inline void accumulateVec3(Vec3& sum, const Vec3& v)
/* RECON: unverified */ {
    sum.x += v.x;
    sum.y += v.y;
    sum.z += v.z;
}

static inline void addInto(Vec3& dst, const Vec3& src)
/* RECON: unverified */ {
    dst.x = src.x + dst.x;
    dst.y = src.y + dst.y;
    dst.z = src.z + dst.z;
}

static inline Vec3 vecDifference(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 vecCross(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return Vec3(a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x);
}

static inline Vec3 vecScale(const Vec3& v, float s)
/* RECON: unverified */ {
    return Vec3(v.x * s, v.y * s, v.z * s);
}

static inline void zero(Vec3& v) /* RECON: unverified */ { v.x = v.y = v.z = 0.0f; }

static inline Mat4 physicsNodeIdentity()
/* RECON: unverified */ {
    Mat4 result;
    float* m = result.m;
    float* row = m;
    unsigned int count = 4;
    while (count--) {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
    m[0] = m[5] = m[10] = m[15] = 1.0f;
    return result;
}

 
 
static inline Vec3 projectOntoAxis(const Vec3& value, const Vec3& axis)
/* RECON: unverified */ {
    const float axisLengthSquared = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
    if (fabsf(axisLengthSquared) > 0.00000011920929f)
    {
        const float scale = (value.x * axis.x + value.y * axis.y + value.z * axis.z)
                          / axisLengthSquared;
        Vec3 projected( axis.x * scale, axis.y * scale, axis.z * scale );
        return projected;
    }
    return Vec3::getZero();
}

 
 
static inline float clipDragComponent(float speed, float drag)
/* RECON: unverified */ {
    if (speed >= 0.0f)
    {
        if (speed > drag)
            return drag;
    }
    else if (speed <= drag)
    {
        return drag;
    }
    return speed;
}

static inline Vec3 rotateVector(const Mat4& transformation, const Vec3& value)
/* RECON: unverified */ {
    Vec3 result(
        transformation.m[0] * value.x + transformation.m[4] * value.y
            + transformation.m[8] * value.z,
        transformation.m[1] * value.x + transformation.m[5] * value.y
            + transformation.m[9] * value.z,
        transformation.m[2] * value.x + transformation.m[6] * value.y
            + transformation.m[10] * value.z
    );
    return result;
}

 
 
 
IPhysicsNode* PhysicsNode::getParent() const
{
    IObject* p = L::parent(m_object);
    return p ? static_cast<IPhysicsNode*>(L::physicsNode(p)) : 0;
}

 
 
void PhysicsNode::addRotationalSpeed(const Vec3& v)
/* RECON: different 33:56286 */ {
    addVec3(m_rotationalSpeed, v);
    snapSmall(m_rotationalSpeed);
}

void PhysicsNode::setRotationalSpeed(const Vec3& v)
/* RECON: different 33:24162 */ {
    m_rotationalSpeed = v;
    snapSmall(m_rotationalSpeed);
}
void PhysicsNode::setRotationalAcceleration(const Vec3& v)
{
    m_rotationalAcceleration.set(v.x, v.y, v.z);
    if (fabsf(m_rotationalAcceleration.x) < EPS) m_rotationalAcceleration.x = 0.0f;
    if (fabsf(m_rotationalAcceleration.y) < EPS) m_rotationalAcceleration.y = 0.0f;
    if (fabsf(m_rotationalAcceleration.z) < EPS) m_rotationalAcceleration.z = 0.0f;
}
void PhysicsNode::setPositionalFriction(const Vec3& v)
{
    m_positionalFriction.set(v.x, v.y, v.z);
    if (fabsf(m_positionalFriction.x) < EPS) m_positionalFriction.x = 0.0f;
    if (fabsf(m_positionalFriction.y) < EPS) m_positionalFriction.y = 0.0f;
    if (fabsf(m_positionalFriction.z) < EPS) m_positionalFriction.z = 0.0f;
}

void PhysicsNode::setRotationalFriction(const Vec3& v)
{
    m_rotationalFriction.set(v.x, v.y, v.z);
    if (fabsf(m_rotationalFriction.x) < EPS) m_rotationalFriction.x = 0.0f;
    if (fabsf(m_rotationalFriction.y) < EPS) m_rotationalFriction.y = 0.0f;
    if (fabsf(m_rotationalFriction.z) < EPS) m_rotationalFriction.z = 0.0f;
}

 
static inline void copyMatrixRow(float* dst, const float* src)
/* RECON: unverified */ {
    std::memcpy(dst, src, 3 * sizeof(float));
    dst[3] = src[3];
}

void PhysicsNode::setPrevTransformation(const Mat4& m)
/* RECON: different 33:31559 */ {
    m_prevTransformationIsObjects = false;
    copyMatrixRow(&m_prevTransformation.m[0], &m.m[0]);
    copyMatrixRow(&m_prevTransformation.m[4], &m.m[4]);
    copyMatrixRow(&m_prevTransformation.m[8], &m.m[8]);
    copyMatrixRow(&m_prevTransformation.m[12], &m.m[12]);
}

static inline Vec3 makeVec3(float x, float y, float z)
/* RECON: unverified */ {
    Vec3 result;
    float* dst = &result.x;
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
    return result;
}

static inline Vec3 makeZeroVec3()
/* RECON: unverified */ {
    Vec3 result;
    float* dst = &result.x;
    dst[0] = 0.0f;
    dst[1] = 0.0f;
    dst[2] = 0.0f;
    return result;
}

PhysicsNode::PhysicsNode()
    : m_refCount(1),
      m_rotationalSpeed(makeVec3(0.0f, 0.0f, 0.0f)),
      m_rotationalAcceleration(makeVec3(0.0f, 0.0f, 0.0f)),
      m_localAngularSpeed(makeVec3(0.0f, 0.0f, 0.0f)),
      m_angularIntegrationVelocity(makeVec3(0.0f, 0.0f, 0.0f)),
      m_positionalFriction(makeVec3(0.0f, 0.0f, 0.0f)),
      m_rotationalFriction(makeVec3(0.0f, 0.0f, 0.0f)),
      m_dragOffset(makeVec3(0.0f, 0.0f, 0.0f)),
      m_dragModifier(makeVec3(0.0f, 0.0f, 0.0f)),
      m_dwordF4(0),
      m_centerOfMassOffset(makeVec3(0.0f, 0.0f, 0.0f)),
      m_centerOfCollisionOffset(makeVec3(0.0f, 0.0f, 0.0f)),
      m_inertiaModifier(makeVec3(1.0f, 1.0f, 1.0f)),
      m_fixToParent(true),
      m_latencyPositions(0),
      m_latencyRotations(0),
      m_latencyIndex(0),
      m_vec12C(makeVec3(0.0f, 0.0f, 0.0f)),
      m_vec138(makeVec3(0.0f, 0.0f, 0.0f)),
      m_byte144(false),
      m_oldPosition(makeVec3(0.0f, 0.0f, 0.0f)),
      m_vec154(makeVec3(0.0f, 0.0f, 0.0f)),
      m_dword19C(0),
      m_dword1D0(0),
      m_prevTransformation(physicsNodeIdentity()),
      m_prevTransformationIsObjects(true),
      m_isPlatformPhysics(false),
      m_inverseInertiaValid(false),
      m_inverseInertia(makeZeroVec3()),
      m_gravityCompensateOnContact(-1),
      m_hasContact(false),
      m_isInAir(true)
{
    m_otherCollisionLod = 1;                          
    for (int i = 0; i < 5; ++i) {
        m_vec160[i].x = 0.0f;
        m_vec160[i].y = 0.0f;
        m_vec160[i].z = 0.0f;
    }
    for (int i = 0; i < 3; ++i) {
        m_vec1AC[i].x = 0.0f;
        m_vec1AC[i].y = 0.0f;
        m_vec1AC[i].z = 0.0f;
    }
    setIsAwake();
}
PhysicsNode::~PhysicsNode()
{
    if (m_latencyPositions)
        delete[] m_latencyPositions;
    if (m_latencyRotations)
        delete[] m_latencyRotations;
}


const Mat4& PhysicsNode::getPrevTransformation() const
{
    if (m_prevTransformationIsObjects)
        return m_object->getAbsoluteTransformation();
    return m_prevTransformation;
}

 
 
void PhysicsNode::setAbsoluteTransformation(const Mat4& m) { m_object->setAbsoluteTransformation(m); }

void PhysicsNode::setAbsolutePosition(const Vec3& p)       { m_object->setAbsolutePosition(p); }

 
void PhysicsNode::setOldPosition(const Vec3& p) { m_oldPosition.set(p.x, p.y, p.z); }
static int stub_18(int*) /* RECON: stub 33:22817 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }
const Vec3& PhysicsNode::getPositionalSpeed() const
{
    if (L::parent(m_object))
        return Vec3::getZero();
    return m_positionalSpeed;
}

 
const Vec3& PhysicsNode::getRotationalSpeed() const
{
    if (L::parent(m_object))
        return Vec3::getZero();
    return m_rotationalSpeed;
}

 
void PhysicsNode::addRef()  { ++m_refCount; }

int  PhysicsNode::getRef()  { return m_refCount; }

 
int  PhysicsNode::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

void* PhysicsNode::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)         return const_cast<PhysicsNode*>(this);
    if (iid == IID_IPhysicsNode)  return const_cast<PhysicsNode*>(this);
    return 0;
}

 
 
 
 
void PhysicsNode::addSpeedAtAbsolutePosition(const Vec3& absolutePosition, const Vec3& speed)
/* RECON: different 33:63095 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace moment_arithmetic;
    if (!m_enabled) return;
    if (getParent() && m_fixToParent) {
        getParent()->addSpeedAtAbsolutePosition(absolutePosition,speed); return;
    }
    addPositionalSpeed(speed);
    const Vec3& origin = getAbsolutePosition();
    Vec3 radius;
    const Vec3 position = copyOf(origin);
    radius.x = absolutePosition.x - position.x;
    radius.y = absolutePosition.y - position.y;
    radius.z = absolutePosition.z - position.z;

    const float mx = radius.y * speed.z - radius.z * speed.y;
    const float my = radius.z * speed.x - radius.x * speed.z;
    const float mz = radius.x * speed.y - radius.y * speed.x;
    const Vec3 moment(mx, my, mz);
    addRotationalSpeed(moment);
#else
    if (!m_enabled)
        return;

    if (getParent() && m_fixToParent)
    {
        getParent()->addSpeedAtAbsolutePosition(absolutePosition, speed);
        return;
    }

    addPositionalSpeed(speed);

    const Vec3& origin = getAbsolutePosition();
    const float rx = absolutePosition.x - origin.x;
    const float ry = absolutePosition.y - origin.y;
    const float rz = absolutePosition.z - origin.z;
    Vec3 moment;
    moment.x = ry * speed.z - rz * speed.y;
    moment.y = rz * speed.x - rx * speed.z;
    moment.z = rx * speed.y - ry * speed.x;
    addRotationalSpeed(moment);
#endif
}

 
 
 
void PhysicsNode::addSpeedAtRelativePosition(const Vec3& relativePosition, const Vec3& speed)
/* RECON: different 33:29442 */ {
    if (!m_enabled)
        return;

    if (getParent() && m_fixToParent)
    {
        getParent()->addSpeedAtRelativePosition(relativePosition, speed);
        return;
    }

    addPositionalSpeed(speed);

    Vec3 moment;
    moment.x = relativePosition.y * speed.z - relativePosition.z * speed.y;
    moment.y = relativePosition.z * speed.x - relativePosition.x * speed.z;
    moment.z = relativePosition.x * speed.y - relativePosition.y * speed.x;
    addRotationalSpeed(moment);
}

 
 
void PhysicsNode::addAccelerationAtRelativePosition(const Vec3& relativePosition, const Vec3& acceleration)
/* RECON: different 33:11408 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace moment_arithmetic;
    if (!m_enabled) return;
    if (getParent() && m_fixToParent) {
        getParent()->addAccelerationAtRelativePosition(relativePosition,acceleration); return;
    }

    addInto(m_positionalAcceleration, acceleration);
    if (fabsf(m_positionalAcceleration.x) < EPS) m_positionalAcceleration.x = 0.0f;
    if (fabsf(m_positionalAcceleration.y) < EPS) m_positionalAcceleration.y = 0.0f;
    if (fabsf(m_positionalAcceleration.z) < EPS) m_positionalAcceleration.z = 0.0f;

    Vec3 radius = vecDifference(relativePosition, m_centerOfMassOffset);
    Vec3 moment = vecCross(radius, acceleration);
    addInto(m_rotationalAcceleration, moment);
    if (fabsf(m_rotationalAcceleration.x) < EPS) m_rotationalAcceleration.x = 0.0f;
    if (fabsf(m_rotationalAcceleration.y) < EPS) m_rotationalAcceleration.y = 0.0f;
    if (fabsf(m_rotationalAcceleration.z) < EPS) m_rotationalAcceleration.z = 0.0f;
#else
    if (!m_enabled)                                                                   
        return;

    IPhysicsNode* parent = getParent();                                               
    if (parent && m_fixToParent)                                                      
    {
        parent->addAccelerationAtRelativePosition(relativePosition, acceleration);    
        return;
    }

    m_positionalAcceleration.x += acceleration.x;                                     
    m_positionalAcceleration.y += acceleration.y;
    m_positionalAcceleration.z += acceleration.z;
    snapSmall(m_positionalAcceleration);

     
    const float rx = relativePosition.x - m_centerOfMassOffset.x;                     
    const float ry = relativePosition.y - m_centerOfMassOffset.y;
    const float rz = relativePosition.z - m_centerOfMassOffset.z;

    m_rotationalAcceleration.x += ry * acceleration.z - rz * acceleration.y;          
    m_rotationalAcceleration.y += rz * acceleration.x - rx * acceleration.z;
    m_rotationalAcceleration.z += rx * acceleration.y - ry * acceleration.x;
    snapSmall(m_rotationalAcceleration);
#endif
}

 
 
void PhysicsNode::addAccelerationAtAbsolutePosition(const Vec3& absolutePosition, const Vec3& acceleration)
/* RECON: different 33:30234 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace moment_arithmetic;
    if (!m_enabled) return;
    if (getParent() && m_fixToParent) {
        getParent()->addAccelerationAtAbsolutePosition(absolutePosition,acceleration); return;
    }
    m_positionalAcceleration.x=((float)((((acceleration.x))+((m_positionalAcceleration.x)))));
    m_positionalAcceleration.y=((float)((((acceleration.y))+((m_positionalAcceleration.y)))));
    m_positionalAcceleration.z=((float)((((acceleration.z))+((m_positionalAcceleration.z)))));
    snapSmall(m_positionalAcceleration);
    Vector radius=difference(absolutePosition,getAbsolutePosition());
    radius.x=((radius.x)-((m_centerOfMassOffset.x)));
    radius.y=((radius.y)-((m_centerOfMassOffset.y)));
    radius.z=((radius.z)-((m_centerOfMassOffset.z)));
    addMoment(m_rotationalAcceleration,cross(radius,acceleration),true);
#else
    if (!m_enabled)                                                                   
        return;

    IPhysicsNode* parent = getParent();                                               
    if (parent && m_fixToParent)                                                      
    {
        parent->addAccelerationAtAbsolutePosition(absolutePosition, acceleration);    
        return;
    }

    m_positionalAcceleration.x += acceleration.x;                                     
    m_positionalAcceleration.y += acceleration.y;
    m_positionalAcceleration.z += acceleration.z;
    snapSmall(m_positionalAcceleration);

    const Vec3& here = getAbsolutePosition();                                         
    const float rx = absolutePosition.x - here.x - m_centerOfMassOffset.x;            
    const float ry = absolutePosition.y - here.y - m_centerOfMassOffset.y;
    const float rz = absolutePosition.z - here.z - m_centerOfMassOffset.z;

    m_rotationalAcceleration.x += ry * acceleration.z - rz * acceleration.y;          
    m_rotationalAcceleration.y += rz * acceleration.x - rx * acceleration.z;
    m_rotationalAcceleration.z += rx * acceleration.y - ry * acceleration.x;
    snapSmall(m_rotationalAcceleration);
#endif
}

 
 
 
 
void PhysicsNode::addPositionalAccelerationToRootParent(const Vec3& acceleration)
/* RECON: different 33:14446 */ {
    if (!m_enabled)
        return;

    if (getParent() && m_fixToParent)
    {
        getParent()->addPositionalAccelerationToRootParent(acceleration);
        return;
    }

    m_positionalAcceleration.x += acceleration.x;
    m_positionalAcceleration.y += acceleration.y;
    m_positionalAcceleration.z += acceleration.z;
    snapSmall(m_positionalAcceleration);
}

 
 
 
 
void PhysicsNode::addRotationalAccelerationAtAbsolutePosition(const Vec3& absolutePosition,
                                                               const Vec3& acceleration)
/* RECON: different 33:51787 */ {
    if (!m_enabled)
        return;

    if (getParent() && m_fixToParent)
    {
        getParent()->addRotationalAccelerationAtAbsolutePosition(absolutePosition, acceleration);
        return;
    }

    Vec3 position = copyOf(getAbsolutePosition());
    Vec3 radius;
    radius.x = absolutePosition.x - position.x - m_centerOfMassOffset.x;
    radius.y = absolutePosition.y - position.y - m_centerOfMassOffset.y;
    radius.z = absolutePosition.z - position.z - m_centerOfMassOffset.z;

    Vec3 moment;
    moment.x = radius.y * acceleration.z - radius.z * acceleration.y;
    moment.y = radius.z * acceleration.x - radius.x * acceleration.z;
    moment.z = radius.x * acceleration.y - radius.y * acceleration.x;

    m_rotationalAcceleration.x += moment.x;
    m_rotationalAcceleration.y += moment.y;
    m_rotationalAcceleration.z += moment.z;
    snapSmall(m_rotationalAcceleration);
}

 
 
 
void PhysicsNode::addRelativeImpulse(const Vec3& relativePosition, const Vec3& impulse)
/* RECON: different 33:23631 */ {
    if (!m_enabled)
        return;

    if (getParent() && m_fixToParent)
    {
        getParent()->addRelativeImpulse(relativePosition, impulse);
        return;
    }

    addInto(m_localLinearSpeed, impulse);
    if (fabsf(m_localLinearSpeed.x) < EPS) m_localLinearSpeed.x = 0.0f;
    if (fabsf(m_localLinearSpeed.y) < EPS) m_localLinearSpeed.y = 0.0f;
    if (fabsf(m_localLinearSpeed.z) < EPS) m_localLinearSpeed.z = 0.0f;

    Vec3 moment = vecCross(relativePosition, impulse);
    addInto(m_localAngularSpeed, moment);
    if (fabsf(m_localAngularSpeed.x) < EPS) m_localAngularSpeed.x = 0.0f;
    if (fabsf(m_localAngularSpeed.y) < EPS) m_localAngularSpeed.y = 0.0f;
    if (fabsf(m_localAngularSpeed.z) < EPS) m_localAngularSpeed.z = 0.0f;
}

 
 
static inline Vec3 vecFilled(float x, float y, float z) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ { // [CHOSEN, not recovered] body of an invented helper
    Vec3 result(x, y, z); // [CHOSEN, not recovered] body of an invented helper
    float* dst = &result.x; // [CHOSEN, not recovered] body of an invented helper
    dst[0] = x; // [CHOSEN, not recovered] body of an invented helper
    dst[1] = y; // [CHOSEN, not recovered] body of an invented helper
    dst[2] = z; // [CHOSEN, not recovered] body of an invented helper
    return result; // [CHOSEN, not recovered] body of an invented helper
} // [CHOSEN, not recovered] body of an invented helper

static inline Vec3 vecProduct(const Vec3& v, float s) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ { // [CHOSEN, not recovered] body of an invented helper
    const float* src = &v.x; // [CHOSEN, not recovered] body of an invented helper
    return vecFilled(src[0] * s, src[1] * s, src[2] * s); // [CHOSEN, not recovered] body of an invented helper
} // [CHOSEN, not recovered] body of an invented helper

static inline Vec3 vecTotal(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ { // [CHOSEN, not recovered] body of an invented helper
    const float* lhs = &a.x; // [CHOSEN, not recovered] body of an invented helper
    const float* rhs = &b.x; // [CHOSEN, not recovered] body of an invented helper
    return vecFilled(lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2]); // [CHOSEN, not recovered] body of an invented helper
} // [CHOSEN, not recovered] body of an invented helper

static inline void vecStore(Vec3& v, const Vec3& from) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ { // [CHOSEN, not recovered] body of an invented helper
    float* dst = &v.x; // [CHOSEN, not recovered] body of an invented helper
    const float* src = &from.x; // [CHOSEN, not recovered] body of an invented helper
    dst[0] = src[0]; // [CHOSEN, not recovered] body of an invented helper
    dst[1] = src[1]; // [CHOSEN, not recovered] body of an invented helper
    dst[2] = src[2]; // [CHOSEN, not recovered] body of an invented helper
} // [CHOSEN, not recovered] body of an invented helper

void PhysicsNode::addFrictionAtAbsolutePosition(const Vec3& absolutePosition, const Vec3& friction)
/* RECON: different 33:47904 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (!m_enabled) return;
    if (getParent() && m_fixToParent) {
        Debug(DEBUGTYPE_6,"Physics/PhysicsNode.cpp",451).getStream() << "addFriction only works on rootParents.";
        return;
    }
    {
        const Vec3 average = vecProduct(vecTotal(vecProduct(m_positionalFriction, static_cast<float>(m_dwordF4)), friction), // [CHOSEN, not recovered] calls of invented helpers
                                        1.0f / static_cast<float>(m_dwordF4 + 1)); // [CHOSEN, not recovered] calls of invented helpers
        vecStore(m_positionalFriction, average); // [CHOSEN, not recovered] call of an invented helper
    }
    const Vec3& origin = getAbsolutePosition(); // [CHOSEN, not recovered] name guessed
    Vec3 radius; // [CHOSEN, not recovered] name guessed
    {
        const Vec3 position(origin); // [CHOSEN, not recovered] copy and name guessed from load order
        const Vec3 point(absolutePosition); // [CHOSEN, not recovered] copy and name guessed from load order
        radius.x = point.x - position.x; // [CHOSEN, not recovered] statement form guessed
        radius.y = point.y - position.y; // [CHOSEN, not recovered] statement form guessed
        radius.z = point.z - position.z; // [CHOSEN, not recovered] statement form guessed
    }
    Vec3 moment; // [CHOSEN, not recovered] name guessed
    moment.x = radius.y * friction.z - radius.z * friction.y; // [CHOSEN, not recovered] statement form guessed
    moment.y = radius.z * friction.x - radius.x * friction.z; // [CHOSEN, not recovered] statement form guessed
    moment.z = radius.x * friction.y - radius.y * friction.x; // [CHOSEN, not recovered] statement form guessed
    {
        float scale; // [CHOSEN, not recovered] shared variable and name guessed
        const Vec3 average = vecProduct(vecTotal(vecProduct(m_rotationalFriction, scale = static_cast<float>(m_dwordF4)), moment), // [CHOSEN, not recovered] calls of invented helpers
                                        scale = 1.0f / static_cast<float>(m_dwordF4 + 1)); // [CHOSEN, not recovered] assignment in the argument guessed
        vecStore(m_rotationalFriction, average); // [CHOSEN, not recovered] call of an invented helper
    }
    ++m_dwordF4;
#else
    if (!m_enabled)                                                                   
        return;

    IPhysicsNode* parent = getParent();                                               
    if (parent && m_fixToParent)                                                      
    {
        Debug(DEBUGTYPE_6, "Physics/PhysicsNode.cpp", 451) << "addFriction only works on rootParents.";
        return;
    }

    const float count = static_cast<float>(m_dwordF4);                                
    const float next = static_cast<float>(m_dwordF4 + 1);
    const float inv = 1.0f / next;
    Vec3 sum;
    sum.x = m_positionalFriction.x * count + friction.x;                              
    sum.y = m_positionalFriction.y * count + friction.y;
    sum.z = m_positionalFriction.z * count + friction.z;
    m_positionalFriction.x = sum.x * inv;
    m_positionalFriction.y = sum.y * inv;
    m_positionalFriction.z = inv * sum.z;

    const Vec3& origin = getAbsolutePosition();                                       
    const float rx = absolutePosition.x - origin.x;
    const float ry = absolutePosition.y - origin.y;
    const float rz = absolutePosition.z - origin.z;
    Vec3 moment;
    moment.x = ry * friction.z - rz * friction.y;
    moment.y = rz * friction.x - rx * friction.z;
    moment.z = rx * friction.y - friction.x * ry;
    Vec3 sum2;
    sum2.x = moment.x + m_rotationalFriction.x * count;                               
    sum2.y = moment.y + m_rotationalFriction.y * count;
    sum2.z = moment.z + m_rotationalFriction.z * count;
    const float inv2 = 1.0f / static_cast<float>(m_dwordF4 + 1);
    m_rotationalFriction.x = sum2.x * inv2;
    m_rotationalFriction.y = sum2.y * inv2;
    m_rotationalFriction.z = inv2 * sum2.z;
    ++m_dwordF4;
#endif
}

 
 
const Vec3& PhysicsNode::getTangentSpeed(const Vec3& absolutePosition)
/* RECON: different 33:31685 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    IPhysicsNode* root = getRootNode();
    if (!root)
        return Vec3::getZero();

    const Vec3& rootPosition = root->getAbsolutePosition();
    Vec3 radius;
    Vec3 position = copyOf(rootPosition);
    Vec3 point = copyOf(absolutePosition);
    radius.x = point.x - position.x;
    radius.y = point.y - position.y;
    radius.z = point.z - position.z;

    const Vec3& w = root->getRotationalSpeed();
    m_vec12C.x = w.y * radius.z - w.z * radius.y;
    m_vec12C.y = w.z * radius.x - radius.z * w.x;
    m_vec12C.z = radius.y * w.x - radius.x * w.y;
    snapSmall(m_vec12C);

    const Vec3& v = root->getPositionalSpeed();
    m_vec12C.x += v.x;
    m_vec12C.y += v.y;
    m_vec12C.z += v.z;
    return m_vec12C;
#else
    IPhysicsNode* root = getRootNode();                                               
    if (!root)
        return Vec3::getZero();

    const Vec3& rootPosition = root->getAbsolutePosition();                           
    const float rx = absolutePosition.x - rootPosition.x;
    const float ry = absolutePosition.y - rootPosition.y;
    const float rz = absolutePosition.z - rootPosition.z;

    const Vec3& w = root->getRotationalSpeed();                                       
    m_vec12C.x = w.y * rz - w.z * ry;                                                 
    m_vec12C.y = w.z * rx - rz * w.x;
    m_vec12C.z = ry * w.x - rx * w.y;
    snapSmall(m_vec12C);

    const Vec3& v = root->getPositionalSpeed();                                       
    m_vec12C.x += v.x;
    m_vec12C.y += v.y;
    m_vec12C.z += v.z;
    return m_vec12C;
#endif
}

 
 

 

 
 
 
const Vec3& PhysicsNode::getTangentAcceleration(const Vec3& absolutePosition)
/* RECON: different 33:50230 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace moment_arithmetic;
    IPhysicsNode* root=getRootNode();
    const Vec3 radius=stored(difference(absolutePosition,root->getAbsolutePosition()));
    const Vector r=load(radius);
    const Vec3& a=root->getRotationalAcceleration();
    Vector tangent={ (((((a.y))*(r.z)))-((((a.z))*(r.y)))),
        (((((a.z))*(r.x)))-((((a.x))*(r.z)))),
        (((((a.x))*(r.y)))-((((a.y))*(r.x)))) };
    Vec3 tangential=stored(tangent);
    if (((fabsf((tangential.x)))<((EPS)))) tangential.x=0;
    if (((fabsf(tangent.y))<((EPS)))) tangential.y=0;
    if (((fabsf(tangent.z))<((EPS)))) tangential.z=0;
    const Vec3& w=root->getRotationalSpeed();
    const Vector inner={ (((((w.y))*(r.z)))-((((w.z))*(r.y)))),
        (((((w.z))*(r.x)))-((((w.x))*(r.z)))),
        (((((w.x))*(r.y)))-((((w.y))*(r.x)))) };
    Vector outer={ (((((w.y))*(inner.z)))-((((w.z))*(inner.y)))),
        (((((w.z))*(inner.x)))-((((w.x))*(inner.z)))),
        (((((w.x))*(inner.y)))-((((w.y))*(inner.x)))) };
    if (((fabsf(outer.x))<((EPS)))) outer.x=(0);
    if (((fabsf(outer.y))<((EPS)))) outer.y=(0);
    if (((fabsf(outer.z))<((EPS)))) outer.z=(0);
    const Vec3 centripetal=stored(outer);
    const Vec3& linear=root->getPositionalAcceleration();
    m_vec138.x=((float)((((((centripetal.x))+((linear.x))))+((tangential.x)))));
    m_vec138.y=((float)((((((centripetal.y))+((linear.y))))+((tangential.y)))));
    m_vec138.z=((float)((((((centripetal.z))+((linear.z))))+((tangential.z)))));
    return m_vec138;
#else
    IPhysicsNode* const root = getRootNode();
    const Vec3& rootPosition = root->getAbsolutePosition();
    const float rx = absolutePosition.x - rootPosition.x;
    const float ry = absolutePosition.y - rootPosition.y;
    const float rz = absolutePosition.z - rootPosition.z;

    const Vec3& angularAcceleration = root->getRotationalAcceleration();
    Vec3 tangential;
    tangential.x = angularAcceleration.y * rz - angularAcceleration.z * ry;
    tangential.y = angularAcceleration.z * rx - angularAcceleration.x * rz;
    tangential.z = angularAcceleration.x * ry - angularAcceleration.y * rx;
    snapSmall(tangential);

    const Vec3& angularSpeed = root->getRotationalSpeed();
    Vec3 angularSpeedCrossRadius;
    angularSpeedCrossRadius.x = angularSpeed.y * rz - angularSpeed.z * ry;
    angularSpeedCrossRadius.y = angularSpeed.z * rx - angularSpeed.x * rz;
    angularSpeedCrossRadius.z = angularSpeed.x * ry - angularSpeed.y * rx;

    Vec3 centripetal;
    centripetal.x = angularSpeed.y * angularSpeedCrossRadius.z
                  - angularSpeed.z * angularSpeedCrossRadius.y;
    centripetal.y = angularSpeed.z * angularSpeedCrossRadius.x
                  - angularSpeed.x * angularSpeedCrossRadius.z;
    centripetal.z = angularSpeed.x * angularSpeedCrossRadius.y
                  - angularSpeed.y * angularSpeedCrossRadius.x;
    snapSmall(centripetal);

    const Vec3& linear = root->getPositionalAcceleration();
    m_vec138.x = (centripetal.x + linear.x) + tangential.x;
    m_vec138.y = (centripetal.y + linear.y) + tangential.y;
    m_vec138.z = (centripetal.z + linear.z) + tangential.z;
    return m_vec138;
#endif
}

void PhysicsNode::setCenterOfMassOffset(const Vec3& v)     { m_centerOfMassOffset.set(v.x, v.y, v.z); }
const Vec3& PhysicsNode::getCenterOfMassOffset() const     { return m_centerOfMassOffset; }
void PhysicsNode::setCenterOfCollisionOffset(const Vec3& v){ m_centerOfCollisionOffset.set(v.x, v.y, v.z); }

 
const Vec3& PhysicsNode::getCenterOfCollisionOffset() const{ return m_centerOfCollisionOffset; }
void PhysicsNode::setInertiaModifier(const Vec3& v)        { m_inertiaModifier.set(v.x, v.y, v.z); }
const Vec3& PhysicsNode::getInertiaModifier() const        { return m_inertiaModifier; }
const Vec3& PhysicsNode::getRotationalAcceleration() const { return m_rotationalAcceleration; }
const Vec3& PhysicsNode::getPositionalFriction() const     { return m_positionalFriction; }
const Vec3& PhysicsNode::getRotationalFriction() const     { return m_rotationalFriction; }
void PhysicsNode::setDragOffset(const Vec3& v)             /* RECON: different 33:32744 */ { Vec3 tmp = v; m_dragOffset = tmp; }
const Vec3& PhysicsNode::getDragOffset() const             { return m_dragOffset; }
void PhysicsNode::setDragModifier(const Vec3& v)           { m_dragModifier.set(v.x, v.y, v.z); }
const Vec3& PhysicsNode::getDragModifier() const           { return m_dragModifier; }
void PhysicsNode::setGravityModifier(float v)              { m_gravityModifier = v; }

 
bool PhysicsNode::getIsPoint() const { return false; }

bool PhysicsNode::hasLatencyCompensation() { return m_latencyPositions != 0; }

 
void PhysicsNode::updateLatencyState()
/* RECON: different 33:40842 */ {
    if (!m_latencyPositions)                                                          
        return;

    const Mat4& transform = getAbsoluteTransformation();                              

    Vec3& position = m_latencyPositions[m_latencyIndex];                              
    position.x = transform.m[12];
    position.y = transform.m[13];
    position.z = transform.m[14];

    Quat rotation;
    rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f;                          
    rotation.fromMat(transform);
    m_latencyRotations[m_latencyIndex] = rotation;                                    

    ++m_latencyIndex;
    if (m_latencyIndex == 16)
        m_latencyIndex = 0;
}

static inline void setComponents(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    float* dst = &v.x;
    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
}

void PhysicsNode::reset(bool full)
{
    PointPhysicsNode::reset(full);
    setComponents(m_rotationalSpeed, 0.0f, 0.0f, 0.0f);
    setComponents(m_angularIntegrationVelocity, 0.0f, 0.0f, 0.0f);
    setComponents(m_rotationalAcceleration, 0.0f, 0.0f, 0.0f);
    setComponents(m_positionalFriction, 0.0f, 0.0f, 0.0f);
    setComponents(m_rotationalFriction, 0.0f, 0.0f, 0.0f);
    m_dwordF4 = 0;
    setComponents(m_localAngularSpeed, 0.0f, 0.0f, 0.0f);
    m_hasContact = false;
    m_isInAir = true;
    if (full)
    {
        m_prevTransformationIsObjects = true;
        m_latencyIndex = 0;
        if (m_latencyPositions)
        {
            for (int i = 0; i < 16; ++i)
            {
                Vec3& position = m_latencyPositions[i];
                const Vec3& zero = Vec3::getZero();
                position.set(zero.x, zero.y, zero.z);
                Quat& rotation = m_latencyRotations[i];
                rotation.w = 1.0f;
                rotation.x = 0.0f;
                rotation.y = 0.0f;
                rotation.z = 0.0f;
            }
        }
    }
}

 
 
void PhysicsNode::initLatencyCompensation()
/* RECON: different 33:56900 */ {
    Vec3* positions = new Vec3[16];
    Vec3* p = positions;
    for (int i = 15; i != -1; --i)
    {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.0f;
        ++p;
    }
    m_latencyPositions = positions;
    Quat* rotations = new Quat[16];
    Quat* r = rotations;
    for (int i = 15; i != -1; --i)
    {
        r->w = 1.0f;
        r->x = 0.0f;
        r->y = 0.0f;
        r->z = 0.0f;
        ++r;
    }
    m_latencyRotations = rotations;
}

 
 
 
 

 
 
const Mat4& PhysicsNode::getLatencyCompensatedTransformation(float latency, int*)
/* RECON: different 33:16267 */ {
    const float samplePeriod = 0.033333335f;
    if (!m_latencyPositions || latency <= samplePeriod)
        return getAbsoluteTransformation();

    int newerIndex = m_latencyIndex;
    float integralSamples;
    const float fractionalSamples = modff(latency / samplePeriod, &integralSamples);
    const float blend = 1.0f - fractionalSamples;

#if DEDICATED && !defined(_MSC_VER)
     
    int sampleCount=((int)(integralSamples));
#else
    int sampleCount = static_cast<int>(integralSamples);
#endif
    if (sampleCount >= 15)
        sampleCount = 14;

#if DEDICATED && !defined(_MSC_VER)
    newerIndex=static_cast<int>(static_cast<unsigned int>(newerIndex)-static_cast<unsigned int>(sampleCount));
    if (newerIndex<0) newerIndex=static_cast<int>(static_cast<unsigned int>(newerIndex)+16u);
    if (static_cast<unsigned int>(newerIndex)>=16u) newerIndex=15;
#else
    newerIndex -= sampleCount;
    if (newerIndex < 0)
        newerIndex += 16;
    if (newerIndex >= 16)
        newerIndex = 15;
#endif

    int olderIndex = newerIndex - 1;
    if (olderIndex < 0)
        olderIndex = 15;

    Quat rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    rotation.slerp(m_latencyRotations[olderIndex], m_latencyRotations[newerIndex], blend);

    struct IdentityResult : Mat4
    {
        IdentityResult()
        {
            float* column = m;
            for (int i = 3; i != -1; --i)
            {
                column[0] = 0.0f;
                column[1] = 0.0f;
                column[2] = 0.0f;
                column[3] = 0.0f;
                column += 4;
            }
            m[0] = m[5] = m[10] = m[15] = 1.0f;
        }
    };

    static IdentityResult result;
    rotation.toMat(result);
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const Vec3& older = m_latencyPositions[olderIndex];
    const Vec3& newer = m_latencyPositions[newerIndex];
    result.m[12] = older.x;
    result.m[13] = older.y;
    result.m[14] = older.z;

    Vec3 offset = vec3Scaled(
        Vec3(newer.x - result.m[12], newer.y - result.m[13],
             newer.z - result.m[14]), blend);
    result.m[12] += offset.x;
    result.m[13] += offset.y;
    result.m[14] += offset.z;
#else
    result.m[12] = m_latencyPositions[olderIndex].x
        + (m_latencyPositions[newerIndex].x - m_latencyPositions[olderIndex].x) * blend;
    result.m[13] = m_latencyPositions[olderIndex].y
        + (m_latencyPositions[newerIndex].y - m_latencyPositions[olderIndex].y) * blend;
    result.m[14] = m_latencyPositions[olderIndex].z
        + (m_latencyPositions[newerIndex].z - m_latencyPositions[olderIndex].z) * blend;
#endif
    return result;
}


IPhysicsNode* PhysicsNode::getRootNode()
{
    return static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(m_object)));
}

const Vec3& PhysicsNode::getAngularIntegrationVelocity() const { return m_angularIntegrationVelocity; }
void PhysicsNode::setAngularIntegrationVelocity(const Vec3& v) { m_angularIntegrationVelocity.set(v.x, v.y, v.z); }
 
void PhysicsNode::setHasContact(bool v)        { m_hasContact = v; }
bool PhysicsNode::getHasContact() const        { return m_hasContact; }

void PhysicsNode::setIsInAir(bool v)           { m_isInAir = v; }
bool PhysicsNode::getIsInAir() const           { return m_isInAir; }
void PhysicsNode::setIsPlatformPhysics(bool v) { m_isPlatformPhysics = v; }
bool PhysicsNode::getIsPlatformPhysics() const { return m_isPlatformPhysics; }
void PhysicsNode::setLocalAngularSpeed(const Vec3& v)          { m_localAngularSpeed.set(v.x, v.y, v.z); }
const Vec3& PhysicsNode::getLocalAngularSpeed() const          { return m_localAngularSpeed; }

 
PhysicsNode* PhysicsNode::getTopFixParent()
{
    PhysicsNode* top = this;
    for (IPhysicsNode* p = getParent(); p && m_fixToParent; p = p->getParent())
        top = static_cast<PhysicsNode*>(p);
    return top;
}


float PhysicsNode::getDragMod(float u)
/* RECON: different 33:15875 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    return ((float)(getDragModLive(u)));
#else
    return u * 25.0f + 1.0f - u;
#endif
}

#if DEDICATED && !defined(_MSC_VER)
 
float PhysicsNode::getDragModLive(float u)
/* RECON: unverified */ {
    
    return (((((((u))*((25))))+((1))))-((u)));
}
#endif

 
namespace {
    float g_posDampingValue        = 0.99f;  float* const g_posDamping        = &g_posDampingValue;         
    float g_sleepSpeedValue        = 0.5f;   float* const g_sleepSpeed        = &g_sleepSpeedValue;         
    float g_sleepRotSpeedValue     = 0.5f;   float* const g_sleepRotSpeed     = &g_sleepRotSpeedValue;      
    float g_localLinearYDampValue  = 0.5f;   float* const g_localLinearYDamp  = &g_localLinearYDampValue;   
    float g_gravityCompSizeValue   = 0.5f;   float* const g_gravityCompSize   = &g_gravityCompSizeValue;    
    float g_inAirGravityModValue   = 0.1f;   float* const g_inAirGravityMod   = &g_inAirGravityModValue;    
    float g_rotDampingValue        = 0.99f;  float* const g_rotDamping        = &g_rotDampingValue;         
    float g_rotDampingWaterValue   = 0.9f;   float* const g_rotDampingWater   = &g_rotDampingWaterValue;    
    float g_inertiaScaleValue      = 1.5f;   float* const g_inertiaScale      = &g_inertiaScaleValue;       
}

namespace {

 
 
 

 
Vec3 projectOntoAxis(const Vec3& v, const float* row)
/* RECON: unverified */ {
    Vec3 out;
    const float lenSq = row[1] * row[1] + row[0] * row[0] + row[2] * row[2];
    if (fabsf(lenSq) > 1.19209290e-7f)                                                
    {
        const float k = (v.y * row[1] + v.x * row[0] + v.z * row[2]) / lenSq;
        out.x = row[0] * k;
        out.y = row[1] * k;
        out.z = row[2] * k;
    }
    else
    {
        out.x = 0.0f; out.y = 0.0f; out.z = 0.0f;
    }
    return out;
}

#if DEDICATED && !defined(_MSC_VER)
 
 
Vec3 projectAngularAxis(float x, float y, float z,
                       const float* row, bool storedLengthTest, bool forceOrder)
/* RECON: unverified */ {
    
    const float length = (((((((row[1]))*((row[1]))))+((((row[0]))*((row[0]))))))+((((row[2]))*((row[2])))));
    const float tested = storedLengthTest ? (((float)(fabsf(length)))) : fabsf(length);
     
    if (!((tested)!=(tested)) && !(((1.19209290e-7f))<(tested)))
        return Vec3(0, 0, 0);
    const float xy = ((((y)*((row[1]))))+(((x)*((row[0])))));
    const float zz = ((z)*((row[2])));
    const float scale = ((forceOrder ? ((zz)+(xy)) : ((xy)+(zz)))/(length));
    return Vec3(((float)((((row[0]))*(scale)))),
                ((float)((((row[1]))*(scale)))),
                ((float)((((row[2]))*(scale)))));
}
#endif

}  

 
 
 
void PhysicsNode::updatePhysics(float dt)
/* RECON: different 33:26188 */ {
    if (!m_enabled)                                                                   
        return;
    IPhysicsNode* root = getRootNode();                                               
    if (m_sleepiness >= 0 && root == this
        && L::objectTemplate(m_object)->getClassID() != CID_SoldierTemplate)          
    {
        if (!m_byte144)
        {
            m_byte144 = true;                                                         
            m_oldPosition = getAbsolutePosition();                                    
        }
        const Vec3 old = m_oldPosition;
        const Vec3& pos = getAbsolutePosition();
        m_oldPosition = pos;
        Vec3 v;
#if DEDICATED && !defined(_MSC_VER)
         
         
        const __typeof__((((1))/(-(dt)))) invDt = (((1))/(-(dt)));
        v.x = ((float)((((((old.x))-((pos.x))))*(invDt))));
        v.y = ((float)((((((old.y))-((pos.y))))*(invDt))));
        v.z = ((float)((((((old.z))-((pos.z))))*(invDt))));
#else
        const float invDt = 1.0f / -dt;
        v.x = (old.x - pos.x) * invDt;
        v.y = (old.y - pos.y) * invDt;
        v.z = (old.z - pos.z) * invDt;
#endif
        Vec3& slot3 = m_vec1AC[m_dword1D0];                                           
        m_vec1A0.x -= slot3.x; m_vec1A0.y -= slot3.y; m_vec1A0.z -= slot3.z;          
        slot3 = v;
#if DEDICATED && !defined(_MSC_VER)
         
         
        const __typeof__((((v.x))+((m_vec1A0.x)))) sx = (((v.x))+((m_vec1A0.x)));
        const __typeof__((((v.y))+((m_vec1A0.y)))) sy = (((v.y))+((m_vec1A0.y)));
        const __typeof__((((v.z))+((m_vec1A0.z)))) sz = (((v.z))+((m_vec1A0.z)));
        m_vec1A0=Vec3(((float)(sx)),((float)(sy)),((float)(sz)));
        m_dword1D0 = (m_dword1D0 + 1) % 3;
        const __typeof__(((((((sx)*(sx)))+(((sy)*(sy)))))+(((sz)*(sz))))) sum3 = ((((((sx)*(sx)))+(((sy)*(sy)))))+(((sz)*(sz))));
        const __typeof__((*g_sleepSpeed)) sleepSpeed = (*g_sleepSpeed);
        const __typeof__(((((((sleepSpeed)*(sleepSpeed)))*((3))))*((3)))) threshold3 = ((((((sleepSpeed)*(sleepSpeed)))*((3))))*((3)));
        bool awake = !((threshold3)>(sum3));
        if (!awake)
#else
        m_vec1A0.x += v.x; m_vec1A0.y += v.y; m_vec1A0.z += v.z;
        m_dword1D0 = (m_dword1D0 + 1) % 3;
        const float sum3 = m_vec1A0.x * m_vec1A0.x + m_vec1A0.y * m_vec1A0.y + m_vec1A0.z * m_vec1A0.z;
        bool awake = false;
        if (*g_sleepSpeed * *g_sleepSpeed * 3.0f * 3.0f <= sum3)
            awake = true;
        else
#endif
        {
            Vec3& slot5 = m_vec160[m_dword19C];                                       
            m_vec154.x -= slot5.x; m_vec154.y -= slot5.y; m_vec154.z -= slot5.z;
            slot5 = m_rotationalSpeed;                                                
#if DEDICATED && !defined(_MSC_VER)
             
            const __typeof__((((m_rotationalSpeed.x))+((m_vec154.x)))) rx = (((m_rotationalSpeed.x))+((m_vec154.x)));
            const __typeof__((((m_rotationalSpeed.y))+((m_vec154.y)))) ry = (((m_rotationalSpeed.y))+((m_vec154.y)));
            const __typeof__((((m_rotationalSpeed.z))+((m_vec154.z)))) rz = (((m_rotationalSpeed.z))+((m_vec154.z)));
            m_vec154=Vec3(((float)(rx)),((float)(ry)),((float)(rz)));
            m_dword19C = (m_dword19C + 1) % 5;
            const __typeof__(((((((rx)*(rx)))+(((ry)*(ry)))))+(((rz)*(rz))))) sum5 = ((((((rx)*(rx)))+(((ry)*(ry)))))+(((rz)*(rz))));
            const __typeof__((*g_sleepRotSpeed)) sleepRotSpeed = (*g_sleepRotSpeed);
            const __typeof__(((((((sleepRotSpeed)*(sleepRotSpeed)))*((5))))*((5)))) threshold5 = ((((((sleepRotSpeed)*(sleepRotSpeed)))*((5))))*((5)));
            awake = !((threshold5)>(sum5));
#else
            m_vec154.x += m_rotationalSpeed.x; m_vec154.y += m_rotationalSpeed.y; m_vec154.z += m_rotationalSpeed.z;
            m_dword19C = (m_dword19C + 1) % 5;
            const float sum5 = m_vec154.x * m_vec154.x + m_vec154.y * m_vec154.y + m_vec154.z * m_vec154.z;
            awake = (*g_sleepRotSpeed * *g_sleepRotSpeed * 5.0f * 5.0f <= sum5);
#endif
        }
        if (awake) setIsAwake();                                                      
        else       setIsSleepier();                                                   
    }
    if (const IObjectTemplate* t = L::objectTemplate(getObject()))                    
        const_cast<IObjectTemplate*>(t)->queryImplementation(CID_SimpleObjectTemplate);    
    if (!getIsSleeping() && root == this)                                             
    {
        if (m_drag > 0.0f)                                                            
        {
            if (L::flags(m_object) & 0x02000000u)                                     
            {
                updatePositionalDragSimple(0.1f, 1.0f);
            }
            else if (ICollisionMesh* mesh = static_cast<ICollisionMesh*>(L::collisionMesh(m_object)))    
            {
                if (mesh->hasLod(1))                                                  
                {
#if DEDICATED && !defined(_MSC_VER)
                     
                     
                    const Vec3 maximum = mesh->getBoundingBox(1)->m_max;
                    const Vec3 minimum = mesh->getBoundingBox(1)->m_min;
                    const __typeof__((((maximum.y))-((minimum.y)))) height = (((maximum.y))-((minimum.y)));
                    const __typeof__((((maximum.z))-((minimum.z)))) depth = (((maximum.z))-((minimum.z)));
                    const __typeof__((((maximum.x))-((minimum.x)))) width = (((maximum.x))-((minimum.x)));
                    __typeof__((((m_underWater))/(height))) waterValue = (((m_underWater))/(height));
                    if (((waterValue)>((1)))) waterValue = (1);
                    const float water = ((float)(waterValue));
                    const __typeof__(((width)*((3.1400001f)))) wpi = ((width)*((3.1400001f)));
                    const __typeof__((((0.25f))*(wpi))) quarterWpi = (((0.25f))*(wpi));
                    const float ax = ((float)(((((((((height)*((3.1400001f))))*((0.25f))))*(depth)))*((m_dragModifier.x)))));
                    const float ay = ((float)(((((depth)*(quarterWpi)))*((m_dragModifier.y)))));
                    const float az = ((float)(((((height)*(quarterWpi)))*((m_dragModifier.z)))));
#else
                    const LocalBoundingBox* box = static_cast<const LocalBoundingBox*>(mesh->getBoundingBox(1));    
                    const float height = box->m_max.y - box->m_min.y;
                    const float depth  = box->m_max.z - box->m_min.z;
                    const float width  = box->m_max.x - box->m_min.x;
                    float water = m_underWater / height;                              
                    if (water > 1.0f)
                        water = 1.0f;
                    const float wpi = width * 3.1400001f;
                    const float ax = height * 3.1400001f * 0.25f * depth * m_dragModifier.x;    
                    const float ay = depth * (0.25f * wpi) * m_dragModifier.y;
                    const float az = height * (0.25f * wpi) * m_dragModifier.z;
#endif
                    updatePositionalDragAdvanced(az, ay, ax, getDragMod(water));
                    updateRotationalDragAdvanced(az, ay, ax, getDragMod(water));
                }
            }
        }
        updateRotationalPhysics(dt);
        updatePositionalPhysics(dt);
        float g = 1.0f;
        if (getShouldGravityCompensateOnContact() && m_hasContact && getPositionalSpeed().y < 0.0f)    
            g = *g_inAirGravityMod;
        m_hasContact = false;                                                         
        g *= m_gravityModifier;                                                       
#if DEDICATED && !defined(_MSC_VER)
         
         
        const float gravity = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity();
        m_positionalAcceleration.y = ((float)((((((gravity))*((g))))+((m_positionalAcceleration.y)))));
#else
        m_positionalAcceleration.y += static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() * g;    
#endif
        m_isInAir = true;                                                             
        return;
    }
    if (root)
        setSleepiness(root->getSleepiness());                                         
    if (getIsSleeping())
        reset(false);                                                                 
    IResponsePhysics* rp = static_cast<IResponsePhysics*>(L::responsePhysics(getObject()));    
    if (rp->getClassID() == CID_ResponsePhysics)                                      
    {
        ResponsePhysics* r = static_cast<ResponsePhysics*>(rp);
        if (int* block = r->m_sharedF4)                                               
        {
             
             
            IObject* restingOn = reinterpret_cast<WeakPtr<IObject>::Ctrl*>(block)->target;
            IPhysicsNode* node = restingOn ? static_cast<IPhysicsNode*>(L::physicsNode(restingOn)) : 0;    
            if (!restingOn || !node->getIsSleeping())
            {
                setIsAwake();
#if DEDICATED && !defined(_MSC_VER)
                 
                 
                int* const current = r->m_sharedF4;
                if (current && --current[0] == 0)
                    ::operator delete(current);
#else
                if (--block[0] == 0)
                    ::operator delete(block);
#endif
                r->m_sharedF4 = 0;
            }
        }
    }
}

 
 
 
void PhysicsNode::updatePositionalPhysics(float dt)
/* RECON: different 33:20388 */ {
    if (!m_enabled || m_isPlatformPhysics)
        return;
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float ax = (m_positionalAcceleration.x), ay = (m_positionalAcceleration.y),
               az = (m_positionalAcceleration.z);
    const float a2 = ((((((ax)*(ax)))+(((ay)*(ay)))))+(((az)*(az))));
    if (((a2)>((1000000)))) {
        float root = sqrtf(a2);
        if (((root)!=(root))) root = (sqrtf(((float)(a2))));
        const float scale = (((1000))/(root));
        m_positionalAcceleration=Vec3(((float)(((ax)*(scale)))),((float)(((ay)*(scale)))),((float)(((az)*(scale)))));
    }
    const float fx = (m_positionalFriction.x), fy = (m_positionalFriction.y),
               fz = (m_positionalFriction.z);
    if (((((((((fx)*(fx)))+(((fy)*(fy)))))+(((fz)*(fz)))))>((62500))))
        m_positionalFriction=Vec3(0,0,0);
#else
    const float a2 = m_positionalAcceleration.x * m_positionalAcceleration.x
                   + m_positionalAcceleration.y * m_positionalAcceleration.y
                   + m_positionalAcceleration.z * m_positionalAcceleration.z;
    if (a2 > 1000000.0f)
    {
        const float s = 1000.0f / sqrtf(a2);
        m_positionalAcceleration.x *= s; m_positionalAcceleration.y *= s; m_positionalAcceleration.z *= s;
    }
    if (m_positionalFriction.x * m_positionalFriction.x + m_positionalFriction.y * m_positionalFriction.y
        + m_positionalFriction.z * m_positionalFriction.z > 62500.0f)                  
    {
        m_positionalFriction.x = m_positionalFriction.y = m_positionalFriction.z = 0.0f;
    }
#endif
    m_localLinearSpeed.y *= *g_localLinearYDamp;                                     
    addPositionalSpeed(m_localLinearSpeed);                                           
    const Vec3 oldSpeed = m_positionalSpeed;                                          
    Vec3 add;
#if DEDICATED && !defined(_MSC_VER)
     
    add.x = ((float)((((((m_positionalFriction.x))+((m_positionalAcceleration.x))))*((dt)))));
    add.y = ((float)((((((m_positionalFriction.y))+((m_positionalAcceleration.y))))*((dt)))));
    add.z = ((float)((((((m_positionalFriction.z))+((m_positionalAcceleration.z))))*((dt)))));
#else
    add.x = (m_positionalFriction.x + m_positionalAcceleration.x) * dt;
    add.y = (m_positionalFriction.y + m_positionalAcceleration.y) * dt;
    add.z = (m_positionalFriction.z + m_positionalAcceleration.z) * dt;
#endif
    addPositionalSpeed(add);
    if (m_underWater > 0.050000001f)
        L::objectTemplate(m_object)->getClassID();                                    
    m_positionalSpeed.x *= *g_posDamping; m_positionalSpeed.y *= *g_posDamping; m_positionalSpeed.z *= *g_posDamping;
    if (fabsf(m_positionalSpeed.x) < 0.000001f) m_positionalSpeed.x = 0.0f;
    if (fabsf(m_positionalSpeed.y) < 0.000001f) m_positionalSpeed.y = 0.0f;
    if (fabsf(m_positionalSpeed.z) < 0.000001f) m_positionalSpeed.z = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
     
     
    const float integrationX = (((((m_positionalSpeed.x))+((oldSpeed.x))))*((0.5f)));
    m_linearIntegrationVelocity.x = ((float)(integrationX));
    m_linearIntegrationVelocity.y = ((float)((((((m_positionalSpeed.y))+((oldSpeed.y))))*((0.5f)))));
    m_linearIntegrationVelocity.z = ((float)((((0.5f))*((((m_positionalSpeed.z))+((oldSpeed.z)))))));
    if ((((0.000001f))>(fabsf(integrationX)))) m_linearIntegrationVelocity.x = 0.0f;
#else
    m_linearIntegrationVelocity.x = (m_positionalSpeed.x + oldSpeed.x) * 0.5f;       
    m_linearIntegrationVelocity.y = (m_positionalSpeed.y + oldSpeed.y) * 0.5f;
    m_linearIntegrationVelocity.z = 0.5f * (m_positionalSpeed.z + oldSpeed.z);
    if (fabsf(m_linearIntegrationVelocity.x) < 0.000001f) m_linearIntegrationVelocity.x = 0.0f;
#endif
    if (fabsf(m_linearIntegrationVelocity.y) < 0.000001f) m_linearIntegrationVelocity.y = 0.0f;
    if (fabsf(m_linearIntegrationVelocity.z) < 0.000001f) m_linearIntegrationVelocity.z = 0.0f;
    const Vec3& pos = getAbsolutePosition();                                          
    Vec3 next;
#if DEDICATED && !defined(_MSC_VER)
     
     
    next.x = ((float)((((pos.x))+((((dt))*((m_linearIntegrationVelocity.x)))))));
    next.y = ((float)((((pos.y))+((((dt))*((m_linearIntegrationVelocity.y)))))));
    next.z = ((float)((((pos.z))+((((dt))*((m_linearIntegrationVelocity.z)))))));
#else
    next.x = pos.x + dt * m_linearIntegrationVelocity.x;
    next.y = pos.y + dt * m_linearIntegrationVelocity.y;
    next.z = pos.z + dt * m_linearIntegrationVelocity.z;
#endif
    setAbsolutePosition(next);                                                        
    m_positionalAcceleration.x = m_positionalAcceleration.y = m_positionalAcceleration.z = 0.0f;
    m_positionalFriction.x = m_positionalFriction.y = m_positionalFriction.z = 0.0f;
    m_localLinearSpeed.x = m_localLinearSpeed.y = m_localLinearSpeed.z = 0.0f;        
    m_localAngularSpeed.x = m_localAngularSpeed.y = m_localAngularSpeed.z = 0.0f;     
}

 
 
void PhysicsNode::updatePositionalDragSimple(float radius, float factor)
/* RECON: different 33:62771 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled || m_isPlatformPhysics) return;
    const Vec3 scaled(m_positionalSpeed.x * factor,
                      m_positionalSpeed.y * factor,
                      m_positionalSpeed.z * factor);
    const Vec3 wind = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind();
    const Vec3 drag = vec3Scaled(
        vec3Scaled(
            vec3Scaled(
                vec3Scaled(
                    vec3Scaled(Vec3(scaled.x - wind.x,
                                    scaled.y - wind.y,
                                    scaled.z - wind.z), 3.1415927f),
                    radius),
                radius),
            m_drag),
        1.0f / m_mass);
    m_positionalAcceleration.x -= drag.x;
    m_positionalAcceleration.y -= drag.y;
    m_positionalAcceleration.z -= drag.z;
#else
    if (!m_enabled || m_isPlatformPhysics)
        return;
    const Vec3 wind = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind();   
    const float rx = m_positionalSpeed.x * factor - wind.x;
    const float ry = m_positionalSpeed.y * factor - wind.y;
    const float rz = factor * m_positionalSpeed.z - wind.z;
    const float k = 3.1415927f * radius * radius * m_drag;
    const float invMass = 1.0f / m_mass;
    m_positionalAcceleration.x -= rx * k * invMass;
    m_positionalAcceleration.y -= ry * k * invMass;
    m_positionalAcceleration.z -= rz * k * invMass;
#endif
}

 
 
}
}
}

namespace {
float* g_phyGravityCompensationSize = &dice::hfe::world::g_gravityCompSizeValue;
}

namespace dice {
namespace hfe {
namespace world {

bool PhysicsNode::getShouldGravityCompensateOnContact() const
/* RECON: different 33:33673 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (m_gravityCompensateOnContact<0) {
        PhysicsNode* self=const_cast<PhysicsNode*>(this);
        self->m_gravityCompensateOnContact=0;
        IObject* object=self->getObject();
        IObject* root=getRootParent(object);
        if (root==object && !root->queryInterface(IID_IPlayerControlObject)) {
            if (!m_object->hasCollisionLod(1)) return false;
            __typeof__(const_cast<LocalBoundingBox*>(static_cast<const LocalBoundingBox*>(
                static_cast<ICollisionMesh*>(L::collisionMesh(m_object))->getBoundingBox(1)))) box = const_cast<LocalBoundingBox*>(static_cast<const LocalBoundingBox*>(
                static_cast<ICollisionMesh*>(L::collisionMesh(m_object))->getBoundingBox(1)));
            if (box->m_derivedDataDirty) box->calcRadius();
            if (box->m_size.x<*g_phyGravityCompensationSize
                && box->m_size.y<*g_phyGravityCompensationSize
                && box->m_size.z<*g_phyGravityCompensationSize) {
                self->m_gravityCompensateOnContact=1;
            }
        }
    }
    return m_gravityCompensateOnContact>0;
#else
    if (m_gravityCompensateOnContact < 0)
    {
        PhysicsNode* self = const_cast<PhysicsNode*>(this);
        self->m_gravityCompensateOnContact = 0;
        IObject* object = self->getObject();                                          
        IObject* root = getRootParent(object);
        if (root == object && !root->queryInterface(IID_IPlayerControlObject))
        {
            if (!object->hasCollisionLod(1))                                          
                return false;
            LocalBoundingBox* box = const_cast<LocalBoundingBox*>(static_cast<const LocalBoundingBox*>(
                static_cast<ICollisionMesh*>(L::collisionMesh(object))->getBoundingBox(1)));    
            if (box->m_derivedDataDirty)                                              
                box->calcRadius();
            const float cap = *g_gravityCompSize;
            if (!(cap <= box->m_size.x) && !(cap <= box->m_size.y) && !(cap <= box->m_size.z))    
                self->m_gravityCompensateOnContact = 1;
        }
    }
    return m_gravityCompensateOnContact > 0;
#endif
}


 
 
void PhysicsNode::updateRotationalDragSimple(float radius, float factor)
/* RECON: different 33:31052 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled || m_isPlatformPhysics) return;
    const float k = (((((((((((radius))*((radius))))*((-3.1415927f))))*((m_drag))))*((factor))))/((m_mass)));
    Vec3 drag = vecScale(m_rotationalSpeed, k);
    accumulateVec3(m_rotationalAcceleration, drag);
    if (fabsf(m_rotationalAcceleration.x) < EPS) m_rotationalAcceleration.x = 0.0f;
    if (fabsf(m_rotationalAcceleration.y) < EPS) m_rotationalAcceleration.y = 0.0f;
    if (fabsf(m_rotationalAcceleration.z) < EPS) m_rotationalAcceleration.z = 0.0f;
#else
    if (!m_enabled || m_isPlatformPhysics)
        return;

    const float k = radius * radius * -3.1415927f * m_drag * factor / m_mass;         
    m_rotationalAcceleration.x += m_rotationalSpeed.x * k;                            
    m_rotationalAcceleration.y += m_rotationalSpeed.y * k;
    m_rotationalAcceleration.z += m_rotationalSpeed.z * k;
    snapSmall(m_rotationalAcceleration);
#endif
}

 
 
 
 
 
static inline float lengthOf(const Vec3& v) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline void scaleInPlace(Vec3& v, float s) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

static inline Vec3 negated(const Vec3& v) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    return Vec3(-v.x, -v.y, -v.z);
}

static inline float& element(Vec3& v, int i) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    return (&v.x)[i];
}

static inline void projectInPlace(Vec3& v, const float* axis) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    const float lengthSquared = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];
    if (fabsf(lengthSquared) <= 0.00000011920929f)
    {
        v.set(0.0f, 0.0f, 0.0f);
    }
    else
    {
        const float s = (v.x * axis[0] + v.y * axis[1] + v.z * axis[2]) / lengthSquared;
        const Vec3 projected(axis[0] * s, axis[1] * s, axis[2] * s);
        v.set(projected.x, projected.y, projected.z);
    }
}

static inline float largerOf(float a, float b) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    return a > b ? a : b;
}

static inline float smallerOf(float a, float b) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    return a > b ? b : a;
}

static inline void rotateInto(const Mat4& m, const Vec3& v, Vec3& out) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ {
    out.set(m.m[0] * v.x + m.m[4] * v.y + m.m[8] * v.z,
            m.m[1] * v.x + m.m[5] * v.y + m.m[9] * v.z,
            m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z);
}

static inline void addElements(Vec3& sum, const Vec3& v) // [CHOSEN, not recovered] helper and its name invented
/* RECON: unverified */ { // [CHOSEN, not recovered] body of an invented helper
    float* dst = &sum.x; // [CHOSEN, not recovered] body of an invented helper
    const float* src = &v.x; // [CHOSEN, not recovered] body of an invented helper
    dst[0] += src[0]; // [CHOSEN, not recovered] body of an invented helper
    dst[1] += src[1]; // [CHOSEN, not recovered] body of an invented helper
    dst[2] += src[2]; // [CHOSEN, not recovered] body of an invented helper
} // [CHOSEN, not recovered] body of an invented helper

void PhysicsNode::updatePositionalDragAdvanced(float areaZ, float areaY, float areaX,
                                                float velocityFactor)
{
#if DEDICATED && !defined(_MSC_VER)
    if (!m_enabled || m_isPlatformPhysics)
        return;

    const Mat4& transformation = getAbsoluteTransformation();
    const Vec3 relative = vecDifference(vecScale(m_positionalSpeed, velocityFactor),
                                        static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind());
    float scale = lengthOf(relative) * m_drag; // [CHOSEN, not recovered] call of an invented helper
    scale /= m_mass;

    Vec3 drag(0.0f, 0.0f, 0.0f);
    Vec3 part(relative);
    projectInPlace(part, transformation.m); // [CHOSEN, not recovered] call of an invented helper
    scaleInPlace(part, scale * areaX); // [CHOSEN, not recovered] call of an invented helper
    accumulateVec3(drag, part);

    part.set(relative.x, relative.y, relative.z);
    projectInPlace(part, transformation.m + 4); // [CHOSEN, not recovered] call of an invented helper
    scaleInPlace(part, scale * areaY); // [CHOSEN, not recovered] call of an invented helper
    accumulateVec3(drag, part);

    part.set(relative.x, relative.y, relative.z);
    projectInPlace(part, transformation.m + 8); // [CHOSEN, not recovered] call of an invented helper
    scaleInPlace(part, scale * areaZ); // [CHOSEN, not recovered] call of an invented helper
    accumulateVec3(drag, part);

    float updateRate = 30.0f; // [CHOSEN, not recovered] name and place of the constant guessed
    scaleInPlace(drag, 1.0f / updateRate); // [CHOSEN, not recovered] call of an invented helper
    if (element(m_positionalSpeed, 0) < 0.0f) // [CHOSEN, not recovered] call of an invented helper
        element(drag, 0) = largerOf(element(m_positionalSpeed, 0), element(drag, 0)); // [CHOSEN, not recovered] calls of invented helpers
    else
        element(drag, 0) = smallerOf(element(m_positionalSpeed, 0), element(drag, 0)); // [CHOSEN, not recovered] calls of invented helpers
    if (element(m_positionalSpeed, 1) < 0.0f) // [CHOSEN, not recovered] call of an invented helper
        element(drag, 1) = largerOf(element(m_positionalSpeed, 1), element(drag, 1)); // [CHOSEN, not recovered] calls of invented helpers
    else
        element(drag, 1) = smallerOf(element(m_positionalSpeed, 1), element(drag, 1)); // [CHOSEN, not recovered] calls of invented helpers
    if (element(m_positionalSpeed, 2) < 0.0f) // [CHOSEN, not recovered] call of an invented helper
        element(drag, 2) = largerOf(element(m_positionalSpeed, 2), element(drag, 2)); // [CHOSEN, not recovered] calls of invented helpers
    else
        element(drag, 2) = smallerOf(element(m_positionalSpeed, 2), element(drag, 2)); // [CHOSEN, not recovered] calls of invented helpers
    scaleInPlace(drag, updateRate); // [CHOSEN, not recovered] call of an invented helper

    if (m_object->hasCollisionLod(1) == true)
    {
        const LocalBoundingBox* const box =
            static_cast<ICollisionMesh*>(L::collisionMesh(m_object))->getBoundingBox(1);
        const Vec3 centre((box->m_max.x + box->m_min.x) * 0.5f,
                          0.0f,
                          (box->m_max.z + box->m_min.z) * 0.5f);
        Vec3 position;
        rotateInto(transformation, centre, position); // [CHOSEN, not recovered] call of an invented helper
        addAccelerationAtRelativePosition(position, negated(drag)); // [CHOSEN, not recovered] negated is an invented helper
    }
    else
    {
        addAccelerationAtRelativePosition(Vec3::getZero(), negated(drag)); // [CHOSEN, not recovered] negated is an invented helper
    }
#else
    if (!m_enabled || m_isPlatformPhysics)
        return;

    const Mat4& transformation = getAbsoluteTransformation();
    const Vec3 wind = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind();
    const Vec3 relativeVelocity(
        m_positionalSpeed.x * velocityFactor - wind.x,
        m_positionalSpeed.y * velocityFactor - wind.y,
        m_positionalSpeed.z * velocityFactor - wind.z
    );
    const float dragScale = sqrtf(relativeVelocity.x * relativeVelocity.x
                                + relativeVelocity.y * relativeVelocity.y
                                + relativeVelocity.z * relativeVelocity.z)
                          * m_drag / m_mass;

    const Vec3 axisX( transformation.m[0], transformation.m[1], transformation.m[2] );
    const Vec3 axisY( transformation.m[4], transformation.m[5], transformation.m[6] );
    const Vec3 axisZ( transformation.m[8], transformation.m[9], transformation.m[10] );
    const Vec3 projectedX = projectOntoAxis(relativeVelocity, axisX);
    const Vec3 projectedY = projectOntoAxis(relativeVelocity, axisY);
    const Vec3 projectedZ = projectOntoAxis(relativeVelocity, axisZ);

    Vec3 drag(
        projectedX.x * (dragScale * areaX)
            + projectedY.x * (dragScale * areaY)
            + projectedZ.x * (dragScale * areaZ),
        projectedX.y * (dragScale * areaX)
            + projectedY.y * (dragScale * areaY)
            + projectedZ.y * (dragScale * areaZ),
        projectedX.z * (dragScale * areaX)
            + projectedY.z * (dragScale * areaY)
            + projectedZ.z * (dragScale * areaZ)
    );
    drag.x *= 0.033333335f;
    drag.y *= 0.033333335f;
    drag.z *= 0.033333335f;
    drag.x = clipDragComponent(m_positionalSpeed.x, drag.x) * 30.0f;
    drag.y = clipDragComponent(m_positionalSpeed.y, drag.y) * 30.0f;
    drag.z = clipDragComponent(m_positionalSpeed.z, drag.z) * 30.0f;

    Vec3 applicationPosition = Vec3::getZero();
    if (m_object->hasCollisionLod(1))
    {
        ICollisionMesh* const collisionMesh = static_cast<ICollisionMesh*>(L::collisionMesh(m_object));
        const LocalBoundingBox* const box = collisionMesh->getBoundingBox(1);
        const Vec3 localCentre(
            (box->m_min.x + box->m_max.x) * 0.5f,
            0.0f,
            (box->m_min.z + box->m_max.z) * 0.5f
        );
        applicationPosition = rotateVector(transformation, localCentre);
    }

    const Vec3 acceleration( -drag.x, -drag.y, -drag.z );
    addAccelerationAtRelativePosition(applicationPosition, acceleration);
#endif
}

static inline float boxSizeX(LocalBoundingBox* box) /* RECON: unverified */ { if (box->m_derivedDataDirty) box->calcRadius(); return box->m_size.x; } // [CHOSEN, not recovered] invented helper, direct member load in listing
static inline float boxSizeY(LocalBoundingBox* box) /* RECON: unverified */ { if (box->m_derivedDataDirty) box->calcRadius(); return box->m_size.y; } // [CHOSEN, not recovered] invented helper, direct member load in listing
static inline float boxSizeZ(LocalBoundingBox* box) /* RECON: unverified */ { if (box->m_derivedDataDirty) box->calcRadius(); return box->m_size.z; } // [CHOSEN, not recovered] invented helper, direct member load in listing
static inline void setElements(Vec3& out, float x, float y, float z) /* RECON: unverified */ { float* dst = &out.x; dst[0] = x; dst[1] = y; dst[2] = z; } // [CHOSEN, not recovered] invented helper, stores in listing order
const Vec3& PhysicsNode::getInverseInertia() // [CHOSEN, not recovered] place in file, for register state only
{
    if (!m_inverseInertiaValid)
    {

    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(L::collisionMesh(m_object));
    if (mesh && !m_object->hasCollisionLod(1))
    {
        Debug(DEBUGTYPE_6, "Physics/PhysicsNode.cpp", 970, "")
            << "When calculation inertia there is no collision mesh for object "
            << L::objectTemplate(getObject())->getName();
    }

    if (mesh)
    {



        LocalBoundingBox* box = const_cast<LocalBoundingBox*>(
            static_cast<const LocalBoundingBox*>(mesh->getBoundingBox(1)));
        float sx = boxSizeX(box); // [CHOSEN, not recovered] call of an invented helper
        float sy = boxSizeY(box); // [CHOSEN, not recovered] call of an invented helper
        float sz = boxSizeZ(box); // [CHOSEN, not recovered] call of an invented helper
#if DEDICATED && !defined(_MSC_VER)
        sx *= sx; sy *= sy; sz *= sz; // [CHOSEN, not recovered] squares kept in same locals
        setElements(m_inverseInertia, 3.0f / (sy + sz), 3.0f / (sx + sz), 3.0f / (sx + sy)); // [CHOSEN, not recovered] invented helper call, operand order guessed
#else
        const float zz = sz * sz;
        const float xx = sx * sx;

        m_inverseInertia.x = 3.0f / (sy * sy + zz);
        m_inverseInertia.y = 3.0f / (zz + xx);
        m_inverseInertia.z = 3.0f / (sy * sy + xx);
#endif
        m_inverseInertiaValid = true;
    }
    }
    return m_inverseInertia;
}


void PhysicsNode::updateRotationalDragAdvanced(float areaZ, float areaY, float areaX,
                                                float velocityFactor)
{
#if DEDICATED && !defined(_MSC_VER)
    if (!m_enabled || m_isPlatformPhysics)
        return;

    const Mat4& transformation = getAbsoluteTransformation();
    float scale = velocityFactor * m_drag * lengthOf(m_rotationalSpeed); // [CHOSEN, not recovered] call of an invented helper
    scale /= m_mass;

    Vec3 part((&m_rotationalSpeed.x)[0], (&m_rotationalSpeed.x)[1], (&m_rotationalSpeed.x)[2]); // [CHOSEN, not recovered] element access form guessed
    projectInPlace(part, transformation.m); // [CHOSEN, not recovered] call of an invented helper
    Vec3 drag = vecScale(part, scale * (areaZ + areaY)); // [CHOSEN, not recovered] helper form guessed

    part.set(m_rotationalSpeed.x, m_rotationalSpeed.y, m_rotationalSpeed.z); // [CHOSEN, not recovered] copy form guessed
    projectInPlace(part, transformation.m + 4); // [CHOSEN, not recovered] call of an invented helper
    float sideScale = scale * (areaZ + areaX); // [CHOSEN, not recovered] variable and its name guessed
    addElements(drag, vecScale(part, sideScale)); // [CHOSEN, not recovered] calls of invented helpers

    part.set(m_rotationalSpeed.x, m_rotationalSpeed.y, m_rotationalSpeed.z); // [CHOSEN, not recovered] copy form guessed
    projectInPlace(part, transformation.m + 8); // [CHOSEN, not recovered] call of an invented helper
    sideScale = scale * (areaZ + areaX); // [CHOSEN, not recovered] variable and its name guessed
    addElements(drag, vecScale(part, sideScale)); // [CHOSEN, not recovered] calls of invented helpers

    float updateRate = 30.0f; // [CHOSEN, not recovered] name and place of the constant guessed
    scaleInPlace(drag, 1.0f / updateRate); // [CHOSEN, not recovered] call of an invented helper
    if (m_rotationalSpeed.x < 0.0f)
        drag.x = largerOf(m_rotationalSpeed.x, drag.x); // [CHOSEN, not recovered] call of an invented helper
    else
        drag.x = smallerOf(m_rotationalSpeed.x, drag.x); // [CHOSEN, not recovered] call of an invented helper
    if (m_rotationalSpeed.y < 0.0f)
        drag.y = largerOf(m_rotationalSpeed.y, drag.y); // [CHOSEN, not recovered] call of an invented helper
    else
        drag.y = smallerOf(m_rotationalSpeed.y, drag.y); // [CHOSEN, not recovered] call of an invented helper
    if (m_rotationalSpeed.z < 0.0f)
        drag.z = largerOf(m_rotationalSpeed.z, drag.z); // [CHOSEN, not recovered] call of an invented helper
    else
        drag.z = smallerOf(m_rotationalSpeed.z, drag.z); // [CHOSEN, not recovered] call of an invented helper
    scaleInPlace(drag, updateRate); // [CHOSEN, not recovered] call of an invented helper

    addElements(m_rotationalAcceleration, negated(drag)); // [CHOSEN, not recovered] calls of invented helpers
    if (fabsf(m_rotationalAcceleration.x) < EPS) m_rotationalAcceleration.x = 0.0f; // [CHOSEN, not recovered] tolerance value is unproven
    if (fabsf(m_rotationalAcceleration.y) < EPS) m_rotationalAcceleration.y = 0.0f; // [CHOSEN, not recovered] tolerance value is unproven
    if (fabsf(m_rotationalAcceleration.z) < EPS) m_rotationalAcceleration.z = 0.0f; // [CHOSEN, not recovered] tolerance value is unproven
#else
    if (!m_enabled || m_isPlatformPhysics)
        return;

    const Mat4& transformation = getAbsoluteTransformation();
    const Vec3 angularSpeed = m_rotationalSpeed;
    const float dragScale = sqrtf(angularSpeed.x * angularSpeed.x
                                + angularSpeed.y * angularSpeed.y
                                + angularSpeed.z * angularSpeed.z)
                          * m_drag / m_mass * velocityFactor;

    const Vec3 axisX( transformation.m[0], transformation.m[1], transformation.m[2] );
    const Vec3 axisY( transformation.m[4], transformation.m[5], transformation.m[6] );
    const Vec3 axisZ( transformation.m[8], transformation.m[9], transformation.m[10] );
    const Vec3 projectedX = projectOntoAxis(angularSpeed, axisX);
    const Vec3 projectedY = projectOntoAxis(angularSpeed, axisY);
    const Vec3 projectedZ = projectOntoAxis(angularSpeed, axisZ);

    const float xScale = dragScale * (areaZ + areaY);
    const float yzScale = dragScale * (areaZ + areaX);             
    Vec3 drag(
        projectedX.x * xScale + projectedY.x * yzScale + projectedZ.x * yzScale,
        projectedX.y * xScale + projectedY.y * yzScale + projectedZ.y * yzScale,
        projectedX.z * xScale + projectedY.z * yzScale + projectedZ.z * yzScale
    );
    drag.x *= 0.033333335f;
    drag.y *= 0.033333335f;
    drag.z *= 0.033333335f;
    drag.x = clipDragComponent(m_rotationalSpeed.x, drag.x) * 30.0f;
    drag.y = clipDragComponent(m_rotationalSpeed.y, drag.y) * 30.0f;
    drag.z = clipDragComponent(m_rotationalSpeed.z, drag.z) * 30.0f;

    m_rotationalAcceleration.x -= drag.x;
    m_rotationalAcceleration.y -= drag.y;
    m_rotationalAcceleration.z -= drag.z;
    snapSmall(m_rotationalAcceleration);
#endif
}

 
 
 
 
 
 
static inline float vectorComponent(const Vec3& value, int axis)
/* RECON: unverified */ {
    return axis == 0 ? value.x : axis == 1 ? value.y : value.z;
}

void PhysicsNode::updateRotationalPhysics(float dt)
/* RECON: different 33:13334 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled || m_isPlatformPhysics)
        return;

    const float accelerationSquared = (((((((m_rotationalAcceleration.y))*((m_rotationalAcceleration.y))))+((((m_rotationalAcceleration.x))*((m_rotationalAcceleration.x))))))+((((m_rotationalAcceleration.z))*((m_rotationalAcceleration.z)))));
    if (((accelerationSquared)>((1000000.0f))))
    {
        float root = sqrtf(accelerationSquared);
        if (((root)!=(root))) root = (sqrtf(((float)(accelerationSquared))));
        const float scale = (((1000.0f))/(root));
        m_rotationalAcceleration.y = ((float)((((m_rotationalAcceleration.y))*(scale))));
        m_rotationalAcceleration.x = ((float)((((m_rotationalAcceleration.x))*(scale))));
        m_rotationalAcceleration.z = ((float)((((m_rotationalAcceleration.z))*(scale))));
    }
    const Vec3& inverse = getInverseInertia();
    const float* const matrix = getAbsoluteTransformation().m;
    const float frictionSquared = (((((((m_rotationalFriction.x))*((m_rotationalFriction.x))))+((((m_rotationalFriction.y))*((m_rotationalFriction.y))))))+((((m_rotationalFriction.z))*((m_rotationalFriction.z)))));
    if (((frictionSquared)>((40000.0f))))
        zero(m_rotationalFriction);

    const float inertiaScale = (*g_inertiaScale);
    m_inertiaModifier.x = ((float)((((m_inertiaModifier.x))*(inertiaScale))));
    m_inertiaModifier.y = ((float)((((m_inertiaModifier.y))*(inertiaScale))));
    m_inertiaModifier.z = ((float)((((m_inertiaModifier.z))*(inertiaScale))));
    const Vec3 local = m_localAngularSpeed;
    Vec3 delta;
    for (int axis = 2; axis >= 0; --axis)
    {
        const Vec3 projected = projectAngularAxis((local.x), (local.y), (local.z),
                                                  matrix + axis * 4, axis == 2, false);
        const float scale = (((vectorComponent(inverse, axis)))/((vectorComponent(m_inertiaModifier, axis))));
        const float x = (((projected.x))*(scale));
        const float y = (((projected.y))*(scale));
        const float z = ((scale)*((projected.z)));
        if (axis == 2)
            delta = Vec3(((float)(x)), ((float)(y)), ((float)(z)));
        else
            delta = Vec3(((float)(((x)+((delta.x))))), ((float)(((y)+((delta.y))))),
                         ((float)(((z)+((delta.z))))));
    }
    addRotationalSpeed(delta);

     
     
    const float accelerationX = m_rotationalAcceleration.x;
    const float frictionX = m_rotationalFriction.x;
    for (int axis = 2; axis >= 0; --axis)
    {
        const float x = (((accelerationX))+((frictionX)));
        const float y = (((m_rotationalFriction.y))+((m_rotationalAcceleration.y)));
        const float z = (((m_rotationalFriction.z))+((m_rotationalAcceleration.z)));
        const Vec3 projected = projectAngularAxis(x, y, z, matrix + axis * 4, true, true);
        const float scale = (((((dt))*((vectorComponent(inverse, axis)))))/((vectorComponent(m_inertiaModifier, axis))));
        const float dx = (((projected.x))*(scale));
        const float dy = (((projected.y))*(scale));
        const float dz = ((scale)*((projected.z)));
        if (axis == 2)
            delta = Vec3(((float)(dx)), ((float)(dy)), ((float)(dz)));
        else
            delta = Vec3(((float)(((dx)+((delta.x))))), ((float)(((dy)+((delta.y))))),
                         ((float)(((dz)+((delta.z))))));
    }
    const float unscale = (((1))/((*g_inertiaScale)));
    m_inertiaModifier.x = ((float)((((m_inertiaModifier.x))*(unscale))));
    m_inertiaModifier.y = ((float)((((m_inertiaModifier.y))*(unscale))));
    m_inertiaModifier.z = ((float)((((m_inertiaModifier.z))*(unscale))));
    const Vec3 previous = m_rotationalSpeed;
    addRotationalSpeed(delta);

    float damping = *g_rotDamping;
    if ((((m_underWater))>((0.050000001f))))
    {
        const unsigned cid = L::objectTemplate(m_object)->getClassID();
        bool heavy = false;
        if (cid == CID_SimpleObjectTemplate)
            heavy = (((static_cast<const SimpleObjectTemplate*>(
                L::objectTemplate(m_object))->m_floaterMod))>((0.0099999998f)));
        else if (cid == CID_ParticleTemplate)
            heavy = (((static_cast<const ParticleTemplate*>(
                L::objectTemplate(m_object))->m_floaterMod))>((0.0099999998f)));
        if (heavy) damping = *g_rotDampingWater;
    }
    const float sx = (((m_rotationalSpeed.x))*((damping)));
    const float sy = (((m_rotationalSpeed.y))*((damping)));
    const float sz = (((m_rotationalSpeed.z))*((damping)));
    m_rotationalSpeed = Vec3(((float)(sx)), ((float)(sy)), ((float)(sz)));
    m_angularIntegrationVelocity = Vec3(
        ((float)(((((sx)+((previous.x))))*((0.5f))))),
        ((float)(((((sy)+((previous.y))))*((0.5f))))),
        ((float)((((0.5f))*((((previous.z))+(sz)))))));
    snapSmall(m_angularIntegrationVelocity);

    const float x = (m_angularIntegrationVelocity.x);
    const float squared = (((((((m_angularIntegrationVelocity.y))*((m_angularIntegrationVelocity.y))))+(((x)*(x)))))+((((m_angularIntegrationVelocity.z))*((m_angularIntegrationVelocity.z)))));
    if (((squared)>((0.0000010000001f))))
    {
        float root = sqrtf(squared);
        if (((root)!=(root))) root = (sqrtf(((float)(squared))));
        const float inverseRoot = (((1))/(root));
        const Vec3 axis(((float)(((x)*(inverseRoot)))),
                           ((float)((((m_angularIntegrationVelocity.y))*(inverseRoot)))),
                           ((float)(((inverseRoot)*((m_angularIntegrationVelocity.z))))));
        const float length = ((float)(root));  
        Mat4& transform = const_cast<Mat4&>(getAbsoluteTransformation());
        const float angle = (((((length))*((dt))))*((57.295776f)));
        const float degrees = ((float)(angle));
        if ((((std::fabs(degrees)))>((1.19209290e-7f))))
        {
            Mat4 rotation = Mat4::getIdentity();
            setRotateAboutLine(rotation, degrees, axis);
            const Mat4 before = transform;
            transform.rotMult(before, rotation);
        }
        setAbsoluteTransformation(transform);
    }
    zero(m_rotationalAcceleration);
    zero(m_rotationalFriction);
    m_dwordF4 = 0;
#else
    if (!m_enabled || m_isPlatformPhysics)                                            
        return;

     
    const float accSq = m_rotationalAcceleration.y * m_rotationalAcceleration.y
                      + m_rotationalAcceleration.x * m_rotationalAcceleration.x
                      + m_rotationalAcceleration.z * m_rotationalAcceleration.z;
    if (accSq > 1000000.0f)
    {
        const float s = 1000.0f / sqrtf(accSq);
        m_rotationalAcceleration.x *= s;
        m_rotationalAcceleration.y *= s;
        m_rotationalAcceleration.z *= s;
    }

    const Vec3& invInertia = getInverseInertia();                                     
    const float* const m = getAbsoluteTransformation().m;                             

    if (m_rotationalFriction.x * m_rotationalFriction.x
      + m_rotationalFriction.y * m_rotationalFriction.y
      + m_rotationalFriction.z * m_rotationalFriction.z > 40000.0f)                   
    {
        m_rotationalFriction.x = 0.0f;
        m_rotationalFriction.y = 0.0f;
        m_rotationalFriction.z = 0.0f;
    }

     
    m_inertiaModifier.x *= *g_inertiaScale;                                           
    m_inertiaModifier.y *= *g_inertiaScale;
    m_inertiaModifier.z *= *g_inertiaScale;

     
    const Vec3 pz = projectOntoAxis(m_localAngularSpeed, m + 8);                      
    const float kz = invInertia.z / m_inertiaModifier.z;
    Vec3 delta;
    delta.x = pz.x * kz; delta.y = pz.y * kz; delta.z = pz.z * kz;

    const Vec3 py = projectOntoAxis(m_localAngularSpeed, m + 4);                      
    const float ky = invInertia.y / m_inertiaModifier.y;
    delta.x += py.x * ky; delta.y += py.y * ky; delta.z += py.z * ky;

    const Vec3 px = projectOntoAxis(m_localAngularSpeed, m);                          
    const float kx = invInertia.x / m_inertiaModifier.x;
    delta.x += px.x * kx; delta.y += px.y * kx; delta.z += px.z * kx;

    addRotationalSpeed(delta);                                                        

     
    Vec3 force;
    force.x = m_rotationalAcceleration.x + m_rotationalFriction.x;
    force.y = m_rotationalFriction.y + m_rotationalAcceleration.y;
    force.z = m_rotationalFriction.z + m_rotationalAcceleration.z;

    const Vec3 fz = projectOntoAxis(force, m + 8);
    const float dz = dt * invInertia.z / m_inertiaModifier.z;
    Vec3 delta2;
    delta2.x = fz.x * dz; delta2.y = fz.y * dz; delta2.z = fz.z * dz;

    const Vec3 fy = projectOntoAxis(force, m + 4);
    const float dy = dt * invInertia.y / m_inertiaModifier.y;
    delta2.x += fy.x * dy; delta2.y += fy.y * dy; delta2.z += fy.z * dy;

    const Vec3 fx = projectOntoAxis(force, m);
    const float dx = dt * invInertia.x / m_inertiaModifier.x;
    delta2.x += fx.x * dx; delta2.y += fx.y * dx; delta2.z += fx.z * dx;

     
    const float unscale = 1.0f / *g_inertiaScale;
    m_inertiaModifier.x *= unscale;
    m_inertiaModifier.y *= unscale;
    m_inertiaModifier.z *= unscale;

    const Vec3 previous = m_rotationalSpeed;                                          
    addRotationalSpeed(delta2);

     
    float damping = *g_rotDamping;                                                    
    if (m_underWater > 0.050000001f)                                                  
    {
        bool heavy = false;
        const IObjectTemplate* t = L::objectTemplate(m_object);                       
        const unsigned int cid = t->getClassID();                                     
        if (cid == CID_SimpleObjectTemplate)
            heavy = static_cast<const SimpleObjectTemplate*>(t)->m_floaterMod > 0.0099999998f;    
        else if (cid == CID_ParticleTemplate)
            heavy = static_cast<const ParticleTemplate*>(t)->m_floaterMod > 0.0099999998f;        
        if (heavy)
            damping = *g_rotDampingWater;                                             
    }
    m_rotationalSpeed.x *= damping;
    m_rotationalSpeed.y *= damping;
    m_rotationalSpeed.z *= damping;

     
    m_angularIntegrationVelocity.x = (m_rotationalSpeed.x + previous.x) * 0.5f;       
    m_angularIntegrationVelocity.y = (m_rotationalSpeed.y + previous.y) * 0.5f;
    m_angularIntegrationVelocity.z = 0.5f * (m_rotationalSpeed.z + previous.z);
    snapSmall(m_angularIntegrationVelocity);

     
    const float wSq = m_angularIntegrationVelocity.y * m_angularIntegrationVelocity.y
                    + m_angularIntegrationVelocity.x * m_angularIntegrationVelocity.x
                    + m_angularIntegrationVelocity.z * m_angularIntegrationVelocity.z;
    if (wSq > 0.0000010000001f)
    {
        const float w = sqrtf(wSq);
        const float inv = 1.0f / w;
        Vec3 axis;
        axis.x = m_angularIntegrationVelocity.x * inv;
        axis.y = m_angularIntegrationVelocity.y * inv;
        axis.z = inv * m_angularIntegrationVelocity.z;

         
        Mat4& transform = const_cast<Mat4&>(getAbsoluteTransformation());
        const float degrees = w * dt * 57.295776f;
        if (fabsf(degrees) > 1.19209290e-7f)
        {
            Mat4 rotation = Mat4::getIdentity();
            setRotateAboutLine(rotation, degrees, axis);
            const Mat4 before = transform;
            transform.rotMult(before, rotation);
        }
        setAbsoluteTransformation(transform);                                         
    }

     
    m_rotationalAcceleration.x = 0.0f; m_rotationalAcceleration.y = 0.0f; m_rotationalAcceleration.z = 0.0f;
    m_rotationalFriction.x = 0.0f;     m_rotationalFriction.y = 0.0f;     m_rotationalFriction.z = 0.0f;
    m_dwordF4 = 0;                                                                    
#endif
}

}  
}  
}  
