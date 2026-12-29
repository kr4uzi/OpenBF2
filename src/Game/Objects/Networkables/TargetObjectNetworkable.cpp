/* RECON: partial 33:2258 */ #line 1 "Game/Objects/Networkables/TargetObjectNetworkable.cpp"
 
#include <iostream>
#include "Networkables.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

#include <cmath>
#include <cstring>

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
{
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
{
    int left = m_refCount;
    --left;
    m_refCount = left;
    if (left == 0 && this != 0)
        delete this;
    return left;
}

 
void* TargetObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:44584 */ {
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(const_cast<TargetObjectNetworkable*>(this));
    return iid == io::IID_INetworkableObject
        ? static_cast<io::INetworkableObject*>(const_cast<TargetObjectNetworkable*>(this))
        : 0;
}

 
 
 
bool TargetObjectNetworkable::init(void* object)
/* RECON: different 33:57114 */ {
    world::TargetObject* target = static_cast<world::TargetObject*>(object);
    m_object = target;
    m_networkableObject = static_cast<io::INetworkableObject*>(
        queryInterface(io::IID_INetworkableObject));
    m_targetObject = target;

    m_baselines = new BaseLine[4];
    if (!m_baselines)
        return false;

    const Vec3 zero;
    m_baselines[0].position.set(zero.x, zero.y, zero.z);
    m_baselines[0].targetActive = 0;
    return true;
}

 
 
void TargetObjectNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:51127 */ {
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    Vec3& position = m_baselines[m_next].position;
    const Mat4& transform = m_object->getParent() ? m_object->getRelativeTransformation()
                                                  : m_object->getAbsoluteTransformation();
    position.set(transform.m[12], transform.m[13], transform.m[14]);

    const Vec3& next = m_baselines[m_next].position;
    const Vec3& prev = m_baselines[m_prev].position;
#if DEDICATED && !defined(_MSC_VER)
    if (object_network_arithmetic::changed(next, prev))
        *stateMask |= 0x01;
#else
    const float eps  = 1.1920929e-7f;
    const bool changed = !(std::fabs(next.x - prev.x) <= eps
                        && std::fabs(next.y - prev.y) <= eps
                        && std::fabs(next.z - prev.z) <= eps);
    if (changed)
        *stateMask |= 0x01;
#endif

    m_baselines[m_next].targetActive = m_targetObject->m_targetActive;
    const unsigned char wasActive = m_baselines[m_prev].targetActive;
    if (wasActive != m_baselines[m_next].targetActive)
        *stateMask |= 0x02;

    const int playerId = m_targetObject->m_targetPlayerId;
    m_baselines[m_next].targetPlayerId = static_cast<unsigned char>(playerId);
    if (m_baselines[m_next].targetPlayerId != m_baselines[m_prev].targetPlayerId)
        *stateMask |= 0x04;
}







bool TargetObjectNetworkable::getNetUpdate(io::BitStream& stream,
                                           io::BaseLineData*  ,
                                           unsigned int stateMask,
                                           int  )
/* RECON: different 33:47454 */ {
    m_updateStartBitPos = stream.getBitPosition();
    stream.writeBits(&stateMask, 5);

    if (stateMask & 0x01)
    {
        const Vec3& position = m_baselines[m_next].position;
        if (stream.hasCompressionVector())
        {
            stream.writeCompressedVector(position,
                reinterpret_cast<const Vec3&>(stream.m_compressionVector), 0.00050000002f);
        }
        else
        {
            unsigned int selector = 0;
            stream.writeBits(&selector, 2);
            stream.writeBits(&position.x, 32);
            stream.writeBits(&position.y, 32);
            stream.writeBits(&position.z, 32);
        }
    }

    if (stateMask & 0x02)
        stream.writeUnsigned(m_baselines[m_next].targetActive, 1);

    if (stateMask & 0x04)
    {
        unsigned int value = m_baselines[m_next].targetPlayerId;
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
{
    m_updateStartBitPos = stream.getBitPosition();
    unsigned int stateMask = 0;
    makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        std::memcpy(&m_baselines[m_next], &m_baselines[m_prev], sizeof(BaseLine));

    stream.readBits(&stateMask, 5);

    if (stateMask & 0x01)
    {
        const Vec3 position = stream.readCompressedVector(
            reinterpret_cast<const Vec3&>(stream.m_compressionVector), 0.00050000002f);
        m_targetObject->setAbsolutePosition(position);
    }

    if (stateMask & 0x02)
    {
        bool active = stream.readBool();
        m_targetObject->setTargetActive(active, true);
    }

    if (stateMask & 0x04)
    {
        unsigned int value = stream.readUnsigned(8);
        m_targetObject->m_targetPlayerId = static_cast<unsigned char>(value);
    }

    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/TargetObjectNetworkable.cpp", 197).getStream()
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
