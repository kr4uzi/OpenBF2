/* RECON: partial 33:2251 */ #line 1 "Game/Objects/Networkables/SpringNetworkable.cpp"
 
 
#include <iostream>
#include "Networkables.h"

#include <cmath>

#include "../IObject.h"
#include "../ObjectLayoutAccess.h"            
#include "../Game/Spring.h"                   
#include "../Game/EngineBase.h"               
#include "../../../Physics/IResponsePhysics.h"    
#include "../../../Physics/PhysicsSpring.h"        
#include "../../../Physics/SpringStateArithmetic.h"
#include "../../../Math/Mat4.h"
#include "../../../IO/BitStream.h"            
#include "../../../Core/Debug.h"              
#include "../../../Core/Ids.h"                
#include "../../../Core/StringUtil.h"         
#include "../../Utility/Vars.h"               

namespace dice {
namespace hfe {

 
 


 
namespace {
int* g_networkSpringFullPrecision = Vars::getInt("network-spring-fullPrecision", 0);    

Vec3 springStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 50.0f; c.y = 50.0f; c.z = 50.0f;
    return c;
}

#if DEDICATED && !defined(_MSC_VER)
inline bool springStateChanged(const Vec3& next, const Vec3& prev) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    return !spring_state_arithmetic::unchanged(next, prev);
}
#endif
}
io::RegistredNetworkStats SpringNetworkable::m_stats("SpringNetworkable", springStatsColour());
bool SpringNetworkable::globalUseSpringFix = true; // [CHOSEN, not recovered] preserve existing enabled default

 
 
IBase* SpringNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:11238 */ {
    if (outer)
        return 0;
    SpringNetworkable* self = new SpringNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
 
SpringNetworkable::SpringNetworkable()
/* RECON: unverified */ {
    m_refCount  = 1;                                  
    m_flag54    = false;                              
    m_baselines = 0;                                  
}

 
 
 
SpringNetworkable::~SpringNetworkable()
{
    if (m_baselines)
    {
        delete[] m_baselines;
        m_baselines = 0;
    }
}

 
void  SpringNetworkable::addRef() { ++m_refCount; }
int   SpringNetworkable::getRef() { return m_refCount; }
int   SpringNetworkable::release()
{
    int r = m_refCount;
    --r;
    m_refCount = r;
    if (r == 0)
        delete this;                                  
    return r;
}

 
void* SpringNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:60236 */ {
    void* result = const_cast<SpringNetworkable*>(this);
    if (iid != IID_IBase && iid != io::IID_INetworkable)
    {
        result = 0;
        if (iid == io::IID_INetworkableObject)
            result = static_cast<io::INetworkableObject*>(const_cast<SpringNetworkable*>(this));
    }
    return result;
}

 
 
 
 
 
 
 
bool SpringNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    BaseLine* ring = new BaseLine[4];                                             
    m_baselines = ring;                                                           
    if (!ring)
        return false;

    reset();                                          
    unsigned int scratch;
    updateStateMask(&scratch);                        
    return true;
}

 
void SpringNetworkable::reset()
/* RECON: different 33:63964 */ {
    m_flag54 = false;                                 

    world::IObject* const engine =
        static_cast<world::Spring*>(m_object)->getEngine();           
    if (engine)
    {

    if ((static_cast<unsigned int>(
             static_cast<world::EngineBase*>(engine)->getEngineType()) & 0x80u) == 0)    
        return;

    world::IResponsePhysics* const grip = static_cast<world::IResponsePhysics*>(
        world::object_detail::LayoutAccess::responsePhysics(m_object));
    if (!grip)
        return;
    if ((grip->getPermanentGrip() & 8u) != 0)                         
        m_flag54 = true;
    }
}

 
 
 
void SpringNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:10473 */ {
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    const world::PhysicsSpring* const spring = static_cast<world::PhysicsSpring*>(
        static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(m_object)));
    if (!spring)
        return;                                      

    Vec3& position = m_baselines[m_next].position;
    const Mat4& transform = m_object->getParent() ? m_object->getRelativeTransformation()
                                                  : m_object->getAbsoluteTransformation();
    position.set(transform.m[12], transform.m[13], transform.m[14]);

    const Vec3& next = m_baselines[m_next].position;
    const Vec3& prev = m_baselines[m_prev].position;
    const float eps  = 1.1920929e-7f;
#if DEDICATED && !defined(_MSC_VER)
    if (springStateChanged(next, prev))
        *stateMask |= 0x01;
#else
    if (!(std::fabs(next.x - prev.x) <= eps
          && std::fabs(next.y - prev.y) <= eps
          && std::fabs(next.z - prev.z) <= eps))
        *stateMask |= 0x01;
#endif

    m_baselines[m_next].springVector.set(spring->m_deflection.x,
                                         spring->m_deflection.y,
                                         spring->m_deflection.z);

    world::IResponsePhysics* const grip = static_cast<world::IResponsePhysics*>(
        world::object_detail::LayoutAccess::responsePhysics(m_object));
    if (m_flag54 && grip && (grip->getPermanentGrip() & 8u) != 0)
        m_baselines[m_next].trailing = spring->m_wheelSpin;
    else
        m_baselines[m_next].trailing = 0.0f;
}

 
 
bool SpringNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                     unsigned int stateMask, int  )
/* RECON: different 33:42837 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    m_next = m_head;                                                              

    unsigned int mask = stateMask;
    stream.writeBits(&mask, 1);                                                   

    if (stateMask)                                                                
    {
        const BaseLine& rec = m_baselines[m_next];

        Vec3 zero; zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        stream.writeHighCompressedVector(rec.position, zero, 0.0020000001f);
        zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;                              
        stream.writeHighCompressedVector(rec.springVector, zero, 0.0020000001f);

        world::IResponsePhysics* const grip = static_cast<world::IResponsePhysics*>(
            world::object_detail::LayoutAccess::responsePhysics(m_object));
        if (m_flag54)
        {
            bool canQuantise = false;
            if (grip)
                canQuantise = (grip->getPermanentGrip() & 8u) != 0;    
            if (canQuantise)
            {
                bool inRange = false;
                if (m_flag54 && std::fabs(rec.trailing) < 256.0)                  
                {
                    unsigned int one = 1;
                    stream.writeBits(&one, 1);
                    inRange = true;
                }
                else
                {
                    unsigned int zeroBit = 0;
                    stream.writeBits(&zeroBit, 1);
                }
                if (inRange)
                {
#if DEDICATED && !defined(_MSC_VER)
                    unsigned int q=spring_state_arithmetic::pack(rec.trailing);
#else
                    double t = (static_cast<double>(rec.trailing) / 256.0 + 1.0) * 0.5;
                    if (t < 0.0)      t = 0.0;
                    else if (t > 1.0) t = 1.0;
                    unsigned int q = static_cast<unsigned int>(t * 65535.0);      
#endif
                    stream.writeBits(&q, 16);
                }
            }
        }
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
 
static inline float readWheelSpin(io::BitStream& stream) // [CHOSEN, not recovered] local decoder for floating point division
/* RECON: unverified */ { // [CHOSEN, not recovered] inferred inline decoder body
    unsigned int maximum = 65535; // [CHOSEN, not recovered] unsigned local for converted divisor
    const float t = static_cast<float>(static_cast<double>(stream.readUnsigned(16)) / maximum); // [CHOSEN, not recovered] round double quotient to float
    float value = t + t - 1.0f; // [CHOSEN, not recovered] midpoint inferred from existing encoder
    if (fabsf(value) <= 3.0518044e-05f) // [CHOSEN, not recovered] threshold from existing spring arithmetic
        value = 0.0f; // [CHOSEN, not recovered] zero small wheel spin values
    return value * 256.0f; // [CHOSEN, not recovered] scale inferred from existing encoder
} // [CHOSEN, not recovered] end inferred inline decoder

void SpringNetworkable::setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive, // [CHOSEN, not recovered] parameter names from existing declaration
                                     io::BaseLineData*, int) // [CHOSEN, not recovered] unused arguments left unnamed
{
    m_updateStartBitPos = stream.getBitPosition();
    world::PhysicsSpring* const spring = static_cast<world::PhysicsSpring*>( // [CHOSEN, not recovered] local name from existing implementation
        static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(m_object))); // [CHOSEN, not recovered] retain existing physics node cast

    unsigned int present = 0; // [CHOSEN, not recovered] flag name and declaration order
    ghostActive = makeRoomForNextUpdate(ghostActive); // [CHOSEN, not recovered] reuse flag per shared stack slot
    if (m_prev != m_next)
        m_baselines[m_next] = m_baselines[m_prev];
    m_baselines[m_next].time = updateTime;

    stream.readBits(&present, 1);
    if (present)
    {
        {
            float* dst = &m_baselines[m_next].position.x; // [CHOSEN, not recovered] contiguous output for vector copy
            const Vec3 value = stream.readHighCompressedVector(Vec3(), 0.002f); // [CHOSEN, not recovered] named temporary and zero constructor
            const float* src = &value.x; // [CHOSEN, not recovered] follow Vec3 copy constructor access
            const float x = src[0], y = src[1], z = src[2]; // [CHOSEN, not recovered] group loads before writing components
            dst[0] = x; // [CHOSEN, not recovered] write through contiguous destination
            dst[1] = y; // [CHOSEN, not recovered] write through contiguous destination
            dst[2] = z; // [CHOSEN, not recovered] write through contiguous destination
        }
        {
            float* dst = &m_baselines[m_next].springVector.x; // [CHOSEN, not recovered] contiguous output for vector copy
            const Vec3 value = stream.readHighCompressedVector(Vec3(), 0.002f); // [CHOSEN, not recovered] named temporary and zero constructor
            const float* src = &value.x; // [CHOSEN, not recovered] follow Vec3 copy constructor access
            const float x = src[0], y = src[1], z = src[2]; // [CHOSEN, not recovered] group loads before writing components
            dst[0] = x; // [CHOSEN, not recovered] write through contiguous destination
            dst[1] = y; // [CHOSEN, not recovered] write through contiguous destination
            dst[2] = z; // [CHOSEN, not recovered] write through contiguous destination
        }

        world::IResponsePhysics* const grip = static_cast<world::IResponsePhysics*>( // [CHOSEN, not recovered] local name from existing implementation
            world::object_detail::LayoutAccess::responsePhysics(m_object)); // [CHOSEN, not recovered] existing accessor for response pointer
        if (m_flag54 && grip && (grip->getPermanentGrip() & 8u) != 0) // [CHOSEN, not recovered] combine successive grip checks
        {
            if (stream.readBool()) // [CHOSEN, not recovered] inline one bit equality test
            {
                m_baselines[m_next].trailing = readWheelSpin(stream); // [CHOSEN, not recovered] inline read with indexed destination
                spring->m_wheelSpin = m_baselines[m_next].trailing; // [CHOSEN, not recovered] one path, other build not compared
            }
        }
    }

    if (stream.hasError())
    {
        Debug(DebugTypeError, "Game/Objects/Networkables/SpringNetworkable.cpp", 261).getStream() // [CHOSEN, not recovered] stream accessor for observed construction order
            << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (ghostActive && present && spring && globalUseSpringFix) // [CHOSEN, not recovered] combine successive spring fix tests
    {
        m_object->setRelativePosition(m_baselines[m_next].position);
        const BaseLine& rec = m_baselines[m_next]; // [CHOSEN, not recovered] name for reloaded baseline
        spring->m_deflection.set(rec.springVector.x, rec.springVector.y, rec.springVector.z); // [CHOSEN, not recovered] component setter as in updateStateMask
    }
}

 
void SpringNetworkable::predict(float)
{
}

void SpringNetworkable::printSpringInfo(world::PhysicsSpring*)
{
}

 
 
void SpringNetworkable::dumpState(int)
{
    char scratch[312];
}

 
 
unsigned int SpringNetworkable::getMinimumBitSize() const
{
    return 48;
}

 
unsigned int SpringNetworkable::getGhostStateMask() const
{
    return 0;
}

}  
}  
