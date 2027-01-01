/* RECON: partial 33:2730 */ #line 1 "Physics/PhysicsSpring.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../Platform/NumericPolicyCheck.h"
#endif

 

#include "PhysicsSpring.h"
#include "EngineArithmetic.h"
#include "MomentArithmetic.h"
#include "ResponseArithmetic.h"

#include <math.h>
#include <iostream>

#include "BasicPhysicsSystem.h"                               
#include "IResponsePhysics.h"                                 
#include "../Core/Debug.h"                                    
#include "../Core/Ids.h"
#include "../Game/Objects/EngineTemplate.h"                   
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/IObjectTemplate.h"                  
#include "../Game/Objects/Game/EngineBase.h"                  
#include "../Game/Objects/Game/Spring.h"                      
#include "../Game/Objects/ObjectLayoutAccess.h"               
#include "../Game/Objects/TemplateLeaves.h"                   
#include "../Game/Utility/Vars.h"
#include "../Math/Mat4.h"
#include "../Platform/X87Compat.h"

namespace {
    int* const   g_forceSleeping       = dice::hfe::Vars::getInt("phy-force-sleeping", 0);
    int* const   g_forceAwake          = dice::hfe::Vars::getInt("phy-force-awake", 0);
    float* const g_wheelFrictionLoss   = dice::hfe::Vars::getFloat("phy-fri-wheel", 0.99f);
    float* const g_wheelFrictionLoss2  = dice::hfe::Vars::getFloat("phy-fri-wheel2", 1.0f);
    float* const g_wheelInertia        = dice::hfe::Vars::getFloat("wheel-inertia", 0.1f);
    int* const   g_debugSpringOnServer = dice::hfe::Vars::getInt("phy-spring-server-debug", 1);
    int* const   g_debugSpringOnClient = dice::hfe::Vars::getInt("phy-spring-client-debug", 0);
    float* const g_torqueMult          = dice::hfe::Vars::getFloat("wh-torque-mult", 0.5f);
    float* const g_torqueOffs          = dice::hfe::Vars::getFloat("wh-torque-offs", 1.0f);
}

namespace dice {
namespace hfe {
namespace world {

extern IBase* basicPhysicsSystem;                             


 
 
PhysicsSpring::PhysicsSpring(const SpringTemplate* springTemplate, const IObject*)
    : PhysicsNode()
    , m_refCount(1)
    , m_relationToParentPosition(0.0f, 0.0f, 0.0f)
    , m_deflection(0.0f, 0.0f, 0.0f)
/* RECON: different 33:45226 33:66180 */ {
    m_relationToParentPosition.x = 0.0f;
    m_deflection.x = 0.0f;
    m_float24C = 0.0f;
    m_wheelSpin = 0.0f;
    m_wheelAngle = 0.0f;
    m_fixToParent = false;                                                            
    m_template = springTemplate;                                                      
}

void PhysicsSpring::setRelationToParentPosition(const Vec3& position)
{
    m_relationToParentPosition.set(position.x, position.y, position.z);
}

 
void PhysicsSpring::reset()
/* RECON: different 33:29855 */ {
    PhysicsNode::reset(true);
    m_deflection.x = 0.0f;
    m_deflection.y = 0.0f;
    m_deflection.z = 0.0f;
    m_float24C = 0.0f;
    m_wheelSpin = 0.0f;
    m_wheelAngle = 0.0f;
}

 
static inline void setVec3(Vec3& v, float x, float y, float z)
/* RECON: unverified */ {
    v.x = x;
    v.y = y;
    v.z = z;
}

PhysicsSpring::~PhysicsSpring() /* RECON: unverified */ {}                                                    

 
 
 
 
 
void PhysicsSpring::addRef()  { ++m_refCount; }

int  PhysicsSpring::getRef()  { return m_refCount; }

int  PhysicsSpring::release()
{
    int left = m_refCount;
    --left;
    m_refCount = left;
    if (left == 0)
        delete this;                                                                  
    return left;
}

void* PhysicsSpring::queryInterface(unsigned int iid) const
{
    PhysicsSpring* self = const_cast<PhysicsSpring*>(this);
    if (iid == IID_IBase)
        return self;
    if (iid != IID_IPhysicsNode)
        return 0;
    return self;
}

 
 
 
const Vec3& PhysicsSpring::calcDefaultPosition(const SpringTemplate* springTemplate, const IObject*)
/* RECON: different 33:58927 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    
    static const float mod = -1.0f;
    const float strength = springTemplate->getStrength();
    float y = 0.15000001f;
    if (strength > 0.0f)
        y = -static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() / (strength * 4.0f) * 1.5f;
    if (y > 1.0f) y = 1.0f;
    if (y < 0.0f) y = 0.0f;
    m_deflection.x = 0.0f;
    m_deflection.z = 0.0f;
    m_deflection.y = y * mod;
    return m_deflection;
#else
    static const float mod = -1.0f;                                                   
    const float strength = springTemplate->getStrength();                             
    float y;
    if (strength > 0.0f)
        y = -static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() / (strength * 4.0f) * 1.5f;    
    else
        y = 0.15000001f;
    if (y < 0.0f)      y = 0.0f;
    else if (y > 1.0f) y = 1.0f;
    m_deflection.x = 0.0f;
    m_deflection.z = 0.0f;
    m_deflection.y = y * mod;
    return m_deflection;
#endif
}

 
float PhysicsSpring::getWheelRadius() const
{
    const float r = m_object->getPhysicBoundingRadius();                              
    return r < 0.1f ? 0.1f : r;
}

namespace {

inline const float& component(const Vec3& v, int index) // [CHOSEN, not recovered] shared Vec3 has no indexed access
/* RECON: unverified */ {
    return (&v.x)[index]; // [CHOSEN, not recovered] body of the guessed helper
}

inline void assign(Vec3& self, float x, float y, float z) // [CHOSEN, not recovered] shared Vec3 has no indexed assignment
/* RECON: unverified */ {
    float* const out = &self.x; // [CHOSEN, not recovered] listing orders the stores like array writes
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

struct SpringVector : public Vec3 // [CHOSEN, not recovered] shared Vec3 has no copy constructor or operators
{
    SpringVector(float x_, float y_, float z_) : Vec3(x_, y_, z_) /* RECON: unverified */ {} // [CHOSEN, not recovered] helper member, name is a guess
    SpringVector(const SpringVector& v) : Vec3(v.x, v.y, v.z) /* RECON: unverified */ {} // [CHOSEN, not recovered] makes returned vectors construct in place
    explicit SpringVector(const Vec3& v) : Vec3(component(v, 0), component(v, 1), component(v, 2)) /* RECON: unverified */ {} // [CHOSEN, not recovered] copy reads all three before storing

    SpringVector& operator*=(float scale) /* RECON: unverified */ { x *= scale; y *= scale; z *= scale; return *this; } // [CHOSEN, not recovered] helper member, form is a guess
};

inline SpringVector operator+(const Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] file-local operator, shared header has none
/* RECON: unverified */ {
    return SpringVector(self.x + rhs.x, self.y + rhs.y, self.z + rhs.z);
}

inline SpringVector operator-(const Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] file-local operator, shared header has none
/* RECON: unverified */ {
    return SpringVector(self.x - rhs.x, self.y - rhs.y, self.z - rhs.z);
}

inline SpringVector operator-(const Vec3& self) // [CHOSEN, not recovered] file-local operator, shared header has none
/* RECON: unverified */ {
    return SpringVector(-self.x, -self.y, -self.z);
}

inline SpringVector operator*(const Vec3& self, float scale) // [CHOSEN, not recovered] file-local operator, shared header has none
/* RECON: unverified */ {
    return SpringVector(self.x * scale, self.y * scale, self.z * scale);
}

struct SpringTransformation // [CHOSEN, not recovered] shared Mat4 has no zeroing constructor
{
    Vec4 rows[4]; // [CHOSEN, not recovered] member name is a guess

    void setIdentity() // [CHOSEN, not recovered] helper member, name is a guess
    /* RECON: unverified */ {
        rows[0].x = 1.0f; rows[0].y = 0.0f; rows[0].z = 0.0f; rows[0].w = 0.0f;
        rows[1].x = 0.0f; rows[1].y = 1.0f; rows[1].z = 0.0f; rows[1].w = 0.0f;
        rows[2].x = 0.0f; rows[2].y = 0.0f; rows[2].z = 1.0f; rows[2].w = 0.0f;
        rows[3].x = 0.0f; rows[3].y = 0.0f; rows[3].z = 0.0f; rows[3].w = 1.0f;
    }

    void setTranslation(float x, float y, float z) // [CHOSEN, not recovered] helper member, name is a guess
    /* RECON: unverified */ {
        rows[3].x = x;
        rows[3].y = y;
        rows[3].z = z;
    }

    void setTranslation(const Vec3& v) // [CHOSEN, not recovered] helper member, name is a guess
    /* RECON: unverified */ {
        setTranslation(component(v, 0), component(v, 1), component(v, 2));
    }
};

}

void PhysicsSpring::updatePhysics(float dt)
/* RECON: different 33:10979 */ {
    IResponsePhysics* response =
        static_cast<IResponsePhysics*>(object_detail::LayoutAccess::responsePhysics(m_object));    
    if (response && (response->getPermanentGrip() & 0x10) != 0)                       
    {
        if (static_cast<const Spring*>(m_object)->m_occupied)
        {
            response->setPermanentGrip(20);                                           
        }
        else
        {
            response->setPermanentGrip(18);
            m_wheelSpin = 0.89999998f * m_wheelSpin;
        }
    }

    IPhysicsNode* root =
        static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(getRootParent(m_object)));    
    if (!root)
        return;

    if (!root->getIsMobile())                                                         
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Vehicle/PhysicsSpring.cpp", 107, "")
            << "Root parent \"" << getRootParent(m_object)->getTemplate()->getName()
            << "\" not mobile, but have a child of type spring.";
    }

    const int follow = root->getSleepiness() - 1;
    const int sleepiness = follow >= 0 ? follow : 0;
    setSleepiness(sleepiness);
    if (getIsSleeping() == true)
        return;

    const SpringVector previous(m_deflection);


    const float* const pm = m_object->getParent()->getAbsoluteTransformation().m;
    Vec3 offset;
#if !DEDICATED || defined(_WIN32)
    const Vec3& relation = m_relationToParentPosition;
     
     
    offset.x = ((float)(((((((pm[8])*(relation.z)))+(((pm[4])*(relation.y)))))+(((pm[0])*(relation.x))))));
    offset.y = ((float)(((((((pm[1])*(relation.x)))+(((pm[9])*(relation.z)))))+(((pm[5])*(relation.y))))));
    offset.z = ((float)(((((((pm[2])*(relation.x)))+(((pm[10])*(relation.z)))))+(((pm[6])*(relation.y))))));
#else
     
    const float x = component(m_relationToParentPosition, 0);
    const float y = component(m_relationToParentPosition, 1);
    const float z = component(m_relationToParentPosition, 2);
    offset.set(pm[0] * x + pm[4] * y + pm[8] * z,
               pm[1] * x + pm[5] * y + pm[9] * z,
               pm[2] * x + pm[6] * y + pm[10] * z);
#endif

    const SpringVector arm = offset + m_object->getParent()->getAbsolutePosition() - root->getAbsolutePosition();


    const SpringVector anchor = arm + root->getAbsolutePosition();

    const SpringVector deflection = anchor - m_object->getAbsolutePosition();
    assign(m_deflection, deflection.x, deflection.y, deflection.z);


    SpringTransformation seat;
    seat.setIdentity();
    seat.setTranslation(m_relationToParentPosition);
    m_object->setRelativeTransformation(reinterpret_cast<const Mat4&>(seat));



    SpringVector velocity = deflection - previous;
    velocity *= 1.0f / dt;

    const float strength = m_template->getStrength();
    const float gravity = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity();
#if !DEDICATED || defined(_WIN32)
     
    const float gravityScale = ((gravity)*(-0.10183300077915192f));
#else
     
    const float gravityScale = ((gravity)/(-9.8199997f));
#endif
    const float k = strength * gravityScale;
    const float damping = m_template->getDamping();                                   

#if DEDICATED && !defined(_MSC_VER)
     
    const SpringVector reaction = -(deflection * k + velocity * damping);
#else
    Vec3 force;
     
    force.x = ((float)(((((k)*(m_deflection.x)))+(((damping)*(velocity.x))))));
    float springY = ((k)*(m_deflection.y));
    float springZ = ((k)*(m_deflection.z));
    float dampingY = ((damping)*(velocity.y));
    float dampingZ = ((damping)*(velocity.z));
#if !DEDICATED || defined(_WIN32)
     
     
    springY = (((float)(springY)));
    springZ = (((float)(springZ)));
    dampingY = (((float)(dampingY)));
    dampingZ = (((float)(dampingZ)));
#endif
    force.y = ((float)(((springY)+(dampingY))));
    force.z = ((float)(((springZ)+(dampingZ))));

    Vec3 reaction;
    reaction.x = -force.x;
    reaction.y = -force.y;
    reaction.z = -force.z;
#endif
    root->addAccelerationAtRelativePosition(arm, reaction);                           

    EngineBase* engine =
        static_cast<EngineBase*>(static_cast<const Spring*>(m_object)->getEngine());
    IResponsePhysics* grip =
        static_cast<IResponsePhysics*>(object_detail::LayoutAccess::responsePhysics(m_object));

     
     
    if (engine && (static_cast<unsigned int>(engine->getEngineType()) & 0x80u) != 0)  
    {
        m_wheelSpin *= *g_wheelFrictionLoss2;
        rotateWheel(m_wheelSpin, dt);
        return;
    }

    m_wheelSpin *= *g_wheelFrictionLoss;
    if (grip && (grip->getPermanentGrip() & 0x88) != 0 && engine && (engine->getEngineType() & 0x40) != 0)
    {
        float spin = m_wheelSpin;
        if (engine->m_byte1DC)                                                        
        {
#if !DEDICATED || defined(_WIN32)
             
            const float scaled = ((((((dt)*(30.0f)))*(m_wheelSpin)))*(0.89999998f));
#else
            const float scaled = ((m_wheelSpin)*(((((dt)*(30.0f)))*(0.89999998f))));
#endif
            spin = ((float)(scaled));
#if !DEDICATED
             
            if (fabsf(scaled) < (0.1f))
#else
             
             
            if (fabsf(spin) < 0.1f)
#endif
                spin = 0.0f;
        }

#if !DEDICATED || defined(_WIN32)
         
         
        const float rpm = ((float)((engine->getCurrentDifferentialRPM(getRelativePosition().x))));
        const float numerator = ((float)(((3.5f)*(engine->m_template->m_differential))));
        const float ratio = ((numerator)/((engine->getGearRatio(engine->m_gear))));
#else
         
        const float numerator = ((float)(((3.5f)*(engine->m_template->m_differential))));
        const float ratio = (((float)(((numerator)/((engine->getGearRatio(engine->m_gear)))))));
        const float rpm = (engine->getCurrentDifferentialRPM(getRelativePosition().x));
#endif
        float driven = ((((((rpm)*(ratio)))*(engine->m_soundInput)))+(((((1.0f)-(engine->m_soundInput)))*(spin))));
#if DEDICATED && defined(_WIN32)
         
        driven = (((float)(driven)));
#endif
#if !DEDICATED
         
        if (fabsf(driven) < (0.001f))
#else
         
         
        if (fabsf(((float)(driven))) < 0.001f)
#endif
            driven = (0.0f);

        m_wheelSpin = ((float)(((((((driven)-(spin)))*(((((dt)*(30.0f)))*(*g_wheelInertia)))))+(spin))));
    }
    rotateWheel(m_wheelSpin / getWheelRadius(), dt);
}

void PhysicsSpring::setIsSleeping() // [CHOSEN, not recovered] placed after updatePhysics for register state
/* RECON: different 33:50076 */ {
    if (*g_forceAwake == 1)
    {
        m_sleepiness = m_sleepTimeout;
        m_object->updateFlags(0x800u, 0u);
        return;
    }
    m_sleepiness = 0;
    m_object->updateFlags(0u, 0x800u);
    m_wheelAngle = 0.0f;
}
void PhysicsSpring::setSleepiness(int sleepiness) // [CHOSEN, not recovered] placed after updatePhysics for register state
/* RECON: different 33:29227 */ {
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
        {
            m_object->updateFlags(0u, 0x800u);
            const Mat4& inv = m_object->getParent()->getInvAbsoluteTransformation();
            const float* m = inv.m;
            Vec3 d;
            d.x = m[0] * m_deflection.x + m[4] * m_deflection.y + m[8]  * m_deflection.z;
            d.y = m[1] * m_deflection.x + m[5] * m_deflection.y + m[9]  * m_deflection.z;
            d.z = m[2] * m_deflection.x + m[6] * m_deflection.y + m[10] * m_deflection.z;
            Vec3 rest(m_relationToParentPosition.x - d.x,
                      m_relationToParentPosition.y - d.y,
                      m_relationToParentPosition.z - d.z);
            m_object->setRelativePosition(rest);
            m_wheelAngle = 0.0f;
        }
    }
    else
    {
        if (!(object_detail::LayoutAccess::flags(m_object) & 0x800u))
            m_object->updateFlags(0x800u, 0u);
    }
    m_sleepiness = sleepiness;
}

void PhysicsSpring::setIsSleepier() // [CHOSEN, not recovered] placed after updatePhysics for register state
/* RECON: different 33:53337 */ {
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
        m_wheelAngle = 0.0f;
    }
}

void PhysicsSpring::setIsAwake() // [CHOSEN, not recovered] placed after updatePhysics for register state
/* RECON: different 33:10870 */ {
    if (*g_forceSleeping == 1)
        return;
    if (m_sleepiness > 0)
    {
        m_sleepiness = m_sleepTimeout;
        return;
    }
    m_object->updateFlags(0x800u, 0u);
    m_sleepiness = m_sleepTimeout;
}

 
 
 
void PhysicsSpring::rotateWheel(float angularStep, float dt)
/* RECON: different 33:57106 */ {
     
     
     
    const float advanced = ((((dt)*(angularStep)))+(m_wheelAngle));
    m_wheelAngle = ((float)(advanced));
    if (advanced <= (-3.1415927f))
        m_wheelAngle = ((float)(((advanced)+(6.2831855f))));
    else if (advanced >= (3.1415927f))
        m_wheelAngle = ((float)(((advanced)-(6.2831855f))));

     
     
    IObject* object = m_object;
    if (m_template->m_rotateUV)                                                       
        return;

    const float degrees = 57.295776f * m_wheelAngle;

    Mat4 transform;
    if (object->getParent())
        transform = object->getRelativeTransformation();
    else
        transform = object->getAbsoluteTransformation();

    if (fabsf(degrees) > 1.19209290e-7f)
    {
        Mat4 rotation;
        for (int i = 0; i < 16; ++i)
            rotation.m[i] = 0.0f;
        rotation.m[0] = rotation.m[5] = rotation.m[10] = rotation.m[15] = 1.0f;
        setRotateAboutLine(rotation, degrees, *reinterpret_cast<const Vec3*>(&transform.m[0]));

        Mat4 before(transform);
        transform.rotMult(before, rotation);
    }

    if (object->getParent())
        object->setRelativeTransformation(transform);                               
    else
        object->setAbsoluteTransformation(transform);                               
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:2745 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
