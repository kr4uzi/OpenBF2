/* RECON: partial 33:2196 */ #line 1 "Game/Objects/Networkables/ItemNetworkable.cpp"
 

#include "Networkables.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"
#include <cmath>
#include <cstring>
#include "../Item.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../IO/BitStream.h"
#include "../../../Math/Mat4.h"

namespace dice {
namespace hfe {
namespace {
Vec3 itemStatsColour()
/* RECON: unverified */ {
    Vec3 colour; colour.x = 140.0f; colour.y = 140.0f; colour.z = 190.0f;
    return colour;
}

 
void writeItemSigned(io::BitStream& stream, int value, unsigned int width)
/* RECON: unverified */ {
    unsigned int sign = value < 0 ? 1u : 0u;
    stream.writeBits(&sign, 1);
    unsigned int magnitude = value < 0 ? 0u - static_cast<unsigned int>(value)
                                       : static_cast<unsigned int>(value);
    stream.writeBits(&magnitude, width);
}
int readItemSigned(io::BitStream& stream, unsigned int width)
/* RECON: unverified */ {
    unsigned int sign = 0, magnitude = 0;
    stream.readBits(&sign, 1);
    stream.readBits(&magnitude, width);
    return sign == 1 ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);
}
}  

 
io::RegistredNetworkStats ItemNetworkable::m_stats("ItemObjectNetworkable", itemStatsColour());

IBase* ItemNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:37834 */ {
    if (outer)
        return 0;
    ItemNetworkable* self = new ItemNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
ItemNetworkable::ItemNetworkable()
/* RECON: unverified */ {
    m_refCount = 1;
    m_records = 0;
}


 
ItemNetworkable::~ItemNetworkable()
/* RECON: different 33:21125 33:32578 33:52977 */ {
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

 
void ItemNetworkable::addRef() { ++m_refCount; }
int ItemNetworkable::getRef() { return m_refCount; }
int ItemNetworkable::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (!remaining)
        delete this;
    return remaining;
}
void* ItemNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:34203 */ {
    ItemNetworkable* self = const_cast<ItemNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
bool ItemNetworkable::init(void* object)
/* RECON: different 33:63017 */ {
    m_object = static_cast<world::IObject*>(object);
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));
    m_records = new Record[4];
    for (int i = 0; i != 4; ++i)
    {
        m_records[i].time = 0.0f;
        m_records[i].byte04 = false;
        m_records[i].position.x = m_records[i].position.y = m_records[i].position.z = 0.0f;
        m_records[i].rotation.x = m_records[i].rotation.y = m_records[i].rotation.z = 0.0f;
        m_records[i].rotation.w = 1.0f;
    }
    m_next = 0;
    const Mat4& transform = m_object->getParent() ? m_object->getRelativeTransformation()
                                                  : m_object->getAbsoluteTransformation();
    m_records[m_next].position.x = transform.m[12];
    m_records[m_next].position.y = transform.m[13];
    m_records[m_next].position.z = transform.m[14];
    m_records[m_next].ownerId = static_cast<world::Item*>(m_object)->getOwnerId();
    m_records[m_next].itemType = static_cast<world::Item*>(m_object)->getItemType();
    m_records[m_next].enabled = static_cast<world::Item*>(m_object)->isEnabled();
    m_records[m_next].team = static_cast<world::Item*>(m_object)->getTeam();
    return m_records != 0;
}

 
void ItemNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:21143 */ {
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;
    const Mat4& transform = m_object->getParent() ? m_object->getRelativeTransformation()
                                                  : m_object->getAbsoluteTransformation();
    m_records[m_next].position.x = transform.m[12];
    m_records[m_next].position.y = transform.m[13];
    m_records[m_next].position.z = transform.m[14];
    const Vec3& next = m_records[m_next].position;
    const Vec3& prev = m_records[m_prev].position;
    const float eps = 1.1920929e-7f;
#if DEDICATED && !defined(_MSC_VER)
    if (!object_network_arithmetic::unchanged(next,prev))
#else
    if (!(std::fabs(next.x - prev.x) <= eps
       && std::fabs(next.y - prev.y) <= eps
       && std::fabs(next.z - prev.z) <= eps))
#endif
        *stateMask |= 0x01;
    m_records[m_next].ownerId = static_cast<world::Item*>(m_object)->getOwnerId();
    if (m_records[m_next].ownerId != m_records[m_prev].ownerId)
        *stateMask |= 0x02;
    m_records[m_next].itemType = static_cast<world::Item*>(m_object)->getItemType();
    if (m_records[m_next].itemType != m_records[m_prev].itemType)
        *stateMask |= 0x04;
    m_records[m_next].enabled = static_cast<world::Item*>(m_object)->isEnabled();
    if (m_records[m_next].enabled != m_records[m_prev].enabled)
        *stateMask |= 0x08;
    m_records[m_next].team = static_cast<world::Item*>(m_object)->getTeam();
    if (m_records[m_next].team != m_records[m_prev].team)
        *stateMask |= 0x10;
}

 
 
bool ItemNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                    unsigned int stateMask, int  )
/* RECON: different 33:47812 */ {
    m_updateStartBitPos = stream.getBitPosition();
    m_next = m_head;
    stream.writeBits(&stateMask, 5);
    if (stateMask & 0x01)
    {
        const Vec3& position = m_records[m_next].position;
        if (stream.hasCompressionVector())
            stream.writeCompressedVector(position, stream.getCompressionVector(), 0.0005f);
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
        writeItemSigned(stream, m_records[m_next].ownerId, 8);
     
    if (stateMask & 0x08)
    {
        unsigned int enabled = m_records[m_next].enabled ? 1u : 0u;
        stream.writeBits(&enabled, 1);
    }
    if (stateMask & 0x10)
        writeItemSigned(stream, m_records[m_next].team, 4);
    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
void ItemNetworkable::setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive,
                                    io::BaseLineData*  , int  )
/* RECON: different 33:56405 */ {
    m_updateStartBitPos = stream.getBitPosition();
    makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        std::memcpy(&m_records[m_next], &m_records[m_prev], sizeof(Record));
    m_records[m_next].time = updateTime;
    unsigned int stateMask = 0;
    stream.readBits(&stateMask, 5);
    if (stateMask & 0x01)
        m_records[m_next].position =
            stream.readCompressedVector(stream.getCompressionVector(), 0.0005f);
    if (stateMask & 0x02)
        m_records[m_next].ownerId = readItemSigned(stream, 8);
    if (stateMask & 0x08)
    {
        unsigned int enabled = 0;
        stream.readBits(&enabled, 1);
        m_records[m_next].enabled = (enabled == 1);
    }
    if (stateMask & 0x10)
        m_records[m_next].team = readItemSigned(stream, 4);
    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/ItemNetworkable.cpp", 153, __FUNCTION__)
            << "error reading data";
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    if (stateMask)
    {
        if (stateMask & 0x01)
        {
            world::IObject* object = m_object;
            const Mat4& current = object->getParent() ? object->getRelativeTransformation()
                                                      : object->getAbsoluteTransformation();
            Quat rotation;
            rotation.x = rotation.y = rotation.z = 0.0f;
            rotation.fromMat(current);
            const Vec3 position = m_records[m_next].position;
            Mat4 transform = {};
            transform.m[0] = transform.m[5] = transform.m[10] = transform.m[15] = 1.0f;
            rotation.toMat(transform);
            transform.m[12] = position.x;
            transform.m[13] = position.y;
            transform.m[14] = position.z;
            if (object->getParent())
                object->setRelativeTransformation(transform);
            else
                object->setAbsoluteTransformation(transform);
        }
        if (stateMask & 0x02)
            static_cast<world::Item*>(m_object)->setOwnerId(m_records[m_next].ownerId);
        if (stateMask & 0x08)
        {
            if (m_records[m_next].enabled)
                static_cast<world::Item*>(m_object)->enableItem();
            else
                static_cast<world::Item*>(m_object)->disableItem();
        }
        if (stateMask & 0x10)
            static_cast<world::Item*>(m_object)->setTeam(m_records[m_next].team);
    }
}

 
void ItemNetworkable::predict(float) {}
 
 
unsigned int ItemNetworkable::getMinimumBitSize() const { return 36; }


#if defined(_WIN64) || defined(__LP64__)
 
 
 

#else

#endif

}  
}  
