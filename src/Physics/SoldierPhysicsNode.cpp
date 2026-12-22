/* RECON: partial 33:3591 */ #line 1 "Physics/SoldierPhysicsNode.cpp"
 

#include "SoldierPhysicsNode.h"
#include "../Platform/X87Compat.h"
#include "DragArithmetic.h"
#include "SoldierArithmetic.h"

#include <math.h>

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

 
 
 
float* const g_posDampVar      = Vars::getFloat("p-pos-damp", 0.99000001f);         
float* const g_posDampWaterVar = Vars::getFloat("p-pos-damp-water", 0.89999998f);   
int*   const g_phyPrintVar     = Vars::getInt("phy-print", -1);                     

typedef object_detail::LayoutAccess L;

static const float EPS = 0.000001f;

static inline void snapSmall(Vec3& v)
/* RECON: unverified */ {
    if (fabsf(v.x) < EPS) v.x = 0.0f;
    if (fabsf(v.y) < EPS) v.y = 0.0f;
    if (fabsf(v.z) < EPS) v.z = 0.0f;
}

static inline void zero(Vec3& v) /* RECON: unverified */ { v.x = v.y = v.z = 0.0f; }

 
 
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
    zero(m_rotationalSpeed);
    m_positionalFriction = m_positionalAcceleration;      
    m_frictionCount = 0;
    zero(m_collidingMeshTangentSpeed);
    m_tangentSpeedTtl = 0;
    m_prevTransformation = Mat4::getIdentity();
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

void SoldierPhysicsNode::setAbsoluteTransformation(const Mat4& m) { m_object->setAbsoluteTransformation(m); }
void SoldierPhysicsNode::setAbsolutePosition(const Vec3& p)       { m_object->setAbsolutePosition(p); }

const Mat4& SoldierPhysicsNode::getPrevTransformation() const
{
    if (m_prevTransformationIsObjects)
        return m_object->getAbsoluteTransformation();
    return m_prevTransformation;
}

 
void SoldierPhysicsNode::setPrevTransformation(const Mat4& m)
/* RECON: different 33:33694 */ {
    m_prevTransformationIsObjects = false;
    m_prevTransformation = m;
}

const Vec3& SoldierPhysicsNode::getPositionalSpeed() const
/* RECON: different 33:52581 */ {
    if (L::parent(m_object))
        return Vec3::getZero();
    return m_positionalSpeed;
}

const Vec3& SoldierPhysicsNode::getRotationalSpeed() const
/* RECON: different 33:50232 */ {
    if (L::parent(m_object))
        return Vec3::getZero();
    return m_rotationalSpeed;
}

 
void SoldierPhysicsNode::setRotationalSpeed(const Vec3& v)
/* RECON: different 33:53421 */ {
    m_rotationalSpeed.y = v.y;
    snapSmall(m_rotationalSpeed);
}

void SoldierPhysicsNode::addRotationalSpeed(const Vec3& v)
/* RECON: different 33:17003 */ {
    m_rotationalSpeed.y = v.y + m_rotationalSpeed.y;
    snapSmall(m_rotationalSpeed);
}

void SoldierPhysicsNode::setPositionalFriction(const Vec3& v)
/* RECON: different 33:63107 */ {
    m_positionalFriction = v;
    snapSmall(m_positionalFriction);
}

 
void SoldierPhysicsNode::addFrictionAtAbsolutePosition(const Vec3&, const Vec3& f)
/* RECON: different 33:17364 */ {
    if (!m_enabled)
        return;
#if DEDICATED && !defined(_MSC_VER)
    m_positionalFriction=soldier_arithmetic::frictionMean(m_positionalFriction,f,m_frictionCount);
    const unsigned int next=static_cast<unsigned int>(m_frictionCount)+1u;
    std::memcpy(&m_frictionCount,&next,sizeof(next));
#else
    const float n = static_cast<float>(m_frictionCount);
    const float sz = m_positionalFriction.z * n + f.z;
    const float sx = m_positionalFriction.x * n + f.x;
    const float sy = m_positionalFriction.y * n + f.y;
    const float inv = 1.0f / static_cast<float>(m_frictionCount + 1);
    m_positionalFriction.x = sx * inv;
    m_positionalFriction.y = sy * inv;
    m_positionalFriction.z = sz * inv;
    ++m_frictionCount;
#endif
}

 
 
 
void SoldierPhysicsNode::updatePositionalDragSimple(float radius, float dragMod)
/* RECON: different 33:66659 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    if (!m_enabled) return;
    const Vec3 scaled(((float)((((m_positionalSpeed.x))*((dragMod))))),
        ((float)((((m_positionalSpeed.y))*((dragMod))))),
        ((float)((((dragMod))*((m_positionalSpeed.z))))));
    const Vec3 wind=physicsSystem()->getWind();
    const float inv=(((1))/((m_mass)));
    const float dragX = (scaled.x - wind.x) * 3.1415927f * radius * radius * m_drag * inv;
    const float dragY = (scaled.y - wind.y) * 3.1415927f * radius * radius * m_drag * inv;
    const float dragZ = (scaled.z - wind.z) * 3.1415927f * radius * radius * m_drag * inv;
    m_positionalAcceleration.x = m_positionalAcceleration.x - dragX;
    m_positionalAcceleration.y = m_positionalAcceleration.y - dragY;
    m_positionalAcceleration.z = m_positionalAcceleration.z - dragZ;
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

 
 
 
 
void SoldierPhysicsNode::updatePositionalPhysics(float dt)
/* RECON: different 33:20322 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace drag_arithmetic;
    if (!m_enabled) return;
    const Vector accel={m_positionalAcceleration.x,m_positionalAcceleration.y,
        m_positionalAcceleration.z};
    const float sq=squared(accel);
    if (((sq)>((1000000)))) {
        const float k=(((1000))/(root(sq)));
        m_positionalAcceleration.y=((float)((((m_positionalAcceleration.y))*(k))));
        m_positionalAcceleration.x=((float)((((m_positionalAcceleration.x))*(k))));
        m_positionalAcceleration.z=((float)((((m_positionalAcceleration.z))*(k))));
    }
    const Vector friction={m_positionalFriction.x,m_positionalFriction.y,m_positionalFriction.z};
    if (squared(friction) > 62500) zero(m_positionalFriction);
    if (*g_phyPrintVar!=-1) printDebug();
    addPositionalSpeed(m_localLinearSpeed);
    const Vec3 before=m_positionalSpeed;
    const Vec3 step(((float)((((((m_positionalFriction.x))+((m_positionalAcceleration.x))))*((dt))))),
        ((float)((((((m_positionalFriction.y))+((m_positionalAcceleration.y))))*((dt))))),
        ((float)((((((m_positionalFriction.z))+((m_positionalAcceleration.z))))*((dt))))));
    addPositionalSpeed(step);
    float water=(m_underWater);
    if (!(((1))>(water))) water=(1);
    if (((water)>((0.050000001f))) && (((0.5f))>(water))) water=(0.5f);
    const float damping=(((((((1))-(water)))*((*g_posDampVar))))+(((water)*((*g_posDampWaterVar)))));
    const Vector speed={(((m_positionalSpeed.x))*(damping)),(((m_positionalSpeed.y))*(damping)),
        ((damping)*((m_positionalSpeed.z)))};
    m_positionalSpeed=Vec3(((float)(speed.x)),((float)(speed.y)),((float)(speed.z)));
    m_linearIntegrationVelocity=Vec3(((float)((((((before.x))+(speed.x)))*((0.5f))))),
        ((float)(((((speed.y)+((before.y))))*((0.5f))))),
        ((float)(((((speed.z)+((before.z))))*((0.5f))))));
    const Vec3& here=getAbsolutePosition();
    const Vec3 there(((float)((((here.x))+((((dt))*((m_linearIntegrationVelocity.x))))))),
        ((float)((((here.y))+((((dt))*((m_linearIntegrationVelocity.y))))))),
        ((float)((((here.z))+((((dt))*((m_linearIntegrationVelocity.z))))))));
    setAbsolutePosition(there);
    zero(m_positionalAcceleration); zero(m_positionalFriction); zero(m_localLinearSpeed);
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

    if (*g_phyPrintVar != -1)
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
    const float damping = (1.0f - underWater) * *g_posDampVar + underWater * *g_posDampWaterVar;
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
/* RECON: unverified 33:20869 */ {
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

void SoldierPhysicsNode::setHasSeparatePhysicsUpdate(bool v) { m_hasSeparatePhysicsUpdate = v; }

 
void SoldierPhysicsNode::reset(bool full)
/* RECON: different 33:16770 */ {
    PointPhysicsNode::reset(full);
    zero(m_positionalFriction);
    m_frictionCount = 0;
    zero(m_rotationalSpeed);
    zero(m_collidingMeshTangentSpeed);
    m_tangentSpeedTtl = 0;
    if (full)
    {
        m_prevTransformationIsObjects = true;
        m_latencyIndex = 0;
        if (m_latency)
        {
            for (int i = 0; i < 16; ++i)
            {
                m_latency[i].position = Vec3::getZero();
                m_latency[i].rotation.w = 1.0f;
                m_latency[i].rotation.x = 0.0f;
                m_latency[i].rotation.y = 0.0f;
                m_latency[i].rotation.z = 0.0f;
                m_latency[i].pose = 0;                      
                m_latency[i].pad[0] = m_latency[i].pad[1] = m_latency[i].pad[2] = 0;
            }
        }
    }
}

bool SoldierPhysicsNode::getIsSleeping() const { return false; }
void SoldierPhysicsNode::setIsSleeping()       {}
void SoldierPhysicsNode::setSleepiness(int)    {}
int  SoldierPhysicsNode::getSleepiness() const { return 1; }
void SoldierPhysicsNode::setIsSleepier()       {}
void SoldierPhysicsNode::setIsAwake()          { PointPhysicsNode::setIsAwake(); }
bool SoldierPhysicsNode::getIsPoint() const    { return false; }

 
void SoldierPhysicsNode::initLatencyCompensation()
/* RECON: different 33:16705 */ {
    LatencyEntry* ring = new LatencyEntry[16];
    for (int i = 0; i < 16; ++i)
    {
        ring[i].position.x = ring[i].position.y = ring[i].position.z = 0.0f;
        ring[i].rotation.x = ring[i].rotation.y = ring[i].rotation.z = 0.0f;
        ring[i].rotation.w = 1.0f;
        ring[i].pose = 0;                                   
        ring[i].pad[0] = ring[i].pad[1] = ring[i].pad[2] = 0;
    }
    m_latency = ring;
}

bool SoldierPhysicsNode::hasLatencyCompensation() { return m_latency != 0; }

 
 
void SoldierPhysicsNode::updateLatencyState()
/* RECON: different 33:47083 */ {
    if (!m_latency)                                                         
        return;

    const Mat4& transform = getAbsoluteTransformation();                    

    LatencyEntry& entry = m_latency[m_latencyIndex];                        
    entry.position.x = transform.m[12];
    entry.position.y = transform.m[13];
    entry.position.z = transform.m[14];

    Quat rotation;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;                                                      
    rotation.fromMat(transform);
    entry.rotation = rotation;

    entry.pose = static_cast<unsigned char>(
        static_cast<Soldier*>(m_object)->getPose());                        

    ++m_latencyIndex;
    if (m_latencyIndex == 16)
        m_latencyIndex = 0;
}

 
 
 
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

IPhysicsNode* SoldierPhysicsNode::getRootNode()
{
    return static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(m_object)));
}


 
void SoldierPhysicsNode::setCollidingMeshTangentSpeed(const Vec3& v)
/* RECON: different 33:33639 */ {
    m_collidingMeshTangentSpeed = v;
    m_tangentSpeedTtl = 20;
}

void SoldierPhysicsNode::getCollidingMeshTangentSpeed(Vec3& out)
/* RECON: different 33:16865 */ {
    if (m_tangentSpeedTtl <= 0)
    {
        out.x = out.y = out.z = 0.0f;
        return;
    }
    --m_tangentSpeedTtl;
    out = m_collidingMeshTangentSpeed;
}

void SoldierPhysicsNode::printDebug() const /* RECON: different 33:14043 */ {}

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
