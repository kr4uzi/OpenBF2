/* RECON: partial 33:2158 */ #line 1 "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp"
 
 
#include <iostream>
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

inline bool sameDirection(const Vec3& next, const Vec3& prev)
/* RECON: unverified */ {
    const float eps = 1.1920929e-7f;
    return std::fabs(next.x - prev.x) <= eps
        && std::fabs(next.y - prev.y) <= eps
        && std::fabs(next.z - prev.z) <= eps;
}

inline bool differentDirection(const Vec3& next, const Vec3& prev)
/* RECON: unverified */ {
    return !sameDirection(next, prev);
}

inline void copyDirection(Vec3& to, const Vec3& from)
/* RECON: unverified */ {
    to.set(from.x, from.y, from.z);
}

inline int readRangedInt(io::BitStream& stream, int lower, int upper)
/* RECON: unverified */ {
    const unsigned int range = static_cast<unsigned int>(upper - lower);
    unsigned int bits = 0;
    while (range + 1 > (1u << bits) - 1)
        ++bits;
    return static_cast<int>(stream.readUnsigned(bits)) + lower;
}

inline void setComponents(float* components, float x, float y, float z)
/* RECON: unverified */ {
    components[0] = x;
    components[1] = y;
    components[2] = z;
}

inline void readDirection(io::BitStream& stream, Vec3& direction)
/* RECON: unverified */ {
    Vec3 value = stream.readCompressedVector(
        reinterpret_cast<const Vec3&>(stream.m_compressionVector), 0.0099999998f);
    setComponents(&direction.x, value.x, value.y, value.z);
}

inline void writeFloat(io::BitStream& stream, const float& value)
/* RECON: unverified */ {
    stream.writeBits(&value, 32);
}

inline void writeDirection(io::BitStream& stream, const Vec3& direction, float precision)
/* RECON: unverified */ {
    if (stream.m_hasCompressionVector)
    {
        stream.writeCompressedVector(direction,
            reinterpret_cast<const Vec3&>(stream.m_compressionVector), precision);
    }
    else
    {
        stream.writeUnsigned(0, 2);
        writeFloat(stream, direction.x);
        writeFloat(stream, direction.y);
        writeFloat(stream, direction.z);
    }
}
}
io::RegistredNetworkStats DestroyableObjectNetworkable::m_stats("DestroyableObjectNetworkable",
                                                                destroyableStatsColour());

 
 
 
 
 
 
void DestroyableObjectNetworkable::updateStateMask(unsigned int* stateMask)
{
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    world::IObjectComponent* const armor = m_object->getArmorComponent();
    if (!armor)
        return;

    world::ArmorGLComp* const armorComp = static_cast<world::ArmorGLComp*>(armor);
    m_baselines[m_next].hitPoints = static_cast<int>(armorComp->getHitPoints());
    if (m_baselines[m_next].hitPoints != m_baselines[m_prev].hitPoints)
        *stateMask |= 0x01;

    copyDirection(m_baselines[m_next].lastHitDirection, armorComp->getLastHitDirection());

    if (differentDirection(m_baselines[m_next].lastHitDirection, m_baselines[m_prev].lastHitDirection))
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
{
    if (m_baselines)
    {
        delete[] m_baselines;
        m_baselines = 0;
    }
}

void  DestroyableObjectNetworkable::addRef() { ++m_refCount; }
int   DestroyableObjectNetworkable::getRef() { return m_refCount; }
int   DestroyableObjectNetworkable::release()
{
    int r = m_refCount;
    --r;
    m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

void* DestroyableObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:24030 */ {
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return const_cast<DestroyableObjectNetworkable*>(this);
    return iid == io::IID_INetworkableObject
        ? static_cast<io::INetworkableObject*>(const_cast<DestroyableObjectNetworkable*>(this)) : 0;
}

 
 
 
 
 
bool DestroyableObjectNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    BaseLine* ring = new BaseLine[4];                                             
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
{
    m_updateStartBitPos = stream.getBitPosition();                                
    m_next = m_head;                                                              

    stream.writeUnsigned(stateMask, 2);                                           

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
            if (value < lower || value > upper)
            {
                stream.setError(4);                   
                Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                    << "(fatal error) Value out of bounds val: " << value
                    << " lower " << lower
                    << " upper: " << upper;
            }
            else
            {
                const unsigned int range = upper - lower;
                unsigned int bits = 0;
                while (range + 1 > (1u << bits) - 1)
                    ++bits;
                stream.writeUnsigned(value - lower, bits);
            }
        }
        if (stateMask & 0x2)
        {
            writeDirection(stream, m_baselines[m_next].lastHitDirection, 0.0099999998f);
        }
    }
    else
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp", 110)
            << "must have armor comp";
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
io::UpdateInterval DestroyableObjectNetworkable::getAverageUpdateDeltaTime() const
{
    if (m_count == 0)
        return 0.0f;
    return (m_baselines[m_head].time - m_baselines[m_tail].time)
        / static_cast<float>(static_cast<unsigned int>(m_count));
}


void DestroyableObjectNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                                bool ghostActive, io::BaseLineData*  ,
                                                int  )
{
    m_updateStartBitPos = stream.getBitPosition();                                
    makeRoomForNextUpdate(ghostActive);                                           
    if (m_prev != m_next)
        m_baselines[m_next] = m_baselines[m_prev];                                
    m_baselines[m_next].time = updateTime;

    const unsigned int mask = stream.readUnsigned(2);

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(m_object->getArmorComponent());          
    if (armor)
    {
        if (mask & 0x1)
        {
            m_baselines[m_next].hitPoints =
                readRangedInt(stream,
                              static_cast<int>(-armor->getMaxWreckHitPoints())
                                  + static_cast<int>(armor->getMaxWreckHitPoints()),
                              static_cast<int>(armor->getMaxHitPoints())
                                  + static_cast<int>(armor->getMaxWreckHitPoints()))
                - static_cast<int>(armor->getMaxWreckHitPoints());
        }
        if (mask & 0x2)
        {
            readDirection(stream, m_baselines[m_next].lastHitDirection);
        }
    }
    else
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp", 163).getStream()
            << "must have armor comp";
    }

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/DestroyableObjectNetworkable.cpp", 176).getStream()
            << formatString("error reading data");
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

 
 
 
unsigned int DestroyableObjectNetworkable::getMinimumBitSize() const
{
    return 6;
}

}  
}  
