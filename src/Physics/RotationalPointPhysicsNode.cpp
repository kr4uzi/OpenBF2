/* RECON: partial 33:3573 */ #line 1 "Physics/RotationalPointPhysicsNode.cpp"
 
#include <iostream>
#include "RotationalPointPhysicsNode.h"
#include "../Platform/X87Compat.h"

#include <math.h>

#include "BasicPhysicsSystem.h"
#include "../Core/Debug.h"
#include "../Core/Ids.h"
#include "../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace world {

static const float EPS = 0.000001f;

static inline void snapSmall(Vec3& v)
/* RECON: unverified */ {
    if (fabsf(v.x) < EPS) v.x = 0.0f;
    if (fabsf(v.y) < EPS) v.y = 0.0f;
    if (fabsf(v.z) < EPS) v.z = 0.0f;
}

static inline void zero(Vec3& v) /* RECON: unverified */ { v.x = v.y = v.z = 0.0f; }

static inline void assign(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline void clear(Vec3& v)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    float* p = &v.x;
    p[0] = 0.0f;
    p[1] = 0.0f;
    p[2] = 0.0f;
}

static inline IPhysicsSystem* physicsSystem()
/* RECON: unverified */ {
    return static_cast<IPhysicsSystem*>(basicPhysicsSystem);
}

static inline Vec3 operator-(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 operator*(const Vec3& v, float s)
/* RECON: unverified */ {
    return Vec3(v.x * s, v.y * s, v.z * s);
}

static inline Vec3 operator/(const Vec3& v, float s)
/* RECON: unverified */ {
    const float inv = 1.0f / s;
    return Vec3(v.x * inv, v.y * inv, v.z * inv);
}

static inline void operator+=(Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
}

static inline void operator-=(Vec3& a, const Vec3& b)  // [CHOSEN, not recovered] invented local helper operator
/* RECON: unverified */ {
    float* p = &a.x;
    p[0] -= b.x;
    p[1] -= b.y;
    p[2] -= b.z;
}

static inline float lerp(float a, float b, float t)
/* RECON: unverified */ {
    return (1.0f - t) * a + t * b;
}

 
 
RotationalPointPhysicsNode::RotationalPointPhysicsNode()
    : m_refCount(1), m_dwordD0(0)
/* RECON: different 33:18293 33:30779 */ {
    setIsAwake();
}

RotationalPointPhysicsNode::~RotationalPointPhysicsNode() {}

void RotationalPointPhysicsNode::addRef()  { ++m_refCount; }
int  RotationalPointPhysicsNode::getRef()  { return m_refCount; }
int  RotationalPointPhysicsNode::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

void* RotationalPointPhysicsNode::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)         return const_cast<RotationalPointPhysicsNode*>(this);
    if (iid == IID_IPhysicsNode)  return const_cast<RotationalPointPhysicsNode*>(this);
    return 0;
}

const Vec3& RotationalPointPhysicsNode::getRotationalSpeed() const { return m_rotationalSpeed; }

void RotationalPointPhysicsNode::addRotationalSpeed(const Vec3& v)
/* RECON: different 33:15723 */ {
    m_rotationalSpeed += v;
    if (fabsf(m_rotationalSpeed.x) < EPS) m_rotationalSpeed.x = 0.0f;
    if (fabsf(m_rotationalSpeed.y) < EPS) m_rotationalSpeed.y = 0.0f;
    if (fabsf(m_rotationalSpeed.z) < EPS) m_rotationalSpeed.z = 0.0f;
}

void RotationalPointPhysicsNode::setRotationalSpeed(const Vec3& v)
{
    assign(m_rotationalSpeed, v.x, v.y, v.z);
    if (fabsf(m_rotationalSpeed.x) < EPS) m_rotationalSpeed.x = 0.0f;
    if (fabsf(m_rotationalSpeed.y) < EPS) m_rotationalSpeed.y = 0.0f;
    if (fabsf(m_rotationalSpeed.z) < EPS) m_rotationalSpeed.z = 0.0f;
}

void RotationalPointPhysicsNode::setRotationalAcceleration(const Vec3& v)
{
    assign(m_rotationalAcceleration, v.x, v.y, v.z);
    if (fabsf(m_rotationalAcceleration.x) < EPS) m_rotationalAcceleration.x = 0.0f;
    if (fabsf(m_rotationalAcceleration.y) < EPS) m_rotationalAcceleration.y = 0.0f;
    if (fabsf(m_rotationalAcceleration.z) < EPS) m_rotationalAcceleration.z = 0.0f;
}

void RotationalPointPhysicsNode::setPositionalFriction(const Vec3& v)
{
    assign(m_positionalFriction, v.x, v.y, v.z);
    if (fabsf(m_positionalFriction.x) < EPS) m_positionalFriction.x = 0.0f;
    if (fabsf(m_positionalFriction.y) < EPS) m_positionalFriction.y = 0.0f;
    if (fabsf(m_positionalFriction.z) < EPS) m_positionalFriction.z = 0.0f;
}

void RotationalPointPhysicsNode::setRotationalFriction(const Vec3& v)
{
    assign(m_rotationalFriction, v.x, v.y, v.z);
    if (fabsf(m_rotationalFriction.x) < EPS) m_rotationalFriction.x = 0.0f;
    if (fabsf(m_rotationalFriction.y) < EPS) m_rotationalFriction.y = 0.0f;
    if (fabsf(m_rotationalFriction.z) < EPS) m_rotationalFriction.z = 0.0f;
}

const Vec3& RotationalPointPhysicsNode::getRotationalAcceleration() const { return m_rotationalAcceleration; }
const Vec3& RotationalPointPhysicsNode::getPositionalFriction() const     { return m_positionalFriction; }
const Vec3& RotationalPointPhysicsNode::getRotationalFriction() const     { return m_rotationalFriction; }

 
void RotationalPointPhysicsNode::updatePhysics(float dt)
/* RECON: different 33:49634 */ {
    if (!m_enabled)
        return;
    if (m_drag > 0.0f)
    {
        if (m_mass < 0.0000099999997f)
            Debug(DEBUGTYPE_6, "Physics/RotationalPointPhysicsNode.cpp", 58)
                << "Mass 0 when calculating drag.";
        const float radius = getBoundingRadius();      
        float u = m_underWater / radius;
        if (u > 1.0f)
            u = 1.0f;
        updatePositionalDragSimple(radius, u * 25.0f + (1.0f - u));
    }
    PointPhysicsNode::updatePositionalPhysics(dt);
    updateRotationalPhysics(dt);
#if DEDICATED && !defined(_MSC_VER)
     
    const __typeof__((physicsSystem()->getGravity())) gravity = (physicsSystem()->getGravity());
    m_positionalAcceleration.y = ((float)(((((gravity)*((m_gravityModifier))))+((m_positionalAcceleration.y)))));
#else
    m_positionalAcceleration.y = physicsSystem()->getGravity() * m_gravityModifier
                               + m_positionalAcceleration.y;
#endif
}

void RotationalPointPhysicsNode::reset(bool full)
{
    PointPhysicsNode::reset(full);
    clear(m_rotationalSpeed);
    clear(m_angularIntegrationVelocity);
    clear(m_rotationalAcceleration);
    clear(m_positionalFriction);
    clear(m_rotationalFriction);
    m_dwordD0 = 0;
}
void RotationalPointPhysicsNode::updatePositionalDragSimple(float radius, float dragMod)
{
    if (!m_enabled)
        return;
    const Vec3 relative = m_positionalSpeed * dragMod - physicsSystem()->getWind();
    m_positionalAcceleration -=
        relative * 3.1415927f * radius * radius * m_drag / m_mass;
}

 
void RotationalPointPhysicsNode::updateRotationalDragSimple(float radius, float dragMod)
{
    if (!m_enabled)
        return;
    m_rotationalAcceleration -= m_rotationalSpeed * (3.1415927f * radius * radius * m_drag * dragMod) / m_mass;
}

 
 
void RotationalPointPhysicsNode::setCenterOfCollisionOffset(const Vec3& v)
/* RECON: different 33:40305 */ {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    Vec3& offset = m_centerOfCollisionOffset;
    offset.x = x;
    offset.y = y;
    offset.z = z;
}

 
const Vec3& RotationalPointPhysicsNode::getCenterOfCollisionOffset() const   { return m_centerOfCollisionOffset; }

 
 
 
 
void RotationalPointPhysicsNode::updateRotationalPhysics(float dt)
/* RECON: different 33:50053 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    const float accelerationSquared = (((((((m_rotationalAcceleration.y))*((m_rotationalAcceleration.y))))+((((m_rotationalAcceleration.x))*((m_rotationalAcceleration.x))))))+((((m_rotationalAcceleration.z))*((m_rotationalAcceleration.z)))));
    if (((accelerationSquared)>((1000000.0f))))
    {
        float root = sqrtf(accelerationSquared);
        if (((root)!=(root))) root = (sqrtf(((float)(accelerationSquared))));
        const float scale = (((1000.0f))/(root));
        m_rotationalAcceleration.y = ((float)((((m_rotationalAcceleration.y))*(scale))));
        m_rotationalAcceleration.z = ((float)((((m_rotationalAcceleration.z))*(scale))));
        m_rotationalAcceleration.x = ((float)((((m_rotationalAcceleration.x))*(scale))));
    }
    const float inertia = (((((((0.66666669f))*((m_mass))))*((0.1f))))*((0.1f)));
    const float scale = (((dt))/(inertia));
    const float dx = (((((m_rotationalAcceleration.x))+((m_rotationalFriction.x))))*(scale));
    const float dy = (((((m_rotationalFriction.y))+((m_rotationalAcceleration.y))))*(scale));
    const float dz = (((((m_rotationalFriction.z))+((m_rotationalAcceleration.z))))*(scale));
    Vec3 delta(((float)(dx)), ((float)(dy)), ((float)(dz)));
    const float deltaSquared = ((((dz)*(dz)))+(((((dy)*(dy)))+(((dx)*(dx))))));
    if (((deltaSquared)>((1000000.0f)))) zero(delta);
    const Vec3 previous = m_rotationalSpeed;
    addRotationalSpeed(delta);
    m_angularIntegrationVelocity = Vec3(
        ((float)((((((m_rotationalSpeed.x))+((previous.x))))*((0.5f))))),
        ((float)((((((m_rotationalSpeed.y))+((previous.y))))*((0.5f))))),
        ((float)((((0.5f))*((((m_rotationalSpeed.z))+((previous.z))))))));
    snapSmall(m_angularIntegrationVelocity);
    const float x = (m_angularIntegrationVelocity.x);
    const float squared = (((((((m_angularIntegrationVelocity.y))*((m_angularIntegrationVelocity.y))))+(((x)*(x)))))+((((m_angularIntegrationVelocity.z))*((m_angularIntegrationVelocity.z)))));
    if (((squared)>((0.0000010000001f))))
    {
        float root = sqrtf(squared);
        if (((root)!=(root))) root = (sqrtf(((float)(squared))));
        const float inverse = (((1))/(root));
        const Vec3 axis(((float)(((x)*(inverse)))),
                           ((float)((((m_angularIntegrationVelocity.y))*(inverse)))),
                           ((float)(((inverse)*((m_angularIntegrationVelocity.z))))));
        const float speed = ((float)(root));
        Mat4& transformation = const_cast<Mat4&>(getAbsoluteTransformation());
        const float degrees = ((float)((((((speed))*((dt))))*((57.295776f)))));
        if (fabsf(degrees) > 1.19209290e-7f)
        {
            Mat4 rotation = Mat4::getIdentity();
            setRotateAboutLine(rotation, degrees, axis);
            const Mat4 before = transformation;
            transformation.rotMult(before, rotation);
        }
        setAbsoluteTransformation(transformation);
    }
    zero(m_rotationalAcceleration);
    zero(m_rotationalFriction);
    m_dwordD0 = 0;
#else
    if (!m_enabled)
        return;

    const float accelerationSq = m_rotationalAcceleration.y * m_rotationalAcceleration.y
                               + m_rotationalAcceleration.x * m_rotationalAcceleration.x
                               + m_rotationalAcceleration.z * m_rotationalAcceleration.z;
    if (accelerationSq > 1000000.0f)
    {
        const float scale = 1000.0f / sqrtf(accelerationSq);
        m_rotationalAcceleration.x *= scale;
        m_rotationalAcceleration.y *= scale;
        m_rotationalAcceleration.z *= scale;
    }

    Vec3 delta;
    const float inertia = (0.66666669f * m_mass) * 0.1f * 0.1f;
    const float scale = dt / inertia;
    delta.x = (m_rotationalAcceleration.x + m_rotationalFriction.x) * scale;
    delta.y = (m_rotationalAcceleration.y + m_rotationalFriction.y) * scale;
    delta.z = (m_rotationalAcceleration.z + m_rotationalFriction.z) * scale;

    if (delta.z * delta.z + delta.y * delta.y + delta.x * delta.x > 1000000.0f)
        zero(delta);

    const Vec3 previous = m_rotationalSpeed;
    addRotationalSpeed(delta);

    m_angularIntegrationVelocity.x = (m_rotationalSpeed.x + previous.x) * 0.5f;
    m_angularIntegrationVelocity.y = (m_rotationalSpeed.y + previous.y) * 0.5f;
    m_angularIntegrationVelocity.z = (m_rotationalSpeed.z + previous.z) * 0.5f;
    snapSmall(m_angularIntegrationVelocity);

    const float angularSpeedSq =
        m_angularIntegrationVelocity.y * m_angularIntegrationVelocity.y
      + m_angularIntegrationVelocity.x * m_angularIntegrationVelocity.x
      + m_angularIntegrationVelocity.z * m_angularIntegrationVelocity.z;
    if (angularSpeedSq > 0.0000010000001f)
    {
        const float angularSpeed = sqrtf(angularSpeedSq);
        const float inverseAngularSpeed = 1.0f / angularSpeed;
        Vec3 axis;
        axis.x = m_angularIntegrationVelocity.x * inverseAngularSpeed;
        axis.y = m_angularIntegrationVelocity.y * inverseAngularSpeed;
        axis.z = m_angularIntegrationVelocity.z * inverseAngularSpeed;

        Mat4& transformation = const_cast<Mat4&>(getAbsoluteTransformation());
        const float degrees = angularSpeed * dt * 57.295776f;
        if (fabsf(degrees) > 1.19209290e-7f)
        {
            Mat4 rotation = Mat4::getIdentity();
            setRotateAboutLine(rotation, degrees, axis);
            const Mat4 before = transformation;
            transformation.rotMult(before, rotation);
        }
        setAbsoluteTransformation(transformation);
    }

    zero(m_rotationalAcceleration);
    zero(m_rotationalFriction);
    m_dwordD0 = 0;
#endif
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:3578 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
