/* RECON: partial 33:2179 */ #line 1 "Game/Objects/Networkables/FreeCameraNetworkable.cpp"
 
 
 
 
 
#include <iostream>
#include "FreeCameraNetworkable.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"
#include <cmath>
#include <cstring>

#include "../Base/FreeCamera.h"
#include "../IObject.h"
#include "../ObjectLayoutAccess.h"       
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/BitStream.h"                 
#include "../../../IO/Network/NetworkManager.h"    
#include "../../../IO/Network/NetworkableInfo.h"
#include "../../../Math/Mat4.h"

namespace dice {
namespace hfe {

 
 
 
namespace {
Vec3 statsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 10.0f; c.y = 180.0f; c.z = 180.0f;
    return c;
}

inline void applyCameraTransform(world::IObject* object, const Quat& rotation, const Vec3& position)
/* RECON: unverified */ {
    Mat4 transform = Mat4::getIdentity();
    rotation.toMat(transform);
    transform.m[12] = position.x;
    transform.m[13] = position.y;
    transform.m[14] = position.z;
    if (object->getParent())
        object->setRelativeTransformation(transform);
    else
        object->setAbsoluteTransformation(transform);
}
}  
io::RegistredNetworkStats FreeCameraNetworkable::m_stats("FreeCameraNetworkable", statsColour());

 
IBase* FreeCameraNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:56432 */ {
    if (outer)
        return 0;

    FreeCameraNetworkable* self = new FreeCameraNetworkable();        
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
 
 
 
FreeCameraNetworkable::FreeCameraNetworkable()
    : m_refCount(1)                                   
    , m_records(0)                                    
/* RECON: unverified */ {
}

 
FreeCameraNetworkable::~FreeCameraNetworkable()
{
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

 
 
void FreeCameraNetworkable::addRef()
/* RECON: different 33:26397 */ {
    int count = m_refCount;
    ++count;
    m_refCount = count;
}

int FreeCameraNetworkable::getRef()
{
    return m_refCount;
}

 
int FreeCameraNetworkable::release()
{
    const int left = m_refCount - 1;
    m_refCount = left;
    if (left == 0 && this != 0)
        delete this;                                  
    return left;
}

 
void* FreeCameraNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:25948 */ {
    FreeCameraNetworkable* self = const_cast<FreeCameraNetworkable*>(this);

    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
bool FreeCameraNetworkable::init(void* object)
/* RECON: different 33:30159 */ {
    typedef world::object_detail::LayoutAccess L;

    world::IObject* iobject = static_cast<world::IObject*>(object);
    m_object = iobject;                                                           
    m_networkableObject = static_cast<io::INetworkableObject*>(
        queryInterface(io::IID_INetworkableObject));                              

    Record* ring = new Record[4];                                                 
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time     = 0.0f;
        ring[i].byte04   = false;
        ring[i].position[0] = 0.0f;
        ring[i].position[1] = 0.0f;
        ring[i].position[2] = 0.0f;
        ring[i].velocity[0] = 0.0f;
        ring[i].velocity[1] = 0.0f;
        ring[i].velocity[2] = 0.0f;
        ring[i].rotation.x = 0.0f;
        ring[i].rotation.y = 0.0f;
        ring[i].rotation.z = 0.0f;
        ring[i].rotation.w = 1.0f;                    
         
    }

    m_records = ring;                                                             
    if (!ring)
        return false;

    const Mat4& rotationSource = L::parent(m_object)
                                     ? m_object->getRelativeTransformation()       
                                     : m_object->getAbsoluteTransformation();      
    ring[0].rotation.fromMat(rotationSource);

    const Mat4& positionSource = L::parent(m_object)                               
                                     ? m_object->getRelativeTransformation()
                                     : m_object->getAbsoluteTransformation();
    ring[0].position[0] = positionSource.m[12];
    ring[0].position[1] = positionSource.m[13];
    ring[0].position[2] = positionSource.m[14];

    ring[0].followedPlayerId =
        static_cast<world::FreeCamera*>(m_object)->m_followedPlayerId;             
    return true;
}


 
 
void FreeCameraNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:20061 */ {
    if (m_object->getFlags() & 1)
        return;                                       

    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    Record& next = m_records[m_next];
    Record& prev = m_records[m_prev];

    const Mat4& forRotation = m_object->getParent() ? m_object->getRelativeTransformation()
                                                    : m_object->getAbsoluteTransformation();
    next.rotation.fromMat(forRotation);
    if (std::memcmp(&next.rotation, &prev.rotation, 16) != 0)    
        *stateMask |= 0x01;

    const Mat4& forPosition = m_object->getParent() ? m_object->getRelativeTransformation()
                                                    : m_object->getAbsoluteTransformation();
    next.position[0] = forPosition.m[12];
    next.position[1] = forPosition.m[13];
    next.position[2] = forPosition.m[14];

#if DEDICATED && !defined(_MSC_VER)
    const bool same=object_network_arithmetic::unchanged(
        Vec3(next.position[0],next.position[1],next.position[2]),
        Vec3(prev.position[0],prev.position[1],prev.position[2]));
#else
    const float eps  = 1.1920929e-7f;
    const bool same  = std::fabs(next.position[0] - prev.position[0]) <= eps
                    && std::fabs(next.position[1] - prev.position[1]) <= eps
                    && std::fabs(next.position[2] - prev.position[2]) <= eps;
#endif
    if (!same)
        *stateMask |= 0x02;

     
     
    next.followedPlayerId =
        static_cast<world::FreeCamera*>(m_object)->m_followedPlayerId;
    if (next.followedPlayerId != prev.followedPlayerId)
        *stateMask |= 0x04;
}

 
 
bool FreeCameraNetworkable::getBaseLine(io::BaseLineData& baseline)
/* RECON: different 33:15939 */ {
    const unsigned int cursor = baseline.m_cursor;                
    if (cursor + 12 > 0x200)
        return false;

    const Record& record = m_records[m_head];                     
    float* out = reinterpret_cast<float*>(baseline.m_data + 2 * cursor);
    out[0] = record.position[0];
    out[1] = record.position[1];
    out[2] = record.position[2];
    baseline.m_cursor = static_cast<unsigned short>(cursor + 12);
    return true;
}

 
 
bool FreeCameraNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                         unsigned int stateMask, int  )
/* RECON: different 33:48925 */ {
    m_updateStartBitPos = stream.getBitPosition();                
    m_next = m_head;                                              

    stream.writeBits(&stateMask, 3);

    const Record& record = m_records[m_next];

    if (stateMask & 0x02)
    {
        if (stream.m_hasCompressionVector)
        {
            stream.writeCompressedVector2(
                *reinterpret_cast<const Vec3*>(record.position),
                *reinterpret_cast<const Vec3*>(stream.m_compressionVector), 0.001f);
        }
        else
        {
            unsigned int selector = 0;                
            stream.writeBits(&selector, 3);
            stream.writeBits(&record.position[0], 32);
            stream.writeBits(&record.position[1], 32);
            stream.writeBits(&record.position[2], 32);
        }
    }

    if (stateMask & 0x01)
        stream.writeUnitQuaternion(record.rotation, 16);

    if (stateMask & 0x04)
    {
        const int followedPlayerId = record.followedPlayerId;     
        if (followedPlayerId < 0)
        {
            unsigned int negative = 1;
            stream.writeBits(&negative, 1);
            unsigned int magnitude = static_cast<unsigned int>(-followedPlayerId);
            stream.writeBits(&magnitude, 8);
        }
        else
        {
            unsigned int negative = 0;
            stream.writeBits(&negative, 1);
            unsigned int magnitude = static_cast<unsigned int>(followedPlayerId);
            stream.writeBits(&magnitude, 8);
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

 
 
 
void FreeCameraNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                         bool ghostActive, io::BaseLineData*  ,
                                         int  )
/* RECON: different 33:47534 */ {
    m_updateStartBitPos = stream.getBitPosition();
    const bool roomForNextUpdate = makeRoomForNextUpdate(ghostActive);

    if (m_prev != m_next)
        std::memcpy(&m_records[m_next], &m_records[m_prev], sizeof(Record));
    Record& record = m_records[m_next];
    record.time = updateTime;

    unsigned int stateMask = 0;
    stream.readBits(&stateMask, 3);

    if (stateMask & 0x02)
    {
        const Vec3 position =
            stream.readCompressedVector2(stream.getCompressionVector(), 0.001f);
        record.position[0] = position.x;
        record.position[1] = position.y;
        record.position[2] = position.z;
    }

    if (stateMask & 0x01)
        record.rotation = stream.readUnitQuaternion(16);

    if (stateMask & 0x04)
    {
        unsigned int sign = 0;
        stream.readBits(&sign, 1);
        unsigned int magnitude = 0;
        stream.readBits(&magnitude, 8);
        record.followedPlayerId = (sign == 1) ? -static_cast<int>(magnitude)
                                               : static_cast<int>(magnitude);
    }

    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/FreeCameraNetworkable.cpp", 180,
              __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }

    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (roomForNextUpdate)
    {
        Mat4 transform = Mat4::getIdentity();
        record.rotation.toMat(transform);
        transform.m[12] = record.position[0];
        transform.m[13] = record.position[1];
        transform.m[14] = record.position[2];

        if (m_object->getParent())
            m_object->setRelativeTransformation(transform);
        else
            m_object->setAbsoluteTransformation(transform);
    }

    if (stateMask & 0x04)
        static_cast<world::FreeCamera*>(m_object)->m_followedPlayerId = record.followedPlayerId;
}

 
 
bool FreeCameraNetworkable::findEmbracingIndices(float time, unsigned int* lo,
                                                unsigned int* hi) const
{
    if (static_cast<unsigned int>(m_count) <= 1u)
        return false;
    if (m_records[m_tail].time > time)
        return false;
    const unsigned int tail = static_cast<unsigned int>(m_tail);
    *lo = tail;
    *hi = tail;
    for (unsigned int i = 1; i < static_cast<unsigned int>(m_count); ++i)
    {
        const unsigned int index = (static_cast<unsigned int>(m_tail) + i) & 3u;
        *hi = index;
        if (m_records[index].time >= time)
            return true;
        *lo = index;
    }
    return false;
}

 
 
void FreeCameraNetworkable::predict(float time)
/* RECON: different 33:25545 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    namespace a=object_network_arithmetic;
    m_next=m_head;
    if (m_forceFullUpdate) return;
    if (static_cast<world::FreeCamera*>(m_object)->getViewMode()==6) return;
    m_networkableInfo->getPredictionMode();
    const float predictedTime=(((time))-((static_cast<uint64_t>(static_cast<unsigned>(io::networkManager->getInterpolationTime())))));
    float timeDelta=(0);
    Record& newest=m_records[m_next];
    if (static_cast<unsigned>(m_count)>1) {
        const Record& previous=m_records[(static_cast<unsigned>(m_next)+3)&3];
        timeDelta=(((newest.time))-((previous.time)));
        const Vec3 velocity=a::velocity(
            Vec3(newest.position[0],newest.position[1],newest.position[2]),
            Vec3(previous.position[0],previous.position[1],previous.position[2]),timeDelta);
        newest.velocity[0]=velocity.x; newest.velocity[1]=velocity.y; newest.velocity[2]=velocity.z;
    } else newest.velocity[0]=newest.velocity[1]=newest.velocity[2]=0;
    if (((predictedTime)>((newest.time)))) {
        const float limit=(static_cast<uint64_t>(static_cast<unsigned>(io::networkManager->getExtrapolationTime())));
        if (!(limit >= predictedTime - newest.time)) {
            applyCameraTransform(m_object,newest.rotation,Vec3(newest.position[0],newest.position[1],newest.position[2])); return;
        }
        if (timeDelta==(0)) timeDelta=limit;
        const Vec3 position=a::extrapolateMotion(
            Vec3(newest.position[0],newest.position[1],newest.position[2]),
            Vec3(newest.velocity[0],newest.velocity[1],newest.velocity[2]),((float)(predictedTime)),newest.time,timeDelta);
        applyCameraTransform(m_object,newest.rotation,position); return;
    }
    const float storedTime=((float)(predictedTime));
    unsigned low,high;
    if (findEmbracingIndices(storedTime,&low,&high)) {
        const Record& first=m_records[low];
        const Record& second=m_records[high];
        const float span=(((second.time))-((first.time)));
        if (((span)>((0)))&&(((500))>(span))) {
            const float fraction = (1.0f >= span) ? 1.0f : (storedTime - first.time) / span;
            Quat rotation={0,0,0,1};
            rotation.slerp(first.rotation,second.rotation,fraction);
            const Vec3 position(a::interpolate(first.position[0],second.position[0],fraction),
                a::interpolate(first.position[1],second.position[1],fraction),
                a::interpolate(first.position[2],second.position[2],fraction));
            applyCameraTransform(m_object,rotation,position); return;
        }
    }
    applyCameraTransform(m_object,newest.rotation,Vec3(newest.position[0],newest.position[1],newest.position[2]));
#else
    m_next = m_head;
    if (m_forceFullUpdate)
        return;
    if (static_cast<world::FreeCamera*>(m_object)->getViewMode() == 6)
        return;
    m_networkableInfo->getPredictionMode();

    const double predictedTime = static_cast<double>(time)
        - static_cast<unsigned int>(io::networkManager->getInterpolationTime());
    float timeDelta = 0.0f;
    Record& newest = m_records[m_next];
    if (static_cast<unsigned int>(m_count) > 1u)
    {
        const Record& previous = m_records[(static_cast<unsigned int>(m_next) + 3u) & 3u];
        timeDelta = newest.time - previous.time;
        if (timeDelta > 0.0f)
        {
#if defined(_WIN32)
             
            const float seconds = timeDelta * 0.001f;
#else
            const float seconds = timeDelta / 1000.0f;
#endif
            const float reciprocal = 1.0f / seconds;
            for (int i = 0; i < 3; ++i)
                newest.velocity[i] = (newest.position[i] - previous.position[i]) * reciprocal;
        }
        else
            newest.velocity[0] = newest.velocity[1] = newest.velocity[2] = 0.0f;
    }
    else
        newest.velocity[0] = newest.velocity[1] = newest.velocity[2] = 0.0f;

     
    const auto applyTransform = [this](const Quat& rotation, const float* position)
    {
        Mat4 transform = Mat4::getIdentity();
        rotation.toMat(transform);
        transform.m[12] = position[0];
        transform.m[13] = position[1];
        transform.m[14] = position[2];
        if (m_object->getParent())
            m_object->setRelativeTransformation(transform);
        else
            m_object->setAbsoluteTransformation(transform);
    };

    if (predictedTime > newest.time)
    {
        const unsigned int maximum = static_cast<unsigned int>(io::networkManager->getExtrapolationTime());
        if (maximum < predictedTime - newest.time)
        {
            applyTransform(newest.rotation, newest.position);
            return;
        }
        if (timeDelta == 0.0f)
            timeDelta = static_cast<float>(maximum);
        const float factor = static_cast<float>((predictedTime - newest.time) / timeDelta);
#if defined(_WIN32)
        const float seconds = timeDelta * 0.001f;
#else
        const float seconds = timeDelta / 1000.0f;
#endif
        float position[3];
        for (int i = 0; i < 3; ++i)
        {
            const float displacement = newest.velocity[i] * seconds;
            position[i] = newest.position[i] + displacement * factor;
        }
        applyTransform(newest.rotation, position);
        return;
    }

    unsigned int lo, hi;
    const float interpolationTime = static_cast<float>(predictedTime);
    if (findEmbracingIndices(interpolationTime, &lo, &hi))
    {
        const Record& first = m_records[lo];
        const Record& second = m_records[hi];
        const float span = second.time - first.time;
        if (span > 0.0f && span < 500.0f)
        {
            const float factor = span > 1.0f ? (interpolationTime - first.time) / span : 1.0f;
            Quat rotation = {0.0f, 0.0f, 0.0f, 1.0f};
            rotation.slerp(first.rotation, second.rotation, factor);
            float position[3];
            for (int i = 0; i < 3; ++i)
                position[i] = first.position[i] + (second.position[i] - first.position[i]) * factor;
            applyTransform(rotation, position);
            return;
        }
    }
    applyTransform(newest.rotation, newest.position);
#endif
}

}  
}  
/* RECON: missing 33:36778 dice::hfe::io::INetworkable::getMinimumBitSize */
