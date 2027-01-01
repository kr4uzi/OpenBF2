/* RECON: partial 33:2746 */ #line 1 "Physics/PhysicsWing.cpp"
 
#include <iostream>
#include "PhysicsWing.h"
#include "WingArithmetic.h"

#include <math.h>

#include "BasicPhysicsSystem.h"                               
#include "HeightmapCluster.h"                                 
#include "../Core/System.h"                                   
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/Game/Wing.h"                        
#include "../Game/Objects/RotationalBundleLeaves.h"           

#include "../Core/Ids.h"
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/ObjectLayoutAccess.h"               
#include "../Game/Utility/Vars.h"

namespace {
    int* const g_forceSleeping = dice::hfe::Vars::getInt("phy-force-sleeping", 0);
    int* const g_forceAwake    = dice::hfe::Vars::getInt("phy-force-awake", 0);
    float* const g_belowWaterLiftMod = dice::hfe::Vars::getFloat("phy-wing-water-mod", 10.0f);
}

namespace dice {
namespace hfe {
namespace world {

extern IBase* basicPhysicsSystem;                             
extern IBase* heightmapCluster;                               

 
 
static inline void setWingMatrixIdentity(Mat4& matrix) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    float* values = matrix.m;
    for (int i = 3; i != -1; --i)
    {
        values[0] = 0.0f;
        values[1] = 0.0f;
        values[2] = 0.0f;
        values[3] = 0.0f;
        values += 4;
    }
    matrix.m[0] = matrix.m[5] = matrix.m[10] = matrix.m[15] = 1.0f;
}

PhysicsWing::PhysicsWing(const WingTemplate* wingTemplate, const IObject* object)
    : PhysicsNode()
    , m_refCount(1)                                                                   
{
    setWingMatrixIdentity(m_matrix);
    m_object2 = object;
    m_template = wingTemplate;
    m_startTick = -1;
}

void PhysicsWing::reset(bool full)
{
    PhysicsNode::reset(full);
    m_startTick = -1;
}

 
void PhysicsWing::setIsSleeping()
/* RECON: different 33:48453 */ {
    if (*g_forceAwake == 1)
    {
        m_sleepiness = m_sleepTimeout;                                                
        m_object->updateFlags(0x800u, 0u);                                            
        return;
    }
    m_sleepiness = 0;
    m_object->updateFlags(0u, 0x800u);
}
void PhysicsWing::setSleepiness(int sleepiness)
/* RECON: different 33:60399 */ {
    if (*g_forceAwake == 1)
    {
        m_sleepiness = m_sleepTimeout;
        m_object->updateFlags(0x800u, 0u);
        return;
    }
    if (*g_forceSleeping == 1)
    {
        m_sleepiness = 0;
        m_object->updateFlags(0u, 0x800u);
        return;
    }
    if (sleepiness <= 0)
    {
        if (object_detail::LayoutAccess::flags(m_object) & 0x800u)                    
            m_object->updateFlags(0u, 0x800u);
    }
    else
    {
        if (!(object_detail::LayoutAccess::flags(m_object) & 0x800u))
            m_object->updateFlags(0x800u, 0u);
    }
    m_sleepiness = sleepiness;
}
void PhysicsWing::setIsSleepier()
/* RECON: different 33:35098 */ {
    if (*g_forceAwake == 1)
        return;
    if (m_sleepiness > 1)
    {
        --m_sleepiness;
    }
    else if (m_sleepiness == 1)
    {
        m_sleepiness = 0;
        m_object->updateFlags(0u, 0x800u);
    }
}

void PhysicsWing::setIsAwake()
/* RECON: different 33:33440 */ {
    if (*g_forceSleeping == 1)
        return;
    if (m_sleepiness <= 0)
        m_object->updateFlags(0x800u, 0u);
    m_sleepiness = m_sleepTimeout;
}


PhysicsWing::~PhysicsWing() /* RECON: unverified */ {}                                                        

 
 
 
void PhysicsWing::addRef()  { ++m_refCount; }

int  PhysicsWing::getRef()  { return m_refCount; }

int  PhysicsWing::release()
{
    int left = m_refCount;
    --left;
    m_refCount = left;
    if (left == 0)
        delete this;
    return left;
}

void* PhysicsWing::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<PhysicsWing*>(this);
    return iid == IID_IPhysicsNode ? const_cast<PhysicsWing*>(this) : 0;
}


 
 
 
LiveScalar calculateLift(const Vec3& airflow, const Vec3&, const Vec3& surfaceNormal, float scale)
/* RECON: different 33:64523 */ {
#if DEDICATED && !defined(_MSC_VER)
#if defined(BF2_WING_ASIN)
     
    return wing_arithmetic::lift(airflow,surfaceNormal,scale,BF2_WING_ASIN);
#else
    return wing_arithmetic::lift(airflow,surfaceNormal,scale);
#endif
#else
    const float speed = sqrtf(airflow.x * airflow.x + airflow.y * airflow.y + airflow.z * airflow.z);
    if (speed == 0.0f)
        return 0.0f;

    const float inv = 1.0f / speed;
    Vec3 dir;
    dir.x = airflow.x * inv;
    dir.y = airflow.y * inv;
    dir.z = airflow.z * inv;

    const float dot = dir.z * surfaceNormal.z + dir.x * surfaceNormal.x + dir.y * surfaceNormal.y;

    float curve = 0.0f;
    if (dot != 0.0f)
    {
        float t = dot;
        if (t > 1.0f)  t = 1.0f;
        if (t < -1.0f) t = -1.0f;
        if (t > 1.0f)  t = 1.0f;                                  
        const float degrees = asinf(t) * 57.295776f;
        if (fabsf(degrees) < 45.0f)
        {
            const float fold = (degrees < 0.0f) ? degrees + 45.0f : 45.0f - degrees;
            curve = fold * degrees / 506.25f;                     
        }
    }

    return (curve * 0.75f + dot * 0.25f) * speed * speed * scale * 0.0024999999f;
#endif
}

static inline void assignVector(Vec3& out, const Vec3& value) /* RECON: unverified */ { out.set(value.x, value.y, value.z); } // [CHOSEN, not recovered] stands for an assignment operator

static inline Vec3 vectorDifference(const Vec3& a, const Vec3& b) /* RECON: unverified */ { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); } // [CHOSEN, not recovered] stands for a subtraction operator

void PhysicsWing::updatePhysics(float)                                              
/* RECON: different 33:49460 */ {
#if DEDICATED && !defined(_MSC_VER)
#include "WingPhysics.inl"
#else
     
    if (m_template->m_startDelay > 0.0f)                                              
    {
        if (m_startTick == -1)                                                        
        {
            m_startTick = static_cast<int>(30.0f * m_template->m_startDelay
                                           + static_cast<float>(WorldPref::getTickCount()));
            return;
        }
         
        if (static_cast<unsigned int>(m_startTick)
                > static_cast<unsigned int>(WorldPref::getTickCount()))
            return;
    }

     
    if (IPhysicsNode* root = getRootNode())                                           
        setSleepiness(root->getSleepiness());                                         
    if (getIsSleeping())                                                              
        return;

     
     
     
    const float liftScale = m_template->m_flapLift + m_template->m_wingLift;          
    const float scale = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()    
                      * liftScale / -9.8199997f;

    PhysicsNode* const top = getTopFixParent();
    const float* const tm = top->getAbsoluteTransformation().m;                       
    const float* const rm = getRelativeTransformation().m;                            

    Vec3 local;
    local.x = m_template->m_positionOffset.x + rm[12];                                
    local.y = m_template->m_positionOffset.y + rm[13];
    local.z = m_template->m_positionOffset.z + rm[14];

    Vec3 offset;
    offset.x = tm[4] * local.y + tm[0] * local.x + tm[8]  * local.z;
    offset.y = tm[9] * local.z + (tm[5] * local.y + tm[1] * local.x);
    offset.z = tm[10] * local.z + tm[6] * local.y + tm[2] * local.x;

    const Vec3& parentPosition = m_object->getParent()->getAbsolutePosition();         
    Vec3 at;
    at.x = parentPosition.x + offset.x;
    at.y = parentPosition.y + offset.y;
    at.z = parentPosition.z + offset.z;

     
    const float water = static_cast<IHeightmapCluster*>(heightmapCluster)
                            ->getWaterLevelInWorldCoords(at.x, at.z);                 
    Vec3 airflow;
    bool underWater;
    if (water <= at.y)
    {
        underWater = false;
        const Vec3& tangent = getTangentSpeed(at);                                    
        const Vec3 wind = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getWind();    
        airflow.x = tangent.x - wind.x;
        airflow.y = tangent.y - wind.y;
        airflow.z = tangent.z - wind.z;
    }
    else
    {
        underWater = true;
        airflow = getTangentSpeed(at);
    }

     
    Vec3 wingUp;
    wingUp.x = m_matrix.m[4];
    wingUp.y = m_matrix.m[5];
    wingUp.z = m_matrix.m[6];

    Vec3 wingForward;                                                                 
    wingForward.x = m_matrix.m[8];
    wingForward.y = m_matrix.m[9];
    wingForward.z = m_matrix.m[10];

    const float lift = calculateLift(airflow, wingForward, wingUp, scale);

    float f;
    if (underWater)
    {
        f = lift * *g_belowWaterLiftMod;                                               
    }
    else
    {
        float altitude = at.y / static_cast<IPhysicsSystem*>(basicPhysicsSystem)
                                    ->getAirDensityZeroAtHeight();                    
        if (altitude > 1.0f) altitude = 1.0f;
        if (altitude < 0.0f) altitude = 0.0f;
        f = lift * (1.0f - altitude);
    }
    if (f > 200.0f)  f = 200.0f;
    if (f < -200.0f) f = -200.0f;

    const float along = -f;
    Vec3 force;
    force.x = m_matrix.m[4] * along;
    force.y = m_matrix.m[5] * along;
    force.z = m_matrix.m[6] * along;
    getTopFixParent()->addAccelerationAtAbsolutePosition(at, force);                  

     
    if (!m_template->m_liftRegulated)                                                 
        return;

    const float speed = sqrtf(airflow.x * airflow.x + airflow.y * airflow.y + airflow.z * airflow.z);
    Vec3 along3;                                                                      
    along3.x = tm[8]  * speed;
    along3.y = tm[9]  * speed;
    along3.z = tm[10] * speed;

    const float regulatedLift = calculateLift(along3, wingForward, wingUp, scale);
    const float neutral = static_cast<Wing*>(m_object)->calculateNeutralLift(
                              along3, -m_template->m_pitchOffset, scale);             

     
    float value = -(neutral * m_template->m_wingToRegulatorRatio                      
                    + regulatedLift
                    + m_template->m_regulateToLift);                                  
    value = value * static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() / -9.8199997f;
    if (value > 1.0f)  value = 1.0f;
    if (value < -1.0f) value = -1.0f;
    static_cast<Wing*>(m_object)->m_liftRegulator = value;                            
#endif
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:2754 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
