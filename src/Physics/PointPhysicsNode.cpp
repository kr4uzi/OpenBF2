/* RECON: partial 33:3427 */ #line 1 "Physics/PointPhysicsNode.cpp"
 

#include "PointPhysicsNode.h"
#include "DragArithmetic.h"
#include "../Platform/X87Compat.h"

#include <math.h>                                     

#include "BasicPhysicsSystem.h"                       
#include "PhysicsUtil.h"                              
#include "../Core/Ids.h"
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/IObjectTemplate.h"
#include "../Game/Objects/Projectiles/GrenadeTrace.h"

namespace dice {
namespace hfe {
namespace world {

 
static const int   s_forceSleep = 0;                  
static const int   s_neverSleep = 0;                  
static const float s_maxPositionalSpeed = 1500.0f;    
 

static const float EPS = 0.000001f;                   

 
static inline void snapSmall(Vec3& v)
/* RECON: unverified */ {
    if (fabsf(v.x) < EPS) v.x = 0.0f;
    if (fabsf(v.y) < EPS) v.y = 0.0f;
    if (fabsf(v.z) < EPS) v.z = 0.0f;
}

static inline IPhysicsSystem* physicsSystem()
/* RECON: unverified */ {
    return static_cast<IPhysicsSystem*>(basicPhysicsSystem);
}

 
PointPhysicsNode::PointPhysicsNode()
/* RECON: different 33:60071 33:65243 */ {
    m_refCount = 1;                                   
    m_positionalSpeed.x = m_positionalSpeed.y = m_positionalSpeed.z = 0.0f;
    m_positionalAcceleration.x = m_positionalAcceleration.y = m_positionalAcceleration.z = 0.0f;
    m_localLinearSpeed.x = m_localLinearSpeed.y = m_localLinearSpeed.z = 0.0f;
    m_linearIntegrationVelocity.x = m_linearIntegrationVelocity.y = m_linearIntegrationVelocity.z = 0.0f;
    m_mass = 1.0f;
    m_gravityModifier = 1.0f;
    m_drag = 0.0f;
    m_underWater = 0.0f;
    m_hasSeparatePhysicsUpdate = false;
    m_sleepTimeout = 30;
    m_sleepiness = 0;
    m_lastPosition.x = m_lastPosition.y = m_lastPosition.z = 0.0f;
    m_absolutePositionalSpeed.x = m_absolutePositionalSpeed.y = m_absolutePositionalSpeed.z = 0.0f;
    m_floaterMod = 0.0f;
    m_byte88 = false;
    m_otherCollisionLod = 0;
}

PointPhysicsNode::~PointPhysicsNode() {}

void PointPhysicsNode::addRef()  { ++m_refCount; }
int  PointPhysicsNode::getRef()  { return m_refCount; }
int  PointPhysicsNode::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

void* PointPhysicsNode::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)         return const_cast<PointPhysicsNode*>(this);
    if (iid == IID_IPhysicsNode)  return const_cast<PointPhysicsNode*>(this);
    return 0;
}

IPhysicsNode* PointPhysicsNode::getParent() const   { return 0; }
const Vec3&   PointPhysicsNode::getPositionalSpeed() const { return m_positionalSpeed; }

 
void PointPhysicsNode::setPositionalSpeed(const Vec3& v)
/* RECON: different 33:14938 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace drag_arithmetic;
    const Vector input={(v.x),(v.y),(v.z)};
    m_positionalSpeed=Vec3(((float)(input.x)),((float)(input.y)),((float)(input.z)));
    const float sq=squared(input);
    float maximum=(s_maxPositionalSpeed);
    if (((sq)>(((maximum)*(maximum))))) {
        float length=sqrtf(sq);
        if (((length)!=(length))) { length=(std::sqrt(((float)(sq)))); maximum=(s_maxPositionalSpeed); }
        const float k=((maximum)/(length));
        m_positionalSpeed.x=((float)((((m_positionalSpeed.x))*(k))));
        m_positionalSpeed.y=((float)((((m_positionalSpeed.y))*(k))));
        m_positionalSpeed.z=((float)(((k)*((m_positionalSpeed.z)))));
    }
    snapSmall(m_positionalSpeed);
#else
    m_positionalSpeed = v;
    const float max = s_maxPositionalSpeed;
    const float sq  = v.y * v.y + v.x * v.x + v.z * v.z;
    if (sq > max * max)
    {
        const float k = max / sqrtf(sq);
        m_positionalSpeed.x *= k;
        m_positionalSpeed.y *= k;
        m_positionalSpeed.z *= k;
    }
    snapSmall(m_positionalSpeed);
#endif
}

 
void PointPhysicsNode::addPositionalSpeed(const Vec3& v)
/* RECON: different 33:20945 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float x = (((v.x))+((m_positionalSpeed.x)));
    m_positionalSpeed.x = ((float)(x));
    const float y = (((v.y))+((m_positionalSpeed.y)));
    m_positionalSpeed.y = ((float)(y));
    const float z = (((v.z))+((m_positionalSpeed.z)));
    m_positionalSpeed.z = ((float)(z));
    const float sq = ((((((y)*(y)))+(((x)*(x)))))+(((z)*(z))));
    const float max = (s_maxPositionalSpeed);
    if (((sq)>(((max)*(max))))) {
        const float k = ((max)/(sqrtf(sq)));
        m_positionalSpeed.x = ((float)((((m_positionalSpeed.x))*(k))));
        m_positionalSpeed.y = ((float)((((m_positionalSpeed.y))*(k))));
        m_positionalSpeed.z = ((float)(((k)*((m_positionalSpeed.z)))));
    }
    snapSmall(m_positionalSpeed);
#else
    m_positionalSpeed.x += v.x;
    m_positionalSpeed.y += v.y;
    m_positionalSpeed.z += v.z;
    const float max = s_maxPositionalSpeed;
    const float sq  = m_positionalSpeed.y * m_positionalSpeed.y
                    + m_positionalSpeed.x * m_positionalSpeed.x
                    + m_positionalSpeed.z * m_positionalSpeed.z;
    if (sq > max * max)
    {
        const float k = max / sqrtf(sq);
        m_positionalSpeed.x *= k;
        m_positionalSpeed.y *= k;
        m_positionalSpeed.z *= k;
    }
    snapSmall(m_positionalSpeed);
#endif
}

 
void PointPhysicsNode::setPositionalAcceleration(const Vec3& a)
/* RECON: different 33:15631 */ {
    m_positionalAcceleration = a;
    snapSmall(m_positionalAcceleration);
}

 
 
void PointPhysicsNode::addSpeedAtAbsolutePosition(const Vec3&, const Vec3& v)
/* RECON: different 33:66669 */ {
    m_positionalSpeed.x += v.x; m_positionalSpeed.y += v.y; m_positionalSpeed.z += v.z;
    snapSmall(m_positionalSpeed);
}
void PointPhysicsNode::addSpeedAtRelativePosition(const Vec3&, const Vec3& v)
/* RECON: different 33:17019 */ {
    m_positionalSpeed.x += v.x; m_positionalSpeed.y += v.y; m_positionalSpeed.z += v.z;
    snapSmall(m_positionalSpeed);
}
void PointPhysicsNode::addAccelerationAtAbsolutePosition(const Vec3&, const Vec3& a)
/* RECON: different 33:38078 */ {
    m_positionalAcceleration.x += a.x; m_positionalAcceleration.y += a.y; m_positionalAcceleration.z += a.z;
    snapSmall(m_positionalAcceleration);
}
void PointPhysicsNode::addAccelerationAtRelativePosition(const Vec3&, const Vec3& a)
/* RECON: different 33:64625 */ {
    m_positionalAcceleration.x += a.x; m_positionalAcceleration.y += a.y; m_positionalAcceleration.z += a.z;
    snapSmall(m_positionalAcceleration);
}

const Vec3& PointPhysicsNode::getTangentSpeed(const Vec3&)        { return m_positionalSpeed; }
const Vec3& PointPhysicsNode::getTangentAcceleration(const Vec3&) { return m_positionalAcceleration; }
const Vec3& PointPhysicsNode::getPositionalAcceleration() const   { return m_positionalAcceleration; }

 
void PointPhysicsNode::updatePhysics(float dt)
/* RECON: different 33:12733 */ {
    if (!m_enabled)
        return;
    if (m_drag > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        
        float u = (((m_underWater))/((0.1f)));
        if (!((u)<((1)))) u = (1);
        const float dragMod = ((float)((((((1))-(u)))+(((u)*((25.0f)))))));
#else
        float u = m_underWater / 0.1f;
        if (u >= 1.0f)
            u = 1.0f;
        const float dragMod = 1.0f - u + u * 25.0f;
#endif
        updatePositionalDragSimple(0.1f, dragMod);
    }
    updatePositionalPhysics(dt);
#if DEDICATED && !defined(_MSC_VER)
     
    const __typeof__((physicsSystem()->getGravity())) gravity = (physicsSystem()->getGravity());
    m_positionalAcceleration.y = ((float)(((((gravity)*((m_gravityModifier))))+((m_positionalAcceleration.y)))));
#else
    m_positionalAcceleration.y = physicsSystem()->getGravity() * m_gravityModifier
                               + m_positionalAcceleration.y;
#endif
}

 
void  PointPhysicsNode::setDrag(float v)              { m_drag = v; }
float PointPhysicsNode::getDrag() const               { return m_drag; }
 
void  PointPhysicsNode::setMass(float v)              { m_mass = v; }
float PointPhysicsNode::getMass() const               { return m_mass; }
 
void  PointPhysicsNode::setGravityModifier(float v)   { m_gravityModifier = v; }
 
float PointPhysicsNode::getGravityModifier() const    { return m_gravityModifier; }
void  PointPhysicsNode::setHasSeparatePhysicsUpdate(bool v) { m_hasSeparatePhysicsUpdate = v; }
bool  PointPhysicsNode::getHasSeparatePhysicsUpdate() const { return m_hasSeparatePhysicsUpdate; }
 
void  PointPhysicsNode::setUnderWater(float v)        { m_underWater = v; }
float PointPhysicsNode::getUnderWater() const         { return m_underWater; }


void PointPhysicsNode::reset(bool full)
/* RECON: different 33:42145 */ {
    m_positionalSpeed.x = m_positionalSpeed.y = m_positionalSpeed.z = 0.0f;
    m_positionalAcceleration.x = m_positionalAcceleration.y = m_positionalAcceleration.z = 0.0f;
    m_localLinearSpeed.x = m_localLinearSpeed.y = m_localLinearSpeed.z = 0.0f;
    m_linearIntegrationVelocity.x = m_linearIntegrationVelocity.y = m_linearIntegrationVelocity.z = 0.0f;
    m_absolutePositionalSpeed.x = m_absolutePositionalSpeed.y = m_absolutePositionalSpeed.z = 0.0f;
    if (full)
    {
        if (m_object)
            m_lastPosition = m_object->getAbsolutePosition();
        else
            m_lastPosition.x = m_lastPosition.y = m_lastPosition.z = 0.0f;
        m_underWater = 0.0f;
    }
    else
    {
        m_positionalAcceleration.y = physicsSystem()->getGravity() * m_gravityModifier;
    }
    m_byte88 = false;
}

 
bool PointPhysicsNode::getIsSleeping() const
/* RECON: different 33:40288 */ {
    if (!m_enabled)
        return true;
    if (s_neverSleep == 1)
        return false;
    if (s_forceSleep == 1)
        return true;
    return m_sleepiness <= 0;
}

void PointPhysicsNode::setIsSleeping()
/* RECON: different 33:45692 */ {
    if (s_neverSleep == 1)
        m_sleepiness = m_sleepTimeout;
    else
        m_sleepiness = 0;
}

void PointPhysicsNode::setSleepiness(int n)
/* RECON: different 33:11499 */ {
    if (s_neverSleep == 1)
        m_sleepiness = m_sleepTimeout;
    else
        m_sleepiness = (s_forceSleep != 1) ? n : 0;
}

int PointPhysicsNode::getSleepiness() const
/* RECON: different 33:38620 */ {
    if (m_enabled)
    {
        if (s_neverSleep == 1) return m_sleepTimeout;
        if (s_forceSleep == 1) return 0;
        return m_sleepiness;
    }
    return m_sleepiness < 0 ? m_sleepiness : 0;
}

void PointPhysicsNode::setIsSleepier()
/* RECON: different 33:58813 */ {
    if (s_neverSleep != 1 && m_sleepiness > 0)
        --m_sleepiness;
}

 
 
void PointPhysicsNode::setIsAwake()
/* RECON: different 33:41441 */ {
    if (s_forceSleep == 1)
        return;
    const int was = m_sleepiness;
    m_sleepiness = m_sleepTimeout;
    if (was > 0)
        return;
    IObject* object = getObject();
    if (!object)
        return;
    if (object == getRootParent(object)
        && object->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate)
    {
        const float radius = object->getPhysicBoundingRadius();
        wakeUpObjects(object->getAbsolutePosition(), radius, object, false);
    }
}

bool PointPhysicsNode::getIsMobile() const  { return true; }
bool PointPhysicsNode::getIsPoint() const   { return true; }
const Vec3& PointPhysicsNode::getAbsolutePositionalSpeed() { return m_absolutePositionalSpeed; }
IPhysicsNode* PointPhysicsNode::getRootNode() { return this; }

 
void PointPhysicsNode::addRelativeImpulse(const Vec3&, const Vec3& v)
/* RECON: different 33:61906 */ {
    m_localLinearSpeed.x += v.x; m_localLinearSpeed.y += v.y; m_localLinearSpeed.z += v.z;
    snapSmall(m_localLinearSpeed);
}

void  PointPhysicsNode::setFloaterMod(float v)        { m_floaterMod = v; }
float PointPhysicsNode::getFloaterMod() const         { return m_floaterMod; }
const Vec3& PointPhysicsNode::getLinearIntegrationVelocity() const { return m_linearIntegrationVelocity; }
void  PointPhysicsNode::setLinearIntegrationVelocity(const Vec3& v) /* RECON: different 33:42779 */ { m_linearIntegrationVelocity = v; }

 
void PointPhysicsNode::postFrameUpdate()
/* RECON: different 33:14450 */ {
    const Vec3& pos = getAbsolutePosition();          
    const float px = pos.x, py = pos.y, pz = pos.z;
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float wx = (((30.0f))*((((px))-((m_lastPosition.x)))));
    const float wy = (((30.0f))*((((py))-((m_lastPosition.y)))));
    const float wz = (((30.0f))*((((pz))-((m_lastPosition.z)))));
    float vx = ((float)(wx)), vy = ((float)(wy)), vz = ((float)(wz));
    if ((((std::fabs(vx)))<((EPS)))) vx = 0.0f;
    if (((fabsf(wy))<((EPS)))) vy = 0.0f;
    if (((fabsf(wz))<((EPS)))) vz = 0.0f;
#else
    float vx = (px - m_lastPosition.x) * 30.0f;
    float vy = 30.0f * (py - m_lastPosition.y);
    float vz = 30.0f * (pz - m_lastPosition.z);
    if (fabsf(vx) < EPS) vx = 0.0f;
    if (fabsf(vy) < EPS) vy = 0.0f;
    if (fabsf(vz) < EPS) vz = 0.0f;
#endif
    m_absolutePositionalSpeed.x = vx;
    m_absolutePositionalSpeed.y = vy;
    m_absolutePositionalSpeed.z = vz;
    m_lastPosition.x = px;
    m_lastPosition.y = py;
    m_lastPosition.z = pz;
}

void  PointPhysicsNode::setLocalLinearSpeed(const Vec3& v)   /* RECON: different 33:35755 */ { m_localLinearSpeed = v; }
const Vec3& PointPhysicsNode::getLocalLinearSpeed() const    { return m_localLinearSpeed; }
void  PointPhysicsNode::setOtherCollisionLod(int v)          { m_otherCollisionLod = v; }
int   PointPhysicsNode::getOtherCollisionLod() const         { return m_otherCollisionLod; }
 
void  PointPhysicsNode::setSleepTimeout(int v)               { m_sleepTimeout = v; }

 
 
 
 
 
void PointPhysicsNode::updatePositionalDragSimple(float radius, float dragMod)
/* RECON: different 33:15775 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    const Vec3 scaled(((float)((((m_positionalSpeed.x))*((dragMod))))),
        ((float)((((m_positionalSpeed.y))*((dragMod))))),
        ((float)((((dragMod))*((m_positionalSpeed.z))))));
    const Vec3 wind = physicsSystem()->getWind();
    const float r2 = (((radius))*((radius)));
    const float inv = (((1))/((m_mass)));
    const float ax = (float)((((scaled.x - wind.x) * -3.1415927f) * r2) * m_drag * inv);
    const float ay = (float)((((scaled.y - wind.y) * -3.1415927f) * r2) * m_drag * inv);
    const float az = (float)((((scaled.z - wind.z) * -3.1415927f) * r2) * m_drag * inv);
    const Vec3 a(ax, ay, az);
    addAccelerationAtAbsolutePosition(Vec3::getZero(), a);
#else
    if (!m_enabled)
        return;
    const Vec3 scaledSpeed(m_positionalSpeed.x * dragMod,
                              m_positionalSpeed.y * dragMod,
                              m_positionalSpeed.z * dragMod);
    const Vec3 wind = physicsSystem()->getWind();
    const float rx = scaledSpeed.x - wind.x;
    const float ry = scaledSpeed.y - wind.y;
    const float rz = scaledSpeed.z - wind.z;
    const float r2 = radius * radius;
    const float invMass = 1.0f / m_mass;
    Vec3 a;
    a.x = (rx * -3.1415927f) * r2 * m_drag * invMass;
    a.y = (ry * -3.1415927f) * r2 * m_drag * invMass;
    a.z = (rz * -3.1415927f) * r2 * m_drag * invMass;
    addAccelerationAtAbsolutePosition(Vec3::getZero(), a);
#endif
}

 
 
void PointPhysicsNode::updatePositionalPhysics(float dt)
/* RECON: different 33:40267 */ {
    if (!m_enabled)
        return;
    addPositionalSpeed(m_localLinearSpeed);
    const float ox = m_positionalSpeed.x, oy = m_positionalSpeed.y, oz = m_positionalSpeed.z;
    Vec3 dv;
    dv.x = dt * m_positionalAcceleration.x;
    dv.y = dt * m_positionalAcceleration.y;
    dv.z = dt * m_positionalAcceleration.z;
    addPositionalSpeed(dv);
#if DEDICATED && !defined(_MSC_VER)
     
    
    m_linearIntegrationVelocity.x = ((float)((((((m_positionalSpeed.x))+((ox))))*((0.5f)))));
    m_linearIntegrationVelocity.y = ((float)((((((m_positionalSpeed.y))+((oy))))*((0.5f)))));
    m_linearIntegrationVelocity.z = ((float)((((0.5f))*((((m_positionalSpeed.z))+((oz)))))));
#else
    m_linearIntegrationVelocity.x = (m_positionalSpeed.x + ox) * 0.5f;
    m_linearIntegrationVelocity.y = (m_positionalSpeed.y + oy) * 0.5f;
    m_linearIntegrationVelocity.z = 0.5f * (m_positionalSpeed.z + oz);
#endif
    snapSmall(m_linearIntegrationVelocity);

    const Vec3& p = m_object->getAbsolutePosition();
    Vec3 np;
#if DEDICATED && !defined(_MSC_VER)
     
    np.x = ((float)((((p.x))+((((dt))*((m_linearIntegrationVelocity.x)))))));
    np.y = ((float)((((p.y))+((((dt))*((m_linearIntegrationVelocity.y)))))));
    np.z = ((float)((((p.z))+((((dt))*((m_linearIntegrationVelocity.z)))))));
#else
    np.x = p.x + dt * m_linearIntegrationVelocity.x;
    np.y = p.y + dt * m_linearIntegrationVelocity.y;
    np.z = p.z + dt * m_linearIntegrationVelocity.z;
#endif
    if (grenade_trace::selected(m_object))
    {
        grenade_trace::log(m_object, "physics",
            "dt=%.9g from=(%.9g,%.9g,%.9g) to=(%.9g,%.9g,%.9g) "
            "velocity=(%.9g,%.9g,%.9g) acceleration=(%.9g,%.9g,%.9g) "
            "impulse_speed=(%.9g,%.9g,%.9g) integration=(%.9g,%.9g,%.9g) "
            "drag=%.9g mass=%.9g gravity_modifier=%.9g",
            dt, p.x, p.y, p.z, np.x, np.y, np.z,
            m_positionalSpeed.x, m_positionalSpeed.y, m_positionalSpeed.z,
            m_positionalAcceleration.x, m_positionalAcceleration.y, m_positionalAcceleration.z,
            m_localLinearSpeed.x, m_localLinearSpeed.y, m_localLinearSpeed.z,
            m_linearIntegrationVelocity.x, m_linearIntegrationVelocity.y, m_linearIntegrationVelocity.z,
            m_drag, m_mass, m_gravityModifier);
    }
    m_object->setAbsolutePosition(np);

    m_positionalAcceleration.x = m_positionalAcceleration.y = m_positionalAcceleration.z = 0.0f;
    m_localLinearSpeed.x = m_localLinearSpeed.y = m_localLinearSpeed.z = 0.0f;
}

}  
}  
}  
/* RECON: missing 33:11464 dice::hfe::world::StaticPhysicsNode::setCenterOfMassOffset */
/* RECON: missing 33:11580 dice::hfe::world::StaticPhysicsNode::setPositionalFriction */
/* RECON: missing 33:12789 dice::hfe::world::StaticPhysicsNode::setRotationalSpeed */
/* RECON: missing 33:13513 dice::hfe::world::StaticPhysicsNode::getInverseInertia */
/* RECON: missing 33:14205 dice::hfe::world::StaticPhysicsNode::setAbsoluteTransformation */
/* RECON: missing 33:15964 dice::hfe::world::StaticPhysicsNode::getIsPlatformPhysics */
/* RECON: missing 33:17289 dice::hfe::world::StaticPhysicsNode::getLocalAngularSpeed */
/* RECON: missing 33:18256 dice::hfe::world::StaticPhysicsNode::setAngularIntegrationVelocity */
/* RECON: missing 33:18778 dice::hfe::world::StaticPhysicsNode::getInertiaModifier */
/* RECON: missing 33:18874 dice::hfe::world::StaticPhysicsNode::setDragModifier */
/* RECON: missing 33:20222 dice::hfe::world::StaticPhysicsNode::addFrictionAtAbsolutePosition */
/* RECON: missing 33:24341 dice::hfe::world::StaticPhysicsNode::setRotationalAcceleration */
/* RECON: missing 33:25667 dice::hfe::world::StaticPhysicsNode::hasLatencyCompensation */
/* RECON: missing 33:27417 dice::hfe::world::StaticPhysicsNode::getRotationalSpeed */
/* RECON: missing 33:27433 dice::hfe::world::StaticPhysicsNode::updateLatencyState */
/* RECON: missing 33:29731 dice::hfe::world::StaticPhysicsNode::setLocalAngularSpeed */
/* RECON: missing 33:30202 dice::hfe::world::StaticPhysicsNode::addRotationalSpeed */
/* RECON: missing 33:31670 dice::hfe::world::StaticPhysicsNode::setDragOffset */
/* RECON: missing 33:32945 dice::hfe::world::StaticPhysicsNode::setCenterOfCollisionOffset */
/* RECON: missing 33:34051 dice::hfe::world::StaticPhysicsNode::getDragOffset */
/* RECON: missing 33:40445 dice::hfe::world::StaticPhysicsNode::getHasContact */
/* RECON: missing 33:40533 dice::hfe::world::StaticPhysicsNode::addRotationalAccelerationAtAbsolutePosition */
/* RECON: missing 33:42960 dice::hfe::world::StaticPhysicsNode::getCenterOfMassOffset */
/* RECON: missing 33:50810 dice::hfe::world::StaticPhysicsNode::getRotationalAcceleration */
/* RECON: missing 33:50828 dice::hfe::world::StaticPhysicsNode::getPrevTransformation */
/* RECON: missing 33:51222 dice::hfe::world::StaticPhysicsNode::getIsInAir */
/* RECON: missing 33:51638 dice::hfe::world::StaticPhysicsNode::setInertiaModifier */
/* RECON: missing 33:51718 dice::hfe::world::StaticPhysicsNode::getAngularIntegrationVelocity */
/* RECON: missing 33:51968 dice::hfe::world::StaticPhysicsNode::setOldPosition */
/* RECON: missing 33:52691 dice::hfe::world::StaticPhysicsNode::setHasContact */
/* RECON: missing 33:54373 dice::hfe::world::StaticPhysicsNode::getCenterOfCollisionOffset */
/* RECON: missing 33:54676 dice::hfe::world::StaticPhysicsNode::getDragModifier */
/* RECON: missing 33:55121 dice::hfe::world::StaticPhysicsNode::setIsPlatformPhysics */
/* RECON: missing 33:56605 dice::hfe::world::StaticPhysicsNode::setAbsolutePosition */
/* RECON: missing 33:57912 dice::hfe::world::StaticPhysicsNode::setIsInAir */
/* RECON: missing 33:62572 dice::hfe::world::StaticPhysicsNode::getShouldGravityCompensateOnContact */
/* RECON: missing 33:64175 dice::hfe::world::StaticPhysicsNode::setPrevTransformation */
/* RECON: missing 33:65108 dice::hfe::world::StaticPhysicsNode::getPositionalFriction */
/* RECON: missing 33:65749 dice::hfe::world::StaticPhysicsNode::getRotationalFriction */
/* RECON: missing 33:66734 dice::hfe::world::StaticPhysicsNode::initLatencyCompensation */
/* RECON: missing 33:66759 dice::hfe::world::StaticPhysicsNode::getLatencyCompensatedTransformation */
/* RECON: missing 33:67061 dice::hfe::world::StaticPhysicsNode::addPositionalAccelerationToRootParent */
/* RECON: missing 33:67401 dice::hfe::world::StaticPhysicsNode::setRotationalFriction */
