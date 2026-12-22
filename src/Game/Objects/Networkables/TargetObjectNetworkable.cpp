/* RECON: partial 33:2258 */ #line 1 "Game/Objects/Networkables/TargetObjectNetworkable.cpp"
 

#include "Networkables.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

#include <cmath>

#include "../Game/TargetObject.h"
#include "../IObject.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/BitStream.h"
#include "../../../Math/Mat4.h"

namespace dice {
namespace hfe {

namespace {
Vec3 targetObjectStatsColour()
/* RECON: unverified */ {
    Vec3 colour;
    colour.x = 180.0f;
    colour.y = 240.0f;
    colour.z = 240.0f;
    return colour;
}
}  

 
io::RegistredNetworkStats TargetObjectNetworkable::m_stats(
    "TargetObjectNetworkable", targetObjectStatsColour());

 
 
IBase* TargetObjectNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:28057 */ {
    if (outer)
        return 0;

    TargetObjectNetworkable* self = new TargetObjectNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
 
TargetObjectNetworkable::TargetObjectNetworkable()
    : m_refCount(1)
    , m_baselines(0)
/* RECON: unverified */ {
     
}

 
TargetObjectNetworkable::~TargetObjectNetworkable()
/* RECON: different 33:10489 33:16157 33:18038 */ {
    if (m_baselines)
    {
        delete[] m_baselines;
        m_baselines = 0;
    }
}

void TargetObjectNetworkable::addRef()
{
    ++m_refCount;
}

int TargetObjectNetworkable::getRef()
{
    return m_refCount;
}

int TargetObjectNetworkable::release()
/* RECON: different 33:27591 */ {
    const bool last = (m_refCount == 1);
    int left = m_refCount; --left; m_refCount = left;
    if (last && this != 0)
        delete this;
    return left;
}

 
void* TargetObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:44584 */ {
    TargetObjectNetworkable* self = const_cast<TargetObjectNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
 
bool TargetObjectNetworkable::init(void* object)
/* RECON: different 33:57114 */ {
    world::TargetObject* target = static_cast<world::TargetObject*>(object);
    m_object = target;
    m_networkableObject = static_cast<io::INetworkableObject*>(
        queryInterface(io::IID_INetworkableObject));
    m_targetObject = target;

    BaseLine* ring = new BaseLine[4];
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time = 0.0f;
        ring[i].byte04 = false;
        ring[i].position.x = 0.0f;
        ring[i].position.y = 0.0f;
        ring[i].position.z = 0.0f;
         
         
         
        ring[i].targetPlayerId = 0;
    }
    m_baselines = ring;
    if (!ring)
        return false;

    ring[0].position.x = 0.0f;
    ring[0].position.y = 0.0f;
    ring[0].position.z = 0.0f;
    ring[0].targetActive = 0;
    return true;
}

 
 
void TargetObjectNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:51127 */ {
    BaseLine* const ring = m_baselines;

    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    const Mat4& transform = m_object->getParent() ? m_object->getRelativeTransformation()
                                                  : m_object->getAbsoluteTransformation();
    ring[m_next].position.x = transform.m[12];
    ring[m_next].position.y = transform.m[13];
    ring[m_next].position.z = transform.m[14];

    const Vec3& next = ring[m_next].position;
    const Vec3& prev = ring[m_prev].position;
    const float eps  = 1.1920929e-7f;
#if DEDICATED && !defined(_MSC_VER)
    const bool same=object_network_arithmetic::unchanged(next,prev);
#else
    const bool same  = std::fabs(next.x - prev.x) <= eps
                    && std::fabs(next.y - prev.y) <= eps
                    && std::fabs(next.z - prev.z) <= eps;
#endif
    if (!same)
        *stateMask |= 0x01;

    ring[m_next].targetActive = m_targetObject->m_targetActive ? 1 : 0;
    if (ring[m_prev].targetActive != ring[m_next].targetActive)
        *stateMask |= 0x02;

    ring[m_next].targetPlayerId = static_cast<unsigned char>(m_targetObject->m_targetPlayerId);
    if (ring[m_next].targetPlayerId != ring[m_prev].targetPlayerId)
        *stateMask |= 0x04;
}

 
 
 
 
 
 
bool TargetObjectNetworkable::getNetUpdate(io::BitStream& stream,
                                           io::BaseLineData*  ,
                                           unsigned int stateMask,
                                           int  )
/* RECON: different 33:47454 */ {
    m_updateStartBitPos = stream.getBitPosition();
    stream.writeBits(&stateMask, 5);

    const BaseLine& record = m_baselines[m_next];
    if (stateMask & 0x01)
    {
        if (stream.hasCompressionVector())
        {
            stream.writeCompressedVector(record.position, stream.getCompressionVector(),
                                         0.00050000002f);
        }
        else
        {
            unsigned int selector = 0;
            stream.writeBits(&selector, 2);
            stream.writeBits(&record.position.x, 32);
            stream.writeBits(&record.position.y, 32);
            stream.writeBits(&record.position.z, 32);
        }
    }

    if (stateMask & 0x02)
    {
        unsigned int active = record.targetActive ? 1u : 0u;
        stream.writeBits(&active, 1);
    }

    if (stateMask & 0x04)
    {
        unsigned int value = record.targetPlayerId;
        stream.writeBits(&value, 8);
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }

    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
 
 
void TargetObjectNetworkable::setNetUpdate(io::BitStream& stream, float  ,
                                           bool ghostActive,
                                           io::BaseLineData*  ,
                                           int  )
/* RECON: different 33:62204 */ {
    m_updateStartBitPos = stream.getBitPosition();
    makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        m_baselines[m_next] = m_baselines[m_prev];

    unsigned int stateMask = 0;
    stream.readBits(&stateMask, 5);

    if (stateMask & 0x01)
    {
        const Vec3 position =
            stream.readCompressedVector(stream.getCompressionVector(), 0.00050000002f);
        m_targetObject->setAbsolutePosition(position);
    }

    if (stateMask & 0x02)
    {
        unsigned int active = 0;
        stream.readBits(&active, 1);
        m_targetObject->setTargetActive(active == 1, true);
    }

    if (stateMask & 0x04)
    {
        unsigned int value = 0;
        stream.readBits(&value, 8);
        m_targetObject->m_targetPlayerId = static_cast<int>(value);
    }

    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/TargetObjectNetworkable.cpp", 197,
              __FUNCTION__)
            << formatString("read error");
        stream.clearError();
    }

    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
}


 
unsigned int TargetObjectNetworkable::getMinimumBitSize() const
{
    return 40;
}

 
void TargetObjectNetworkable::predict(float)
{
}

}  
}  
