/* RECON: partial 33:2251 */ #line 1 "Game/Objects/Networkables/SpringNetworkable.cpp"
 
 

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
}  
io::RegistredNetworkStats SpringNetworkable::m_stats("SpringNetworkable", springStatsColour());
int SpringNetworkable::globalUseSpringFix = 1;

 
 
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
/* RECON: different 33:13730 33:62944 33:67076 */ {
    if (m_baselines)
    {
        delete[] m_baselines;
        m_baselines = 0;
    }
}

 
void  SpringNetworkable::addRef() { ++m_refCount; }
int   SpringNetworkable::getRef() { return m_refCount; }
int   SpringNetworkable::release()
/* RECON: different 33:12807 */ {
    const bool last = (m_refCount == 1);
    int r = m_refCount; --r; m_refCount = r;
    if (last)
        delete this;                                  
    return r;
}

 
void* SpringNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:60236 */ {
    SpringNetworkable* self = const_cast<SpringNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
 
 
 
 
 
bool SpringNetworkable::init(void* object)
/* RECON: different 33:18258 */ {
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    BaseLine* ring = new BaseLine[4];                                             
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time   = 0.0f;
        ring[i].byte04 = false;
        ring[i].position.x = 0.0f; ring[i].position.y = 0.0f; ring[i].position.z = 0.0f;
        ring[i].springVector.x = 0.0f; ring[i].springVector.y = 0.0f; ring[i].springVector.z = 0.0f;
         
    }
    m_baselines = ring;                                                           
    if (!ring)
        return false;

    reset();                                          
    unsigned int scratch = 0;
    updateStateMask(&scratch);                        
    return true;
}

 
void SpringNetworkable::reset()
/* RECON: different 33:63964 */ {
    m_flag54 = false;                                 

    world::IObject* const engine =
        static_cast<world::Spring*>(m_object)->getEngine();           
    if (!engine)
        return;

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

 
 
 
void SpringNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:10473 */ {
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    const world::PhysicsSpring* const spring = static_cast<world::PhysicsSpring*>(
        static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(m_object)));
    if (!spring)
        return;                                      

    BaseLine* const ring = m_baselines;

    const Mat4& transform = m_object->getParent() ? m_object->getRelativeTransformation()
                                                  : m_object->getAbsoluteTransformation();
    ring[m_next].position.x = transform.m[12];
    ring[m_next].position.y = transform.m[13];
    ring[m_next].position.z = transform.m[14];

    const Vec3& next = ring[m_next].position;
    const Vec3& prev = ring[m_prev].position;
    const float eps  = 1.1920929e-7f;
#if DEDICATED && !defined(_MSC_VER)
    const bool same=spring_state_arithmetic::unchanged(next,prev);
#else
    const bool same  = std::fabs(next.x - prev.x) <= eps
                    && std::fabs(next.y - prev.y) <= eps
                    && std::fabs(next.z - prev.z) <= eps;
#endif
    if (!same)
        *stateMask |= 0x01;                          

     
    ring[m_next].springVector.x = spring->m_deflection.x;
    ring[m_next].springVector.y = spring->m_deflection.y;
    ring[m_next].springVector.z = spring->m_deflection.z;

    float trailing = 0.0f;
    world::IResponsePhysics* const grip = static_cast<world::IResponsePhysics*>(
        world::object_detail::LayoutAccess::responsePhysics(m_object));
    if (m_flag54 && grip && (grip->getPermanentGrip() & 8u) != 0)
        trailing = spring->m_wheelSpin;
    ring[m_next].trailing = trailing;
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

 
 
 
void SpringNetworkable::setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive,
                                     io::BaseLineData*  , int  )
/* RECON: different 33:38235 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    world::PhysicsSpring* const spring = static_cast<world::PhysicsSpring*>(
        static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(m_object)));

    unsigned int present = 0;
    const bool roomForNextUpdate = makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        m_baselines[m_next] = m_baselines[m_prev];                                
    m_baselines[m_next].time = updateTime;

    stream.readBits(&present, 1);
    if (present)
    {
        BaseLine& rec = m_baselines[m_next];

        Vec3 zero; zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        rec.position = stream.readHighCompressedVector(zero, 0.0020000001f);
        zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        rec.springVector = stream.readHighCompressedVector(zero, 0.0020000001f);

        world::IResponsePhysics* const grip = static_cast<world::IResponsePhysics*>(
            world::object_detail::LayoutAccess::responsePhysics(m_object));
        if (m_flag54)
        {
            if (grip)
            {
                if ((grip->getPermanentGrip() & 8u) != 0)             
                {
                    unsigned int inRange = 0;
                    stream.readBits(&inRange, 1);
                    if (inRange == 1)
                    {
                        unsigned int q = 0;
                        stream.readBits(&q, 16);
#if DEDICATED && !defined(_MSC_VER)
                        rec.trailing=spring_state_arithmetic::unpack(q);
#else
                        const float t = static_cast<float>(q / 65535.0);
                        double f = static_cast<double>(t) + static_cast<double>(t) - 1.0;
                        if (!(std::fabs(f) > 3.0518044e-05))                      
                            f = 0.0;
                        rec.trailing = static_cast<float>(f * 256.0);
#endif
                        spring->m_wheelSpin = rec.trailing;                      
                    }
                }
            }
        }
    }

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/SpringNetworkable.cpp", 261, __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (roomForNextUpdate && present && spring)
    {
        if (globalUseSpringFix)
        {
            const BaseLine& rec = m_baselines[m_next];
            m_object->setRelativePosition(rec.position);                          
            spring->m_deflection.x = rec.springVector.x;
            spring->m_deflection.y = rec.springVector.y;
            spring->m_deflection.z = rec.springVector.z;
        }
    }
}

 
void SpringNetworkable::predict(float)
{
}

void SpringNetworkable::printSpringInfo(world::PhysicsSpring*)
{
}

 
 
void SpringNetworkable::dumpState(int)
/* RECON: different 33:22734 */ {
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
