/* RECON: partial 33:3591 */ #line 1 "Physics/SoldierPhysicsNode.cpp"
 

#include "SoldierPhysicsNode.h"
#include "../Platform/X87Compat.h"
#include "DragArithmetic.h"
#include "SoldierArithmetic.h"

#include <math.h>
#include <iostream>

#include "BasicPhysicsSystem.h"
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

 
 
static inline Vec3 projectOntoDragAxis(const Vec3& value, const Vec3& axis)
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

 
 
static inline float clipSoldierDragComponent(float speed, float drag)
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

 
 
 
 
 
 

 
 
 
void SoldierPhysicsNode::updatePositionalDragAdvanced(float areaZ, float areaY, float areaX,
                                                       float velocityFactor)
/* RECON: different 33:32350 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace drag_arithmetic;
    if (!m_enabled) return;
    const Mat4& transformation=getAbsoluteTransformation();
    const Vec3 scaled(((float)((((m_positionalSpeed.x))*((velocityFactor))))),
        ((float)((((m_positionalSpeed.y))*((velocityFactor))))),
        ((float)((((velocityFactor))*((m_positionalSpeed.z))))));
    const Vec3 wind=physicsSystem()->getWind();
    const Vector live={(((scaled.x))-((wind.x))),(((scaled.y))-((wind.y))),
        (((scaled.z))-((wind.z)))};
    const Vec3 relative(((float)(live.x)),((float)(live.y)),((float)(live.z)));
    const float scale=((float)(((((root(squared(live)))*((-m_drag))))/((m_mass)))));
    Vec3 sum(0,0,0);
    accumulate(sum,project(relative,transformation.m,false),(((scale))*((areaX))));
    accumulate(sum,project(relative,transformation.m+4,false),(((scale))*((areaY))));
    const Vector step=lastStep(sum,project(relative,transformation.m+8,false),(((scale))*((areaZ))));
    m_positionalAcceleration.x=((float)((((((clipped(m_positionalSpeed.x,step.x)))*((30))))+((m_positionalAcceleration.x)))));
    m_positionalAcceleration.y=((float)((((((clipped(m_positionalSpeed.y,step.y)))*((30))))+((m_positionalAcceleration.y)))));
    m_positionalAcceleration.z=((float)((((((clipped(m_positionalSpeed.z,step.z)))*((30))))+((m_positionalAcceleration.z)))));
    snapSmall(m_positionalAcceleration);
#else
    if (!m_enabled)
        return;

    const Mat4& transformation = getAbsoluteTransformation();
    const Vec3 wind = physicsSystem()->getWind();
    const Vec3 relativeVelocity(
        m_positionalSpeed.x * velocityFactor - wind.x,
        m_positionalSpeed.y * velocityFactor - wind.y,
        m_positionalSpeed.z * velocityFactor - wind.z
    );
    const float dragScale = sqrtf(relativeVelocity.x * relativeVelocity.x
                                + relativeVelocity.y * relativeVelocity.y
                                + relativeVelocity.z * relativeVelocity.z)
                          * -m_drag / m_mass;

    const Vec3 axisX( transformation.m[0], transformation.m[1], transformation.m[2] );
    const Vec3 axisY( transformation.m[4], transformation.m[5], transformation.m[6] );
    const Vec3 axisZ( transformation.m[8], transformation.m[9], transformation.m[10] );
    const Vec3 projectedX = projectOntoDragAxis(relativeVelocity, axisX);
    const Vec3 projectedY = projectOntoDragAxis(relativeVelocity, axisY);
    const Vec3 projectedZ = projectOntoDragAxis(relativeVelocity, axisZ);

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
    drag.x = clipSoldierDragComponent(m_positionalSpeed.x, drag.x) * 30.0f;
    drag.y = clipSoldierDragComponent(m_positionalSpeed.y, drag.y) * 30.0f;
    drag.z = clipSoldierDragComponent(m_positionalSpeed.z, drag.z) * 30.0f;

#if !DEDICATED
    addPositionalAcceleration(drag);
#else
    m_positionalAcceleration.x += drag.x;
    m_positionalAcceleration.y += drag.y;
    m_positionalAcceleration.z += drag.z;
    snapSmall(m_positionalAcceleration);
#endif
#endif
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

static inline void scalePositionalVector(Vec3& v, float scale)
/* RECON: unverified */ {
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
}

static inline void assignPositionalVector(Vec3& self, const Vec3& value)
/* RECON: unverified */ {
    self.x = value.x;
    self.y = value.y;
    self.z = value.z;
}

void SoldierPhysicsNode::updatePositionalPhysics(float dt)
/* RECON: different 33:20322 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (!m_enabled)
        return;

    const float accelerationSq = soldierLengthSquared(m_positionalAcceleration);
    if (accelerationSq > 1000000.0f)
        scalePositionalVector(m_positionalAcceleration, 1000.0f / sqrtf(accelerationSq));

    if (soldierLengthSquared(m_positionalFriction) > 62500.0f)
        m_positionalFriction.set(0.0f, 0.0f, 0.0f);
    if (*g_printDebug!=-1) printDebug();
    addPositionalSpeed(m_localLinearSpeed);
    const Vec3 before(m_positionalSpeed.x, m_positionalSpeed.y, m_positionalSpeed.z);
    addPositionalSpeed(componentScaled(
        componentSum(m_positionalAcceleration, m_positionalFriction), dt));
    float water = 1.0f > m_underWater ? m_underWater : 1.0f;
    if (water > 0.050000001f)
        water = 0.5f > water ? 0.5f : water;

    const float damping = (1.0f - water) * *g_globalPositionalDamping
                        + water * *g_globalPositionalDampingUnderWater;
    scalePositionalVector(m_positionalSpeed, damping);
    assignPositionalVector(m_linearIntegrationVelocity,
        componentScaled(componentSum(m_positionalSpeed, before), 0.5f));
    const Vec3& here = getAbsolutePosition();
    setAbsolutePosition(componentSum(here, componentScaled(m_linearIntegrationVelocity, dt)));

    m_positionalAcceleration.set(0.0f, 0.0f, 0.0f);
    m_positionalFriction.set(0.0f, 0.0f, 0.0f);
    m_localLinearSpeed.set(0.0f, 0.0f, 0.0f);
#else
    if (!m_enabled)
        return;

    const float accelerationSq = m_positionalAcceleration.x * m_positionalAcceleration.x
                               + m_positionalAcceleration.y * m_positionalAcceleration.y
                               + m_positionalAcceleration.z * m_positionalAcceleration.z;
    if (accelerationSq > 1000000.0f)                              
    {
        const float scale = 1000.0f / sqrtf(accelerationSq);
        m_positionalAcceleration.x *= scale;
        m_positionalAcceleration.y *= scale;
        m_positionalAcceleration.z *= scale;
    }

    if (m_positionalFriction.x * m_positionalFriction.x
        + m_positionalFriction.y * m_positionalFriction.y
        + m_positionalFriction.z * m_positionalFriction.z > 62500.0f)    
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
    if (underWater > 0.050000001f && underWater < 0.5f)
        underWater = 0.5f;                                         
    const float damping = (1.0f - underWater) * *g_globalPositionalDamping
                        + underWater * *g_globalPositionalDampingUnderWater;
    m_positionalSpeed.x *= damping;
    m_positionalSpeed.y *= damping;
    m_positionalSpeed.z *= damping;

    m_linearIntegrationVelocity.x = (m_positionalSpeed.x + speedBefore.x) * 0.5f;
    m_linearIntegrationVelocity.y = (m_positionalSpeed.y + speedBefore.y) * 0.5f;
    m_linearIntegrationVelocity.z = (m_positionalSpeed.z + speedBefore.z) * 0.5f;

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
