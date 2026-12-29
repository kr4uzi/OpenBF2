/* RECON: partial 33:2224 */ #line 1 "Game/Objects/Networkables/RotationalBundleNetworkable.cpp"
 
#include <iostream>
#include "Networkables.h"
#include "../../../Physics/RotationNetworkArithmetic.h"

#include <cmath>

#include "../IObject.h"
#include "../RotationalBundleTemplate.h"       
#include "../Game/RotationalBundle.h"          
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkManager.h"    
#include "../../../IO/Network/NetworkableInfo.h"   
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"          

namespace dice {
namespace hfe {

 
 
 
namespace {
Vec3 rotStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 255.0f; c.y = 255.0f; c.z = 255.0f;
    return c;
}
}  
io::RegistredNetworkStats RotationalBundleNetworkable::m_stats("RotationalBundleNetworkable",
                                                               rotStatsColour());

namespace {

 
inline void foldRotation(float& v)
/* RECON: unverified */ {
    if (v > 180.0f)
        v -= 180.0f * static_cast<float>(static_cast<int>(v / 180.0f));
    else if (v < -180.0f)
        v += 180.0f * static_cast<float>(static_cast<int>(-v / 180.0f));
}

}  

 
 
void RotationalBundleNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:18802 */ {
    if (m_object->getFlags() & 1)
        return;                                       

    m_prev = m_head;
    m_next = (m_head + 1) & 3;
    m_head = m_next;

    {
        const world::RotationalBundle* const bundle =
            static_cast<const world::RotationalBundle*>(m_object);
        float* const rot = m_records[m_next].rotation;
        const float rx = bundle->m_currentRotation.x;
        const float ry = bundle->m_currentRotation.y;
        const float rz = bundle->m_currentRotation.z;
        rot[0] = rx;
        rot[1] = ry;
        rot[2] = rz;
    }

    if (m_records[m_next].rotation[0] != m_records[m_prev].rotation[0])
    {
        *stateMask |= 0x01;
        foldRotation(m_records[m_next].rotation[0]);
    }
    if (m_records[m_next].rotation[1] != m_records[m_prev].rotation[1])
    {
        *stateMask |= 0x02;
        foldRotation(m_records[m_next].rotation[1]);
    }
    if (m_records[m_next].rotation[2] != m_records[m_prev].rotation[2])
    {
        *stateMask |= 0x04;
        foldRotation(m_records[m_next].rotation[2]);
    }

    {
        const world::RotationalBundle* const bundle =
            static_cast<const world::RotationalBundle*>(m_object);
        float* const spd = m_records[m_next].speed;
        const float sx = bundle->m_currentRotationalSpeed.x;
        const float sy = bundle->m_currentRotationalSpeed.y;
        const float sz = bundle->m_currentRotationalSpeed.z;
        spd[0] = sx;
        spd[1] = sy;
        spd[2] = sz;
    }

    if (m_records[m_next].speed[0] != m_records[m_prev].speed[0])
        *stateMask |= 0x08;
    if (m_records[m_next].speed[1] != m_records[m_prev].speed[1])
        *stateMask |= 0x10;
    if (m_records[m_next].speed[2] != m_records[m_prev].speed[2])
        *stateMask |= 0x20;

    m_records[m_next].excessInput =
        static_cast<const world::RotationalBundle*>(m_object)->m_excessInput.y;
    if (m_records[m_next].excessInput != m_records[m_prev].excessInput)
        *stateMask |= 0x40;
}

 
 
 
 
namespace {

inline const world::RotationalBundleTemplate* bundleTemplateOf(const world::IObject* object)
/* RECON: unverified */ {
    return static_cast<const world::RotationalBundleTemplate*>(object->getTemplate());
}

void writeUnitChannel(io::BitStream& stream, float v, unsigned int width)
/* RECON: unverified */ {
    if (width == 32)                                      
    {
        stream.writeBits(&v, 32);
        return;
    }
    double t = (static_cast<double>(v) + 1.0) * 0.5;
    if (t < 0.0)      t = 0.0;
    else if (t > 1.0) t = 1.0;
    unsigned int q = static_cast<unsigned int>(t * ((1u << width) - 1u));    
    stream.writeBits(&q, width);
}

float readUnitChannel(io::BitStream& stream, unsigned int width)
/* RECON: unverified */ {
    if (width == 32)                                      
    {
        float f = 0.0f;
        stream.readBits(&f, 32);
        return f;
    }
    const unsigned int max = (1u << width) - 1u;
    unsigned int q = 0;
    stream.readBits(&q, width);
    const float t = static_cast<float>(q) / static_cast<float>(max);
    double f = static_cast<double>(t) + static_cast<double>(t) - 1.0;
     
     
    if (!(2.0 / static_cast<double>(max) < std::fabs(f)))
        f = 0.0;
    return static_cast<float>(f);
}

#if DEDICATED && !defined(_MSC_VER)
void writePacked(io::BitStream& stream, float value, float range, unsigned bits)
/* RECON: unverified */ {
    const unsigned q = rotation_network_arithmetic::pack(value, range, bits);
    stream.writeBits(&q, bits);
}

float readPacked(io::BitStream& stream, unsigned bits, float range, bool fixed = false)
/* RECON: unverified */ {
    unsigned q = 0;
    stream.readBits(&q, bits);
    return rotation_network_arithmetic::unpack(q, bits, range, fixed);
}
#endif

}  

 
 
 
IBase* RotationalBundleNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:35544 */ {
    if (outer)
        return 0;
    RotationalBundleNetworkable* self = new RotationalBundleNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

RotationalBundleNetworkable::RotationalBundleNetworkable()
/* RECON: unverified */ {
    m_refCount       = 1;                             
    m_localStateMask = 0;                             
    m_records        = 0;                             
}

 
RotationalBundleNetworkable::~RotationalBundleNetworkable()
{
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

void  RotationalBundleNetworkable::addRef() { ++m_refCount; }
int   RotationalBundleNetworkable::getRef() { return m_refCount; }
int   RotationalBundleNetworkable::release()
{
    int r = m_refCount;
    --r;
    m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

void* RotationalBundleNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:50685 */ {
    RotationalBundleNetworkable* self = const_cast<RotationalBundleNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    return (iid == io::IID_INetworkableObject)
        ? static_cast<io::INetworkableObject*>(self)
        : 0;
}

 
 
bool RotationalBundleNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    Record* ring = new Record[4];                                                 
    m_records = ring;                                                             
    if (!ring)
        return false;

    m_localStateMask = 0;                                                         
    const world::RotationalBundleTemplate* templ = bundleTemplateOf(m_object);
    if (templ->getInputToYaw() != 64)
    {
        const unsigned int old = m_localStateMask;
        m_localStateMask = old | 0x01;
        if (!templ->m_automaticReset)
            m_localStateMask = old | 0x09;
    }
    if (templ->getInputToPitch() != 64)
    {
        const unsigned int old = m_localStateMask;
        m_localStateMask = old | 0x02;
        if (!templ->m_automaticReset)
            m_localStateMask = old | 0x12;
    }
    if (templ->getInputToRoll() != 64)
    {
        const unsigned int old = m_localStateMask;
        m_localStateMask = old | 0x04;
        if (!templ->m_automaticReset)
            m_localStateMask = old | 0x24;
    }
    if (templ->getRememberExcessInput())
        m_localStateMask |= 0x40u;

    reset();                                          
    return true;
}

 
void RotationalBundleNetworkable::reset()
{
    io::NetworkableBase::reset();

    {
        const world::RotationalBundle* const bundle =
            static_cast<const world::RotationalBundle*>(m_object);
        float* const rot = m_records[0].rotation;
        const float rx = bundle->m_currentRotation.x;
        const float ry = bundle->m_currentRotation.y;
        const float rz = bundle->m_currentRotation.z;
        rot[0] = rx;
        rot[1] = ry;
        rot[2] = rz;
    }
    {
        const world::RotationalBundle* const bundle =
            static_cast<const world::RotationalBundle*>(m_object);
        float* const spd = m_records[0].speed;
        const float sx = bundle->m_currentRotationalSpeed.x;
        const float sy = bundle->m_currentRotationalSpeed.y;
        const float sz = bundle->m_currentRotationalSpeed.z;
        spd[0] = sx;
        spd[1] = sy;
        spd[2] = sz;
    }
    {
        const world::RotationalBundle* const bundle =
            static_cast<const world::RotationalBundle*>(m_object);
        m_records[0].excessInput = bundle->m_excessInput.y;
    }
}

 
 
bool RotationalBundleNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                               unsigned int stateMask, int precision)
/* RECON: different 33:36091 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    m_next = m_head;                                                              

    unsigned int mask = stateMask & m_localStateMask;                             
    stream.writeBits(&mask, 7);

    const world::RotationalBundleTemplate* templ = bundleTemplateOf(m_object);
    const unsigned int width = (io::StatePrecisionFull == precision) ? 16u : 12u;
    const Record& rec = m_records[m_next];

#if DEDICATED && !defined(_MSC_VER)
    if (mask&1) writePacked(stream,rec.rotation[0],180.0f,width);
    if (mask&2) writePacked(stream,rec.rotation[1],180.0f,width);
    if (mask&4) writePacked(stream,rec.rotation[2],180.0f,width);
    if (mask&8) writePacked(stream,rec.speed[0],fabsf(templ->m_maxSpeed.x)*16,width);
    if (mask&16) writePacked(stream,rec.speed[1],fabsf(templ->m_maxSpeed.y)*16,width);
    if (mask&32) writePacked(stream,rec.speed[2],fabsf(templ->m_maxSpeed.z)*16,width);
    if (mask&64) writePacked(stream,rec.excessInput,41.0f,16);
#else
    if (mask & 0x01)
        writeUnitChannel(stream, rec.rotation[0] / 180.0f, width);
    if (mask & 0x02)
        writeUnitChannel(stream, rec.rotation[1] / 180.0f, width);
    if (mask & 0x04)
        writeUnitChannel(stream, rec.rotation[2] / 180.0f, width);

    if (mask & 0x08)
        writeUnitChannel(stream, rec.speed[0] / (std::fabs(templ->m_maxSpeed.x) * 16.0f), width);
    if (mask & 0x10)
        writeUnitChannel(stream, rec.speed[1] / (std::fabs(templ->m_maxSpeed.y) * 16.0f), width);
    if (mask & 0x20)
        writeUnitChannel(stream, rec.speed[2] / (std::fabs(templ->m_maxSpeed.z) * 16.0f), width);

    if (mask & 0x40)
    {
        double t = (static_cast<double>(rec.excessInput) / 41.0 + 1.0) * 0.5;
        if (t < 0.0)      t = 0.0;
        else if (t > 1.0) t = 1.0;
        unsigned int q = static_cast<unsigned int>(t * 65535.0);
        stream.writeBits(&q, 16);
    }
#endif

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
void RotationalBundleNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                               bool ghostActive, io::BaseLineData*  ,
                                               int precision)
/* RECON: different 33:48170 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    const world::RotationalBundleTemplate* templ = bundleTemplateOf(m_object);

    const bool roomForNextUpdate = makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        m_records[m_next] = m_records[m_prev];                                    
    m_records[m_next].time = updateTime;

    unsigned int mask = 0;
    stream.readBits(&mask, 7);

    const unsigned int width = (io::StatePrecisionFull == precision) ? 16u : 12u;
    Record& rec = m_records[m_next];

#if DEDICATED && !defined(_MSC_VER)
    if (mask&1) rec.rotation[0]=readPacked(stream,width,180.0f);
    if (mask&2) rec.rotation[1]=readPacked(stream,width,180.0f);
    if (mask&4) rec.rotation[2]=readPacked(stream,width,180.0f);
    if (mask&8) rec.speed[0]=readPacked(stream,width,(float)(fabsf(templ->m_maxSpeed.x)*16));
    if (mask&16) rec.speed[1]=readPacked(stream,width,(float)(fabsf(templ->m_maxSpeed.y)*16));
    if (mask&32) rec.speed[2]=readPacked(stream,width,(float)(fabsf(templ->m_maxSpeed.z)*16));
    if (mask&64) rec.excessInput=readPacked(stream,16,41.0f,true);
    for (int axis=0;axis<3;++axis)
        if ((((.001f))>=(fabsf((rec.rotation[axis]))))) rec.rotation[axis]=0;
    for (int axis=0;axis<3;++axis)
        if ((((.001f))>=(fabsf((rec.speed[axis]))))) rec.speed[axis]=0;
    if ((((.001f))>=(fabsf((rec.excessInput))))) rec.excessInput=0;
#else
    if (mask & 0x01)
        rec.rotation[0] = readUnitChannel(stream, width) * 180.0f;
    if (mask & 0x02)
        rec.rotation[1] = readUnitChannel(stream, width) * 180.0f;
    if (mask & 0x04)
        rec.rotation[2] = readUnitChannel(stream, width) * 180.0f;

    if (mask & 0x08)
        rec.speed[0] = readUnitChannel(stream, width) * (std::fabs(templ->m_maxSpeed.x) * 16.0f);
    if (mask & 0x10)
        rec.speed[1] = readUnitChannel(stream, width) * (std::fabs(templ->m_maxSpeed.y) * 16.0f);
    if (mask & 0x20)
        rec.speed[2] = readUnitChannel(stream, width) * (std::fabs(templ->m_maxSpeed.z) * 16.0f);

    if (mask & 0x40)
    {
        unsigned int q = 0;
        stream.readBits(&q, 16);
        const float t = static_cast<float>(q / 65535.0);
        double f = static_cast<double>(t) + static_cast<double>(t) - 1.0;
        if (std::fabs(f) <= 3.0518044e-05)                
            f = 0.0;
        rec.excessInput = static_cast<float>(f * 41.0);
    }

     
    for (int axis = 0; axis < 3; ++axis)
    {
        if (std::fabs(rec.rotation[axis]) <= 0.001)
            rec.rotation[axis] = 0.0f;
    }
    for (int axis = 0; axis < 3; ++axis)
    {
        if (std::fabs(rec.speed[axis]) <= 0.001)
            rec.speed[axis] = 0.0f;
    }
    if (std::fabs(rec.excessInput) <= 0.001)
        rec.excessInput = 0.0f;
#endif

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/RotationalBundleNetworkable.cpp", 313,
              __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (roomForNextUpdate)
    {
        world::RotationalBundle* const bundle =
            static_cast<world::RotationalBundle*>(m_object);
        float* const speedDst    = &bundle->m_currentRotationalSpeed.x;
        float* const rotationDst = &bundle->m_currentRotation.x;
        float* const tailDst     = &bundle->m_forwardAxis.x;

        speedDst[0] = rec.speed[0];  speedDst[1] = rec.speed[1];  speedDst[2] = rec.speed[2];
        rotationDst[0] = rec.rotation[0]; rotationDst[1] = rec.rotation[1]; rotationDst[2] = rec.rotation[2];
        tailDst[0] = rec.tail24[0];  tailDst[1] = rec.tail24[1];  tailDst[2] = rec.tail24[2];
        if (mask & 0x40)
            bundle->m_excessInput.z = rec.excessInput;

         
        bundle->setState();
    }
}

 
 
 
 
 
bool RotationalBundleNetworkable::findEmbracingIndices(float t, unsigned int* lo,
                                                       unsigned int* hi) const
{
#if DEDICATED && !defined(_MSC_VER)
    if (static_cast<unsigned>(m_count) <= 1)
#else
    if (m_count <= 1)                                     
#endif
        return false;

    unsigned int idx = static_cast<unsigned int>(m_tail);    
    if (m_records[idx].time > t)
        return false;                                     

    *lo = idx;
    *hi = idx;
    for (unsigned int i = 1; i < static_cast<unsigned int>(m_count); ++i)
    {
        idx = (static_cast<unsigned int>(m_tail) + i) & 3;
        *hi = idx;                                        
        if (m_records[idx].time >= t)
            return true;
        *lo = idx;                                        
    }
    return false;                                         
}

 
 
void RotationalBundleNetworkable::predict(float now)
/* RECON: different 33:19338 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    namespace a=rotation_network_arithmetic;
    m_next=m_head;
    if (m_forceFullUpdate) return;
    const int mode=static_cast<int>(m_networkableInfo->getPredictionMode());
    if (mode!=1)
    {
        if (!mode)
        {
            const Record& rec=m_records[m_next];
            world::RotationalBundle* const bundle=static_cast<world::RotationalBundle*>(m_object);
            bundle->m_currentRotationalSpeed.x=rec.speed[0];
            bundle->m_currentRotationalSpeed.y=rec.speed[1];
            bundle->m_currentRotationalSpeed.z=rec.speed[2];
            bundle->m_currentRotation.x=rec.rotation[0];
            bundle->m_currentRotation.y=rec.rotation[1];
            bundle->m_currentRotation.z=rec.rotation[2];
            bundle->setState();
        }
        return;
    }
    const unsigned count=static_cast<unsigned>(m_count);
    const float time=(((now))-((static_cast<uint64_t>(static_cast<unsigned>(io::networkManager->getInterpolationTime())))));
    float lastSpan=(0);
    if (count>1)
        lastSpan=(((m_records[m_next].time))-((m_records[(static_cast<unsigned>(m_tail)+count-1)&3].time)));
    const float newestTime=m_records[m_next].time;
    if (((time)>((newestTime))))
    {
        const float elapsed=((time)-((newestTime)));
        const float limit=(static_cast<uint64_t>(static_cast<unsigned>(io::networkManager->getExtrapolationTime())));
        if (!((limit)>=(elapsed)))
        {
            const Record& rec=m_records[m_next];
            world::RotationalBundle* const bundle=static_cast<world::RotationalBundle*>(m_object);
            bundle->m_currentRotationalSpeed.x=rec.speed[0];
            bundle->m_currentRotationalSpeed.y=rec.speed[1];
            bundle->m_currentRotationalSpeed.z=rec.speed[2];
            bundle->m_currentRotation.x=rec.rotation[0];
            bundle->m_currentRotation.y=rec.rotation[1];
            bundle->m_currentRotation.z=rec.rotation[2];
            bundle->setState();
            return;
        }
        const float span=(lastSpan==(0)||((lastSpan)!=(lastSpan))) ? limit : lastSpan;
        const float fraction=((elapsed)/(span));
        const Record& rec=m_records[m_next];
        world::RotationalBundle* const bundle=static_cast<world::RotationalBundle*>(m_object);
        float* const rotation=&bundle->m_currentRotation.x;
        float* const speed=&bundle->m_currentRotationalSpeed.x;
        if (count<=1) {
            for (int axis=0;axis<3;++axis)
                rotation[axis]=a::extrapolate(rec.rotation[axis],rec.speed[axis],fraction);
        } else {
            const Record& previous=m_records[(static_cast<unsigned>(m_tail)+count-1)&3];
            for (int axis=0;axis<3;++axis)
                speed[axis]=a::extrapolatePair(rec.speed[axis],previous.speed[axis],fraction);
            for (int axis=0;axis<3;++axis)
                rotation[axis]=a::extrapolatePair(rec.rotation[axis],previous.rotation[axis],fraction);
        }
        bundle->setState();
        return;
    }
     
    const float storedTime=((float)(time));
    unsigned low=0,high=0;
    if (findEmbracingIndices(storedTime,&low,&high))
    {
        const Record& first=m_records[low];
        const Record& second=m_records[high];
        const float span=(((second.time))-((first.time)));
        if (((span)>((0)))&&(((500))>(span)))
        {
            const float fraction=(((1))>=(span)) ? (1) : (((((storedTime))-((first.time))))/(span));
            world::RotationalBundle* const bundle=static_cast<world::RotationalBundle*>(m_object);
            float* const speed=&bundle->m_currentRotationalSpeed.x;
            float* const rotation=&bundle->m_currentRotation.x;
            for (int axis=0;axis<3;++axis)
                speed[axis]=a::interpolate(first.speed[axis],second.speed[axis],fraction);
            for (int axis=0;axis<3;++axis)
                rotation[axis]=a::interpolate(first.rotation[axis],second.rotation[axis],fraction);
            bundle->setState();
            return;
        }
    }
    {
        const Record& rec=m_records[m_next];
        world::RotationalBundle* const bundle=static_cast<world::RotationalBundle*>(m_object);
        bundle->m_currentRotationalSpeed.x=rec.speed[0];
        bundle->m_currentRotationalSpeed.y=rec.speed[1];
        bundle->m_currentRotationalSpeed.z=rec.speed[2];
        bundle->m_currentRotation.x=rec.rotation[0];
        bundle->m_currentRotation.y=rec.rotation[1];
        bundle->m_currentRotation.z=rec.rotation[2];
        bundle->setState();
    }
#else
    m_next = m_head;                                      

    if (m_forceFullUpdate)                                
        return;

    const int mode = static_cast<int>(m_networkableInfo->getPredictionMode());    
    world::RotationalBundle* const bundle =
        static_cast<world::RotationalBundle*>(m_object);
    float* const rotationDst = &bundle->m_currentRotation.x;
    float* const speedDst    = &bundle->m_currentRotationalSpeed.x;
    const Record* const ring = m_records;

    if (mode != 1)
    {
        if (mode)
            return;                                       

         
        const Record& rec = ring[m_next];
        speedDst[0] = rec.speed[0];  speedDst[1] = rec.speed[1];  speedDst[2] = rec.speed[2];
        rotationDst[0] = rec.rotation[0]; rotationDst[1] = rec.rotation[1]; rotationDst[2] = rec.rotation[2];
        bundle->setState();
        return;
    }

     
    const unsigned int count = static_cast<unsigned int>(m_count);
    const float predictTime =
        now - static_cast<float>(io::networkManager->getInterpolationTime());     

    float lastUpdateSpan = 0.0f;
    if (count > 1)
        lastUpdateSpan = ring[m_next].time
                       - ring[(static_cast<unsigned int>(m_tail) + count - 1) & 3].time;

    const float newestTime = ring[m_next].time;
    if (predictTime <= newestTime)
    {
         
        unsigned int lo = 0, hi = 0;
        if (findEmbracingIndices(predictTime, &lo, &hi))
        {
            const float t0   = ring[lo].time;
            const float span = ring[hi].time - t0;
            if (span > 0.0 && span < 500.0)
            {
                const float frac = (1.0f >= span) ? 1.0f : (predictTime - t0) / span;

                 
                float s0[3] = { ring[lo].speed[0], ring[lo].speed[1], ring[lo].speed[2] };
                float s1[3] = { ring[hi].speed[0], ring[hi].speed[1], ring[hi].speed[2] };
                for (int axis = 0; axis < 3; ++axis)
                {
                    if (std::fabs(s1[axis] - s0[axis]) > 180.0)
                    {
                        if (s0[axis] < 0.0f) s0[axis] = s0[axis] + 360.0f;
                        if (s1[axis] < 0.0f) s1[axis] = s1[axis] + 360.0f;
                    }
                }
                speedDst[0] = s0[0] + (s1[0] - s0[0]) * frac;
                speedDst[1] = s0[1] + (s1[1] - s0[1]) * frac;
                speedDst[2] = s0[2] + (s1[2] - s0[2]) * frac;

                 
                float r0[3] = { ring[lo].rotation[0], ring[lo].rotation[1], ring[lo].rotation[2] };
                float r1[3] = { ring[hi].rotation[0], ring[hi].rotation[1], ring[hi].rotation[2] };
                for (int axis = 0; axis < 3; ++axis)
                {
                    if (std::fabs(r1[axis] - r0[axis]) > 180.0)
                    {
                        if (r0[axis] < 0.0f) r0[axis] = r0[axis] + 360.0f;
                        if (r1[axis] < 0.0f) r1[axis] = r1[axis] + 360.0f;
                    }
                }
                rotationDst[0] = r0[0] + (r1[0] - r0[0]) * frac;
                rotationDst[1] = r0[1] + (r1[1] - r0[1]) * frac;
                rotationDst[2] = r0[2] + (r1[2] - r0[2]) * frac;

                bundle->setState();
                return;
            }
        }
         
    }
    else
    {
         
        const float over      = predictTime - newestTime;
        const float maxExtrap =
            static_cast<float>(io::networkManager->getExtrapolationTime());       
        if (maxExtrap >= over)
        {
            float span = lastUpdateSpan;
            if (span == 0.0f)
                span = maxExtrap;
            const float frac = over / span;
            const Record& rec = ring[m_next];

            if (count <= 1)
            {
                 
                rotationDst[0] = rec.speed[0] * frac + rec.rotation[0];
                rotationDst[1] = rec.speed[1] * frac + rec.rotation[1];
                rotationDst[2] = rec.speed[2] * frac + rec.rotation[2];
                bundle->setState();
                return;
            }

            const Record& prev = ring[(static_cast<unsigned int>(m_tail) + count - 1) & 3];
            speedDst[0] = (rec.speed[0] - prev.speed[0]) * frac + rec.speed[0];
            speedDst[1] = (rec.speed[1] - prev.speed[1]) * frac + rec.speed[1];
            speedDst[2] = (rec.speed[2] - prev.speed[2]) * frac + rec.speed[2];

            rotationDst[0] = (rec.rotation[0] - prev.rotation[0]) * frac + rec.rotation[0];
            rotationDst[1] = (rec.rotation[1] - prev.rotation[1]) * frac + rec.rotation[1];
            rotationDst[2] = (rec.rotation[2] - prev.rotation[2]) * frac + rec.rotation[2];

            bundle->setState();
            return;
        }
         
    }

     
    {
        const Record& rec = ring[m_next];
        speedDst[0] = rec.speed[0];  speedDst[1] = rec.speed[1];  speedDst[2] = rec.speed[2];
        rotationDst[0] = rec.rotation[0]; rotationDst[1] = rec.rotation[1]; rotationDst[2] = rec.rotation[2];
        bundle->setState();
    }
#endif
}

 
 
 
 
namespace {

class BaseLineWriter
{
public:
    explicit BaseLineWriter(io::BaseLineData& baseline) : m_baseline(&baseline) /* RECON: unverified */ {}

    unsigned char* position() const /* RECON: unverified */ { return m_baseline->m_data + m_baseline->m_cursor * 2; }
    bool hasRoom(unsigned int size) const /* RECON: unverified */ { return m_baseline->m_cursor + size <= 0x200u; }
    void advance(unsigned int size) /* RECON: unverified */ { m_baseline->m_cursor += size; }

private:
    io::BaseLineData* m_baseline;
    char              m_scratch[0x14C];
};

}  

bool RotationalBundleNetworkable::getBaseLine(io::BaseLineData& baseline)
/* RECON: different 33:53670 */ {
    BaseLineWriter writer(baseline);
    Vec3* const out = reinterpret_cast<Vec3*>(writer.position());

    if (!writer.hasRoom(0x18))
        return false;

    m_next = m_head;                                                              
    out[0] = *reinterpret_cast<const Vec3*>(m_records[m_next].speed);
    out[1] = *reinterpret_cast<const Vec3*>(m_records[m_next].rotation);

    writer.advance(0x18);
    return true;
}

 
 
unsigned int RotationalBundleNetworkable::getMinimumBitSize() const
{
    return 24;
}

io::PlayerInputMap world::RotationalBundleTemplate::getInputToYaw() const
{
    return m_inputToYaw;
}

io::PlayerInputMap world::RotationalBundleTemplate::getInputToPitch() const
{
    return m_inputToPitch;
}

io::PlayerInputMap world::RotationalBundleTemplate::getInputToRoll() const
{
    return m_inputToRoll;
}

bool world::RotationalBundleTemplate::getRememberExcessInput() const
{
    return m_rememberExcessInput;
}

 
unsigned int RotationalBundleNetworkable::getGhostStateMask() const
{
    return 0x3Fu;
}

}  
}  
