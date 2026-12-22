/* RECON: partial 33:2231 */ #line 1 "Game/Objects/Networkables/SimpleObjectNetworkable.cpp"
 
 

#include "Networkables.h"
#include "../../../Physics/StateHistoryArithmetic.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

 
 
 

#include <cmath>
#include <cstdio>                                     
#include <cstdlib>                                    
#include <cstring>                                    

#include "../IObject.h"
#include "../IObjectTemplate.h"                       
#include "../ObjectLayoutAccess.h"                    
#include "../Game/SupplyObject.h"                     
#include "../Game/Parachute.h"                        
#include "../GameLogicComp/IArmorGLComp.h"            
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkManager.h"       
#include "../../../IO/Network/NetworkableInfo.h"      
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"                        
#include "../../../Core/StringUtil.h"                 
#include "../../../Core/System.h"                     
#include "../../../Math/Mat4.h"
#include "../../../Physics/IPhysicsNode.h"            
#include "../../../Physics/PhysicsUtil.h"             

namespace dice {
namespace hfe {

 
 
int getWeaponIndex(const std::vector<world::IObject*>& weapons, world::IObject* weapon);

 
namespace {
Vec3 g_zeroReference;                                 

Vec3 simpleStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 20.0f; c.y = 200.0f; c.z = 50.0f;
    return c;
}

 
inline world::IPhysicsNode* physicsNodeOf(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(object));
}

 
inline world::IArmorGLComp* armorCompOf(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::IArmorGLComp*>(world::object_detail::LayoutAccess::armorComponent(object));
}

inline bool nodeIsMobile(const world::IPhysicsNode* node)
/* RECON: unverified */ {
    return node->getIsMobile();                       
}

 
 
inline const Mat4& snapshotTransformOf(const world::IObject* object)
/* RECON: unverified */ {
    return object->getParent() ? object->getRelativeTransformation()
                               : object->getAbsoluteTransformation();
}

 
inline void applyTransform(world::IObject* object, const Quat& rotation, const Vec3& position)
/* RECON: unverified */ {
    Mat4 m = Mat4::getIdentity();
    rotation.toMat(m);
    m.m[12] = position.x;
    m.m[13] = position.y;
    m.m[14] = position.z;
    if (object->getParent())
        object->setRelativeTransformation(m);         
    else
        object->setAbsoluteTransformation(m);         
}

}  

io::RegistredNetworkStats SimpleObjectNetworkable::m_stats("SimpleObjectNetworkable",
                                                           simpleStatsColour());

 
 
 
SimpleObjectNetworkable::UPDATE::UPDATE()
/* RECON: different 33:36959 */ {
    time   = 0.0f;
    byte04 = false;
    position.x = 0.0f; position.y = 0.0f; position.z = 0.0f;
    rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f; rotation.w = 1.0f;
    quat28.x = 0.0f; quat28.y = 0.0f; quat28.z = 0.0f; quat28.w = 1.0f;
    vec38.x = 0.0f; vec38.y = 0.0f; vec38.z = 0.0f;
    vec44.x = 0.0f; vec44.y = 0.0f; vec44.z = 0.0f;
    vec50.x = 0.0f; vec50.y = 0.0f; vec50.z = 0.0f;
    vec5C.x = 0.0f; vec5C.y = 0.0f; vec5C.z = 0.0f;
    vec68.x = 0.0f; vec68.y = 0.0f; vec68.z = 0.0f;
    vec74.x = 0.0f; vec74.y = 0.0f; vec74.z = 0.0f;
    vec80.x = 0.0f; vec80.y = 0.0f; vec80.z = 0.0f;
    vec8C.x = 0.0f; vec8C.y = 0.0f; vec8C.z = 0.0f;
     
     
    exactTime = 0.0f;
    hitPoints = 0;
    byte9C = false;
    replicationState = 0;
    weaponIndex[0] = weaponIndex[1] = weaponIndex[2] = 0;
    parachuteAC = 0;
    supplyB0 = 0;
    pcoB4 = 0;
    isDucking = 0;
}

 
 
 
IBase* SimpleObjectNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:40037 */ {
    if (outer)
        return 0;
    SimpleObjectNetworkable* self = new SimpleObjectNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

SimpleObjectNetworkable::SimpleObjectNetworkable()
/* RECON: unverified */ {
    m_refCount    = 1;                                
    m_predictTime = 0.0f;                             
    m_records     = 0;                                
}

 
SimpleObjectNetworkable::~SimpleObjectNetworkable()
/* RECON: different 33:10631 33:34783 33:43759 */ {
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

void  SimpleObjectNetworkable::addRef() { ++m_refCount; }
int   SimpleObjectNetworkable::getRef() { return m_refCount; }
int   SimpleObjectNetworkable::release()
/* RECON: different 33:33503 */ {
    const bool last = (m_refCount == 1);
    int r = m_refCount; --r; m_refCount = r;
    if (last)
        delete this;
    return r;
}

void* SimpleObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:67065 */ {
    SimpleObjectNetworkable* self = const_cast<SimpleObjectNetworkable*>(this);
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(self);
    if (iid == io::IID_INetworkableObject)
        return static_cast<io::INetworkableObject*>(self);
    return 0;
}

 
 
 
bool SimpleObjectNetworkable::init(void* object)
{
    m_object = static_cast<world::IObject*>(object);                              
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    UPDATE* ring = new UPDATE[4];                                                 
    m_records = ring;                                                             
    if (!ring)
        return false;
    reset();                                          
    return true;
}

 
 
void SimpleObjectNetworkable::reset()
/* RECON: different 33:58133 */ {
    io::NetworkableBase::reset();
    m_next = 0;                                                                   

    UPDATE& rec0 = m_records[0];
    const Mat4& transform = snapshotTransformOf(m_object);
    rec0.rotation.fromMat(transform);
#if DEDICATED && !defined(_MSC_VER)
    const Mat4& positionTransform=snapshotTransformOf(m_object);
    rec0.position.x = positionTransform.m[12];
    rec0.position.y = positionTransform.m[13];
    rec0.position.z = positionTransform.m[14];
#else
    rec0.position.x = transform.m[12];
    rec0.position.y = transform.m[13];
    rec0.position.z = transform.m[14];
#endif

    world::IPhysicsNode* const node = physicsNodeOf(m_object);
    if (node && nodeIsMobile(node))
    {
        rec0.vec38 = node->getPositionalSpeed();          
        rec0.vec44 = node->getPositionalAcceleration();   
        rec0.vec5C = node->getRotationalSpeed();          
        rec0.vec68 = node->getRotationalAcceleration();   
        rec0.vec50 = node->getPositionalFriction();       
        rec0.vec74 = node->getRotationalFriction();       

        rec0.byte9C = node->getIsSleeping();              

        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                == world::CID_SupplyObjectTemplate)
        {
             
            rec0.supplyB0 = static_cast<world::SupplyObject*>(m_object)->m_suppliesLanded;
        }
    }

    world::IArmorGLComp* const armor = armorCompOf(m_object);
    if (armor)
    {
#if DEDICATED && !defined(_MSC_VER)
        rec0.hitPoints = object_network_arithmetic::ceiledHealth(armor->getHitPoints());
#else
        rec0.hitPoints = static_cast<int>(std::ceil(armor->getHitPoints()));  
#endif
    }

    rec0.replicationState = 0;                        
}

 
 
void SimpleObjectNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:21790 */ {
    if (m_object->getFlags() & 1)
        return;                                       

    m_prev = m_head;                                  
    m_head = (m_head + 1) & 3;                        
    m_next = m_head;                                  

    UPDATE& next = m_records[m_next];
    UPDATE& prev = m_records[m_prev];
    const float eps = 1.1920929e-7f;

     
    next.rotation.fromMat(snapshotTransformOf(m_object));
#if DEDICATED && !defined(_MSC_VER)
    object_network_arithmetic::normalize(next.rotation);
#else
    {
        Quat& q = next.rotation;
        const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (len >= eps)
        {
            q.w /= len; q.x /= len; q.y /= len; q.z /= len;
        }
        else
        {
            q.w = 1.0f; q.x = 0.0f; q.y = 0.0f; q.z = 0.0f;
        }
    }
#endif
    if (std::memcmp(&next.rotation, &prev.rotation, 0x10) != 0)
        *stateMask |= 0x1u;

     
    {
        const Mat4& transform = snapshotTransformOf(m_object);
        next.position.x = transform.m[12];
        next.position.y = transform.m[13];
        next.position.z = transform.m[14];
#if DEDICATED && !defined(_MSC_VER)
        const bool same = object_network_arithmetic::unchanged(next.position,prev.position);
#else
        const bool same = std::fabs(next.position.x - prev.position.x) <= eps
                       && std::fabs(next.position.y - prev.position.y) <= eps
                       && std::fabs(next.position.z - prev.position.z) <= eps;
#endif
        if (!same)
            *stateMask |= 0x2u;
    }

     
    world::IPhysicsNode* const node = physicsNodeOf(m_object);
    if (node && nodeIsMobile(node))
    {
        typedef const Vec3& (world::IPhysicsNode::*ChannelGetter)() const;
        struct Channel { ChannelGetter getter; int fieldOffset; unsigned int bit; };
         
         
         
        static const Channel channels[8] = {
            { &world::IPhysicsNode::getPositionalSpeed,        0x38, 0x0004u },    
            { &world::IPhysicsNode::getPositionalAcceleration, 0x44, 0x0020u },    
            { &world::IPhysicsNode::getRotationalSpeed,        0x5C, 0x0008u },    
            { &world::IPhysicsNode::getRotationalAcceleration, 0x68, 0x0040u },    
            { &world::IPhysicsNode::getPositionalFriction,     0x50, 0x0100u },    
            { &world::IPhysicsNode::getRotationalFriction,     0x74, 0x0200u },    
            { &world::IPhysicsNode::getLocalLinearSpeed,       0x80, 0x4000u },    
            { &world::IPhysicsNode::getLocalAngularSpeed,      0x8C, 0x4000u },    
        };
        for (int i = 0; i < 8; ++i)
        {
            const Vec3& src = (node->*channels[i].getter)();
            Vec3& dst = *reinterpret_cast<Vec3*>(
                reinterpret_cast<char*>(&next) + channels[i].fieldOffset);
            const Vec3& old = *reinterpret_cast<const Vec3*>(
                reinterpret_cast<const char*>(&prev) + channels[i].fieldOffset);
            dst = src;
#if DEDICATED && !defined(_MSC_VER)
            const bool same = object_network_arithmetic::unchanged(dst,old);
#else
            const bool same = std::fabs(dst.x - old.x) <= eps
                           && std::fabs(dst.y - old.y) <= eps
                           && std::fabs(dst.z - old.z) <= eps;
#endif
            if (!same)
                *stateMask |= channels[i].bit;
        }

        next.byte9C = node->getIsSleeping();              
        if (prev.byte9C != next.byte9C)
            *stateMask |= 0x80u;

        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                == world::CID_SupplyObjectTemplate)
        {
             
            next.supplyB0 = static_cast<world::SupplyObject*>(m_object)->m_suppliesLanded;
            if (prev.supplyB0 != next.supplyB0)
                *stateMask |= 0x8000u;
        }
    }

     
    world::IArmorGLComp* const armor = armorCompOf(m_object);
    if (armor)
    {
#if DEDICATED && !defined(_MSC_VER)
        next.hitPoints = object_network_arithmetic::ceiledHealth(armor->getHitPoints());
#else
        next.hitPoints = static_cast<int>(std::ceil(armor->getHitPoints()));
#endif
        if (next.hitPoints != prev.hitPoints)
            *stateMask |= 0x10u;
    }

     
    next.replicationState = static_cast<world::SimpleObject*>(m_object)->m_replicationState;
    if (next.replicationState != prev.replicationState)
        *stateMask |= 0x400u;

     
    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = m_object; o; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    if (pco)
    {
        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                == world::CID_ParachuteTemplate)
        {
            next.parachuteAC = static_cast<world::Parachute*>(m_object)->m_triggerMessage;
            if (next.parachuteAC != prev.parachuteAC)
                *stateMask |= 0x2000u;
        }
        else
        {
            static const unsigned int slotBits[3] = { 0x800u, 0x1000u, 0x20000u };
            for (int slot = 0; slot < 3; ++slot)
            {
                if (pco->getActiveWeapon(slot))           
                {
                    const std::vector<world::IObject*>& weapons =
                        *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(slot));
                    next.weaponIndex[slot] = getWeaponIndex(weapons, pco->getActiveWeapon(slot));
                }
                else
                {
                    next.weaponIndex[slot] = -1;
                }
                if (next.weaponIndex[slot] != prev.weaponIndex[slot])
                    *stateMask |= slotBits[slot];
            }

             
            next.pcoB4 = pco->getAmmoStatus();            
            if (next.pcoB4 != prev.pcoB4)
                *stateMask |= 0x10000u;

            next.isDucking = pco->getIsDucking() ? 1 : 0;
            if (next.isDucking != prev.isDucking)
                *stateMask |= 0x40000u;
        }
    }
}

 
namespace {
unsigned int bitsToHold(unsigned int n)
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while ((1u << (bits & 31u)) - 1u < n);
    return bits;
}

void rangedOutOfBounds(io::BitStream& stream, int value, int lower, int upper)
/* RECON: unverified */ {
    stream.setError(4);
    Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
        << "(fatal error) Value out of bounds val: " << value
        << " lower " << lower
        << " upper: " << upper;
}
}  

 
 
namespace {
int ghostTraceTarget()
/* RECON: unverified */ {
    static int target = -2;                           
    if (target == -2)
    {
        const char* env = std::getenv("BF2_TRACE_GHOST");
        target = env ? std::atoi(env) : 0;
    }
    return target;
}
}  

bool SimpleObjectNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData* baseline,
                                           unsigned int stateMask, int precision)
/* RECON: different 33:56681 */ {
    m_updateStartBitPos = stream.getBitPosition();                                

    const int traceTarget = ghostTraceTarget();
    const bool trace = traceTarget == -1
                    || (traceTarget > 0 && traceTarget == static_cast<int>(m_networkableId));
    if (trace)
        std::fprintf(stderr, "[TRACE %u] SONW mask=%05X prec=%d baseline=%d start=%u\n",
                     m_networkableId, stateMask, precision, baseline ? 1 : 0,
                     m_updateStartBitPos);
#define BF2_SONW_TRACE(tag) \
    do { if (trace) std::fprintf(stderr, "[TRACE %u]   %-10s -> +%u\n", m_networkableId, tag, \
                                 stream.getBitPosition() - m_updateStartBitPos); } while (0)

    unsigned int mask = stateMask;
    stream.writeBits(&mask, 19);
    BF2_SONW_TRACE("mask19");

    const UPDATE& rec = m_records[m_next];
    world::IPhysicsNode* const comp = physicsNodeOf(m_object);

    if (baseline)
    {
         
        unsigned char* const base = reinterpret_cast<unsigned char*>(baseline);
        const unsigned short cursor = *reinterpret_cast<const unsigned short*>(base + 0x400);
        const Vec3* const ref = reinterpret_cast<const Vec3*>(base + cursor * 2);

        if (stateMask & 0x2)
            stream.writeCompressedVector(rec.position, ref[0], 0.00050000002f);
#if DEDICATED && !defined(_MSC_VER)
        world::IPhysicsNode* const branchNode = physicsNodeOf(m_object);
        if (branchNode && nodeIsMobile(branchNode))
#else
        if (comp && nodeIsMobile(comp))
#endif
        {
            if (stateMask & 0x4)
                stream.writeCompressedVector(rec.vec38, ref[1], 0.001f);
            if (stateMask & 0x8)
                stream.writeCompressedVector(rec.vec5C, ref[2], 0.001f);
        }
        *reinterpret_cast<unsigned short*>(base + 0x400) =
            static_cast<unsigned short>(cursor + 36);                             
        BF2_SONW_TRACE("baseArm");
    }
    else
    {
         
        if (stateMask & 0x2)
        {
            if (stream.hasCompressionVector())
            {
                stream.writeCompressedVector(rec.position, stream.getCompressionVector(),
                                             0.00050000002f);
            }
            else
            {
                unsigned int selector = 0;            
                stream.writeBits(&selector, 2);
                stream.writeBits(&rec.position.x, 32);
                stream.writeBits(&rec.position.y, 32);
                stream.writeBits(&rec.position.z, 32);
            }
        }
#if DEDICATED && !defined(_MSC_VER)
        world::IPhysicsNode* const branchNode = physicsNodeOf(m_object);
        if (branchNode && nodeIsMobile(branchNode))
#else
        if (comp && nodeIsMobile(comp))
#endif
        {
            if (stateMask & 0x4)
                stream.writeCompressedVector(rec.vec38, g_zeroReference, 0.001f);
                BF2_SONW_TRACE("vec38abs");
            if (io::StatePrecisionFull != precision)
            {
                if (stateMask & 0x8)
                    stream.writeCompressedVector2(rec.vec5C, g_zeroReference, 0.0099999998f);
            }
            else
            {
                if (stateMask & 0x8)
                    stream.writeCompressedVector(rec.vec5C, g_zeroReference, 0.001f);
            }
        }
    }

     
    if (stateMask & 0x1)
        stream.writeUnitQuaternion(rec.rotation, 14);
    BF2_SONW_TRACE("quat14");

#if DEDICATED && !defined(_MSC_VER)
    world::IPhysicsNode* const tailNode = physicsNodeOf(m_object);
    if (tailNode && nodeIsMobile(tailNode))
#else
    if (comp && nodeIsMobile(comp))
#endif
    {
        if (stateMask & 0x4000)
            stream.writeCompressedVector(rec.vec80, g_zeroReference, 0.001f);
        if (stateMask & 0x4000)                       
            stream.writeCompressedVector(rec.vec8C, g_zeroReference, 0.001f);
        if (stateMask & 0x20)
            stream.writeCompressedVector(rec.vec44, g_zeroReference, 0.000099999997f);
        if (stateMask & 0x40)
            stream.writeCompressedVector(rec.vec68, g_zeroReference, 0.000099999997f);
        if (stateMask & 0x100)
            stream.writeCompressedVector(rec.vec50, g_zeroReference, 0.000099999997f);
        if (stateMask & 0x200)
            stream.writeCompressedVector(rec.vec74, g_zeroReference, 0.000099999997f);
        if (stateMask & 0x80)
        {
            unsigned int bit = rec.byte9C ? 1u : 0u;
            stream.writeBits(&bit, 1);
        }
        if (stateMask & 0x8000)
        {
            unsigned int bit = rec.supplyB0 ? 1u : 0u;
            stream.writeBits(&bit, 1);
        }
    }
    BF2_SONW_TRACE("mobileBlk");

    world::IArmorGLComp* const armor = armorCompOf(m_object);
    if (armor)
    {
        if (stateMask & 0x10)
        {
             
#if DEDICATED && !defined(_MSC_VER)
            namespace arithmetic=object_network_arithmetic;
            const int wreck=arithmetic::truncated(armor->getMaxWreckHitPoints());
            const int value=arithmetic::addInteger(rec.hitPoints,wreck);
            const int negative=arithmetic::truncated(-armor->getMaxWreckHitPoints());
            const int positive=arithmetic::truncated(armor->getMaxWreckHitPoints());
            const int lower=arithmetic::addInteger(negative,positive);
            const int maximum=arithmetic::truncated(armor->getMaxHitPoints());
            const int wreckMaximum=arithmetic::truncated(armor->getMaxWreckHitPoints());
            const int upper=arithmetic::addInteger(maximum,wreckMaximum);
#else
            const int value = rec.hitPoints
                + static_cast<int>(armor->getMaxWreckHitPoints());
            const int lower = static_cast<int>(-armor->getMaxWreckHitPoints())
                + static_cast<int>(armor->getMaxWreckHitPoints());
            const int upper = static_cast<int>(armor->getMaxHitPoints())
                + static_cast<int>(armor->getMaxWreckHitPoints());
#endif
#if DEDICATED && !defined(_MSC_VER)
            if (static_cast<unsigned>(value)>=static_cast<unsigned>(lower) && static_cast<unsigned>(value)<=static_cast<unsigned>(upper))
#else
            if (value >= lower && value <= upper)
#endif
            {
#if DEDICATED && !defined(_MSC_VER)
                const unsigned int span = static_cast<unsigned int>(upper) - static_cast<unsigned int>(lower);
#else
                const unsigned int span = static_cast<unsigned int>(upper - lower);
#endif
#if DEDICATED && !defined(_MSC_VER)
                const unsigned bits=arithmetic::rangeBits(span);
#else
                unsigned int bits = 0;
                if (span != 0xFFFFFFFFu)              
                {
                    do
                        ++bits;
                    while (span + 1 > (1u << (bits & 31u)) - 1u);
                }
#endif
#if DEDICATED && !defined(_MSC_VER)
                unsigned int out = static_cast<unsigned int>(value) - static_cast<unsigned int>(lower);
#else
                unsigned int out = static_cast<unsigned int>(value - lower);
#endif
                stream.writeBits(&out, bits);
            }
            else
            {
                rangedOutOfBounds(stream, value, lower, upper);
            }
        }
    }
    BF2_SONW_TRACE("armor10");

    if (stateMask & 0x400)
    {
        unsigned int state = rec.replicationState;
        stream.writeBits(&state, 2);
    }
    BF2_SONW_TRACE("repl400");

    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = m_object; o; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    if (pco)
    {
        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                == world::CID_ParachuteTemplate)
        {
            if (stateMask & 0x2000)
            {
                const int value = rec.parachuteAC;
#if DEDICATED && !defined(_MSC_VER)
                if (static_cast<unsigned>(value) <= 7u)
#else
                if (value <= 7)
#endif
                {
                    unsigned int out = static_cast<unsigned int>(value);
                    stream.writeBits(&out, bitsToHold(8));                        
                }
                else
                {
                    rangedOutOfBounds(stream, value, 0, 7);
                }
            }
        }
        else
        {
            static const unsigned int slotBits[3] = { 0x800u, 0x1000u, 0x20000u };
            for (int slot = 0; slot < 3; ++slot)
            {
                if (stateMask & slotBits[slot])
                {
#if DEDICATED && !defined(_MSC_VER)
                    const int value = object_network_arithmetic::addInteger(rec.weaponIndex[slot],1);
#else
                    const int value = rec.weaponIndex[slot] + 1;
#endif
#if DEDICATED && !defined(_MSC_VER)
                    if (static_cast<unsigned>(value) <= 8u)
#else
                    if (value <= 8)
#endif
                    {
                        unsigned int out = static_cast<unsigned int>(value);
                        stream.writeBits(&out, bitsToHold(9));                    
                    }
                    else
                    {
                        rangedOutOfBounds(stream, value, 0, 8);
                    }
                }
            }
            if (stateMask & 0x10000)
            {
                const int value = rec.pcoB4;
#if DEDICATED && !defined(_MSC_VER)
                if (static_cast<unsigned>(value) <= 15u)
#else
                if (value <= 15)
#endif
                {
                    unsigned int out = static_cast<unsigned int>(value);
                    stream.writeBits(&out, bitsToHold(16));                       
                }
                else
                {
                    rangedOutOfBounds(stream, value, 0, 15);
                }
            }
            if (stateMask & 0x40000)
            {
                unsigned int bit = rec.isDucking ? 1u : 0u;
                stream.writeBits(&bit, 1);
            }
        }
    }

    BF2_SONW_TRACE("pcoBlk");
#undef BF2_SONW_TRACE

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    return true;
}

 
 
void SimpleObjectNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                           bool ghostActive, io::BaseLineData* baseline,
                                           int precision)
/* RECON: different 33:29415 */ {
    world::IPhysicsNode* const comp = physicsNodeOf(m_object);
    m_updateStartBitPos = stream.getBitPosition();                                

    const bool roomForNextUpdate = makeRoomForNextUpdate(ghostActive);
    if (m_prev != m_next)
        m_records[m_next] = m_records[m_prev];                                    
    m_records[m_next].time = updateTime;
    if (io::networkManager->getByte5C())
        m_records[m_next].exactTime = static_cast<float>(g_system->getExactTime());  

    unsigned int mask = 0;
    stream.readBits(&mask, 19);

    UPDATE& rec = m_records[m_next];

    if (baseline)
    {
        unsigned char* const base = reinterpret_cast<unsigned char*>(baseline);
        const unsigned short cursor = *reinterpret_cast<const unsigned short*>(base + 0x400);
        const Vec3* const ref = reinterpret_cast<const Vec3*>(base + cursor * 2);

        if (mask & 0x2)
            rec.position = stream.readCompressedVector(ref[0], 0.00050000002f);
#if DEDICATED && !defined(_MSC_VER)
        world::IPhysicsNode* const branchNode = physicsNodeOf(m_object);
        if (branchNode && nodeIsMobile(branchNode))
#else
        if (comp && nodeIsMobile(comp))
#endif
        {
            if (mask & 0x4)
                rec.vec38 = stream.readCompressedVector(ref[1], 0.001f);
            if (mask & 0x8)
                rec.vec5C = stream.readCompressedVector(ref[2], 0.001f);
        }
        *reinterpret_cast<unsigned short*>(base + 0x400) =
            static_cast<unsigned short>(cursor + 36);
    }
    else
    {
        if (mask & 0x2)
            rec.position = stream.readCompressedVector(stream.getCompressionVector(),
                                                       0.00050000002f);
#if DEDICATED && !defined(_MSC_VER)
        world::IPhysicsNode* const branchNode = physicsNodeOf(m_object);
        if (branchNode && nodeIsMobile(branchNode))
#else
        if (comp && nodeIsMobile(comp))
#endif
        {
            if (mask & 0x4)
                rec.vec38 = stream.readCompressedVector(g_zeroReference, 0.001f);
            if (io::StatePrecisionFull != precision)
            {
                if (mask & 0x8)
                    rec.vec5C = stream.readCompressedVector2(g_zeroReference, 0.0099999998f);
            }
            else
            {
                if (mask & 0x8)
                    rec.vec5C = stream.readCompressedVector(g_zeroReference, 0.001f);
            }
        }
    }

    if (mask & 0x1)
        rec.rotation = stream.readUnitQuaternion(14);

#if DEDICATED && !defined(_MSC_VER)
    world::IPhysicsNode* const compLate = comp;  
#else
    world::IPhysicsNode* const compLate = physicsNodeOf(m_object);
#endif
    if (compLate && nodeIsMobile(compLate))
    {
        if (mask & 0x4000)
            rec.vec80 = stream.readCompressedVector(g_zeroReference, 0.001f);
        if (mask & 0x4000)                            
            rec.vec8C = stream.readCompressedVector(g_zeroReference, 0.001f);
        if (mask & 0x20)
            rec.vec44 = stream.readCompressedVector(g_zeroReference, 0.000099999997f);
        if (mask & 0x40)
            rec.vec68 = stream.readCompressedVector(g_zeroReference, 0.000099999997f);
        if (mask & 0x100)
            rec.vec50 = stream.readCompressedVector(g_zeroReference, 0.000099999997f);
        if (mask & 0x200)
            rec.vec74 = stream.readCompressedVector(g_zeroReference, 0.000099999997f);
        if (mask & 0x80)
        {
            unsigned int bit = 0;
            stream.readBits(&bit, 1);
            rec.byte9C = (bit == 1);
        }
        if (mask & 0x8000)
        {
            unsigned int bit = 0;
            stream.readBits(&bit, 1);
            rec.supplyB0 = (bit == 1) ? 1 : 0;
        }
    }

    world::IArmorGLComp* const armor = armorCompOf(m_object);
    if (armor)
    {
        if (mask & 0x10)
        {
             
#if DEDICATED && !defined(_MSC_VER)
            namespace arithmetic=object_network_arithmetic;
            const int negative=arithmetic::truncated(-armor->getMaxWreckHitPoints());
            const int positive=arithmetic::truncated(armor->getMaxWreckHitPoints());
            const int lower=arithmetic::addInteger(negative,positive);
            const int maximum=arithmetic::truncated(armor->getMaxHitPoints());
            const int wreckMaximum=arithmetic::truncated(armor->getMaxWreckHitPoints());
            const int upper=arithmetic::addInteger(maximum,wreckMaximum);
#else
            const int lower = static_cast<int>(-armor->getMaxWreckHitPoints())
                + static_cast<int>(armor->getMaxWreckHitPoints());
            const int upper = static_cast<int>(armor->getMaxHitPoints())
                + static_cast<int>(armor->getMaxWreckHitPoints());
#endif
#if DEDICATED && !defined(_MSC_VER)
            const unsigned int span = static_cast<unsigned int>(upper) - static_cast<unsigned int>(lower);
#else
            const unsigned int span = static_cast<unsigned int>(upper - lower);
#endif
#if DEDICATED && !defined(_MSC_VER)
            const unsigned bits=arithmetic::rangeBits(span);
#else
            unsigned int bits = 0;
            if (span != 0xFFFFFFFFu)
            {
                do
                    ++bits;
                while (span + 1 > (1u << (bits & 31u)) - 1u);
            }
#endif
            unsigned int q = 0;
            stream.readBits(&q, bits);
#if DEDICATED && !defined(_MSC_VER)
            const int wreck=arithmetic::truncated(armor->getMaxWreckHitPoints());
            rec.hitPoints=arithmetic::subtractInteger(arithmetic::addInteger(static_cast<int>(q),lower),wreck);
#else
            rec.hitPoints = static_cast<int>(q) + lower
                - static_cast<int>(armor->getMaxWreckHitPoints());
#endif
        }
    }

    if (mask & 0x400)
    {
        unsigned int state = 0;
        stream.readBits(&state, 2);
        rec.replicationState = static_cast<unsigned char>(state);
    }

    world::IPlayerControlObject* pco = 0;
    for (world::IObject* o = m_object; o; o = o->getParent())
    {
        pco = static_cast<world::IPlayerControlObject*>(
                  o->queryInterface(world::IID_IPlayerControlObject));
        if (pco)
            break;
    }
    const bool isParachute = pco
        && world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
               == world::CID_ParachuteTemplate;
    if (pco)
    {
        if (isParachute)
        {
            if (mask & 0x2000)
            {
                unsigned int value = 0;
                stream.readBits(&value, bitsToHold(8));                           
                rec.parachuteAC = static_cast<int>(value);
            }
        }
        else
        {
            static const unsigned int slotBits[3] = { 0x800u, 0x1000u, 0x20000u };
            for (int slot = 0; slot < 3; ++slot)
            {
                if (mask & slotBits[slot])
                {
                    unsigned int value = 0;
                    stream.readBits(&value, bitsToHold(9));                       
                    rec.weaponIndex[slot] = static_cast<int>(value) - 1;
                }
            }
            if (mask & 0x10000)
            {
                unsigned int value = 0;
                stream.readBits(&value, bitsToHold(16));                          
                rec.pcoB4 = static_cast<int>(value);
            }
            if (mask & 0x40000)
            {
                unsigned int bit = 0;
                stream.readBits(&bit, 1);
                rec.isDucking = (bit == 1) ? 1 : 0;
            }
        }
    }

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/SimpleObjectNetworkable.cpp", 523,
              __FUNCTION__)
            << formatString("error reading data");
        stream.clearError();
        return;
    }
    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);

     
    if (isParachute)
    {
        if ((mask & 0x2000)
            && world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                   == world::CID_ParachuteTemplate)
        {
            static_cast<world::Parachute*>(m_object)->setTriggerMessage(rec.parachuteAC);
        }
    }
    else
    {
        static const unsigned int slotBits[3] = { 0x800u, 0x1000u, 0x20000u };
        for (int slot = 0; slot < 3; ++slot)
        {
            if ((mask & slotBits[slot]) && pco && rec.weaponIndex[slot] != -1)
            {
                const std::vector<world::IObject*>& weapons =
                    *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(slot));
                 
                if (rec.weaponIndex[slot] < static_cast<int>(weapons.size()))
#if DEDICATED && !defined(_MSC_VER)
                {
                     
                    const __typeof__(*static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(slot))) &currentWeapons = *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(slot));
                    pco->setActiveWeapon(currentWeapons[rec.weaponIndex[slot]],slot);
                }
#else
                    pco->setActiveWeapon(weapons[rec.weaponIndex[slot]], slot);
#endif
            }
        }
        if ((mask & 0x10000) && pco)
            pco->setAmmoStatus(rec.pcoB4);            
        if ((mask & 0x40000) && pco)
            pco->setIsDucking(rec.isDucking != 0);
    }

     
    if (roomForNextUpdate)
    {
        applyTransform(m_object, rec.rotation, rec.position);

        if (comp && nodeIsMobile(comp))
        {
#if DEDICATED && !defined(_MSC_VER)
            if (mask & 0x4) comp->setPositionalSpeed(rec.vec38);  
#else
            comp->setPositionalSpeed(rec.vec38);
#endif
            if (mask & 0x20)
                comp->setPositionalAcceleration(rec.vec44);           
            if (mask & 0x8)
                comp->setRotationalSpeed(rec.vec5C);                  
            if (mask & 0x40)
                comp->setRotationalAcceleration(rec.vec68);           
            if (mask & 0x100)
                comp->setPositionalFriction(rec.vec50);               
            if (mask & 0x200)
                comp->setRotationalFriction(rec.vec74);               
            if (mask & 0x4000)
            {
                comp->setLocalLinearSpeed(rec.vec80);                 
                comp->setLocalAngularSpeed(rec.vec8C);                
            }
            if ((mask & 0x80) && !m_isInNetwork)      
            {
                if (rec.byte9C)
                    comp->setSleepiness(-1);                          
                else
                    comp->setIsAwake();                               
            }
        }
        m_dword10 = -1;                               
    }

     
    if (armor)
    {
        if (mask & 0x10)
#if DEDICATED && !defined(_MSC_VER)
            armor->setHitPoints(((float)((rec.hitPoints))));
#else
            armor->setHitPoints(static_cast<float>(rec.hitPoints));
#endif               
    }
    if (mask & 0x400)
    {
        static_cast<world::SimpleObject*>(m_object)->m_replicationState = rec.replicationState;
    }
    if ((mask & 0x8000)
        && world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
               == world::CID_SupplyObjectTemplate)
    {
        static_cast<world::SupplyObject*>(m_object)->setSuppliesLanded(rec.supplyB0 != 0);
    }
}

 
 
 
void SimpleObjectNetworkable::predict(float now)
/* RECON: different 33:60194 */ {
    world::IPhysicsNode* const comp = physicsNodeOf(m_object);
    m_next = m_head;                                  

    if (m_forceFullUpdate)                            
        return;

    g_system->getExactTime();                         

    if (comp && nodeIsMobile(comp))
    {
        if (m_records[m_next].byte9C || m_dword0C)    
        {
            if (comp->getSleepiness() != -1)                          
                world::setSleepinessRecursive(m_object, -1);
        }
        else
        {
            comp->setIsAwake();                                       
        }
        (void)comp->getAbsolutePosition();            
    }

    int mode = static_cast<int>(m_networkableInfo->getPredictionMode());    
    if (mode == 1 && io::networkManager->getGlobalPredictionMode() == 2)
        mode = 2;                                     

    if (mode != 1)
    {
        if (mode)
            return;                                   

         
        const UPDATE& rec = m_records[m_next];
        applyTransform(m_object, rec.rotation, rec.position);
        if (comp && nodeIsMobile(comp))
        {
            Vec3 zero;
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setPositionalAcceleration(zero);                    
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalSpeed(zero);                           
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalAcceleration(zero);                    
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalFriction(zero);                        
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setPositionalFriction(zero);                        
        }
        return;
    }

     
#if DEDICATED && !defined(_MSC_VER)
    
    namespace arithmetic=object_network_arithmetic;
    const float predictTime=((float)((((now))-((static_cast<unsigned>(io::networkManager->getInterpolationTime()))))));
#else
    const float predictTime =
        now - static_cast<float>(io::networkManager->getInterpolationTime());
#endif
    m_predictTime = predictTime;                      

    UPDATE& rec = m_records[m_next];
#if DEDICATED && !defined(_MSC_VER)
    if (static_cast<unsigned>(m_count) > 1)
#else
    if (m_count > 1)
#endif
    {
        const UPDATE& prevRec = m_records[(static_cast<unsigned int>(m_next) + 3) & 3];
#if DEDICATED && !defined(_MSC_VER)
        rec.vec38=arithmetic::velocity(rec.position,prevRec.position,(((rec.time))-((prevRec.time))));
#else
        const float span = rec.time - prevRec.time;
        if (span > 0.0f)
        {
            const float perSecond = 1.0f / (span / 1000.0f);
            rec.vec38.x = (rec.position.x - prevRec.position.x) * perSecond;
            rec.vec38.y = (rec.position.y - prevRec.position.y) * perSecond;
            rec.vec38.z = (rec.position.z - prevRec.position.z) * perSecond;
        }
        else
        {
            rec.vec38.x = 0.0f; rec.vec38.y = 0.0f; rec.vec38.z = 0.0f;
        }
#endif
    }
    else
    {
        rec.vec38.x = 0.0f; rec.vec38.y = 0.0f; rec.vec38.z = 0.0f;
    }

    if (comp)
    {
        if (nodeIsMobile(comp))
            comp->setPositionalSpeed(rec.vec38);                      
        if (nodeIsMobile(comp))                        
        {
            Vec3 zero;
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setPositionalAcceleration(zero);                    
            comp->setRotationalSpeed(rec.vec5C);                      
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalAcceleration(zero);                    
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalFriction(zero);                        
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setPositionalFriction(zero);                        
        }
    }

#if DEDICATED && !defined(_MSC_VER)
    if (!(((predictTime))>((rec.time))))
#else
    if (predictTime <= rec.time)
#endif
    {
         
        unsigned int lo = 0, hi = 0;
        if (findEmbracingIndices(predictTime, &lo, &hi))
        {
            const float t0   = m_records[lo].time;
#if DEDICATED && !defined(_MSC_VER)
            const float span=(((m_records[hi].time))-((t0)));
#else
            const float span = m_records[hi].time - t0;
#endif
            if (span > 0.0 && span < 500.0)
            {
#if DEDICATED && !defined(_MSC_VER)
                const float frac=((span)>((1))) ? ((float)((((((predictTime))-((t0))))/(span)))) : 1;
#else
                const float frac = (span <= 1.0f) ? 1.0f : (predictTime - t0) / span;
#endif

                Quat blended;
                blended.x = 0.0f; blended.y = 0.0f; blended.z = 0.0f; blended.w = 1.0f;
                blended.slerp(m_records[lo].rotation, m_records[hi].rotation, frac);

                Vec3 position;
#if DEDICATED && !defined(_MSC_VER)
                position.x=arithmetic::interpolate(m_records[lo].position.x,m_records[hi].position.x,frac);
#else
                position.x = m_records[lo].position.x
                    + (m_records[hi].position.x - m_records[lo].position.x) * frac;
#endif
#if DEDICATED && !defined(_MSC_VER)
                position.y=arithmetic::interpolate(m_records[lo].position.y,m_records[hi].position.y,frac);
#else
                position.y = m_records[lo].position.y
                    + (m_records[hi].position.y - m_records[lo].position.y) * frac;
#endif
#if DEDICATED && !defined(_MSC_VER)
                position.z=arithmetic::interpolate(m_records[lo].position.z,m_records[hi].position.z,frac);
#else
                position.z = m_records[lo].position.z
                    + (m_records[hi].position.z - m_records[lo].position.z) * frac;
#endif

                applyTransform(m_object, blended, position);
                m_dword10 = 2;                        
                return;
            }
        }
         
        applyTransform(m_object, rec.rotation, rec.position);
        m_dword10 = 0;                                
        return;
    }

     
#if DEDICATED && !defined(_MSC_VER)
    const float over=(((predictTime))-((rec.time)));
    const float maxExtrap=(static_cast<unsigned>(io::networkManager->getExtrapolationTime()));
#else
    const float over      = predictTime - rec.time;
    const float maxExtrap = static_cast<float>(io::networkManager->getExtrapolationTime());
#endif
    if (maxExtrap >= over)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float elapsed=((over)>(maxExtrap)) ? maxExtrap : over;
        const Vec3 position=arithmetic::extrapolate(rec.position,rec.vec38,elapsed);
#else
        float t = over;
        if (t > maxExtrap)
            t = maxExtrap;
        t /= 1000.0f;                                 

        Vec3 position;
        position.x = rec.vec38.x * t + rec.position.x;
        position.y = rec.vec38.y * t + rec.position.y;
        position.z = rec.vec38.z * t + rec.position.z;
#endif

        applyTransform(m_object, rec.rotation, position);
        m_dword10 = 1;                                
    }
     
}

 
 
bool SimpleObjectNetworkable::findEmbracingIndices(float t, unsigned int* lo,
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

 
 
 
 
bool SimpleObjectNetworkable::getBaseLine(io::BaseLineData& baseline)
/* RECON: different 33:21862 */ {
    unsigned char* const base = reinterpret_cast<unsigned char*>(&baseline);
    unsigned short& cursor = *reinterpret_cast<unsigned short*>(base + 0x400);

    if (cursor + 0x24u > 0x200u)
        return false;

    Vec3* const out = reinterpret_cast<Vec3*>(base + cursor * 2);
    m_next = m_head;                                                              
    const UPDATE& rec = m_records[m_next];
    out[0] = rec.position;
    out[1] = rec.vec38;
    out[2] = rec.vec5C;

    cursor = static_cast<unsigned short>(cursor + 0x24);
    return true;
}

 
 
void SimpleObjectNetworkable::printInfo()
/* RECON: different 33:26301 */ {
    m_next = m_head;
}

 
io::UpdateInterval SimpleObjectNetworkable::getAverageUpdateDeltaTime() const
/* RECON: different 33:25288 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!m_count) return (0);
    return state_history_arithmetic::interval(m_records[m_head].time,m_records[m_tail].time,static_cast<unsigned>(m_count));
#else
    if (!m_count)
        return 0.0f;
    return (m_records[m_head].time - m_records[m_tail].time) / static_cast<float>(m_count);
#endif
}

 
 
unsigned int SimpleObjectNetworkable::getMinimumBitSize() const
{
    return 80;
}

 
 
 
unsigned int SimpleObjectNetworkable::getGhostStateMask() const
{
    return 0x5849Bu;
}

}  
}  
