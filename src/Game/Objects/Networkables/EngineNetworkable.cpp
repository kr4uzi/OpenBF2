/* RECON: partial 33:2172 */ #line 1 "Game/Objects/Networkables/EngineNetworkable.cpp"
 

#include "Networkables.h"
#include "../../../Physics/EngineNetworkArithmetic.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

 
 
 

#include <cmath>

#include "../IObject.h"
#include "../ObjectLayoutAccess.h"            
#include "../Game/EngineBase.h"               
#include "../EngineTemplate.h"                
#include "../../../IO/BitStream.h"            
#include "../../../IO/Network/NetworkManager.h"    
#include "../../../Core/Debug.h"              
#include "../../../Core/Ids.h"                
#include "../../../Core/StringUtil.h"         
#include "../../Utility/Vars.h"               
#include <cstdio>                             
#include <cstdlib>                            

namespace dice {
namespace hfe {

 
namespace {
int* g_networkEngineFullPrecision = Vars::getInt("network-engine-fullPrecision", 0);    

Vec3 engineStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 220.0f; c.y = 220.0f; c.z = 220.0f;
    return c;
}
}  
io::RegistredNetworkStats EngineNetworkable::m_stats("EngineNetworkable", engineStatsColour());

namespace {

 
inline world::EngineBase* engineOf(const world::IObject* e)
/* RECON: unverified */ {
    return static_cast<world::EngineBase*>(
        const_cast<world::IObject*>(e));                  
}

inline const float* engineLinearSpeed (const world::IObject* e)
    /* RECON: unverified */ { return &engineOf(e)->getCurrentRotation().x; }         
inline const float* engineAngularRate (const world::IObject* e)
    /* RECON: unverified */ { return &engineOf(e)->getCurrentRotationalSpeed().x; }  
inline int          engineState       (const world::IObject* e)
    /* RECON: unverified */ { return engineOf(e)->getEngineType(); }                 

inline bool signedLowByteIsNegative(int value)
/* RECON: unverified */ {
     
    return (static_cast<unsigned int>(value) & 0x80u) != 0;
}

 
inline const world::EngineTemplate* engineTemplateOf(const world::IObject* engineObject)
/* RECON: unverified */ {
    return static_cast<const world::EngineTemplate*>(
        world::object_detail::LayoutAccess::objectTemplate(engineObject));    
}

}  

 
 
void EngineNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:36861 */ {
    if (m_object->getFlags() & 1)
        return;                                       

    m_prev = m_head;
    m_head = (m_head + 1) & 3;
    m_next = m_head;

    Record& next = m_records[m_next];
    Record& prev = m_records[m_prev];

    world::IObject* const engine = m_engine;
    world::EngineBase* const eng = engineOf(engine);      
                                                          
                                                          

    next.currentGear = eng->m_gear;                                  
    if (next.currentGear != prev.currentGear)
        *stateMask |= 0x002;

    next.forwardSpeed = engineLinearSpeed(engine)[2];           
    if (next.forwardSpeed != prev.forwardSpeed)
        *stateMask |= 0x004;

    next.lateralSpeed = engineLinearSpeed(engine)[0];           
    if (next.lateralSpeed != prev.lateralSpeed)
        *stateMask |= 0x008;

    next.angularRate = engineAngularRate(engine)[2];            
    if (next.angularRate != prev.angularRate)
        *stateMask |= 0x010;

    next.field1C4 = eng->m_input;                                    
    if (next.field1C4 != prev.field1C4)
        *stateMask |= 0x020;

    next.field1D4 = eng->m_float1D4;                                 
    if (next.field1D4 != prev.field1D4)
        *stateMask |= 0x040;

     
    const float throttle = eng->m_float1C8;                          
    float clamped;
    if (throttle < -1.0f)
        clamped = -1.0f;
    else
    {
        clamped = throttle;
        if (clamped > 1.0f)
            clamped = 1.0f;
    }
    next.throttle = clamped;
    if (next.throttle != prev.throttle)
        *stateMask |= 0x080;

     
    if (!signedLowByteIsNegative(engineState(engine)))
    {
        *stateMask &= ~0x400u;                        
    }
    else
    {
        const world::EngineTemplate* const engineTemplate = engineTemplateOf(engine);    
        const float lowerBound = engineTemplate->m_newCar2MinRpm;    
        const float upperBound = engineTemplate->m_newCar2MaxRpm;    

        const int divisor = eng->m_dword1F0;                         
#if DEDICATED && !defined(_MSC_VER)
        
        float ratio=(0);
        if (divisor>0)
            ratio=(((eng->m_dword1EC))/((((float)((divisor))))));
        float excess=fabsf(ratio);
        if ((((lowerBound))>(excess))) excess=(lowerBound);
        else if (((excess)>((upperBound)))) excess=(upperBound);
        next.excessRpm=((float)(excess));
#else
        float ratio = 0.0f;
        if (divisor > 0)                              
            ratio = eng->m_dword1EC / static_cast<float>(divisor);   

        float excess = std::fabs(ratio);
        if (lowerBound > excess)
            excess = lowerBound;
        else if (excess > upperBound)
            excess = upperBound;

        next.excessRpm = excess;
#endif
        if (next.excessRpm != prev.excessRpm)
            *stateMask |= 0x400;

        next.differentialNegative = (0.0f > ratio) ? 1 : 0;
        next.field1E4 = eng->m_soundInput;  

        *stateMask |= 0x400;                          
    }

     
    const float measure = eng->m_rotationInput.z;                    
                                                                     
    next.aboveThreshold = (std::fabs(measure) > 0.0099999998f) ? 1 : 0;
    if (prev.aboveThreshold != next.aboveThreshold)
        *stateMask |= 0x200;

    next.isNegative = (0.0f > measure) ? 1 : 0;       

     
    if ((engineState(engine) & 0x20) != 0)
    {
        next.field1D8 = eng->m_currentAngle;                         
        if (next.field1D8 != prev.field1D8)
            *stateMask |= 0x100;
    }
}

 
namespace {

 
inline int  engineGearChange(const world::IObject* e)
    /* RECON: unverified */ { return engineOf(e)->getGearChange(); }              
inline void engineSetGearChange(const world::IObject* e, int v)
    /* RECON: unverified */ { engineOf(e)->setGearChange(v); }                    
inline void engineSetCurrentRotation(const world::IObject* e, const Vec3& v)
    /* RECON: unverified */ { engineOf(e)->setCurrentRotation(v); }               
inline void engineSetCurrentRotationalSpeed(const world::IObject* e, const Vec3& v)
    /* RECON: unverified */ { engineOf(e)->setCurrentRotationalSpeed(v); }        

 
 
 
inline unsigned int quantiseUnit(double t, double steps)
/* RECON: unverified */ {
    if (t < 0.0)      t = 0.0;
    else if (t > 1.0) t = 1.0;
    return static_cast<unsigned int>(t * steps);      
}

}  

 
 
 
IBase* EngineNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:18041 */ {
    if (outer)
        return 0;
    EngineNetworkable* self = new EngineNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

EngineNetworkable::EngineNetworkable()
/* RECON: unverified */ {
    m_refCount = 1;                                   
    m_dword54  = 0;                                   
    m_engine   = 0;                                   
    m_records  = 0;                                   
}

 
 
EngineNetworkable::~EngineNetworkable()
/* RECON: different 33:41542 33:51075 33:65017 */ {
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

void  EngineNetworkable::addRef() { ++m_refCount; }
int   EngineNetworkable::getRef() { return m_refCount; }
int   EngineNetworkable::release()
/* RECON: different 33:26005 */ {
    const bool last = (m_refCount == 1);
    int r = m_refCount; --r; m_refCount = r;
    if (last)
        delete this;
    return r;
}

void* EngineNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:22465 */ {
    EngineNetworkable* self = const_cast<EngineNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
 
bool EngineNetworkable::init(void* object)
/* RECON: different 33:19026 */ {
    m_object = static_cast<world::IObject*>(object);                              
    m_engine = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    Record* ring = new Record[4];                                                 
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time   = 0.0f;
        ring[i].byte04 = false;
         
    }
    m_records = ring;                                                             
    if (!ring)
        return false;
    reset();                                          
    return true;
}

 
 
 
void EngineNetworkable::reset()
/* RECON: different 33:54415 */ {
    io::NetworkableBase::reset();
    if (m_records)                                    
    {                                                 
        char* raw = reinterpret_cast<char*>(m_records);
        for (int i = 0; i < 4; ++i)
        {
            unsigned int* p = reinterpret_cast<unsigned int*>(raw + 60 * i);
            for (int d = 0; d < 15; ++d)
                p[d] = 0;
        }
    }
}

 
 
 
bool EngineNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                     unsigned int stateMask, int  )
/* RECON: different 33:19923 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    m_next = m_head;                                                              
    const world::EngineTemplate* const templ = engineTemplateOf(m_object);

     
     
     
     
     
     
    {
        static int traceArmed = -1;
        if (traceArmed < 0)
            traceArmed = std::getenv("BF2_TRACE_GHOST") ? 1 : 0;
        if (traceArmed)
        {
            std::fprintf(stderr,
                         "[ENG %s] mask=%03X maxGear=%u templType=%d engState=%d start=%u\n",
                         templ->getName().c_str(), stateMask,
                         static_cast<unsigned int>(templ->m_numberOfGears),
                         templ->getEngineType(),
                         m_engine ? engineState(m_engine) : -999,
                         m_updateStartBitPos);
            std::fflush(stderr);
        }
    }

    unsigned int mask = stateMask;
    stream.writeBits(&mask, 11);

    const Record& rec = m_records[m_next];

    if (stateMask & 0x002)
    {
        const unsigned int gear    = static_cast<unsigned int>(rec.currentGear);
        const unsigned int maxGear = static_cast<unsigned int>(templ->m_numberOfGears);    
        if (gear > maxGear)
        {
            stream.setError(4);
            Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                << "(fatal error) Value out of bounds val: " << gear
                << " lower " << 0
                << " upper: " << maxGear;
        }
        else
        {
#if DEDICATED && !defined(_MSC_VER)
            const unsigned bits=object_network_arithmetic::rangeBits(maxGear);
#else
            unsigned int bits = 0;
            if (maxGear != 0xFFFFFFFFu)                   
            {
                do
                    ++bits;
                while (maxGear + 1 > (1u << (bits & 31u)) - 1u);
            }
#endif
            unsigned int value = gear;
            stream.writeBits(&value, bits);
        }
    }

     
     
     
#if DEDICATED && !defined(_MSC_VER)
    
    namespace a=engine_network_arithmetic;
    const float fwdScale=a::range(templ->m_minRotation.z,templ->m_maxRotation.z);
#else
    const float fwdScale = (std::fabs(templ->m_minRotation.z) <=
                            std::fabs(templ->m_maxRotation.z))
                               ? std::fabs(templ->m_maxRotation.z)
                               : std::fabs(templ->m_minRotation.z);
#endif
    if (stateMask & 0x004)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned int q=a::pack(rec.forwardSpeed,(((fwdScale))*((1.25f))),65535);
#else
        unsigned int q = quantiseUnit((rec.forwardSpeed / (fwdScale * 1.25) + 1.0) * 0.5, 65535.0);
#endif
        stream.writeBits(&q, 16);
    }

#if DEDICATED && !defined(_MSC_VER)
    const float latScale=a::range(templ->m_minRotation.x,templ->m_maxRotation.x);
#else
    const float latScale = (std::fabs(templ->m_minRotation.x) <=
                            std::fabs(templ->m_maxRotation.x))
                               ? std::fabs(templ->m_maxRotation.x)
                               : std::fabs(templ->m_minRotation.x);
#endif
    if (stateMask & 0x008)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned int q=a::pack(rec.lateralSpeed,(((latScale))*((1.25f))),65535);
#else
        unsigned int q = quantiseUnit((rec.lateralSpeed / (latScale * 1.25) + 1.0) * 0.5, 65535.0);
#endif
        stream.writeBits(&q, 16);
    }

    if (stream.hasError())                                
    {
        stream.clearError();
        return false;
    }

    if (stateMask & 0x010)
    {
        const float angScale = std::fabs(templ->m_maxSpeed.z);       
#if DEDICATED && !defined(_MSC_VER)
        unsigned int q=a::pack(rec.angularRate,(((angScale))*((1.25f))),65535);
#else
        unsigned int q = quantiseUnit((rec.angularRate / (angScale * 1.25) + 1.0) * 0.5, 65535.0);
#endif
        stream.writeBits(&q, 16);
    }

    if (stream.hasError())                                
    {
        stream.clearError();
        return false;
    }

    if (stateMask & 0x020)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned int q=a::pack(rec.field1C4,(1.25f),4095);
#else
        unsigned int q = quantiseUnit((rec.field1C4 / 1.25 + 1.0) * 0.5, 4095.0);
#endif
        stream.writeBits(&q, 12);
    }
    if (stateMask & 0x040)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned int q=a::pack(rec.field1D4,(1.25f),4095);
#else
        unsigned int q = quantiseUnit((rec.field1D4 / 1.25 + 1.0) * 0.5, 4095.0);
#endif
        stream.writeBits(&q, 12);
    }
    if (stateMask & 0x080)
    {
#if DEDICATED && !defined(_MSC_VER)
        unsigned int q=a::pack(rec.throttle,(1.25f),4095);
#else
        unsigned int q = quantiseUnit((rec.throttle / 1.25 + 1.0) * 0.5, 4095.0);
#endif
        stream.writeBits(&q, 12);
    }

    if ((static_cast<unsigned int>(engineTemplateOf(m_object)->getEngineType()) & 0x20u) != 0)    
    {
        if (stateMask & 0x100)
        {
            const float scale = std::fabs(engineTemplateOf(m_object)->getMaxAngleOfAttack());    
#if DEDICATED && !defined(_MSC_VER)
            unsigned int q=a::pack(rec.field1D8,(((scale))*((1.25f))),65535);
#else
            unsigned int q = quantiseUnit((rec.field1D8 / (scale * 1.25) + 1.0) * 0.5, 65535.0);
#endif
            stream.writeBits(&q, 16);
        }
    }

    if (stateMask & 0x200)
    {
        unsigned int above = rec.aboveThreshold ? 1u : 0u;
        stream.writeBits(&above, 1);
    }
    if (stateMask & 0x200)                                
    {
        unsigned int negative = rec.isNegative ? 1u : 0u;
        stream.writeBits(&negative, 1);
    }

    if (signedLowByteIsNegative(engineState(m_engine)) && (stateMask & 0x400))
    {
        const world::EngineTemplate* const tpl = engineTemplateOf(m_engine);
        const float lower = tpl->m_newCar2MinRpm;             
        const float upper = tpl->m_newCar2MaxRpm;             

        unsigned int negativeBit = rec.differentialNegative ? 1u : 0u;
        stream.writeBits(&negativeBit, 1);

#if DEDICATED && !defined(_MSC_VER)
        unsigned int q16=soldier_network_arithmetic::pack((((((rec.excessRpm))-((lower))))/((((upper))-((lower))))),65535);
#else
        unsigned int q16 = quantiseUnit((rec.excessRpm - lower) / (upper - lower), 65535.0);
#endif
        stream.writeBits(&q16, 16);

#if DEDICATED && !defined(_MSC_VER)
        unsigned int q8=soldier_network_arithmetic::pack((rec.field1E4),255);
#else
        double t = rec.field1E4;
        unsigned int q8 = quantiseUnit(t, 255.0);
#endif
        stream.writeBits(&q8, 8);

        const int gearChange = engineGearChange(m_engine);
        if (gearChange < 0)
        {
#if DEDICATED && !defined(_MSC_VER)
            unsigned int sign = 1, magnitude = 0u-static_cast<unsigned int>(gearChange);
#else
            unsigned int sign = 1, magnitude = static_cast<unsigned int>(-gearChange);
#endif
            stream.writeBits(&sign, 1);
            stream.writeBits(&magnitude, 2);
        }
        else
        {
            unsigned int sign = 0, magnitude = static_cast<unsigned int>(gearChange);
            stream.writeBits(&sign, 1);
            stream.writeBits(&magnitude, 2);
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
float dequantiseUnit16(io::BitStream& stream)
/* RECON: unverified */ {
    unsigned int q = 0;
    stream.readBits(&q, 16);
    const float t = static_cast<float>(q / 65535.0);
    double f = static_cast<double>(t) + static_cast<double>(t) - 1.0;
    if (!(std::fabs(f) > 3.0518044e-05))
        f = 0.0;
    return static_cast<float>(f);
}

float dequantiseUnit12(io::BitStream& stream)
/* RECON: unverified */ {
    unsigned int q = 0;
    stream.readBits(&q, 12);
    const float t = static_cast<float>(q / 4095.0);
    double f = static_cast<double>(t) + static_cast<double>(t) - 1.0;
    if (!(std::fabs(f) > 0.00048840052))
        f = 0.0;
    return static_cast<float>(f);
}

#if DEDICATED && !defined(_MSC_VER)
inline float readScaled(io::BitStream& stream, unsigned bits, float scale, bool storedMagnitude)
/* RECON: unverified */ {
    unsigned q = 0;
    stream.readBits(&q, bits);
    return engine_network_arithmetic::unpack(q, (1u << bits) - 1u, scale, storedMagnitude);
}
#endif
}  

 
 
 
void EngineNetworkable::setNetUpdate(io::BitStream& stream, float updateTime, bool ghostActive,
                                     io::BaseLineData*  , int precision)
/* RECON: different 33:24430 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    const world::EngineTemplate* const templ = engineTemplateOf(m_object);

    makeRoomForNextUpdate(ghostActive);                                           
    if (m_prev != m_next)
        m_records[m_next] = m_records[m_prev];                                    
    m_records[m_next].time = updateTime;

    unsigned int mask = 0;
    stream.readBits(&mask, 11);

    Record& rec = m_records[m_next];
    world::EngineBase* const eng = engineOf(m_engine);    

    if (mask & 0x002)
    {
        const unsigned int maxGear = static_cast<unsigned int>(templ->m_numberOfGears);    
#if DEDICATED && !defined(_MSC_VER)
        const unsigned bits=object_network_arithmetic::rangeBits(maxGear);
#else
        unsigned int bits = 0;
        if (maxGear != 0xFFFFFFFFu)                       
        {
            do
                ++bits;
            while (maxGear + 1 > (1u << (bits & 31u)) - 1u);
        }
#endif
        unsigned int value = 0;
        stream.readBits(&value, bits);
        rec.currentGear = static_cast<int>(value);
    }

#if DEDICATED && !defined(_MSC_VER)
    
    namespace a=engine_network_arithmetic;
    const float fwdScale=a::range(templ->m_minRotation.z,templ->m_maxRotation.z);
    if (mask&4) rec.forwardSpeed=readScaled(stream,16,((float)((((fwdScale))*((1.25f))))),false);
    const float latScale=a::range(templ->m_minRotation.x,templ->m_maxRotation.x);
    if (mask&8) rec.lateralSpeed=readScaled(stream,16,((float)((((latScale))*((1.25f))))),false);
     
    const float angularScale=a::range(templ->m_minRotation.z,templ->m_maxRotation.z);
    if (mask&16) rec.angularRate=readScaled(stream,16,((float)((((angularScale))*((1.25f))))),true);
    if (mask&32) rec.field1C4=readScaled(stream,12,1.25f,true);
    if (mask&64) rec.field1D4=readScaled(stream,12,1.25f,true);
    if (mask&128) rec.throttle=readScaled(stream,12,1.25f,true);
    if ((static_cast<unsigned>(engineState(m_engine))&32u)&&(mask&256)) {
        const float scale=((float)(((fabsf((templ->getMaxAngleOfAttack())))*((1.25f)))));
        rec.field1D8=readScaled(stream,16,scale,true);
    }
#else
    const float fwdScale = (std::fabs(templ->m_minRotation.z) <=       
                            std::fabs(templ->m_maxRotation.z))
                               ? std::fabs(templ->m_maxRotation.z)
                               : std::fabs(templ->m_minRotation.z);
    if (mask & 0x004)
        rec.forwardSpeed = dequantiseUnit16(stream) * (fwdScale * 1.25f);

    const float latScale = (std::fabs(templ->m_minRotation.x) <=       
                            std::fabs(templ->m_maxRotation.x))
                               ? std::fabs(templ->m_maxRotation.x)
                               : std::fabs(templ->m_minRotation.x);
    if (mask & 0x008)
        rec.lateralSpeed = dequantiseUnit16(stream) * (latScale * 1.25f);

    if (mask & 0x010)
    {
         
         
        const float angScale = (std::fabs(templ->m_minRotation.z) <=
                                std::fabs(templ->m_maxRotation.z))
                                   ? std::fabs(templ->m_maxRotation.z)
                                   : std::fabs(templ->m_minRotation.z);
        rec.angularRate = dequantiseUnit16(stream) * (angScale * 1.25f);
    }

    if (mask & 0x020)
        rec.field1C4 = dequantiseUnit12(stream) * 1.25f;
    if (mask & 0x040)
        rec.field1D4 = dequantiseUnit12(stream) * 1.25f;
    if (mask & 0x080)
        rec.throttle = dequantiseUnit12(stream) * 1.25f;

     
    if ((static_cast<unsigned int>(engineState(m_engine)) & 0x20u) != 0)
    {
        if (mask & 0x100)
        {
            const float scale = std::fabs(engineTemplateOf(m_object)->getMaxAngleOfAttack());    
            rec.field1D8 = dequantiseUnit16(stream) * (scale * 1.25f);
        }
    }
#endif

    if (mask & 0x200)
    {
        unsigned int above = 0;
        stream.readBits(&above, 1);
        rec.aboveThreshold = (above == 1) ? 1 : 0;
    }
    if (mask & 0x200)                                     
    {
        unsigned int negative = 0;
        stream.readBits(&negative, 1);
        rec.isNegative = (negative == 1) ? 1 : 0;
    }

    if (signedLowByteIsNegative(engineState(m_engine)) && (mask & 0x400))
    {
        const world::EngineTemplate* const tpl = engineTemplateOf(m_engine);
        const float lower = tpl->m_newCar2MinRpm;          
        const float upper = tpl->m_newCar2MaxRpm;          

        unsigned int negativeBit = 0;
        stream.readBits(&negativeBit, 1);
#if DEDICATED && !defined(_MSC_VER)
        const float span=((float)((((upper))-((lower)))));
#endif
        unsigned int q16 = 0;
        stream.readBits(&q16, 16);
#if DEDICATED && !defined(_MSC_VER)
        rec.excessRpm=a::rpm(q16,lower,span,negativeBit==1);
#else
        const float span = upper - lower;
        const float rpm  = static_cast<float>(q16 / 65535.0) * span + lower;
        rec.excessRpm = (negativeBit == 1) ? -rpm : rpm;   
#endif

         
        eng->m_dword1EC = 0.0f;
        eng->m_dword1F0 = 0;
        if (rec.excessRpm != 0.0f)
        {
#if DEDICATED && !defined(_MSC_VER)
            eng->m_dword1EC=((float)((((rec.excessRpm))+((eng->m_dword1EC)))));
#else
            eng->m_dword1EC += rec.excessRpm;
#endif
            ++eng->m_dword1F0;
        }

        unsigned int q8 = 0;
        stream.readBits(&q8, 8);
#if DEDICATED && !defined(_MSC_VER)
        rec.field1E4=soldier_network_arithmetic::ratio(q8,255);
#else
        rec.field1E4 = static_cast<float>(q8 / 255.0);
#endif
        eng->m_soundInput = rec.field1E4;                  

        unsigned int sign = 0;
        stream.readBits(&sign, 1);
        int gearChange;
        if (sign == 1)
        {
            unsigned int magnitude = 0;
            stream.readBits(&magnitude, 2);
            gearChange = -static_cast<int>(magnitude);
        }
        else
        {
            unsigned int magnitude = 0;
            stream.readBits(&magnitude, 2);
            gearChange = static_cast<int>(magnitude);
        }
        engineSetGearChange(m_engine, gearChange);        
    }

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/EngineNetworkable.cpp", 383, __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

     
    eng->m_byte208 = (precision != io::StatePrecisionFull);          

    if (mask & 0x002)
        eng->m_gear = rec.currentGear;                               
    if (mask & 0x00C)                                     
    {
        Vec3 v; v.x = rec.lateralSpeed; v.y = 0.0f; v.z = rec.forwardSpeed;
        engineSetCurrentRotation(m_engine, v);            
    }
    if (mask & 0x010)
    {
        Vec3 w; w.x = 0.0f; w.y = 0.0f; w.z = rec.angularRate;
        engineSetCurrentRotationalSpeed(m_engine, w);     
    }
    if (mask & 0x020)
        eng->m_input = rec.field1C4;                                 
    if (mask & 0x040)
        eng->m_float1D4 = rec.field1D4;                              
    if (mask & 0x080)
        eng->m_float1C8 = rec.throttle;                              
    if (mask & 0x100)
        eng->m_currentAngle = rec.field1D8;                          
    if (mask & 0x200)
    {
        unsigned int bits = 0;                            
        if (rec.aboveThreshold)
            bits = 0x3F800000u;                           
        if (rec.isNegative)
            bits ^= 0x80000000u;                          
        eng->m_dword204 = static_cast<int>(bits);                    
    }
}

 
 
 
 
 
 
void EngineNetworkable::predict(float)
/* RECON: different 33:34982 */ {
    if (m_forceFullUpdate)                                
        return;
    world::EngineBase* const eng = engineOf(m_engine);
    if (!eng->m_engineRunning)                                       
        return;

    const Record& rec = m_records[m_next];
    eng->m_wrecked = (rec.byte06 != 0);                              
    eng->m_gear = rec.currentGear;                                   

    Vec3 v; v.x = rec.lateralSpeed; v.y = 0.0f; v.z = rec.forwardSpeed;
    engineSetCurrentRotation(m_engine, v);

    Vec3 w; w.x = 0.0f; w.y = 0.0f; w.z = rec.angularRate;
    engineSetCurrentRotationalSpeed(m_engine, w);

    eng->m_input = rec.field1C4;                                     
    eng->m_float1D4 = rec.field1D4;                                  
    eng->m_currentAngle = rec.field1D8;                              
}

 
 
bool EngineNetworkable::getBaseLine(io::BaseLineData& baseline)
/* RECON: different 33:40741 */ {
    unsigned char* const base = reinterpret_cast<unsigned char*>(&baseline);
    unsigned short& cursor = *reinterpret_cast<unsigned short*>(base + 0x400);

    if (cursor + 0x10u > 0x200u)
        return false;

    float* const out = reinterpret_cast<float*>(base + cursor * 2);
    m_next = m_head;                                                              
    const Record& rec = m_records[m_next];
    out[0] = rec.angularRate;
    out[1] = rec.forwardSpeed;
    out[2] = rec.field1C4;
    out[3] = rec.field1D4;

    cursor = static_cast<unsigned short>(cursor + 0x10);
    return true;
}

 
void EngineNetworkable::dumpState(int)
{
}

 
 
unsigned int EngineNetworkable::getMinimumBitSize() const
{
    return 32;
}

 
unsigned int EngineNetworkable::getGhostStateMask() const
{
    return 0x327u;
}

}  
}  
