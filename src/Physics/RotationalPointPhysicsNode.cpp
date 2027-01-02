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

static inline Vec3 operator+(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] invented local helper operator
/* RECON: unverified */ { // [CHOSEN, not recovered] invented local helper operator
    return Vec3(a.x + b.x, a.y + b.y, a.z + b.z); // [CHOSEN, not recovered] operand order chosen from the loads
} // [CHOSEN, not recovered] invented local helper operator

static inline void operator*=(Vec3& v, float s) // [CHOSEN, not recovered] invented local helper operator
/* RECON: unverified */ { // [CHOSEN, not recovered] invented local helper operator
    v.x *= s; // [CHOSEN, not recovered] invented local helper operator
    v.y *= s; // [CHOSEN, not recovered] invented local helper operator
    v.z *= s; // [CHOSEN, not recovered] invented local helper operator
} // [CHOSEN, not recovered] invented local helper operator

static inline float lengthSquared(const Vec3& v) // [CHOSEN, not recovered] invented local helper, name guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] invented local helper, name guessed
    return v.x * v.x + v.y * v.y + v.z * v.z; // [CHOSEN, not recovered] term order chosen from the loads
} // [CHOSEN, not recovered] invented local helper, name guessed

static inline void copyVector(Vec3& v, const Vec3& source) // [CHOSEN, not recovered] invented local helper, name guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] invented local helper, name guessed
    float* p = &v.x; // [CHOSEN, not recovered] invented local helper, name guessed
    p[0] = source.x; // [CHOSEN, not recovered] invented local helper, name guessed
    p[1] = source.y; // [CHOSEN, not recovered] invented local helper, name guessed
    p[2] = source.z; // [CHOSEN, not recovered] invented local helper, name guessed
} // [CHOSEN, not recovered] invented local helper, name guessed

static inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented local helper, name guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] invented local helper, name guessed
    row[0] = x; // [CHOSEN, not recovered] invented local helper, name guessed
    row[1] = y; // [CHOSEN, not recovered] invented local helper, name guessed
    row[2] = z; // [CHOSEN, not recovered] invented local helper, name guessed
    row[3] = w; // [CHOSEN, not recovered] invented local helper, name guessed
} // [CHOSEN, not recovered] invented local helper, name guessed

struct RowMatrix // [CHOSEN, not recovered] stands for Mat4 with constructors
{ // [CHOSEN, not recovered] stands for Mat4 with constructors
    Vec4 rows[4]; // [CHOSEN, not recovered] zeroed rows shown by the loops
    RowMatrix() // [CHOSEN, not recovered] identity constructor, form guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] identity constructor, form guessed
        rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; // [CHOSEN, not recovered] identity constructor, form guessed
    } // [CHOSEN, not recovered] identity constructor, form guessed
    RowMatrix(const Mat4& source) // [CHOSEN, not recovered] copy by rows, form guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] copy by rows, form guessed
        setRow(&rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] row copy by invented helper
        setRow(&rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] row copy by invented helper
        setRow(&rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] row copy by invented helper
        setRow(&rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] row copy by invented helper
    } // [CHOSEN, not recovered] copy by rows, form guessed
}; // [CHOSEN, not recovered] stands for Mat4 with constructors

typedef Mat4& (*RotateAboutLine)(Mat4&, float, const Vec3&); // [CHOSEN, not recovered] Mat4.h declares void, listing suggests Mat4&

 
 
 
 
void RotationalPointPhysicsNode::updateRotationalPhysics(float dt)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    const float accelerationSquared = lengthSquared(m_rotationalAcceleration); // [CHOSEN, not recovered] call of invented local helper
    if (accelerationSquared > 1000000.0f) // [CHOSEN, not recovered] constant kept from the earlier source
        m_rotationalAcceleration *= 1000.0f / sqrtf(accelerationSquared); // [CHOSEN, not recovered] call of invented local operator
    const float scale = dt / (0.66666669f * m_mass * 0.1f * 0.1f); // [CHOSEN, not recovered] constants kept from the earlier source
    Vec3 delta = (m_rotationalAcceleration + m_rotationalFriction) * scale; // [CHOSEN, not recovered] call of invented local operator
    if (lengthSquared(delta) > 1000000.0f) // [CHOSEN, not recovered] call of invented local helper
        delta.set(0.0f, 0.0f, 0.0f);
    const Vec3& current = m_rotationalSpeed; // [CHOSEN, not recovered] reference chosen from the early address
    const Vec3 previous(m_rotationalSpeed.x, m_rotationalSpeed.y, m_rotationalSpeed.z); // [CHOSEN, not recovered] component form chosen from the loads
    addRotationalSpeed(delta);
    copyVector(m_angularIntegrationVelocity, (previous + current) * 0.5f); // [CHOSEN, not recovered] invented helper and operator, constant kept
    if (fabsf(m_angularIntegrationVelocity.x) < EPS) m_angularIntegrationVelocity.x = 0.0f; // [CHOSEN, not recovered] snap tolerance value not proven
    if (fabsf(m_angularIntegrationVelocity.y) < EPS) m_angularIntegrationVelocity.y = 0.0f; // [CHOSEN, not recovered] snap tolerance value not proven
    if (fabsf(m_angularIntegrationVelocity.z) < EPS) m_angularIntegrationVelocity.z = 0.0f; // [CHOSEN, not recovered] snap tolerance value not proven
    const float speedSquared = lengthSquared(m_angularIntegrationVelocity); // [CHOSEN, not recovered] call of invented local helper
    if (speedSquared > 0.0000010000001f) // [CHOSEN, not recovered] constant kept from the earlier source
    {
        const float speed = sqrtf(speedSquared);
        const Vec3& axis = m_angularIntegrationVelocity / speed; // [CHOSEN, not recovered] bound reference chosen from the early address
        Mat4& transformation = const_cast<Mat4&>(getAbsoluteTransformation());
        const float degrees = speed * dt * 57.295776f; // [CHOSEN, not recovered] constant kept from the earlier source
        if (fabsf(degrees) > 1.19209290e-7f) // [CHOSEN, not recovered] constant kept from the earlier source
        {
            RowMatrix rotation; // [CHOSEN, not recovered] local type stands for Mat4
            reinterpret_cast<RotateAboutLine>(setRotateAboutLine)(reinterpret_cast<Mat4&>(rotation), degrees, axis); // [CHOSEN, not recovered] casts for returned Mat4& and local type
            RowMatrix before(transformation); // [CHOSEN, not recovered] local type stands for Mat4
            transformation.rotMult(reinterpret_cast<Mat4&>(before), reinterpret_cast<Mat4&>(rotation)); // [CHOSEN, not recovered] cast of the local type
        }
        setAbsoluteTransformation(transformation);
    }
    clear(m_rotationalAcceleration); // [CHOSEN, not recovered] call of invented local helper
    clear(m_rotationalFriction); // [CHOSEN, not recovered] call of invented local helper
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

void RotationalPointPhysicsNode::updatePhysics(float dt) // [CHOSEN, not recovered] moved here only for register state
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

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:3578 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
