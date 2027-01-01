/* RECON: partial 33:2231 */ #line 1 "Game/Objects/Networkables/SimpleObjectNetworkable.cpp"
 
 
#include <iostream>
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

 
inline world::IPhysicsNode* physicsNodeOf(world::IObject* object) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    return static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(object));
}

 
inline world::IArmorGLComp* armorCompOf(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::IArmorGLComp*>(world::object_detail::LayoutAccess::armorComponent(object));
}

inline bool nodeIsMobile(const world::IPhysicsNode* node) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    return node->getIsMobile();                       
}

 
 
inline const Mat4& snapshotTransformOf(const world::IObject* object) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    return object->getParent() ? object->getRelativeTransformation()
                               : object->getAbsoluteTransformation();
}

 
inline void setVec3(Vec3& out, const Vec3& in) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    const float x = in.x, y = in.y, z = in.z;
    float* const v = &out.x;
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

inline void setTranslationOf(Vec3& out, const Mat4& transform) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    out.set(transform.m[12], transform.m[13], transform.m[14]);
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
    : time(0.0f), byte04(false)
/* RECON: different 33:36959 */ {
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
{
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

void  SimpleObjectNetworkable::addRef() { ++m_refCount; }
int   SimpleObjectNetworkable::getRef() { return m_refCount; }
int   SimpleObjectNetworkable::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

void* SimpleObjectNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:67065 */ {
    if (iid == IID_IBase || iid == io::IID_INetworkable)
        return static_cast<io::INetworkable*>(const_cast<SimpleObjectNetworkable*>(this));
    return (iid == io::IID_INetworkableObject) ? static_cast<io::INetworkableObject*>(const_cast<SimpleObjectNetworkable*>(this)) : 0;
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
{
    io::NetworkableBase::reset();
    m_next = 0;                                                                   

    const Mat4& transform = snapshotTransformOf(m_object);
    m_records[m_next].rotation.fromMat(transform);
    setTranslationOf(m_records[m_next].position, snapshotTransformOf(m_object));

    world::IPhysicsNode* const node = physicsNodeOf(m_object);
    if (node && nodeIsMobile(node))
    {
        setVec3(m_records[m_next].vec38, node->getPositionalSpeed());
        setVec3(m_records[m_next].vec44, node->getPositionalAcceleration());
        setVec3(m_records[m_next].vec5C, node->getRotationalSpeed());
        setVec3(m_records[m_next].vec68, node->getRotationalAcceleration());
        setVec3(m_records[m_next].vec50, node->getPositionalFriction());
        setVec3(m_records[m_next].vec74, node->getRotationalFriction());

        m_records[m_next].byte9C = node->getIsSleeping();

        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                == world::CID_SupplyObjectTemplate)
        {
             
            m_records[m_next].supplyB0 = static_cast<world::SupplyObject*>(m_object)->m_suppliesLanded;
        }
    }

    world::IArmorGLComp* const armor =
        static_cast<world::IArmorGLComp*>(m_object->getArmorComponent());
    if (armor)
    {
        m_records[m_next].hitPoints =
            static_cast<int>(static_cast<float>(std::ceil(static_cast<double>(armor->getHitPoints()))));
    }

    m_records[m_next].replicationState = 0;
}



namespace {
inline world::IPlayerControlObject* findPlayerControlObject(world::IObject* object)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    while (object)
    {
        world::IPlayerControlObject* result = static_cast<world::IPlayerControlObject*>(
            object->queryInterface(world::IID_IPlayerControlObject));
        if (result)
            return result;
        object = object->getParent();
    }
    return 0;
}

inline float squaredLength(const Quat& q)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    const float* axis = &q.x;
    float sum = q.w * q.w;
    sum += *axis * *axis;
    ++axis;
    sum += *axis * *axis;
    ++axis;
    sum += *axis * *axis;
    return sum;
}

inline void normalizeRotation(Quat& q)  // [CHOSEN, not recovered] file-local helper, name chosen
/* RECON: unverified */ {
    const float length = std::sqrt(squaredLength(q));
    if (length < 1.1920929e-7f)
    {
        q.w = 1.0f;
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
    }
    else
    {
        q.w /= length;
        q.x /= length;
        q.y /= length;
        q.z /= length;
    }
}
}

void SimpleObjectNetworkable::updateStateMask(unsigned int* stateMask)
{
    if (m_object->getFlags() & 1)
        return;                                       

    m_prev = m_head;                                  
    m_head = (m_head + 1) & 3;                        
    m_next = m_head;                                  


     
    m_records[m_next].rotation.fromMat(snapshotTransformOf(m_object));
    normalizeRotation(m_records[m_next].rotation);
    if (std::memcmp(&m_records[m_next].rotation, &m_records[m_prev].rotation, sizeof(Quat)) != 0)
        *stateMask |= 0x1u;


    setTranslationOf(m_records[m_next].position, snapshotTransformOf(m_object));
    if (object_network_arithmetic::changed(
            m_records[m_next].position, m_records[m_prev].position))
        *stateMask |= 0x2u;


    world::IPhysicsNode* const node = physicsNodeOf(m_object);
    if (node && nodeIsMobile(node))
    {
        setVec3(m_records[m_next].vec38, node->getPositionalSpeed());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec38, m_records[m_prev].vec38))
            *stateMask |= 0x4u;

        setVec3(m_records[m_next].vec44, node->getPositionalAcceleration());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec44, m_records[m_prev].vec44))
            *stateMask |= 0x20u;

        setVec3(m_records[m_next].vec5C, node->getRotationalSpeed());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec5C, m_records[m_prev].vec5C))
            *stateMask |= 0x8u;

        setVec3(m_records[m_next].vec68, node->getRotationalAcceleration());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec68, m_records[m_prev].vec68))
            *stateMask |= 0x40u;

        setVec3(m_records[m_next].vec50, node->getPositionalFriction());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec50, m_records[m_prev].vec50))
            *stateMask |= 0x100u;

        setVec3(m_records[m_next].vec74, node->getRotationalFriction());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec74, m_records[m_prev].vec74))
            *stateMask |= 0x200u;

        setVec3(m_records[m_next].vec80, node->getLocalLinearSpeed());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec80, m_records[m_prev].vec80))
            *stateMask |= 0x4000u;

        setVec3(m_records[m_next].vec8C, node->getLocalAngularSpeed());
        if (object_network_arithmetic::changed(
                m_records[m_next].vec8C, m_records[m_prev].vec8C))
            *stateMask |= 0x4000u;

        m_records[m_next].byte9C = node->getIsSleeping();
        if (m_records[m_next].byte9C != m_records[m_prev].byte9C)
            *stateMask |= 0x80u;

        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                == world::CID_SupplyObjectTemplate)
        {
             
            m_records[m_next].supplyB0 = static_cast<world::SupplyObject*>(m_object)->m_suppliesLanded;
            if (m_records[m_next].supplyB0 != m_records[m_prev].supplyB0)
                *stateMask |= 0x8000u;
        }
    }


    world::IArmorGLComp* const armor =
        static_cast<world::IArmorGLComp*>(m_object->getArmorComponent());
    if (armor)
    {
        m_records[m_next].hitPoints =
            static_cast<int>(static_cast<float>(std::ceil(static_cast<double>(armor->getHitPoints()))));  // [CHOSEN, not recovered] platform split at this store removed
        if (m_records[m_next].hitPoints != m_records[m_prev].hitPoints)
            *stateMask |= 0x10u;
    }

     
    m_records[m_next].replicationState = static_cast<world::SimpleObject*>(m_object)->m_replicationState;
    if (m_records[m_next].replicationState != m_records[m_prev].replicationState)
        *stateMask |= 0x400u;

    world::IPlayerControlObject* const pco = findPlayerControlObject(m_object);
    if (pco)
    {
        if (world::object_detail::LayoutAccess::objectTemplate(m_object)->getClassID()
                != world::CID_ParachuteTemplate)
        {
            if (pco->getActiveWeapon(0))
            {
                m_records[m_next].weaponIndex[0] = getWeaponIndex(
                    *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(0)),
                    pco->getActiveWeapon(0));
                if (m_records[m_next].weaponIndex[0] != m_records[m_prev].weaponIndex[0])
                    *stateMask |= 0x800u;
            }
            else
            {
                m_records[m_next].weaponIndex[0] = -1;
                if (m_records[m_next].weaponIndex[0] != m_records[m_prev].weaponIndex[0])
                    *stateMask |= 0x800u;
            }

            if (pco->getActiveWeapon(1))
            {
                m_records[m_next].weaponIndex[1] = getWeaponIndex(
                    *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(1)),
                    pco->getActiveWeapon(1));
                if (m_records[m_next].weaponIndex[1] != m_records[m_prev].weaponIndex[1])
                    *stateMask |= 0x1000u;
            }
            else
            {
                m_records[m_next].weaponIndex[1] = -1;
                if (m_records[m_next].weaponIndex[1] != m_records[m_prev].weaponIndex[1])
                    *stateMask |= 0x1000u;
            }

            if (pco->getActiveWeapon(2))
            {
                m_records[m_next].weaponIndex[2] = getWeaponIndex(
                    *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(2)),
                    pco->getActiveWeapon(2));
                if (m_records[m_next].weaponIndex[2] != m_records[m_prev].weaponIndex[2])
                    *stateMask |= 0x20000u;
            }
            else
            {
                m_records[m_next].weaponIndex[2] = -1;
                if (m_records[m_next].weaponIndex[2] != m_records[m_prev].weaponIndex[2])
                    *stateMask |= 0x20000u;
            }

             
            m_records[m_next].pcoB4 = pco->getAmmoStatus();
            if (m_records[m_next].pcoB4 != m_records[m_prev].pcoB4)
                *stateMask |= 0x10000u;

            m_records[m_next].isDucking = pco->getIsDucking();
            if (m_records[m_next].isDucking != m_records[m_prev].isDucking)
                *stateMask |= 0x40000u;
        }
        else
        {
            world::Parachute* const parachute = static_cast<world::Parachute*>(m_object);
            m_records[m_next].parachuteAC = parachute->m_triggerMessage;
            if (m_records[m_next].parachuteAC != m_records[m_prev].parachuteAC)
                *stateMask |= 0x2000u;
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
    Vec3 position;

    if (m_forceFullUpdate)
        return;

    Vec3 absolutePosition;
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
        absolutePosition = comp->getAbsolutePosition();
    }

    int mode = static_cast<int>(m_networkableInfo->getPredictionMode());    
    if (mode == 1 && io::networkManager->getGlobalPredictionMode() == 2)
        mode = 2;                                     

    switch (mode)
    {
    case 0:
    {
        const UPDATE& rec = m_records[m_next];
        world::IObject* const object = m_object;
        const Quat& rotation = rec.rotation;
        const Vec3 recordPosition = rec.position;
        {
            Mat4 m;
            for (int i = 0; i < 4; ++i)
            {
                m.m[i * 4] = 0.0f;
                m.m[i * 4 + 1] = 0.0f;
                m.m[i * 4 + 2] = 0.0f;
                m.m[i * 4 + 3] = 0.0f;
            }
            m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f;
            rotation.toMat(m);
            m.m[12] = recordPosition.x;
            m.m[13] = recordPosition.y;
            m.m[14] = recordPosition.z;
            if (object->getParent())
                object->setRelativeTransformation(m);
            else
                object->setAbsoluteTransformation(m);
        }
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
    case 1:
        break;
    case 2:
        return;
    default:
        return;
    }

    const float predictTime = now - static_cast<float>(
        static_cast<unsigned int>(io::networkManager->getInterpolationTime()));
    m_predictTime = predictTime;                      

    if (static_cast<unsigned int>(m_count) > 1)
    {
        UPDATE& rec = m_records[m_next];
        const unsigned int previous = (static_cast<unsigned int>(m_next) + 3) & 3;
        const UPDATE& prevRec = m_records[previous];
        const float span = rec.time - prevRec.time;
        if (span > 0.0f)
        {
            const float perSecond = 1.0f / (span / 1000.0f);
            const Vec3 difference(rec.position.x - prevRec.position.x,
                                  rec.position.y - prevRec.position.y,
                                  rec.position.z - prevRec.position.z);
            const Vec3 speed(difference.x * perSecond,
                             difference.y * perSecond,
                             difference.z * perSecond);
            rec.vec38.x = speed.x;
            rec.vec38.y = speed.y;
            rec.vec38.z = speed.z;
        }
        else
        {
            rec.vec38 = Vec3(0.0f, 0.0f, 0.0f);
        }
    }
    else
    {
        m_records[m_next].vec38 = Vec3(0.0f, 0.0f, 0.0f);
    }

    if (comp)
    {
        if (nodeIsMobile(comp))
            comp->setPositionalSpeed(m_records[m_next].vec38);
        if (nodeIsMobile(comp))
        {
            Vec3 zero;
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setPositionalAcceleration(zero);
            comp->setRotationalSpeed(m_records[m_next].vec5C);
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalAcceleration(zero);                    
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setRotationalFriction(zero);                        
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            comp->setPositionalFriction(zero);                        
        }
    }

    if (!(predictTime > m_records[m_next].time))
    {
         
        unsigned int lo = 0, hi = 0;
        if (findEmbracingIndices(predictTime, &lo, &hi))
        {
            const float t0   = m_records[lo].time;
            const float span = m_records[hi].time - t0;
            if (span > 0.0 && span < 500.0)
            {
                const float frac = (span > 1.0f) ? (predictTime - t0) / span : 1.0f;

                Quat blended;
                blended.x = 0.0f; blended.y = 0.0f; blended.z = 0.0f; blended.w = 1.0f;
                blended.slerp(m_records[lo].rotation, m_records[hi].rotation, frac);

                const Vec3 difference(
                    m_records[hi].position.x - m_records[lo].position.x,
                    m_records[hi].position.y - m_records[lo].position.y,
                    m_records[hi].position.z - m_records[lo].position.z);
                const Vec3 offset(difference.x * frac,
                                  difference.y * frac,
                                  difference.z * frac);
                position.x = offset.x + m_records[lo].position.x;
                position.y = offset.y + m_records[lo].position.y;
                position.z = offset.z + m_records[lo].position.z;

                const Vec3 recordPosition = position;
                world::IObject* const object = m_object;
                Mat4 m;
                for (int i = 0; i < 4; ++i)
                {
                    m.m[i * 4] = 0.0f;
                    m.m[i * 4 + 1] = 0.0f;
                    m.m[i * 4 + 2] = 0.0f;
                    m.m[i * 4 + 3] = 0.0f;
                }
                m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f;
                blended.toMat(m);
                m.m[12] = recordPosition.x;
                m.m[13] = recordPosition.y;
                m.m[14] = recordPosition.z;
                if (object->getParent())
                    object->setRelativeTransformation(m);
                else
                    object->setAbsoluteTransformation(m);
                m_dword10 = 2;                        
                return;
            }
        }
         
        world::IObject* const object = m_object;
        const Quat& rotation = m_records[m_next].rotation;
        const Vec3 recordPosition = m_records[m_next].position;
        Mat4 m;
        for (int i = 0; i < 4; ++i)
        {
            m.m[i * 4] = 0.0f;
            m.m[i * 4 + 1] = 0.0f;
            m.m[i * 4 + 2] = 0.0f;
            m.m[i * 4 + 3] = 0.0f;
        }
        m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f;
        rotation.toMat(m);
        m.m[12] = recordPosition.x;
        m.m[13] = recordPosition.y;
        m.m[14] = recordPosition.z;
        if (object->getParent())
            object->setRelativeTransformation(m);
        else
            object->setAbsoluteTransformation(m);
        m_dword10 = 0;
        return;
    }

     
    const float over = predictTime - m_records[m_next].time;
    const float maxExtrap = static_cast<float>(
        static_cast<unsigned int>(io::networkManager->getExtrapolationTime()));
    if (maxExtrap >= over)
    {
        float t = over;
        if (t > maxExtrap)
            t = maxExtrap;
        t /= 1000.0f;

        const Vec3 offset(m_records[m_next].vec38.x * t,
                          m_records[m_next].vec38.y * t,
                          m_records[m_next].vec38.z * t);
        position.x = offset.x + m_records[m_next].position.x;
        position.y = offset.y + m_records[m_next].position.y;
        position.z = offset.z + m_records[m_next].position.z;

        const Vec3 recordPosition = position;
        world::IObject* const object = m_object;
        const Quat& rotation = m_records[m_next].rotation;
        Mat4 m;
        for (int i = 0; i < 4; ++i)
        {
            m.m[i * 4] = 0.0f;
            m.m[i * 4 + 1] = 0.0f;
            m.m[i * 4 + 2] = 0.0f;
            m.m[i * 4 + 3] = 0.0f;
        }
        m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f;
        rotation.toMat(m);
        m.m[12] = recordPosition.x;
        m.m[13] = recordPosition.y;
        m.m[14] = recordPosition.z;
        if (object->getParent())
            object->setRelativeTransformation(m);
        else
            object->setAbsoluteTransformation(m);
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

    Vec3* const out = reinterpret_cast<Vec3*>(base + cursor * 2);

    if (cursor + 0x24u > 0x200u)
        return false;

    m_next = m_head;
    out[0] = Vec3(m_records[m_next].position);
    out[1] = Vec3(m_records[m_next].vec38);
    out[2] = Vec3(m_records[m_next].vec5C);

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
    const float oldest = m_records[m_tail].time;
    const float newest = m_records[m_head].time;
    return state_history_arithmetic::interval(newest, oldest, static_cast<unsigned>(m_count));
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
