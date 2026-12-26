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

static inline void clear(Vec3& v)
/* RECON: unverified */ {
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}

static inline IPhysicsSystem* physicsSystem()
/* RECON: unverified */ {
    return static_cast<IPhysicsSystem*>(basicPhysicsSystem);
}

 
 
RotationalPointPhysicsNode::RotationalPointPhysicsNode()
/* RECON: different 33:18293 33:30779 */ {
    m_refCount = 1;
    zero(m_rotationalSpeed);
    zero(m_angularIntegrationVelocity);
    zero(m_rotationalAcceleration);
    zero(m_positionalFriction);
    zero(m_rotationalFriction);
    m_dwordD0 = 0;
    zero(m_centerOfCollisionOffset);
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

void RotationalPointPhysicsNode::setRotationalSpeed(const Vec3& v)
/* RECON: different 33:63093 */ {
    m_rotationalSpeed = v;
    snapSmall(m_rotationalSpeed);
}

void RotationalPointPhysicsNode::addRotationalSpeed(const Vec3& v)
/* RECON: different 33:15723 */ {
    m_rotationalSpeed.x += v.x; m_rotationalSpeed.y += v.y; m_rotationalSpeed.z += v.z;
    snapSmall(m_rotationalSpeed);
}

void RotationalPointPhysicsNode::setRotationalAcceleration(const Vec3& v)
/* RECON: different 33:27824 */ {
    m_rotationalAcceleration = v;
    snapSmall(m_rotationalAcceleration);
}

void RotationalPointPhysicsNode::setPositionalFriction(const Vec3& v)
/* RECON: different 33:52056 */ {
    m_positionalFriction = v;
    snapSmall(m_positionalFriction);
}

void RotationalPointPhysicsNode::setRotationalFriction(const Vec3& v)
/* RECON: different 33:64072 */ {
    m_rotationalFriction = v;
    snapSmall(m_rotationalFriction);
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
            Debug(DEBUGTYPE_6, "Physics/RotationalPointPhysicsNode.cpp", 58, __FUNCTION__)
                << "Mass 0 when calculating drag.";
        const float radius = getBoundingRadius();      
#if DEDICATED && !defined(_MSC_VER)
         
        
        float u = (((m_underWater))/((radius)));
        if (((u)>((1)))) u = (1);
        const float dragMod = ((float)((((((1))-(u)))+(((u)*((25.0f)))))));
#else
        float u = m_underWater / radius;
        if (u > 1.0f)
            u = 1.0f;
        const float dragMod = 1.0f - u + u * 25.0f;
#endif
        updatePositionalDragSimple(radius, dragMod);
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

void RotationalPointPhysicsNode::setCenterOfCollisionOffset(const Vec3& v)
/* RECON: different 33:40305 */ {
    const Vec3 copy(v.x, v.y, v.z);
    Vec3& offset = m_centerOfCollisionOffset;
    offset = copy;
}
const Vec3& RotationalPointPhysicsNode::getCenterOfCollisionOffset() const   { return m_centerOfCollisionOffset; }

 
void RotationalPointPhysicsNode::reset(bool full)
/* RECON: different 33:19407 */ {
    PointPhysicsNode::reset(full);
    clear(m_rotationalSpeed);
    clear(m_angularIntegrationVelocity);
    clear(m_rotationalAcceleration);
    clear(m_positionalFriction);
    clear(m_rotationalFriction);
    m_dwordD0 = 0;
}

 
 
void RotationalPointPhysicsNode::updatePositionalDragSimple(float radius, float dragMod)
/* RECON: different 33:37866 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    const Vec3 scaled(((float)((((m_positionalSpeed.x))*((dragMod))))),
        ((float)((((m_positionalSpeed.y))*((dragMod))))),
        ((float)((((dragMod))*((m_positionalSpeed.z))))));
    const Vec3 wind=physicsSystem()->getWind();
    const float inv=(((1))/((m_mass)));
    const float ax = (scaled.x - wind.x) * 3.1415927f * radius * radius * m_drag * inv;
    const float ay = (scaled.y - wind.y) * 3.1415927f * radius * radius * m_drag * inv;
    const float az = (scaled.z - wind.z) * 3.1415927f * radius * radius * m_drag * inv;
    m_positionalAcceleration.x = m_positionalAcceleration.x - ax;
    m_positionalAcceleration.y = m_positionalAcceleration.y - ay;
    m_positionalAcceleration.z = m_positionalAcceleration.z - az;
#else
    if (!m_enabled)
        return;
    const Vec3 wind = physicsSystem()->getWind();
    const float rx = m_positionalSpeed.x * dragMod - wind.x;
    const float ry = m_positionalSpeed.y * dragMod - wind.y;
    const float rz = dragMod * m_positionalSpeed.z - wind.z;
    const float ax = rx * 3.1415927f * radius * radius * m_drag;
    const float ay = ry * 3.1415927f * radius * radius * m_drag;
    const float az = radius * (3.1415927f * rz * radius) * m_drag;
    const float invMass = 1.0f / m_mass;
    m_positionalAcceleration.x = m_positionalAcceleration.x - ax * invMass;
    m_positionalAcceleration.y = m_positionalAcceleration.y - ay * invMass;
    m_positionalAcceleration.z = m_positionalAcceleration.z - az * invMass;
#endif
}

 
void RotationalPointPhysicsNode::updateRotationalDragSimple(float radius, float dragMod)
/* RECON: different 33:36384 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    const float k=(((((((radius))*((((radius))*((3.1415927f))))))*((m_drag))))*((dragMod)));
    const float inv=(((1))/((m_mass)));
    m_rotationalAcceleration.x=((float)((((m_rotationalAcceleration.x))-((((((m_rotationalSpeed.x))*(k)))*(inv))))));
    m_rotationalAcceleration.y=((float)((((m_rotationalAcceleration.y))-((((((m_rotationalSpeed.y))*(k)))*(inv))))));
    m_rotationalAcceleration.z=((float)((((m_rotationalAcceleration.z))-((((((m_rotationalSpeed.z))*(k)))*(inv))))));
#else
    if (!m_enabled)
        return;
    const float k = radius * (radius * 3.1415927f) * m_drag * dragMod;
    const float invMass = 1.0f / m_mass;
    m_rotationalAcceleration.x = m_rotationalAcceleration.x - (m_rotationalSpeed.x * k) * invMass;
    m_rotationalAcceleration.y = m_rotationalAcceleration.y - (m_rotationalSpeed.y * k) * invMass;
    m_rotationalAcceleration.z = m_rotationalAcceleration.z - (m_rotationalSpeed.z * k) * invMass;
#endif
}

 
 
 
 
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
