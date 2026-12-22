/* RECON: partial 33:2151 */ #line 1 "Game/Objects/Networkables/ControlPointNetworkable.cpp"
 

#include "ControlPointNetworkable.h"
#include "../../../Physics/StateHistoryArithmetic.h"
#include "../../../Physics/ControlPointStateArithmetic.h"

#include <cmath>

#include "../Game/ControlPoint.h"
#include "../IObject.h"
#include "../../../IO/BitStream.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {

 
 
 
namespace {
Vec3 statsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 255.0f; c.y = 200.0f; c.z = 240.0f;
    return c;
}
}  
io::RegistredNetworkStats ControlPointNetworkable::m_stats("ControlPointNetworkable", statsColour());

 
 
 
IBase* ControlPointNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:60943 */ {
    if (outer)
        return 0;
    ControlPointNetworkable* self = new ControlPointNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

ControlPointNetworkable::ControlPointNetworkable()
/* RECON: unverified */ {
    m_refCount     = 1;                               
    m_baselines    = 0;                               
    m_controlPoint = 0;                               
}

 
ControlPointNetworkable::~ControlPointNetworkable()
/* RECON: different 33:28556 33:58169 33:63364 */ {
    if (m_baselines)
    {
        delete[] m_baselines;
        m_baselines = 0;
    }
}

 
 
void ControlPointNetworkable::addRef() { ++m_refCount; }
int  ControlPointNetworkable::getRef() { return m_refCount; }
int  ControlPointNetworkable::release()
/* RECON: different 33:22148 */ {
    const bool last = (m_refCount == 1);
    int r = m_refCount; --r; m_refCount = r;
    if (last)
        delete this;                                  
    return r;
}

 
void* ControlPointNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:24411 */ {
    ControlPointNetworkable* self = const_cast<ControlPointNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
bool ControlPointNetworkable::init(void* object)
/* RECON: different 33:34477 */ {
    world::IObject* iobject = static_cast<world::IObject*>(object);
    m_object = iobject;                                                           
    io::INetworkableObject* self =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    
    m_controlPoint = static_cast<world::ControlPoint*>(iobject);                  
    m_networkableObject = self;                                                   

    BaseLine* ring = new BaseLine[4];                                             
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time   = 0.0f;
        ring[i].byte04 = false;
    }
    m_baselines = ring;                                                           
    if (!ring)
        return false;

    world::ControlPoint* cp = m_controlPoint;
    ring[0].team                    = cp->getTeam();                              
    ring[0].bool158                 = cp->m_isNeutral;                               
    ring[0].takeOverCounter         = cp->m_takeOverCounter;                      
    ring[0].takeOverChangePerSecond = cp->m_takeOverChangePerSecond;              
    ring[0].allowCaptureByTeam1     = cp->m_allowCaptureByTeam[0];                
    ring[0].allowCaptureByTeam2     = cp->m_allowCaptureByTeam[1];                
    ring[0].flagTeam                = cp->getFlag();                              
    ring[0].capturingState          = cp->getCapturingState();                    
    return true;
}

 
 
void ControlPointNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:27380 */ {
    world::ControlPoint* cp = m_controlPoint;
    BaseLine* ring = m_baselines;

    m_prev = m_head;                                                              
    m_head = (m_head + 1) & 3;                                                    
    m_next = m_head;                                                              
    BaseLine& next = ring[m_next];
    BaseLine& prev = ring[m_prev];

    next.team = cp->getTeam();                                                    
    if (next.team != prev.team)                          *stateMask |= 0x01;
    next.bool158 = cp->m_isNeutral;
    if (prev.bool158 != next.bool158)                    *stateMask |= 0x02;
    next.takeOverCounter = cp->m_takeOverCounter;
    if (next.takeOverCounter != prev.takeOverCounter)    *stateMask |= 0x04;
    next.allowCaptureByTeam1 = cp->m_allowCaptureByTeam[0];
    if (prev.allowCaptureByTeam1 != next.allowCaptureByTeam1) *stateMask |= 0x08;
    next.allowCaptureByTeam2 = cp->m_allowCaptureByTeam[1];
    if (prev.allowCaptureByTeam2 != next.allowCaptureByTeam2) *stateMask |= 0x10;
    next.flagTeam = cp->m_currentFlagTeam;                                        
    if (next.flagTeam != prev.flagTeam)                  *stateMask |= 0x20;
    next.capturingState = cp->m_capturingState;                                   
    if (next.capturingState != prev.capturingState)      *stateMask |= 0x40;

    next.takeOverCounter         = cp->m_takeOverCounter;                         
    next.takeOverChangePerSecond = cp->m_takeOverChangePerSecond;                 
    if (next.takeOverCounter != prev.takeOverCounter)    *stateMask |= 0x04;      
}

 
 
namespace {
 
void writeSigned3(io::BitStream& stream, int value)
/* RECON: unverified */ {
    unsigned int sign; unsigned int magnitude;
    if (value < 0) { sign = 1; magnitude = 0u-static_cast<unsigned int>(value); }
    else           { sign = 0; magnitude = static_cast<unsigned int>(value); }
    stream.writeBits(&sign, 1);
    stream.writeBits(&magnitude, 3);
}
void writeFlag3(io::BitStream& stream, bool value)    
/* RECON: unverified */ {
    unsigned int zero = 0; unsigned int v = value ? 1u : 0u;
    stream.writeBits(&zero, 1);
    stream.writeBits(&v, 3);
}
void writeUnit16(io::BitStream& stream, float value)    
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    unsigned int q=control_point_state_arithmetic::pack(value);
#else
    double t = (static_cast<double>(value) / 1.25 + 1.0) * 0.5;
    if (t < 0.0)      t = 0.0;
    else if (t > 1.0) t = 1.0;
    unsigned int q = static_cast<unsigned int>(static_cast<int>(t * 65535.0));    
#endif
    stream.writeBits(&q, 16);
}
 
 
 
 
float readUnit16(io::BitStream& stream,bool storedMagnitude)
/* RECON: unverified */ {
    unsigned int q = 0;
    stream.readBits(&q, 16);
#if DEDICATED && !defined(_MSC_VER)
    return control_point_state_arithmetic::unpack(q,storedMagnitude);
#else
    const float t = static_cast<float>(q / 65535.0);
    double f = static_cast<double>(t) + static_cast<double>(t) - 1.0;    
    if (!(std::fabs(f) > 3.0518044e-05))
        f = 0.0;
    return static_cast<float>(f * 1.25);
#endif
}
int readSigned3(io::BitStream& stream)
/* RECON: unverified */ {
    unsigned int sign = 0; unsigned int magnitude = 0;
    stream.readBits(&sign, 1);
    stream.readBits(&magnitude, 3);
    return sign == 1 ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);
}
}  

bool ControlPointNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                           unsigned int stateMask, int  )
/* RECON: different 33:37784 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    unsigned int mask = stateMask;
    stream.writeBits(&mask, 7);
    const BaseLine& rec = m_baselines[m_next];
    if (mask & 0x01) writeSigned3(stream, rec.team);
    if (mask & 0x02) { unsigned int b = rec.bool158 ? 1u : 0u; stream.writeBits(&b, 1); }
    if (mask & 0x04) { writeUnit16(stream, rec.takeOverCounter); writeUnit16(stream, rec.takeOverChangePerSecond); }
    if (mask & 0x08) writeFlag3(stream, rec.allowCaptureByTeam1);
    if (mask & 0x10) writeFlag3(stream, rec.allowCaptureByTeam2);
    if (mask & 0x20) writeSigned3(stream, rec.flagTeam);
    if (mask & 0x40) writeSigned3(stream, rec.capturingState);

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
void ControlPointNetworkable::setNetUpdate(io::BitStream& stream, float  , bool ghostActive,
                                           io::BaseLineData*  , int  )
/* RECON: different 33:66230 */ {
    m_updateStartBitPos = stream.getBitPosition();                                
    unsigned int mask = 0;
    makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        m_baselines[m_next] = m_baselines[m_prev];                                
    stream.readBits(&mask, 7);
    BaseLine& rec = m_baselines[m_next];
    if (mask & 0x01) rec.team = readSigned3(stream);
    if (mask & 0x02) { unsigned int b = 0; stream.readBits(&b, 1); rec.bool158 = (b == 1); }
    if (mask & 0x04) { rec.takeOverCounter = readUnit16(stream,false); rec.takeOverChangePerSecond = readUnit16(stream,true); }
    if (mask & 0x08) rec.allowCaptureByTeam1 = (readSigned3(stream) != 0);
    if (mask & 0x10) rec.allowCaptureByTeam2 = (readSigned3(stream) != 0);
    if (mask & 0x20) rec.flagTeam = readSigned3(stream);
    if (mask & 0x40) rec.capturingState = readSigned3(stream);

    if (stream.hasError())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/ControlPointNetworkable.cpp", 190, __FUNCTION__)
            << "read error";
        stream.clearError();
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

    if (mask)
    {
        world::ControlPoint* cp = m_controlPoint;
        if (mask & 0x01) cp->setTeam(static_cast<unsigned int>(rec.team));        
        if (mask & 0x02) cp->m_isNeutral = rec.bool158;                              
        if (mask & 0x04)
        {
            cp->m_takeOverCounter = rec.takeOverCounter;                          
            cp->setTakeOverChangePerSecond(rec.takeOverChangePerSecond);          
        }
        if (mask & 0x08) cp->setAllowCaptureByTeam(0, rec.allowCaptureByTeam1);   
        if (mask & 0x10) cp->setAllowCaptureByTeam(1, rec.allowCaptureByTeam2);
        if (mask & 0x20) cp->setFlag(rec.flagTeam, false);                        
        if (mask & 0x40) cp->setCapturingState(rec.capturingState);               
        cp->updateFlagPosition();                                                 
    }
}

 
 
unsigned int ControlPointNetworkable::getMinimumBitSize() const { return 6; }

io::UpdateInterval ControlPointNetworkable::getAverageUpdateDeltaTime() const
/* RECON: different 33:42276 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!m_count) return (0);
    return state_history_arithmetic::interval(m_baselines[m_head].time,m_baselines[m_tail].time,static_cast<unsigned>(m_count));
#else
    if (m_count == 0)
        return 0.0f;
    return (m_baselines[m_head].time - m_baselines[m_tail].time) / static_cast<float>(m_count);
#endif
}

void ControlPointNetworkable::predict(float) {}

}  
}  
