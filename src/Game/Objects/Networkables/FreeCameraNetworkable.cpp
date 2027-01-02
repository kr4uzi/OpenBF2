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
}
io::RegistredNetworkStats FreeCameraNetworkable::m_stats("FreeCameraNetworkable", statsColour());

 
 
 
 
 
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
{
    typedef world::object_detail::LayoutAccess L;

    world::IObject* iobject = static_cast<world::IObject*>(object);
    m_object = iobject;                                                           
    m_networkableObject = static_cast<io::INetworkableObject*>(
        queryInterface(io::IID_INetworkableObject));                              

    Record* ring = new Record[4];                                                 
    m_records = ring;                                                             
    if (!ring)
        return false;

    const Mat4& rotationSource = L::parent(m_object)
                                     ? m_object->getRelativeTransformation()       
                                     : m_object->getAbsoluteTransformation();      
    m_records[0].rotation.fromMat(rotationSource);

    Vec3& position = *reinterpret_cast<Vec3*>(m_records[0].position);
    const Mat4& positionSource = L::parent(m_object)
                                     ? m_object->getRelativeTransformation()
                                     : m_object->getAbsoluteTransformation();
    position.set(positionSource.m[12], positionSource.m[13], positionSource.m[14]);

    m_records[0].followedPlayerId =
        static_cast<world::FreeCamera*>(m_object)->m_followedPlayerId;
    return true;
}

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

 
 
 
namespace {
struct CameraTransform // [CHOSEN, not recovered] helper name; zeroed rows, then unit diagonal
{
    Vec4 rows[4]; // [CHOSEN, not recovered] member name; row zeroing loop proven
    CameraTransform() /* RECON: unverified */ { rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; } // [CHOSEN, not recovered] form fits the store order
};

inline Vec3& asVector(float* v) /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(v); } // [CHOSEN, not recovered] helper for float[3] record members

inline Vec3 positionOf(const FreeCameraNetworkable::Record& record) /* RECON: unverified */ { return Vec3(record.position[0], record.position[1], record.position[2]); } // [CHOSEN, not recovered] helper; member-wise copy proven

inline void assignVector(Vec3& to, const Vec3& from) /* RECON: unverified */ { to.set(&from.x); } // [CHOSEN, not recovered] helper for member-wise vector assignment

inline void setComponents(float* to, float x, float y, float z) /* RECON: unverified */ { to[0] = x; to[1] = y; to[2] = z; } // [CHOSEN, not recovered] helper; stores in order are proven

inline void assignComponents(float* to, const Vec3& from) /* RECON: unverified */ { const float* v = &from.x; setComponents(to, v[0], v[1], v[2]); } // [CHOSEN, not recovered] helper; loads before stores are proven

inline void assignRotation(Quat& to, const Quat& from) // [CHOSEN, not recovered] helper name; stands for a Quat assignment
/* RECON: unverified */ {
    assignComponents(&to.x, reinterpret_cast<const Vec3&>(from)); // [CHOSEN, not recovered] vector part first fits load order
    to.w = from.w; // [CHOSEN, not recovered] separate last member fits load order
}

inline void applyCameraTransform(world::IObject* object, const Quat& rotation, Vec3 position) // [CHOSEN, not recovered] helper name, by-value position
/* RECON: unverified */ {
    CameraTransform transform; // [CHOSEN, not recovered] stands for a Mat4 constructor
    rotation.toMat(reinterpret_cast<Mat4&>(transform)); // [CHOSEN, not recovered] cast of the invented type
    assignVector(reinterpret_cast<Vec3&>(transform.rows[3]), position); // [CHOSEN, not recovered] call of the invented helper
    if (object->getParent())
        object->setRelativeTransformation(reinterpret_cast<Mat4&>(transform)); // [CHOSEN, not recovered] cast of the invented type
    else
        object->setAbsoluteTransformation(reinterpret_cast<Mat4&>(transform)); // [CHOSEN, not recovered] cast of the invented type
}
}

void FreeCameraNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                         bool ghostActive, io::BaseLineData*  ,
                                         int  )
{
    m_updateStartBitPos = stream.getBitPosition();

    Vec3 position; // [CHOSEN, not recovered] name; zeroed and never used in original
    Quat rotation; // [CHOSEN, not recovered] name; set to unit, never used
    rotation.w = 1.0f; // [CHOSEN, not recovered] stands for a Quat constructor
    rotation.x = 0.0f; // [CHOSEN, not recovered] stands for a Quat constructor
    rotation.y = 0.0f; // [CHOSEN, not recovered] stands for a Quat constructor
    rotation.z = 0.0f; // [CHOSEN, not recovered] stands for a Quat constructor
    unsigned int stateMask = 0;
    CameraTransform transform; // [CHOSEN, not recovered] invented type and name; original never uses it

    ghostActive = makeRoomForNextUpdate(ghostActive);

    if (m_prev != m_next)
        std::memcpy(&m_records[m_next], &m_records[m_prev], sizeof(Record));
    m_records[m_next].time = updateTime;

    stream.readBits(&stateMask, 3);

    if (stateMask & 0x02)
        assignComponents(m_records[m_next].position, // [CHOSEN, not recovered] call of the invented helper
                         stream.readCompressedVector2(
                             *reinterpret_cast<const Vec3*>(stream.m_compressionVector), 0.001f));

    if (stateMask & 0x01)
        assignRotation(m_records[m_next].rotation, stream.readUnitQuaternion(16)); // [CHOSEN, not recovered] call of the invented helper

    if (stateMask & 0x04)
        m_records[m_next].followedPlayerId = stream.readUnsigned(1) == 1
                                                 ? -static_cast<int>(stream.readUnsigned(8))
                                                 : static_cast<int>(stream.readUnsigned(8));

    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/FreeCameraNetworkable.cpp", 180).getStream()
            << formatString("error reading data");
        stream.clearError();
        return;
    }

    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (ghostActive)
        applyCameraTransform(m_object, m_records[m_next].rotation, positionOf(m_records[m_next])); // [CHOSEN, not recovered] calls of the invented helpers

    if (stateMask & 0x04)
        static_cast<world::FreeCamera*>(m_object)->m_followedPlayerId =
            m_records[m_next].followedPlayerId;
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

 
 
#if DEDICATED && !defined(_MSC_VER)
namespace {
inline Vec3 difference(const Vec3& a, const Vec3& b) /* RECON: unverified */ { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); } // [CHOSEN, not recovered] helper name, vector subtraction
inline Vec3 product(const Vec3& a, float scale) /* RECON: unverified */ { return Vec3(a.x * scale, a.y * scale, a.z * scale); } // [CHOSEN, not recovered] helper name, vector scaling
inline Vec3 sum(const float* a, const Vec3& b) /* RECON: unverified */ { return Vec3(b.x + a[0], b.y + a[1], b.z + a[2]); } // [CHOSEN, not recovered] helper name, vector addition
}
#endif

void FreeCameraNetworkable::predict(float time)
/* RECON: different 33:25545 */ {
#if DEDICATED && !defined(_MSC_VER)
    m_next = m_head;
    Vec3 position;
    if (m_forceFullUpdate)
        return;
    if (static_cast<world::FreeCamera*>(m_object)->getViewMode() == 6)
        return;

    Vec3 unusedVector; // [CHOSEN, not recovered] original zeroes a second, unused vector
    io::PredictionMode mode = m_networkableInfo->getPredictionMode();
    mode = io::PMLinear; // [CHOSEN, not recovered] result proven unused, overriding is guessed
    if (mode == io::PMNone) // [CHOSEN, not recovered] dead branch, explains stack space and order
    {
        applyCameraTransform(m_object, m_records[m_next].rotation, positionOf(m_records[m_next])); // [CHOSEN, not recovered] content of the dead branch guessed
        return; // [CHOSEN, not recovered] content of the dead branch guessed
    }

    const double predictedTime = static_cast<double>(time)
        - static_cast<unsigned int>(io::networkManager->getInterpolationTime());
    float fraction = 1.0f; // [CHOSEN, not recovered] variable name; 1.0 load proven here
    float timeDelta = 0.0f;
    if (mode == io::PMCubic) // [CHOSEN, not recovered] dead branch, explains the instruction order
    {
        applyCameraTransform(m_object, m_records[m_next].rotation, positionOf(m_records[m_next])); // [CHOSEN, not recovered] content of the dead branch guessed
        return; // [CHOSEN, not recovered] content of the dead branch guessed
    }
    if (static_cast<unsigned int>(m_count) > 1u)
    {
        const int previous = (m_next + 3) & 3;
        timeDelta = m_records[m_next].time - m_records[previous].time;
        if (timeDelta > 0.0f)
            assignVector(asVector(m_records[m_next].velocity), // [CHOSEN, not recovered] calls of the invented helpers
                         product(difference(asVector(m_records[m_next].position), // [CHOSEN, not recovered] calls of the invented helpers
                                            asVector(m_records[previous].position)), // [CHOSEN, not recovered] call of the invented helper
                                 1.0f / (timeDelta / 1000.0f)));
        else
            asVector(m_records[m_next].velocity).set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] call of the invented helper
    }
    else
        asVector(m_records[m_next].velocity).set(0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] call of the invented helper

    if (predictedTime > m_records[m_next].time)
    {
        if (predictedTime - m_records[m_next].time
            <= static_cast<unsigned int>(io::networkManager->getExtrapolationTime()))
        {
            if (timeDelta == 0.0f)
                timeDelta = static_cast<unsigned int>(io::networkManager->getExtrapolationTime());
            const float seconds = timeDelta / 1000.0f;
            fraction = (static_cast<float>(predictedTime) - m_records[m_next].time) / timeDelta;
            const Vec3 displacement = product(asVector(m_records[m_next].velocity), seconds); // [CHOSEN, not recovered] calls of the invented helpers
            assignVector(position, sum(m_records[m_next].position, product(displacement, fraction))); // [CHOSEN, not recovered] calls of the invented helpers
            applyCameraTransform(m_object, m_records[m_next].rotation, position); // [CHOSEN, not recovered] call of the invented helper
            return;
        }
    }
    else
    {
        unsigned int low, high;
        const float interpolationTime = static_cast<float>(predictedTime);
        if (findEmbracingIndices(interpolationTime, &low, &high))
        {
            const float span = m_records[high].time - m_records[low].time;
            if (span > 0.0f && span < 500.0f)
            {
                const float factor = span <= 1.0f ? 1.0f : (interpolationTime - m_records[low].time) / span;
                Quat rotation;
                rotation.w = 1.0f; // [CHOSEN, not recovered] stands for a Quat constructor
                rotation.x = 0.0f; // [CHOSEN, not recovered] stands for a Quat constructor
                rotation.y = 0.0f; // [CHOSEN, not recovered] stands for a Quat constructor
                rotation.z = 0.0f; // [CHOSEN, not recovered] stands for a Quat constructor
                Vec3 interpolated;
                rotation.slerp(m_records[low].rotation, m_records[high].rotation, factor);
                assignVector(interpolated, // [CHOSEN, not recovered] calls of the invented helpers
                             sum(m_records[low].position, // [CHOSEN, not recovered] calls of the invented helpers
                                 product(difference(asVector(m_records[high].position), // [CHOSEN, not recovered] calls of the invented helpers
                                                    asVector(m_records[low].position)), factor))); // [CHOSEN, not recovered] call of the invented helper
                applyCameraTransform(m_object, rotation, interpolated); // [CHOSEN, not recovered] call of the invented helper
                return;
            }
        }
    }
    applyCameraTransform(m_object, m_records[m_next].rotation, positionOf(m_records[m_next])); // [CHOSEN, not recovered] calls of the invented helpers
    BF_ASSERT(m_object); // [CHOSEN, not recovered] compiled-out assertion, condition and place guessed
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
