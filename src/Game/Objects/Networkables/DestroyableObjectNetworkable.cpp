/* RECON: partial 33:2158 */ #line 1 "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp"
 
 

#include "Networkables.h"
#include "../../../Physics/StateHistoryArithmetic.h"

 
 
 

#include <cmath>

#include "../IObject.h"
#include "../GameLogicComp/ArmorGLComp.h"
#include "../../../IO/BitStream.h"            
#include "../../../Core/Debug.h"              
#include "../../../Core/Ids.h"                
#include "../../../Core/StringUtil.h"         
#include "../../../Math/Vec3.h"
#include "../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {

 
 
 
namespace {
Vec3 destroyableStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 10.0f; c.y = 140.0f; c.z = 10.0f;
    return c;
}
}  
io::RegistredNetworkStats DestroyableObjectNetworkable::m_stats("DestroyableObjectNetworkable",
                                                                destroyableStatsColour());

 
 
void DestroyableObjectNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:22971 */ {
    m_prev = m_head;                                     
    m_head = (m_head + 1) & 3;                           
    m_next = m_head;                                     

    world::IObjectComponent* const armor = m_object->getArmorComponent();
    if (!armor)
        return;                                          

    world::ArmorGLComp* const armorComp = static_cast<world::ArmorGLComp*>(armor);
    BaseLine* const ring = m_baselines;

    ring[m_next].hitPoints = ((int)((armorComp->getHitPoints())));                    
    if (ring[m_next].hitPoints != ring[m_prev].hitPoints)
        *stateMask |= 0x01;

    ring[m_next].lastHitDirection = armorComp->getLastHitDirection();    

    const Vec3& next = ring[m_next].lastHitDirection;
    const Vec3& prev = ring[m_prev].lastHitDirection;
    const float eps  = 1.1920929e-7f;
    const bool same  = std::fabs(next.x - prev.x) <= eps
                    && std::fabs(next.y - prev.y) <= eps
                    && std::fabs(next.z - prev.z) <= eps;
    if (!same)
        *stateMask |= 0x02;
}

 
 
 
 
IBase* DestroyableObjectNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:47753 */ {
    if (outer)
        return 0;
    DestroyableObjectNetworkable* self = new DestroyableObjectNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
DestroyableObjectNetworkable::DestroyableObjectNetworkable()
/* RECON: unverified */ {
    m_refCount  = 1;                                  
    m_baselines = 0;                                  
}

 
 
DestroyableObjectNetworkable::~DestroyableObjectNetworkable()
/* RECON: different 33:21983 33:31354 33:56562 */ {
    if (m_baselines)
    {
        delete[] m_baselines;
        m_baselines = 0;
    }
}

void  DestroyableObjectNetworkable::addRef() { ++m_refCount; }
int   DestroyableObjectNetworkable::getRef() { return m_refCount; }
int   DestroyableObjectNetworkable::release()
/* RECON: different 33:14590 */ {
    const bool last = (m_refCount == 1);
    int r = m_refCount; --r; m_refCount = r;
    if (last)
        delete this;
    return r;
}

void* DestroyableObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:24030 */ {
    DestroyableObjectNetworkable* self = const_cast<DestroyableObjectNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
 
 
 
bool DestroyableObjectNetworkable::init(void* object)
/* RECON: different 33:12925 */ {
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    BaseLine* ring = new BaseLine[4];                                             
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time   = 0.0f;
        ring[i].byte04 = false;
        ring[i].lastHitDirection.x = 0.0f;
        ring[i].lastHitDirection.y = 0.0f;
        ring[i].lastHitDirection.z = 0.0f;
         
    }
    m_baselines = ring;                                                           
    m_next = 0;                                                                   

    world::IObjectComponent* const armor = m_object->getArmorComponent();         
    if (armor)
    {
        const double ceiled = std::ceil(static_cast<double>(
            static_cast<world::ArmorGLComp*>(armor)->getHitPoints()));
#if DEDICATED && !defined(_MSC_VER)
         
        ring[0].hitPoints = ((int)((((float)((ceiled))))));
#else
         
        ring[0].hitPoints = ((int)((ceiled)));
#endif
    }
    return m_baselines != 0;
}

 
 
 
bool DestroyableObjectNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                                unsigned int stateMask, int  )
/* RECON: different 33:43801 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    m_next = m_head;                                                              

    unsigned int mask = stateMask;
    stream.writeBits(&mask, 2);                                                   

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(m_object->getArmorComponent());          
    if (armor)
    {
        if (stateMask & 0x1)
        {
             
            const unsigned int value = static_cast<unsigned int>(m_baselines[m_next].hitPoints)
                + static_cast<unsigned int>(((int)((armor->getMaxWreckHitPoints()))));  
            const unsigned int lower = static_cast<unsigned int>(
                  static_cast<int>(-armor->getMaxWreckHitPoints())
                + static_cast<int>( armor->getMaxWreckHitPoints()));              
            const unsigned int upper = static_cast<unsigned int>(
                  static_cast<int>( armor->getMaxHitPoints())
                + static_cast<int>( armor->getMaxWreckHitPoints()));
            if (value >= lower && value <= upper)
            {
                const unsigned int range = upper - lower;
                unsigned int bits = 0;
                if (range != 0xFFFFFFFFu)
                {
                    do
                        ++bits;
                    while (range + 1 > (1u << (bits & 31u)) - 1);
                }
                unsigned int scratch = value - lower;
                stream.writeBits(&scratch, bits);
            }
            else
            {
                stream.setError(4);                   
                Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                    << "(fatal error) Value out of bounds val: " << value
                    << " lower " << lower
                    << " upper: " << upper;
            }
        }
        if (stateMask & 0x2)
        {
            const BaseLine& rec = m_baselines[m_next];
            if (stream.hasCompressionVector())
            {
                stream.writeCompressedVector(rec.lastHitDirection, stream.getCompressionVector(),
                                             0.0099999998f);
            }
            else
            {
                unsigned int selector = 0;            
                stream.writeBits(&selector, 2);
                stream.writeBits(&rec.lastHitDirection.x, 32);
                stream.writeBits(&rec.lastHitDirection.y, 32);
                stream.writeBits(&rec.lastHitDirection.z, 32);
            }
        }
    }
    else
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp", 110,
              __FUNCTION__) << "must have armor comp";
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
void DestroyableObjectNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                                bool ghostActive, io::BaseLineData*  ,
                                                int  )
/* RECON: different 33:41922 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    makeRoomForNextUpdate(ghostActive);                                           
    if (m_prev != m_next)
        m_baselines[m_next] = m_baselines[m_prev];                                
    m_baselines[m_next].time = updateTime;

    unsigned int mask = 0;
    stream.readBits(&mask, 2);

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(m_object->getArmorComponent());          
    if (armor)
    {
        if (mask & 0x1)
        {
            const int lower = static_cast<int>(-armor->getMaxWreckHitPoints())
                            + static_cast<int>( armor->getMaxWreckHitPoints());   
            const int range = static_cast<int>( armor->getMaxHitPoints())
                            + static_cast<int>( armor->getMaxWreckHitPoints()) - lower;
            unsigned int bits = 0;
            if (range != -1)
            {
                do
                    ++bits;
                while (static_cast<unsigned int>(range) + 1 > (1u << (bits & 31u)) - 1);
            }
            unsigned int raw = 0;
            stream.readBits(&raw, bits);
            m_baselines[m_next].hitPoints =
                static_cast<int>(raw) + lower - static_cast<int>(armor->getMaxWreckHitPoints());
        }
        if (mask & 0x2)
        {
            m_baselines[m_next].lastHitDirection =
                stream.readCompressedVector(stream.getCompressionVector(), 0.0099999998f);
        }
    }
    else
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp", 163,
              __FUNCTION__) << "must have armor comp";
    }

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp", 176,
              __FUNCTION__) << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (mask != 0 && armor)
    {
        if (mask & 0x2)
            armor->setLastHitDirection(m_baselines[m_next].lastHitDirection, true);    
        if (mask & 0x1)
            armor->setHitPoints(static_cast<float>(m_baselines[m_next].hitPoints));  
    }
}

 
void DestroyableObjectNetworkable::predict(float)
{
}

 
io::UpdateInterval DestroyableObjectNetworkable::getAverageUpdateDeltaTime() const
/* RECON: different 33:24406 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!m_count) return (0);
    return state_history_arithmetic::interval(m_baselines[m_head].time,m_baselines[m_tail].time,static_cast<unsigned>(m_count));
#else
    if (m_count == 0)
        return 0.0f;
    return (m_baselines[m_head].time - m_baselines[m_tail].time) / static_cast<float>(m_count);
#endif
}

 
 
unsigned int DestroyableObjectNetworkable::getMinimumBitSize() const
{
    return 6;
}

}  
}  
