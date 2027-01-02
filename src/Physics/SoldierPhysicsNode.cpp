/* RECON: partial 33:3591 */ #line 1 "Physics/SoldierPhysicsNode.cpp"
 

#include "SoldierPhysicsNode.h"
#include "../Platform/X87Compat.h"
#include "SoldierArithmetic.h"

#include <math.h>
#include <iostream>

#include "BasicPhysicsSystem.h"
#include "../Core/Debug.h"  // [CHOSEN, not recovered] header of the removed diagnostic
#include "../Core/Ids.h"
#include "../Game/Utility/Vars.h"           
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/ObjectLayoutAccess.h"
#include "../Game/Objects/Game/Soldier.h"    
#include "../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace world {

const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

}
}
}

namespace {

float* g_globalPositionalDamping = dice::hfe::Vars::getFloat("p-pos-damp", 0.99000001f);
float* g_globalPositionalDampingUnderWater = dice::hfe::Vars::getFloat("p-pos-damp-water", 0.89999998f);
int*   g_printDebug = dice::hfe::Vars::getInt("phy-print", -1);
int*   g_collDrawSoldierBulletCollision = dice::hfe::Vars::getInt("phy-draw-soldier-bullet-collision", 0);
float* g_stopFloat = dice::hfe::Vars::getFloat("phy-soldier-stop-float", 0.89999998f);

}

namespace dice {
namespace hfe {
namespace world {

typedef object_detail::LayoutAccess L;

static const float EPS = 0.000001f;

static inline void snapSmall(Vec3& v)
/* RECON: unverified */ {
    if (fabsf(v.x) < EPS) v.x = 0.0f;
    if (fabsf(v.y) < EPS) v.y = 0.0f;
    if (fabsf(v.z) < EPS) v.z = 0.0f;
}

static inline void zero(Vec3& v) /* RECON: unverified */ { v.x = v.y = v.z = 0.0f; }

static inline Vec3 vec3Difference(const Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    Vec3 result( self.x - rhs.x, self.y - rhs.y, self.z - rhs.z );
    return result;
}

static inline Vec3& vec3Subtract(Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    self.x -= rhs.x;
    self.y -= rhs.y;
    self.z -= rhs.z;
    return self;
}

static inline Vec3 componentSum(const Vec3& self, const Vec3& rhs)
/* RECON: unverified */ {
    const float x = self.x + rhs.x;
    const float y = self.y + rhs.y;
    const float z = self.z + rhs.z;
    return Vec3(x, y, z);
}

static inline Vec3 componentScaled(const Vec3& self, float scale)
/* RECON: unverified */ {
    const float x = self.x * scale;
    const float y = self.y * scale;
    const float z = self.z * scale;
    return Vec3(x, y, z);
}

static inline void setComponents(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline Vec3 scaledFloats(const Vec3& self, float scale)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    const float* v = &self.x;
    return Vec3(v[0] * scale, v[1] * scale, v[2] * scale);
}

static inline Vec3 summedFloats(const Vec3& self, const Vec3& rhs)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    const float* a = &self.x;
    const float* b = &rhs.x;
    return Vec3(a[0] + b[0], a[1] + b[1], a[2] + b[2]);
}

static inline void setFloats(float* v, float x, float y, float z)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

static inline void setMatrixRow(float* row, float x, float y, float z, float w)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

static inline Quat rotationOf(const Mat4& m)
/* RECON: unverified */ {
    Quat rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    rotation.fromMat(m);
    return rotation;
}

static inline void setAxisComponents(Quat& q, float x, float y, float z)
/* RECON: unverified */ {
    q.x = x;
    q.z = z;
    q.y = y;
}

static inline void assignRotation(Quat& self, const Quat& value)
/* RECON: unverified */ {
    setAxisComponents(self, value.x, value.y, value.z);
    self.w = value.w;
}

 
 
static inline void projectOntoDragAxis(Vec3& value, const float* axis)  // [CHOSEN, not recovered] inferred in-place projection and names
/* RECON: unverified */ {  // [CHOSEN, not recovered] inferred in-place projection and names
    const float axisLengthSquared = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];  // [CHOSEN, not recovered] inferred in-place projection and names
    if (fabsf(axisLengthSquared) <= 0.00000011920929f)  // [CHOSEN, not recovered] axis tolerance from previous source
    {  // [CHOSEN, not recovered] inferred in-place projection and names
        value.set(0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] inferred in-place projection and names
        return;  // [CHOSEN, not recovered] inferred in-place projection and names
    }  // [CHOSEN, not recovered] inferred in-place projection and names

    const float scale = (value.x * axis[0] + value.y * axis[1] + value.z * axis[2]) / axisLengthSquared;  // [CHOSEN, not recovered] inferred in-place projection and names
    const Vec3 projected(axis[0] * scale, axis[1] * scale, axis[2] * scale);  // [CHOSEN, not recovered] inferred in-place projection and names
    value.set(projected.x, projected.y, projected.z);  // [CHOSEN, not recovered] inferred in-place projection and names
}  // [CHOSEN, not recovered] inferred in-place projection and names

static inline void clipSoldierDragComponent(float speed, float& drag)  // [CHOSEN, not recovered] inferred in-place clipping and names
/* RECON: unverified */ {  // [CHOSEN, not recovered] inferred in-place clipping and names
    if (speed < 0.0f)  // [CHOSEN, not recovered] inferred in-place clipping and names
        drag = speed > drag ? speed : drag;  // [CHOSEN, not recovered] inferred in-place clipping and names
    else  // [CHOSEN, not recovered] inferred in-place clipping and names
        drag = speed > drag ? drag : speed;  // [CHOSEN, not recovered] inferred in-place clipping and names
}  // [CHOSEN, not recovered] inferred in-place clipping and names

static inline void scalePositionalVector(Vec3& v, float scale)  // [CHOSEN, not recovered] existing scaling helper moved for inlining
/* RECON: unverified */ {  // [CHOSEN, not recovered] existing scaling helper moved for inlining
    v.x *= scale;  // [CHOSEN, not recovered] existing scaling helper moved for inlining
    v.y *= scale;  // [CHOSEN, not recovered] existing scaling helper moved for inlining
    v.z *= scale;  // [CHOSEN, not recovered] existing scaling helper moved for inlining
}  // [CHOSEN, not recovered] existing scaling helper moved for inlining

static inline Vec3& vec3Add(Vec3& self, const Vec3& rhs)  // [CHOSEN, not recovered] inferred in-place counterpart of vec3Subtract
/* RECON: unverified */ {  // [CHOSEN, not recovered] inferred in-place counterpart of vec3Subtract
    float* v = &self.x;  // [CHOSEN, not recovered] inferred component access for vector addition
    v[0] += rhs.x;  // [CHOSEN, not recovered] inferred component access for vector addition
    v[1] += rhs.y;  // [CHOSEN, not recovered] inferred component access for vector addition
    v[2] += rhs.z;  // [CHOSEN, not recovered] inferred component access for vector addition
    return self;  // [CHOSEN, not recovered] inferred in-place counterpart of vec3Subtract
}  // [CHOSEN, not recovered] inferred in-place counterpart of vec3Subtract

static inline IPhysicsSystem* physicsSystem()
/* RECON: unverified */ {
    return static_cast<IPhysicsSystem*>(basicPhysicsSystem);
}

 
SoldierPhysicsNode::SoldierPhysicsNode()
/* RECON: different 33:30007 33:68387 */ {
    m_refCount = 1;
    m_rotationalSpeed.set(0.0f, 0.0f, 0.0f);
    m_positionalFriction.set(m_positionalAcceleration.x, m_positionalAcceleration.y,
                             m_positionalAcceleration.z);
    m_frictionCount = 0;
    m_collidingMeshTangentSpeed.set(0.0f, 0.0f, 0.0f);
    m_tangentSpeedTtl = 0;
    float* m = m_prevTransformation.m;
    float* row = m;
    int i = 4;
    while (i--)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
    m[0] = m[5] = m[10] = m[15] = 1.0f;
    m_prevTransformationIsObjects = true;
    m_latency = 0;
    m_latencyIndex = 0;
    m_otherCollisionLod = 2;                          
}


SoldierPhysicsNode::~SoldierPhysicsNode()
{
    if (m_latency)
        delete[] m_latency;
}
static int stub_7(int*) /* RECON: stub 33:44484 */ { int a[40]; a[0] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }
const Mat4& SoldierPhysicsNode::getPrevTransformation() const
{
    if (m_prevTransformationIsObjects)
        return m_object->getAbsoluteTransformation();
    return m_prevTransformation;
}
void SoldierPhysicsNode::setAbsoluteTransformation(const Mat4& m) { m_object->setAbsoluteTransformation(m); }
void SoldierPhysicsNode::setAbsolutePosition(const Vec3& p)       { m_object->setAbsolutePosition(p); }

const Vec3& SoldierPhysicsNode::getPositionalSpeed() const
{
    if (L::parent(m_object))
        return Vec3::getZero();
    return m_positionalSpeed;
}

const Vec3& SoldierPhysicsNode::getRotationalSpeed() const
{
    if (L::parent(m_object))
        return Vec3::getZero();
    return m_rotationalSpeed;
}

void SoldierPhysicsNode::addRef()  { ++m_refCount; }
int  SoldierPhysicsNode::getRef()  { return m_refCount; }

int  SoldierPhysicsNode::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
void* SoldierPhysicsNode::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)         return const_cast<SoldierPhysicsNode*>(this);
    if (iid == IID_IPhysicsNode)  return const_cast<SoldierPhysicsNode*>(this);
    return 0;
}

IPhysicsNode* SoldierPhysicsNode::getParent() const
{
    IObject* p = L::parent(m_object);
    return p ? static_cast<IPhysicsNode*>(L::physicsNode(p)) : 0;
}

void SoldierPhysicsNode::addRotationalSpeed(const Vec3& v)
{
    m_rotationalSpeed.y += v.y;
    if (fabsf(m_rotationalSpeed.x) < EPS) m_rotationalSpeed.x = 0.0f;
    if (fabsf(m_rotationalSpeed.y) < EPS) m_rotationalSpeed.y = 0.0f;
    if (fabsf(m_rotationalSpeed.z) < EPS) m_rotationalSpeed.z = 0.0f;
}

 
void SoldierPhysicsNode::setRotationalSpeed(const Vec3& v)
{
    m_rotationalSpeed.y = v.y;
    if (fabsf(m_rotationalSpeed.x) < EPS) m_rotationalSpeed.x = 0.0f;
    if (fabsf(m_rotationalSpeed.y) < EPS) m_rotationalSpeed.y = 0.0f;
    if (fabsf(m_rotationalSpeed.z) < EPS) m_rotationalSpeed.z = 0.0f;
}

void SoldierPhysicsNode::setPositionalFriction(const Vec3& v)
{
    setComponents(m_positionalFriction, v.x, v.y, v.z);
    if (fabsf(m_positionalFriction.x) < EPS) m_positionalFriction.x = 0.0f;
    if (fabsf(m_positionalFriction.y) < EPS) m_positionalFriction.y = 0.0f;
    if (fabsf(m_positionalFriction.z) < EPS) m_positionalFriction.z = 0.0f;
}

void SoldierPhysicsNode::setPrevTransformation(const Mat4& m)
{
    m_prevTransformationIsObjects = false;
    setMatrixRow(m_prevTransformation.m, m.m[0], m.m[1], m.m[2], m.m[3]);
    setMatrixRow(m_prevTransformation.m + 4, m.m[4], m.m[5], m.m[6], m.m[7]);
    setMatrixRow(m_prevTransformation.m + 8, m.m[8], m.m[9], m.m[10], m.m[11]);
    setMatrixRow(m_prevTransformation.m + 12, m.m[12], m.m[13], m.m[14], m.m[15]);
}

 
void SoldierPhysicsNode::addFrictionAtAbsolutePosition(const Vec3&, const Vec3& f)
{
    if (!m_enabled)
        return;
    const Vec3 result = scaledFloats(
        summedFloats(scaledFloats(m_positionalFriction, static_cast<float>(m_frictionCount)), f),
        1.0f / static_cast<float>(m_frictionCount + 1));
    setFloats(&m_positionalFriction.x, result.x, result.y, result.z);
    ++m_frictionCount;
}

 
 
 
void SoldierPhysicsNode::updatePositionalDragSimple(float radius, float dragMod)
/* RECON: different 33:66659 */ {
    if (!m_enabled)
        return;
    const Vec3 relative = vec3Difference(componentScaled(m_positionalSpeed, dragMod),
                                         physicsSystem()->getWind());
    vec3Subtract(m_positionalAcceleration,
        componentScaled(
            componentScaled(
                componentScaled(
                    componentScaled(
                        componentScaled(relative, 3.1415927f),
                        radius),
                    radius),
                m_drag),
            1.0f / m_mass));
}

 
 
 
 
 
 

 
 
 
void SoldierPhysicsNode::updatePositionalDragAdvanced(float areaZ, float areaY, float areaX,  // [CHOSEN, not recovered] parameter names from existing source
                                                       float velocityFactor)  // [CHOSEN, not recovered] parameter names from existing source
{
    if (!m_enabled)
        return;

    const Mat4& transformation = getAbsoluteTransformation();  // [CHOSEN, not recovered] local matrix reference name inferred
    const Vec3 relative = vec3Difference(componentScaled(m_positionalSpeed, velocityFactor),  // [CHOSEN, not recovered] helper names from simple drag
                                         physicsSystem()->getWind());  // [CHOSEN, not recovered] helper names from simple drag
    const float dragScale = -m_drag * sqrtf(relative.x * relative.x + relative.y * relative.y  // [CHOSEN, not recovered] scale name and expression grouping inferred
                                          + relative.z * relative.z) / m_mass;  // [CHOSEN, not recovered] scale name and expression grouping inferred

    Vec3 drag;  // [CHOSEN, not recovered] local vector names inferred
    Vec3 projected;  // [CHOSEN, not recovered] local vector name inferred
    projected.set(&relative.x);  // [CHOSEN, not recovered] inferred reuse of vector storage
    projectOntoDragAxis(projected, &transformation.m[0]);  // [CHOSEN, not recovered] inferred row access and projection helper
    scalePositionalVector(projected, dragScale * areaX);  // [CHOSEN, not recovered] reuse existing vector scaling helper
    vec3Add(drag, projected);  // [CHOSEN, not recovered] inferred vector addition helper

    projected.set(&relative.x);  // [CHOSEN, not recovered] inferred reuse of vector storage
    projectOntoDragAxis(projected, &transformation.m[4]);  // [CHOSEN, not recovered] inferred row access and projection helper
    scalePositionalVector(projected, dragScale * areaY);  // [CHOSEN, not recovered] reuse existing vector scaling helper
    vec3Add(drag, projected);  // [CHOSEN, not recovered] inferred vector addition helper

    projected.set(&relative.x);  // [CHOSEN, not recovered] inferred reuse of vector storage
    projectOntoDragAxis(projected, &transformation.m[8]);  // [CHOSEN, not recovered] inferred row access and projection helper
    scalePositionalVector(projected, dragScale * areaZ);  // [CHOSEN, not recovered] reuse existing vector scaling helper
    vec3Add(drag, projected);  // [CHOSEN, not recovered] inferred vector addition helper

    float updateRate = 30.0f;  // [CHOSEN, not recovered] rate and name from prior arithmetic
    const float step = 1.0f / updateRate;  // [CHOSEN, not recovered] step name and reciprocal inferred
    float* components = &drag.x;  // [CHOSEN, not recovered] inferred in-place component scaling
    components[0] *= step;  // [CHOSEN, not recovered] inferred in-place component scaling
    components[1] *= step;  // [CHOSEN, not recovered] inferred in-place component scaling
    components[2] *= step;  // [CHOSEN, not recovered] inferred in-place component scaling

    clipSoldierDragComponent(m_positionalSpeed.x, drag.x);  // [CHOSEN, not recovered] inferred component access and clipping helper
    clipSoldierDragComponent(m_positionalSpeed.y, drag.y);  // [CHOSEN, not recovered] inferred component access and clipping helper
    clipSoldierDragComponent(m_positionalSpeed.z, drag.z);  // [CHOSEN, not recovered] inferred component access and clipping helper
    scalePositionalVector(drag, updateRate);  // [CHOSEN, not recovered] reuse existing vector scaling helper

#if !DEDICATED  // [CHOSEN, not recovered] retain existing client acceleration path
    addPositionalAcceleration(drag);  // [CHOSEN, not recovered] retain existing client acceleration path
#else  // [CHOSEN, not recovered] retain existing client acceleration path
    vec3Add(m_positionalAcceleration, drag);  // [CHOSEN, not recovered] inferred vector addition helper
    if (fabsf(m_positionalAcceleration.x) < EPS) m_positionalAcceleration.x = 0.0f;  // [CHOSEN, not recovered] tolerance from existing acceleration code
    if (fabsf(m_positionalAcceleration.y) < EPS) m_positionalAcceleration.y = 0.0f;  // [CHOSEN, not recovered] tolerance from existing acceleration code
    if (fabsf(m_positionalAcceleration.z) < EPS) m_positionalAcceleration.z = 0.0f;  // [CHOSEN, not recovered] tolerance from existing acceleration code
#endif  // [CHOSEN, not recovered] retain existing client acceleration path
}

#if !DEDICATED
 
 
void SoldierPhysicsNode::addPositionalAcceleration(const Vec3& value)
/* RECON: unverified */ {
    m_positionalAcceleration.x = ((float)((((m_positionalAcceleration.x))+((value.x)))));
    m_positionalAcceleration.y = ((float)((((value.y))+((m_positionalAcceleration.y)))));
    m_positionalAcceleration.z = ((float)((((value.z))+((m_positionalAcceleration.z)))));
    if (((fabsf((m_positionalAcceleration.x)))<((EPS))))
        m_positionalAcceleration.x = 0.0f;
    if (((fabsf((m_positionalAcceleration.y)))<((EPS))))
        m_positionalAcceleration.y = 0.0f;
    if (((fabsf((m_positionalAcceleration.z)))<((EPS))))
        m_positionalAcceleration.z = 0.0f;
}
#endif

const Vec3& SoldierPhysicsNode::getTangentSpeed(const Vec3&)
{
    return getRootNode()->getPositionalSpeed();
}

const Vec3& SoldierPhysicsNode::getPositionalFriction() const { return m_positionalFriction; }

 
 
 
 
static inline float soldierLengthSquared(const Vec3& v)
/* RECON: unverified */ {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

static inline void assignPositionalVector(Vec3& self, const Vec3& value)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {  // [CHOSEN, not recovered] invented helper function, name guessed
    setFloats(&self.x, value.x, value.y, value.z);  // [CHOSEN, not recovered] component access through pointer inferred
}  // [CHOSEN, not recovered] invented helper function, name guessed

void SoldierPhysicsNode::updatePositionalPhysics(float dt)
/* RECON: different 33:20322 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (!m_enabled)
        return;

    const float accelerationSq = soldierLengthSquared(m_positionalAcceleration);  // [CHOSEN, not recovered] helper and local name guessed
    if (accelerationSq > 1000000.0f)  // [CHOSEN, not recovered] limit constant and test form inferred
        scalePositionalVector(m_positionalAcceleration, 1000.0f / sqrtf(accelerationSq));  // [CHOSEN, not recovered] helper name and constant form inferred

    if (soldierLengthSquared(m_positionalFriction) > 62500.0f)  // [CHOSEN, not recovered] helper name and limit constant inferred
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Too high friction: " << m_positionalFriction;  // [CHOSEN, not recovered] removed diagnostic, text guessed
        m_positionalFriction.set(0.0f, 0.0f, 0.0f);
    }
    if (*g_printDebug!=-1) printDebug();
    addPositionalSpeed(m_localLinearSpeed);
    const Vec3 before(m_positionalSpeed.x, m_positionalSpeed.y, m_positionalSpeed.z);  // [CHOSEN, not recovered] local name inferred, member reads from listing
    addPositionalSpeed(componentScaled(  // [CHOSEN, not recovered] helper name and call nesting guessed
        componentSum(m_positionalAcceleration, m_positionalFriction), dt));  // [CHOSEN, not recovered] helper name and operand order guessed
    float water = 1.0f > m_underWater ? m_underWater : 1.0f;
    if (water > 0.050000001f)
        water = 0.5f > water ? 0.5f : water;  // [CHOSEN, not recovered] constant and conditional form inferred

    const float damping = (1.0f - water) * *g_globalPositionalDamping
                        + water * *g_globalPositionalDampingUnderWater;
    float* speed = &m_positionalSpeed.x;  // [CHOSEN, not recovered] inferred in-place component scaling
    speed[0] *= damping;  // [CHOSEN, not recovered] inferred in-place component scaling
    speed[1] *= damping;  // [CHOSEN, not recovered] inferred in-place component scaling
    speed[2] *= damping;  // [CHOSEN, not recovered] inferred in-place component scaling
    assignPositionalVector(m_linearIntegrationVelocity,  // [CHOSEN, not recovered] existing helper, assignment form inferred
        scaledFloats(summedFloats(before, m_positionalSpeed), 0.5f));  // [CHOSEN, not recovered] existing helpers, operand order inferred
    Vec3 position(getAbsolutePosition());  // [CHOSEN, not recovered] local name and copy inferred
    vec3Add(position, scaledFloats(m_linearIntegrationVelocity, dt));  // [CHOSEN, not recovered] existing helpers, in-place sum inferred
    setAbsolutePosition(position);  // [CHOSEN, not recovered] call through inferred local copy

    setFloats(&m_positionalAcceleration.x, 0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] existing helper, store form inferred
    setFloats(&m_positionalFriction.x, 0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] existing helper, store form inferred
    setFloats(&m_localLinearSpeed.x, 0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] existing helper, store form inferred
#else
    if (!m_enabled)
        return;

    const float accelerationSq = m_positionalAcceleration.x * m_positionalAcceleration.x
                               + m_positionalAcceleration.y * m_positionalAcceleration.y
                               + m_positionalAcceleration.z * m_positionalAcceleration.z;
    if (accelerationSq > 1000000.0f)                                // [CHOSEN, not recovered] alternate platform branch, limit constant inferred
    {
        const float scale = 1000.0f / sqrtf(accelerationSq);  // [CHOSEN, not recovered] alternate platform branch, constant form inferred
        m_positionalAcceleration.x *= scale;
        m_positionalAcceleration.y *= scale;
        m_positionalAcceleration.z *= scale;
    }

    if (m_positionalFriction.x * m_positionalFriction.x
        + m_positionalFriction.y * m_positionalFriction.y
        + m_positionalFriction.z * m_positionalFriction.z > 62500.0f)      // [CHOSEN, not recovered] alternate platform branch, limit constant inferred
    {
        m_positionalFriction.x = 0.0f;                             
        m_positionalFriction.y = 0.0f;
        m_positionalFriction.z = 0.0f;
    }

    if (*g_printDebug != -1)
        printDebug();

    addPositionalSpeed(m_localLinearSpeed);                        

    const Vec3 speedBefore = m_positionalSpeed;

    Vec3 step;
    step.x = (m_positionalAcceleration.x + m_positionalFriction.x) * dt;
    step.y = (m_positionalAcceleration.y + m_positionalFriction.y) * dt;
    step.z = (m_positionalAcceleration.z + m_positionalFriction.z) * dt;
    addPositionalSpeed(step);

    float underWater = m_underWater;
    if (underWater >= 1.0f)
        underWater = 1.0f;
    if (underWater > 0.050000001f && underWater < 0.5f)  // [CHOSEN, not recovered] alternate platform branch, test form inferred
        underWater = 0.5f;                                           // [CHOSEN, not recovered] alternate platform branch, constant inferred
    const float damping = (1.0f - underWater) * *g_globalPositionalDamping
                        + underWater * *g_globalPositionalDampingUnderWater;
    m_positionalSpeed.x *= damping;
    m_positionalSpeed.y *= damping;
    m_positionalSpeed.z *= damping;

    m_linearIntegrationVelocity.x = (m_positionalSpeed.x + speedBefore.x) * 0.5f;  // [CHOSEN, not recovered] alternate platform branch, averaging form inferred
    m_linearIntegrationVelocity.y = (m_positionalSpeed.y + speedBefore.y) * 0.5f;  // [CHOSEN, not recovered] alternate platform branch, averaging form inferred
    m_linearIntegrationVelocity.z = (m_positionalSpeed.z + speedBefore.z) * 0.5f;  // [CHOSEN, not recovered] alternate platform branch, averaging form inferred

    const Vec3& here = getAbsolutePosition();                      
    Vec3 there;
    there.x = here.x + dt * m_linearIntegrationVelocity.x;
    there.y = here.y + dt * m_linearIntegrationVelocity.y;
    there.z = here.z + dt * m_linearIntegrationVelocity.z;
    setAbsolutePosition(there);                                    

    m_positionalAcceleration.x = 0.0f;
    m_positionalAcceleration.y = 0.0f;
    m_positionalAcceleration.z = 0.0f;
    m_positionalFriction.x = 0.0f;
    m_positionalFriction.y = 0.0f;
    m_positionalFriction.z = 0.0f;
    m_localLinearSpeed.x = 0.0f;
    m_localLinearSpeed.y = 0.0f;
    m_localLinearSpeed.z = 0.0f;
#endif
}

 
 
 
void SoldierPhysicsNode::updatePhysics(float dt)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    getRootNode();
    if ((((m_drag))>((0)))) {
        const float u=(((1))>((m_underWater))) ? m_underWater : 1.0f;
        const float dragMod=getDragMod(u);
        updatePositionalDragAdvanced(0.25f,0.25f,0.89999998f,dragMod);
        const float next=(((1))>((m_underWater))) ? m_underWater : 1.0f;
        (void)getDragMod(next);
    }
    updatePositionalPhysics(dt);
    const float g=physicsSystem()->getGravity();
    m_frictionCount=0;
    m_positionalAcceleration.y=((float)((((((g))*((m_gravityModifier))))+((m_positionalAcceleration.y)))));
#else
    if (!m_enabled)
        return;
    getRootNode();
    if (m_drag > 0.0f)
    {
        float u = 1.0f;
        if (m_underWater < 1.0f)
            u = m_underWater;
        const float dragMod = getDragMod(u);
        updatePositionalDragAdvanced(0.25f, 0.25f, 0.89999998f, dragMod);
    }
    updatePositionalPhysics(dt);
    const float g = physicsSystem()->getGravity();
    m_frictionCount = 0;
    m_positionalAcceleration.y = g * m_gravityModifier + m_positionalAcceleration.y;
#endif
}

void SoldierPhysicsNode::setIsAwake()          { PointPhysicsNode::setIsAwake(); }

static inline void resetLatencyRotation(SoldierPhysicsNode::LatencyEntry& entry)
/* RECON: unverified */ {
    entry.rotation.w = 1.0f;
    entry.rotation.x = 0.0f;
    entry.rotation.y = 0.0f;
    entry.rotation.z = 0.0f;
}

 
void SoldierPhysicsNode::reset(bool full)
/* RECON: different 33:16770 */ {
    PointPhysicsNode::reset(full);
    m_positionalFriction.set(0.0f, 0.0f, 0.0f);
    m_frictionCount = 0;
    m_rotationalSpeed.set(0.0f, 0.0f, 0.0f);
    m_collidingMeshTangentSpeed.set(0.0f, 0.0f, 0.0f);
    m_tangentSpeedTtl = 0;
    if (full)
    {
        m_prevTransformationIsObjects = true;
        m_latencyIndex = 0;
        if (m_latency)
        {
            for (int i = 0; i < 16; ++i)
            {
                Vec3& position = m_latency[i].position;
                const Vec3& zeroPos = Vec3::getZero();
                position.set(zeroPos.x, zeroPos.y, zeroPos.z);
                resetLatencyRotation(m_latency[i]);
                m_latency[i].pose = 0;                      
            }
        }
    }
}

void SoldierPhysicsNode::setHasSeparatePhysicsUpdate(bool v) { m_hasSeparatePhysicsUpdate = v; }
void SoldierPhysicsNode::updateLatencyState()
/* RECON: different 33:47083 */ {
    if (!m_latency)                                                         
        return;

    const Mat4& transform = getAbsoluteTransformation();                    

    setComponents(m_latency[m_latencyIndex].position,
                  transform.m[12], transform.m[13], transform.m[14]);
    assignRotation(m_latency[m_latencyIndex].rotation, rotationOf(transform));

    const int pose = static_cast<Soldier*>(m_object)->getPose();
    m_latency[m_latencyIndex].pose = static_cast<unsigned char>(pose);

    ++m_latencyIndex;
    if (m_latencyIndex == 16)
        m_latencyIndex = 0;
}
void SoldierPhysicsNode::initLatencyCompensation()
/* RECON: different 33:16705 */ {
    LatencyEntry* ring = new LatencyEntry[16];
    LatencyEntry* entry = ring;
    for (int i = 15; i >= 0; --i, ++entry)
    {
        entry->position.x = entry->position.y = entry->position.z = 0.0f;
        entry->rotation.x = entry->rotation.y = entry->rotation.z = 0.0f;
        entry->rotation.w = 1.0f;
    }
    m_latency = ring;
}
bool SoldierPhysicsNode::getIsPoint() const    { return false; }
bool SoldierPhysicsNode::getIsSleeping() const { return false; }
void SoldierPhysicsNode::setIsSleeping()       {}
void SoldierPhysicsNode::setSleepiness(int)    {}

 
int  SoldierPhysicsNode::getSleepiness() const { return 1; }

void SoldierPhysicsNode::setIsSleepier()       {}

 
 
bool SoldierPhysicsNode::hasLatencyCompensation() { return m_latency != 0; }

 
 
 
const Mat4& SoldierPhysicsNode::getLatencyCompensatedTransformation(float latency, int* pose)
/* RECON: different 33:50923 */ {
    const float samplePeriod = 0.033333335f;
    if (!m_enabled || !m_latency ||
#if DEDICATED && !defined(_MSC_VER)
        (((samplePeriod))>=((latency))))
#else
        latency <= samplePeriod)
#endif
    {
        if (pose)
            *pose = -1;
        return getAbsoluteTransformation();
    }

    float integralSamples = 0.0f;
    const float fractionalSamples = modff(
#if DEDICATED && !defined(_MSC_VER)
        ((float)((((latency))/((samplePeriod))))),
#else
        latency / samplePeriod,
#endif
        &integralSamples);
#if DEDICATED && !defined(_MSC_VER)
    const float blend=((float)((((1))-((fractionalSamples)))));
    int sampleCount=((int)((integralSamples)));
#else
    const float blend = 1.0f - fractionalSamples;

    int sampleCount = static_cast<int>(integralSamples);
#endif
    if (sampleCount >= 15)
        sampleCount = 14;

    int newerIndex;
#if DEDICATED && !defined(_MSC_VER)
    const unsigned int indexBits=static_cast<unsigned int>(m_latencyIndex)-static_cast<unsigned int>(sampleCount);
    std::memcpy(&newerIndex,&indexBits,sizeof(newerIndex));
#else
    newerIndex = m_latencyIndex - sampleCount;
#endif
    if (newerIndex < 0)
        newerIndex += 16;
    if (
#if DEDICATED && !defined(_MSC_VER)
        static_cast<unsigned int>(newerIndex) >= 16u)
#else
        newerIndex >= 16)
#endif
        newerIndex = 15;

    int olderIndex = newerIndex - 1;
    if (olderIndex < 0)
        olderIndex = 15;

    Quat rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    rotation.slerp(m_latency[olderIndex].rotation, m_latency[newerIndex].rotation, blend);

    static Mat4 compensated = Mat4::getIdentity();
    rotation.toMat(compensated);
#if DEDICATED && !defined(_MSC_VER)
    compensated.m[12]=soldier_arithmetic::interpolate(m_latency[olderIndex].position.x,m_latency[newerIndex].position.x,blend);
    compensated.m[13]=soldier_arithmetic::interpolate(m_latency[olderIndex].position.y,m_latency[newerIndex].position.y,blend);
    compensated.m[14]=soldier_arithmetic::interpolate(m_latency[olderIndex].position.z,m_latency[newerIndex].position.z,blend);
#else
    compensated.m[12] = m_latency[olderIndex].position.x
        + (m_latency[newerIndex].position.x - m_latency[olderIndex].position.x) * blend;
    compensated.m[13] = m_latency[olderIndex].position.y
        + (m_latency[newerIndex].position.y - m_latency[olderIndex].position.y) * blend;
    compensated.m[14] = m_latency[olderIndex].position.z
        + (m_latency[newerIndex].position.z - m_latency[olderIndex].position.z) * blend;
#endif

    if (pose)
        *pose = m_latency[olderIndex].pose;
    return compensated;
}

void SoldierPhysicsNode::setCollidingMeshTangentSpeed(const Vec3& v)
/* RECON: different 33:33639 */ {
    Vec3* dst = &m_collidingMeshTangentSpeed;
    const float vx = v.x;
    const float vz = v.z;
    const float vy = v.y;
    dst->x = vx;
    dst->z = vz;
    dst->y = vy;
    m_tangentSpeedTtl = 20;
}


 
void SoldierPhysicsNode::getCollidingMeshTangentSpeed(Vec3& out)
/* RECON: different 33:16865 */ {
    if (m_tangentSpeedTtl <= 0)
    {
        const Vec3 zero;
        out = zero;
        return;
    }
    --m_tangentSpeedTtl;
    out.y = m_collidingMeshTangentSpeed.y;
    out.x = m_collidingMeshTangentSpeed.x;
    out.z = m_collidingMeshTangentSpeed.z;
}

void SoldierPhysicsNode::printDebug() const /* RECON: different 33:14043 */ {}

IPhysicsNode* SoldierPhysicsNode::getRootNode()
{
    return static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(m_object)));
}

float SoldierPhysicsNode::getDragMod(float u)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    return ((float)((((((((u))*((25))))+((1))))-((u)))));
#else
    return u * 25.0f + 1.0f - u;
#endif
}

}  
}  
}  
