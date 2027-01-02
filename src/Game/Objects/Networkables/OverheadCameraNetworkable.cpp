/* RECON: partial 33:2210 */ #line 1 "Game/Objects/Networkables/OverheadCameraNetworkable.cpp"
 
 
 
 
#include <iostream>
#include "Networkables.h"
#include "../../../Physics/CameraStateArithmetic.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

#include <cmath>
#include <cstring>

#include "../Game/OverheadCamera.h"
#include "../IObject.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkManager.h"
#include "../../../IO/Network/NetworkableInfo.h"
#include "../../../Math/Mat4.h"
#include "../../Utility/Vars.h"

namespace dice {
namespace hfe {

namespace {
Vec3 statsColour()
/* RECON: unverified */ {
    Vec3 colour;
    colour.x = 180.0f;
    colour.y = 180.0f;
    colour.z = 180.0f;
    return colour;
}
}  

 
io::RegistredNetworkStats OverheadCameraNetworkable::m_stats(
    "OverheadCameraNetworkable", statsColour());


static float* const g_overheadPredictionDelta = // [CHOSEN, not recovered] static and const are guessed, name recovered
    Vars::getFloat("overheadCamera-maxPositionDelta", 7.0f);


 
 
IBase* OverheadCameraNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:27759 */ {
    if (outer)
        return 0;

    OverheadCameraNetworkable* self = new OverheadCameraNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

OverheadCameraNetworkable::OverheadCameraNetworkable()
    : m_refCount(1)
    , m_records(0)
/* RECON: unverified */ {
}

 
 
OverheadCameraNetworkable::~OverheadCameraNetworkable()
{
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

void OverheadCameraNetworkable::addRef()
{
    ++m_refCount;
}

int OverheadCameraNetworkable::getRef()
{
    return m_refCount;
}

int OverheadCameraNetworkable::release()
{
    int left = m_refCount;
    --left;
    m_refCount = left;
    if (left == 0 && this != 0)
        delete this;
    return left;
}

 
void* OverheadCameraNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:11458 */ {
    void* result = const_cast<OverheadCameraNetworkable*>(this);
    if (iid != IID_IBase && iid != io::IID_INetworkable)
    {
        result = 0;
        if (iid == io::IID_INetworkableObject)
            result = static_cast<io::INetworkableObject*>(
                const_cast<OverheadCameraNetworkable*>(this));
    }
    return result;
}

 
 
bool OverheadCameraNetworkable::init(void* object)
/* RECON: different 33:35800 */ {
    m_object = static_cast<world::IObject*>(object);
    m_networkableObject = static_cast<io::INetworkableObject*>(
        queryInterface(io::IID_INetworkableObject));

    m_records = new Record[4];
    if (!m_records)
        return false;

    world::OverheadCamera* camera = static_cast<world::OverheadCamera*>(m_object);
    m_records[0].position = Vec3(camera->getAbsolutePosition());
    m_records[0].defaultTeam = camera->m_defaultTeam;
    m_records[0].enabled = world::OverheadCamera::m_enabled;
    m_records[0].panX = 0.0f;
    m_records[0].panZ = 0.0f;
    return true;
}

 
 
 
void OverheadCameraNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:56762 */ {
    if (m_object->getFlags() & 1)
        return;

    world::OverheadCamera* camera = static_cast<world::OverheadCamera*>(m_object);
    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    Record& next = m_records[m_next];
    const Record& prev = m_records[m_prev];

    next.panX = camera->m_panState[0];
    if (next.panX != prev.panX)
        *stateMask |= 0x01;

    next.panZ = camera->m_panState[2];
    if (next.panZ != prev.panZ)
        *stateMask |= 0x01;

    const Mat4& transform = camera->getParent() ? camera->getRelativeTransformation()
                                                 : camera->getAbsoluteTransformation();
    next.position.x = transform.m[12];
    next.position.y = transform.m[13];
    next.position.z = transform.m[14];

    const float epsilon = 1.1920929e-7f;
#if DEDICATED && !defined(_MSC_VER)
    const bool samePosition=object_network_arithmetic::unchanged(next.position,prev.position);
#else
    const bool samePosition =
        std::fabs(next.position.x - prev.position.x) <= epsilon
        && std::fabs(next.position.y - prev.position.y) <= epsilon
        && std::fabs(next.position.z - prev.position.z) <= epsilon;
#endif
    if (!samePosition)
        *stateMask |= 0x02;

    next.defaultTeam = camera->m_defaultTeam;
    if (next.defaultTeam != prev.defaultTeam)
        *stateMask |= 0x04;

    next.enabled = world::OverheadCamera::m_enabled;
    if (next.enabled != prev.enabled)
        *stateMask |= 0x08;
}

 
 
bool OverheadCameraNetworkable::getBaseLine(io::BaseLineData& baseline)
/* RECON: different 33:38862 */ {
    float* out = reinterpret_cast<float*>(baseline.m_data + 2 * baseline.m_cursor);
    if (baseline.m_cursor + 12 > 0x200)
        return false;

    const Record& record = m_records[m_head];
    out[0] = record.position.x;
    out[1] = record.position.y;
    out[2] = record.position.z;
    baseline.m_cursor += 12;
    return true;
}

 
 
 
bool OverheadCameraNetworkable::getNetUpdate(io::BitStream& stream,
                                             io::BaseLineData*  ,
                                             unsigned int stateMask,
                                             int  )
/* RECON: different 33:17804 */ {
    m_updateStartBitPos = stream.getBitPosition();
    m_next = m_head;
    stream.writeBits(&stateMask, 4);

    const Record& record = m_records[m_next];
    world::OverheadCamera* camera = static_cast<world::OverheadCamera*>(m_object);

    if (stateMask & 0x01)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned value=camera_state_arithmetic::pack(record.panX,camera->getMaxSpeedExtended());
#else
        double unit = (static_cast<double>(record.panX) / camera->getMaxSpeed() + 1.0) * 0.5;
        if (unit < 0.0)
            unit = 0.0;
        else if (unit > 1.0)
            unit = 1.0;
        unsigned int value = static_cast<unsigned int>(unit * 255.0);
#endif
        stream.writeBits(&value, 8);
    }
    if (stateMask & 0x01)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned value=camera_state_arithmetic::pack(record.panZ,camera->getMaxSpeedExtended());
#else
        double unit = (static_cast<double>(record.panZ) / camera->getMaxSpeed() + 1.0) * 0.5;
        if (unit < 0.0)
            unit = 0.0;
        else if (unit > 1.0)
            unit = 1.0;
        unsigned int value = static_cast<unsigned int>(unit * 255.0);
#endif
        stream.writeBits(&value, 8);
    }

    if (stateMask & 0x02)
    {
        if (stream.hasCompressionVector())
        {
            stream.writeCompressedVector2(record.position, stream.getCompressionVector(), 0.001f);
        }
        else
        {
            unsigned int selector = 0;
            stream.writeBits(&selector, 3);
            stream.writeBits(&record.position.x, 32);
            stream.writeBits(&record.position.y, 32);
            stream.writeBits(&record.position.z, 32);
        }
    }

    if (stateMask & 0x04)
    {
        const int team = record.defaultTeam;
        if (team < 0)
        {
            unsigned int sign = 1;
            unsigned int magnitude = static_cast<unsigned int>(-team);
            stream.writeBits(&sign, 1);
            stream.writeBits(&magnitude, 7);
        }
        else
        {
            unsigned int sign = 0;
            unsigned int magnitude = static_cast<unsigned int>(team);
            stream.writeBits(&sign, 1);
            stream.writeBits(&magnitude, 7);
        }
    }

    if (stateMask & 0x08)
    {
        unsigned int enabled = record.enabled ? 1u : 0u;
        stream.writeBits(&enabled, 1);
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
 
void OverheadCameraNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                             bool ghostActive,
                                             io::BaseLineData*  ,
                                             int  )
/* RECON: different 33:17378 */ {
    m_updateStartBitPos = stream.getBitPosition();
    const bool roomForNextUpdate = makeRoomForNextUpdate(ghostActive);

    if (m_prev != m_next)
        std::memcpy(&m_records[m_next], &m_records[m_prev], sizeof(Record));
    Record& record = m_records[m_next];
    record.time = updateTime;

    unsigned int stateMask = 0;
    stream.readBits(&stateMask, 4);
    world::OverheadCamera* camera = static_cast<world::OverheadCamera*>(m_object);

    if (stateMask & 0x01)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float maxSpeed=((float)(camera->getMaxSpeedExtended()));
#else
        const float maxSpeed = camera->getMaxSpeed();
#endif
        unsigned int value = 0;
        stream.readBits(&value, 8);
#if DEDICATED && !defined(_MSC_VER)
        record.panX=camera_state_arithmetic::unpack(value,maxSpeed);
#else
        const float unit = static_cast<float>(value / 255.0);
        float decoded = unit + unit - 1.0f;
        if (std::fabs(decoded) <= 0.0078431377f)
            decoded = 0.0f;
        record.panX = decoded * maxSpeed;
#endif
    }
    if (stateMask & 0x01)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float maxSpeed=((float)(camera->getMaxSpeedExtended()));
#else
        const float maxSpeed = camera->getMaxSpeed();
#endif
        unsigned int value = 0;
        stream.readBits(&value, 8);
#if DEDICATED && !defined(_MSC_VER)
        record.panZ=camera_state_arithmetic::unpack(value,maxSpeed);
#else
        const float unit = static_cast<float>(value / 255.0);
        float decoded = unit + unit - 1.0f;
        if (std::fabs(decoded) <= 0.0078431377f)
            decoded = 0.0f;
        record.panZ = decoded * maxSpeed;
#endif
    }

    if (stateMask & 0x02)
        record.position = stream.readCompressedVector2(stream.getCompressionVector(), 0.001f);

    if (stateMask & 0x04)
    {
        unsigned int sign = 0;
        stream.readBits(&sign, 1);
        unsigned int magnitude = 0;
        stream.readBits(&magnitude, 7);
        record.defaultTeam = (sign == 1) ? -static_cast<int>(magnitude)
                                         : static_cast<int>(magnitude);
    }

    if (stateMask & 0x08)
    {
        unsigned int enabled = 0;
        stream.readBits(&enabled, 1);
        record.enabled = (enabled == 1);
    }

    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/OverheadCameraNetworkable.cpp", 205,
              __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }

    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (roomForNextUpdate)
        camera->setAbsolutePosition(record.position);
    if (stateMask & 0x04)
        camera->m_defaultTeam = record.defaultTeam;
    if (stateMask & 0x08)
        world::OverheadCamera::m_enabled = record.enabled;
}

 
unsigned int OverheadCameraNetworkable::getMinimumBitSize() const
{
    return 50;                                          
}

 
 
bool OverheadCameraNetworkable::findEmbracingIndices(float time, unsigned int* lo,
                                                      unsigned int* hi) const
{
    if (static_cast<unsigned int>(m_count) <= 1)
        return false;

    unsigned int index = static_cast<unsigned int>(m_tail);
    if (m_records[index].time > time)
        return false;

    *lo = index;
    *hi = index;
    for (unsigned int i = 1; i < static_cast<unsigned int>(m_count); ++i)
    {
        index = (static_cast<unsigned int>(m_tail) + i) & 3;
        *hi = index;
        if (m_records[index].time >= time)
            return true;
        *lo = index;
    }
    return false;
}

 
 
 
namespace {
struct CameraRows // [CHOSEN, not recovered] helper type, Mat4 has no row constructor
{ // [CHOSEN, not recovered] helper type, Mat4 has no row constructor
    Vec4 row[4]; // [CHOSEN, not recovered] zeroed rows as in the listing

    static void setRow(float* out, float x, float y, float z, float w) // [CHOSEN, not recovered] row helper, name and form guessed
    /* RECON: unverified */ { // [CHOSEN, not recovered] row helper, name and form guessed
        out[0] = x; // [CHOSEN, not recovered] row helper, name and form guessed
        out[1] = y; // [CHOSEN, not recovered] row helper, name and form guessed
        out[2] = z; // [CHOSEN, not recovered] row helper, name and form guessed
        out[3] = w; // [CHOSEN, not recovered] row helper, name and form guessed
    } // [CHOSEN, not recovered] row helper, name and form guessed

    CameraRows(const Vec3& right, const Vec3& up, const Vec3& forward, const Vec3& position) // [CHOSEN, not recovered] signature guessed from four vector arguments
    /* RECON: unverified */ { // [CHOSEN, not recovered] constructor body form guessed
        setRow(&row[0].x, right.x, right.y, right.z, 0.0f); // [CHOSEN, not recovered] constructor body form guessed
        setRow(&row[1].x, up.x, up.y, up.z, 0.0f); // [CHOSEN, not recovered] constructor body form guessed
        setRow(&row[2].x, forward.x, forward.y, forward.z, 0.0f); // [CHOSEN, not recovered] constructor body form guessed
        setRow(&row[3].x, position.x, position.y, position.z, 1.0f); // [CHOSEN, not recovered] constructor body form guessed
    } // [CHOSEN, not recovered] constructor body form guessed
}; // [CHOSEN, not recovered] helper type, Mat4 has no row constructor

inline void vec3Assign(Vec3& self, const Vec3& rhs) // [CHOSEN, not recovered] helper named after vec4Assign in Vec3.h
/* RECON: unverified */ { // [CHOSEN, not recovered] memberwise copy form guessed
    self.x = rhs.x; // [CHOSEN, not recovered] memberwise copy form guessed
    self.y = rhs.y; // [CHOSEN, not recovered] memberwise copy form guessed
    self.z = rhs.z; // [CHOSEN, not recovered] memberwise copy form guessed
} // [CHOSEN, not recovered] memberwise copy form guessed

inline Vec3 vec3Moved(const Vec3& position, const Vec3& step) // [CHOSEN, not recovered] sum helper, name and form guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] sum helper, name and form guessed
    const float* start = &position.x; // [CHOSEN, not recovered] pointer reads keep the listing's order
    return Vec3(start[0] + step.x, start[1] + step.y, start[2] + step.z); // [CHOSEN, not recovered] sum helper, name and form guessed
} // [CHOSEN, not recovered] sum helper, name and form guessed
}

void OverheadCameraNetworkable::predict(float now)
/* RECON: different 33:26260 */ {
    m_next = m_head;

    Vec3 predicted;
    if (m_forceFullUpdate)
        return;

    Vec3 speed; // [CHOSEN, not recovered] zeroed but never read, name guessed
    (void)m_networkableInfo->getPredictionMode();

    CameraRows orientation(Vec3(1.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 1.0f), // [CHOSEN, not recovered] call of the guessed row helper
                           Vec3(0.0f, -1.0f, 0.0f), m_object->getAbsolutePosition()); // [CHOSEN, not recovered] call of the guessed row helper
    m_object->setAbsoluteTransformation(reinterpret_cast<const Mat4&>(orientation)); // [CHOSEN, not recovered] cast needed by guessed row helper

#if DEDICATED && !defined(_MSC_VER)
    const double time = now - static_cast<unsigned int>(io::networkManager->getInterpolationTime()); // [CHOSEN, not recovered] double from later float stores
    float fraction = 1.0f; // [CHOSEN, not recovered] early 1.0 load, place guessed
    if (static_cast<unsigned int>(m_count) > 1 && time > m_records[m_next].time) // [CHOSEN, not recovered] count test recovered, second condition guessed
    { // [CHOSEN, not recovered] statement removed by compiler, content unknown
    } // [CHOSEN, not recovered] statement removed by compiler, content unknown

    if (time > m_records[m_next].time)
    {
        const unsigned int maximum = static_cast<unsigned int>(io::networkManager->getExtrapolationTime()); // [CHOSEN, not recovered] local and its name guessed
        if (time - m_records[m_next].time <= maximum)
        {
            const float elapsed = static_cast<float>(time - m_records[m_next].time); // [CHOSEN, not recovered] local and its name guessed
            const float limit = static_cast<float>(maximum); // [CHOSEN, not recovered] local and its name guessed
            const float seconds = (elapsed > limit ? limit : elapsed) / 1000.0f; // [CHOSEN, not recovered] single expression, listing clamps without a jump
            const Vec3 travelled(seconds * m_records[m_next].panX, 0.0f, // [CHOSEN, not recovered] local and its name guessed
                                 seconds * m_records[m_next].panZ);
            vec3Assign(predicted, m_records[m_next].position.plus(travelled));// [CHOSEN, not recovered] call of the guessed copy helper
            m_object->setAbsolutePosition(predicted);
        }
    }
    else
    {
        const float sampleTime = static_cast<float>(time); // [CHOSEN, not recovered] local and its name guessed
        unsigned int lo;
        unsigned int hi;
        if (findEmbracingIndices(sampleTime, &lo, &hi))
        {
            const float span = m_records[hi].time - m_records[lo].time; // [CHOSEN, not recovered] local and its name guessed
            const Record& lower = m_records[lo]; // [CHOSEN, not recovered] local reference and its name guessed
            const Vec3& from = lower.position; // [CHOSEN, not recovered] local reference and its name guessed
            const Vec3& to = m_records[hi].position; // [CHOSEN, not recovered] local reference and its name guessed
            const Vec3 offset(to.x - from.x, to.y - from.y, to.z - from.z); // [CHOSEN, not recovered] local and its name guessed
            if (span > 0.0f && span < 500.0f
                && offset.x * offset.x + offset.y * offset.y + offset.z * offset.z
                    < *g_overheadPredictionDelta * *g_overheadPredictionDelta)
            {
                fraction = span <= 1.0f ? 1.0f : (sampleTime - lower.time) / span;
                vec3Assign(predicted, vec3Moved(from, offset.scaledBy(fraction))); // [CHOSEN, not recovered] call of the guessed copy helper
                m_object->setAbsolutePosition(predicted);
                return;
            }
        }
        m_object->setAbsolutePosition(m_records[m_next].position);
    }
#else
    world::OverheadCamera* camera = static_cast<world::OverheadCamera*>(m_object);
    const float predictionTime =
        now - static_cast<float>(io::networkManager->getInterpolationTime());
    const Record& newest = m_records[m_next];

    if (predictionTime <= newest.time)
    {
        unsigned int lo = 0;
        unsigned int hi = 0;
        if (findEmbracingIndices(predictionTime, &lo, &hi))
        {
            const Record& lower = m_records[lo];
            const Record& upper = m_records[hi];
            const float span = upper.time - lower.time;
            const float dx = upper.position.x - lower.position.x;
            const float dy = upper.position.y - lower.position.y;
            const float dz = upper.position.z - lower.position.z;
            const float maxDelta = *g_overheadPredictionDelta;

            if (span > 0.0f && span < 500.0f
                && maxDelta * maxDelta > dx * dx + dy * dy + dz * dz)
            {
                const float fraction = (1.0f >= span)
                    ? 1.0f
                    : (predictionTime - lower.time) / span;
                predicted.x = lower.position.x + dx * fraction;
                predicted.y = lower.position.y + dy * fraction;
                predicted.z = lower.position.z + dz * fraction;
                camera->setAbsolutePosition(predicted);
                return;
            }
        }

        camera->setAbsolutePosition(newest.position);
        return;
    }

    const float beyondNewest = predictionTime - newest.time;
    const float maxExtrapolation =
        static_cast<float>(io::networkManager->getExtrapolationTime());
    if (maxExtrapolation >= beyondNewest)
    {
        const float elapsed = (beyondNewest <= maxExtrapolation)
            ? beyondNewest
            : maxExtrapolation;
        const float seconds = elapsed / 1000.0f;
        predicted.x = newest.position.x + newest.panX * seconds;
        predicted.y = newest.position.y;
        predicted.z = newest.position.z + newest.panZ * seconds;
        camera->setAbsolutePosition(predicted);
    }
#endif
}

}  
}  
