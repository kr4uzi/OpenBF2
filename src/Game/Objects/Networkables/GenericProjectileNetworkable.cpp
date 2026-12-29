/* RECON: partial 33:2186 */ #line 1 "Game/Objects/Networkables/GenericProjectileNetworkable.cpp"
 
 
#include <iostream>
#include "Networkables.h"
#include "../../../Physics/StateHistoryArithmetic.h"
#include "../../../Physics/ObjectNetworkArithmetic.h"

 
 
 

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Projectiles/GenericProjectile.h"
#include "../Projectiles/GenericProjectileTemplate.h"
#include "../Projectiles/GrenadeTrace.h"
#include "../Projectiles/TVMissileTrace.h"
#include "../GameLogicComp/ArmorGLComp.h"
#include "../GameLogicComp/IArmorGLComp.h"             
#include "../IObjectTemplate.h"                        
#include "../ObjectLayoutAccess.h"                     
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"                  
#include "../../../Core/System.h"                      
#include "../../../Core/WeakPtr.h"                     
#include "../../../Game/Utility/Vars.h"                
#include "../../../IO/BitStream.h"
#include "../../../IO/Network/NetworkManager.h"        
#include "../../../IO/Network/NetworkableInfo.h"       
#include "../../../Physics/IPhysicsNode.h"             
#include "../../../Physics/PointPhysicsNode.h"         
#include "../../../Scene/Object/ObjectManager.h"       
#include "../../../Math/Mat4.h"
#include "../../../Math/Quat.h"
#include "../../../Math/Vec3.h"
#include "../Fx/FxTrace.h"                            

namespace dice {
namespace hfe {

 
namespace {

float* const g_localPredictionLerpTime = Vars::getFloat("local-prediction-lerpTime", 1.0f);
float* const g_localPredictionMinDelay = Vars::getFloat("local-prediction-minDelay", 0.15f);

Vec3 projectileStatsColour()
/* RECON: unverified */ {
    Vec3 c; c.x = 0.0f; c.y = 250.0f; c.z = 0.0f;
    return c;
}

}  

 
 
 
static bool getIsAttached(world::IPhysicsNode* node, world::GenericProjectile* projectile)
/* RECON: different 33:2190 */ {
    typedef world::object_detail::LayoutAccess L;
    if (L::parent(projectile))
        return true;
    if (!node)
        return true;
    if (!node->getHasSeparatePhysicsUpdate())
        return false;
    return !node->getEnabled();
}

namespace {

 
Mat4 recordTransform(const GenericProjectileNetworkable::Record& record)
/* RECON: unverified */ {
    Mat4 m = Mat4::getIdentity();
    record.rotation.toMat(m);
    m.m[12] = record.position.x;
    m.m[13] = record.position.y;
    m.m[14] = record.position.z;
    return m;
}

 
 
void applyTransform(world::IObject* object, const Quat& rotation, Vec3 position)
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

 
 
 
void stopPhysicsNode(world::IPhysicsNode* node)
/* RECON: unverified */ {
    Vec3 zero;
    zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
    node->setPositionalSpeed(zero);                   
    zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
    node->setPositionalAcceleration(zero);            
    zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
    node->setRotationalSpeed(zero);                   
    zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
    node->setRotationalAcceleration(zero);            
    zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
    node->setRotationalFriction(zero);                
    zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
    node->setPositionalFriction(zero);                
}

 
 
 
world::IArmorGLComp* findArmor(world::IObject* start)
/* RECON: unverified */ {
    for (world::IObject* o = start; o; o = o->getParent())
        if (world::IObjectComponent* c = o->getArmorComponent())
            return static_cast<world::IArmorGLComp*>(c);
    return 0;
}

 
world::GenericProjectile* weakProjectile(void* block)
/* RECON: unverified */ {
    if (!block)
        return 0;
    return static_cast<world::GenericProjectile*>(
        static_cast<WeakPtr<world::IObject>::Ctrl*>(block)->target);
}

}  

io::RegistredNetworkStats GenericProjectileNetworkable::m_stats("GenericProjectileNetworkable",
                                                                projectileStatsColour());

 
 
IBase* GenericProjectileNetworkable::create(unsigned int iid, IBase* outer)
/* RECON: different 33:58913 */ {
    if (outer)
        return 0;
    GenericProjectileNetworkable* self = new GenericProjectileNetworkable();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (!result)
        self->release();
    return result;
}

 
GenericProjectileNetworkable::GenericProjectileNetworkable()
/* RECON: unverified */ {
    m_refCount = 1;                                   
    m_records  = 0;                                   
    m_predictTime = 0.0f;                             
}

 
GenericProjectileNetworkable::~GenericProjectileNetworkable()
{
    if (m_records)
    {
        delete[] m_records;
        m_records = 0;
    }
}

void  GenericProjectileNetworkable::addRef() { ++m_refCount; }
int   GenericProjectileNetworkable::getRef() { return m_refCount; }
int   GenericProjectileNetworkable::release()
{
    int r = m_refCount;
    --r;
    m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

 
void* GenericProjectileNetworkable::queryInterface(unsigned int iid) const
/* RECON: different 33:33793 */ {
    void* result = static_cast<io::INetworkable*>(const_cast<GenericProjectileNetworkable*>(this));
    if (iid != IID_IBase && iid != io::IID_INetworkable)
        result = iid == io::IID_INetworkableObject
            ? static_cast<io::INetworkableObject*>(const_cast<GenericProjectileNetworkable*>(this))
            : 0;
    return result;
}

 
 
#if DEDICATED && !defined(_MSC_VER)
 
#define BF2_GPN_PRIME_RECORD(record, projectile) \
    do { \
        const Mat4& rotation=L::parent(projectile)?(projectile)->getRelativeTransformation():(projectile)->getAbsoluteTransformation(); \
        (record).rotation.fromMat(rotation); \
        const Mat4& position=L::parent(projectile)?(projectile)->getRelativeTransformation():(projectile)->getAbsoluteTransformation(); \
        (record).position.x=position.m[12]; \
        (record).position.y=position.m[13]; \
        (record).position.z=position.m[14]; \
        (record).detonate=(projectile)->getDetonate(); \
        (record).field1C4=(projectile)->m_dword1C4; \
        (record).vector1CC=(projectile)->m_vector1CC; \
        (record).hasTargetNetworkable=0; \
        (record).targetNetworkableId=0; \
        world::IArmorGLComp* const armor=static_cast<world::IArmorGLComp*>(L::armorComponent(projectile)); \
        if (armor) (record).hitPointsCeil=object_network_arithmetic::ceiledHealth(armor->getHitPoints()); \
    } while (0)
#else
#define BF2_GPN_PRIME_RECORD(record, projectile)                                                   \
    do                                                                                             \
    {                                                                                              \
        const Mat4& primeTransform = L::parent(projectile)                                         \
                                         ? (projectile)->getRelativeTransformation()               \
                                         : (projectile)->getAbsoluteTransformation();              \
        (record).rotation.fromMat(primeTransform);                                                 \
        (record).position.x = primeTransform.m[12];                                                \
        (record).position.y = primeTransform.m[13];                                                \
        (record).position.z = primeTransform.m[14];                                                \
        (record).detonate = (projectile)->getDetonate() ? 1 : 0;                                   \
        (record).field1C4 = (projectile)->m_dword1C4;                                              \
        (record).vector1CC = (projectile)->m_vector1CC;                                            \
        (record).hasTargetNetworkable = 0;                                                         \
        (record).targetNetworkableId = 0;                                                          \
        world::ArmorGLComp* const primeArmor =                                                     \
            static_cast<world::ArmorGLComp*>(L::armorComponent(projectile));                       \
        if (primeArmor)                                                                            \
            (record).hitPointsCeil = static_cast<int>(std::ceil(primeArmor->getHitPoints()));      \
    } while (0)
#endif

 
 
 
 
bool GenericProjectileNetworkable::init(void* object)
/* RECON: different 33:16935 */ {
    m_object = static_cast<world::IObject*>(object);                               
    m_networkableObject =
        static_cast<io::INetworkableObject*>(queryInterface(io::IID_INetworkableObject));    

    Record* const ring = new Record[4];                                            
    for (int i = 0; i < 4; ++i)
    {
        ring[i].time = 0.0f;
        ring[i].byte04 = false;
        ring[i].position.x = 0.0f; ring[i].position.y = 0.0f; ring[i].position.z = 0.0f;
        ring[i].rotation.x = 0.0f; ring[i].rotation.y = 0.0f; ring[i].rotation.z = 0.0f;
        ring[i].rotation.w = 1.0f;                                                 
#if !(DEDICATED && !defined(_MSC_VER))
        ring[i].detonate = 0;
        ring[i].field1C4 = 0;
#endif
        ring[i].vector1CC.x = 0.0f; ring[i].vector1CC.y = 0.0f; ring[i].vector1CC.z = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
         
        ring[i].predictVelocity.x = 0.0f;
        ring[i].predictVelocity.y = 0.0f;
        ring[i].predictVelocity.z = 0.0f;
#else
        ring[i].hitPointsCeil = 0;
        ring[i].hasTargetNetworkable = 0;
        ring[i].targetNetworkableId = 0;
         
#endif
    }
    m_records = ring;                                                              
    m_predictTime = -1.0f;                                                         
    if (!ring)
        return false;

    m_next = 0;                                                                    
    {
        typedef world::object_detail::LayoutAccess L;
        world::GenericProjectile* const projectile =
            static_cast<world::GenericProjectile*>(m_object);
        BF2_GPN_PRIME_RECORD(ring[0], projectile);
    }
    return true;
}

 
 
void GenericProjectileNetworkable::reset()
/* RECON: different 33:61180 */ {
    typedef world::object_detail::LayoutAccess L;
    io::NetworkableBase::reset();
    m_next = 0;
    m_predictTime = -1.0f;
    m_records[m_next].rotation.fromMat(L::parent(m_object)
                                           ? m_object->getRelativeTransformation()
                                           : m_object->getAbsoluteTransformation());
    m_records[m_next].position = *reinterpret_cast<const Vec3*>(
        &(L::parent(m_object) ? m_object->getRelativeTransformation()
                              : m_object->getAbsoluteTransformation()).m[12]);
    m_records[m_next].detonate =
        static_cast<world::GenericProjectile*>(m_object)->getDetonate();
    m_records[m_next].field1C4 =
        static_cast<world::GenericProjectile*>(m_object)->m_dword1C4;
    m_records[m_next].vector1CC =
        static_cast<world::GenericProjectile*>(m_object)->m_vector1CC;
    m_records[m_next].hasTargetNetworkable = 0;
    m_records[m_next].targetNetworkableId = 0;
    world::IArmorGLComp* const armor =
        static_cast<world::IArmorGLComp*>(L::armorComponent(m_object));
    if (armor)
        m_records[m_next].hitPointsCeil =
            object_network_arithmetic::ceiledHealth(armor->getHitPoints());
}

 
void GenericProjectileNetworkable::setGhostActive(bool active)
{
    m_predictTime = -1.0f;                            
    m_ghostActive = active;                           
}

 
unsigned int GenericProjectileNetworkable::getMinimumBitSize() const
{
    return 20;
}

 
io::UpdateInterval GenericProjectileNetworkable::getAverageUpdateDeltaTime() const
/* RECON: different 33:40924 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (m_count == 0)
        return 0.0f;
    const float oldest = m_records[m_tail].time;
    const float newest = m_records[m_head].time;
    return (newest - oldest) / static_cast<float>(static_cast<unsigned int>(m_count));
#else
    if (m_count == 0)
        return 0.0f;
    return (m_records[m_head].time - m_records[m_tail].time) / static_cast<float>(m_count);
#endif
}

 
bool GenericProjectileNetworkable::findEmbracingIndices(float t, unsigned int* lo,
                                                        unsigned int* hi) const
{
    if (static_cast<unsigned int>(m_count) <= 1u)
        return false;
    const unsigned int tail = static_cast<unsigned int>(m_tail);
    if (m_records[tail].time > t)
        return false;
    *lo = tail;
    *hi = tail;
    for (unsigned int step = 1; step < static_cast<unsigned int>(m_count); ++step)
    {
        const unsigned int idx = (static_cast<unsigned int>(m_tail) + step) & 3;
        *hi = idx;
        if (m_records[idx].time >= t)
            return true;
        *lo = idx;
    }
    return false;
}

 
 
void GenericProjectileNetworkable::updateStateMask(unsigned int* stateMask)
/* RECON: different 33:56466 */ {
    typedef world::object_detail::LayoutAccess L;
    world::GenericProjectile* const projectile =
        static_cast<world::GenericProjectile*>(m_object);
    const float eps = 1.1920929e-7f;

    m_prev = m_head;                                        
    m_head = (m_head + 1) & 3;                              
    m_next = m_head;                                        

    Record* const rec  = &m_records[m_next];
    Record* const prev = &m_records[m_prev];

     
     
    if (L::flags(projectile) & 0x01000000u)
    {
        const Mat4& transform = L::parent(projectile)
                                    ? projectile->getRelativeTransformation()
                                    : projectile->getAbsoluteTransformation();
        rec->rotation.fromMat(transform);
        if (std::memcmp(&rec->rotation, &prev->rotation, 0x10) != 0)
            *stateMask |= 0x1;

#if DEDICATED && !defined(_MSC_VER)
        const Mat4& position=L::parent(m_object)?m_object->getRelativeTransformation():m_object->getAbsoluteTransformation();
        rec->position.x = position.m[12];
        rec->position.y = position.m[13];
        rec->position.z = position.m[14];
        const bool same=object_network_arithmetic::unchanged(rec->position,prev->position);
#else
        rec->position.x = transform.m[12];
        rec->position.y = transform.m[13];
        rec->position.z = transform.m[14];
        const bool same = std::fabs(rec->position.x - prev->position.x) <= eps
                       && std::fabs(rec->position.y - prev->position.y) <= eps
                       && std::fabs(rec->position.z - prev->position.z) <= eps;
#endif
        if (!same)
            *stateMask |= 0x2;
    }

    const bool detonate = projectile->getDetonate();
    rec->detonate = detonate ? 1 : 0;
    if (prev->detonate != rec->detonate)
        *stateMask |= 0x4;
    projectile->setDetonate(detonate);                      

    rec->hasTargetNetworkable = 0;
    if (detonate)
    {
        world::IObject* target = 0;
        if (projectile->m_targetObjectWeak)
             
             
            target = static_cast<WeakPtr<world::IObject>::Ctrl*>(
                projectile->m_targetObjectWeak)->target;
        io::INetworkable* net = 0;
        if (target)
            net = world::getRootParent(target)->getNetworkable();
        if (net)
        {
            rec->hasTargetNetworkable = 1;
            rec->targetNetworkableId = net->m_networkableId;        
        }
    }

    rec->field1C4 = projectile->m_dword1C4;
    if (rec->field1C4 != prev->field1C4)
        *stateMask |= 0x4;

    rec->vector1CC = projectile->m_vector1CC;
    {
#if DEDICATED && !defined(_MSC_VER)
        const bool same=object_network_arithmetic::unchanged(rec->vector1CC,prev->vector1CC);
#else
        const bool same = std::fabs(rec->vector1CC.x - prev->vector1CC.x) <= eps
                       && std::fabs(rec->vector1CC.y - prev->vector1CC.y) <= eps
                       && std::fabs(rec->vector1CC.z - prev->vector1CC.z) <= eps;
#endif
        if (!same)
            *stateMask |= 0x4;
    }

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(L::armorComponent(projectile));
    if (armor)
    {
#if DEDICATED && !defined(_MSC_VER)
        rec->hitPointsCeil=object_network_arithmetic::ceiledHealth(armor->getHitPoints());
#else
        rec->hitPointsCeil = static_cast<int>(std::ceil(armor->getHitPoints()));
#endif
        if (rec->hitPointsCeil != prev->hitPointsCeil)
            *stateMask |= 0x10;
    }
    if (world::tv_missile_trace::armed())
        world::tv_missile_trace::log(projectile, "snapshot",
            "launch_tick=%d mask=%u root=%u record=%u pos=%.9g,%.9g,%.9g "
            "quat=%.9g,%.9g,%.9g,%.9g",
            projectile->m_dword1BC, *stateMask, (L::flags(projectile) & 0x01000000u) ? 1u : 0u,
            static_cast<unsigned int>(m_next), rec->position.x, rec->position.y, rec->position.z,
            rec->rotation.x, rec->rotation.y, rec->rotation.z, rec->rotation.w);
}

 
 
bool GenericProjectileNetworkable::getNetUpdate(io::BitStream& stream, io::BaseLineData*  ,
                                                unsigned int stateMask, int  )
/* RECON: different 33:41153 */ {
    typedef world::object_detail::LayoutAccess L;

    m_updateStartBitPos = stream.getBitPosition();                     
    m_next = m_head;                                                   
    Record* const rec = &m_records[m_next];

    unsigned int mask = stateMask;
    stream.writeBits(&mask, 5);

    if (mask & 0x2)
    {
        if (stream.hasCompressionVector())
        {
            stream.writeCompressedVector(rec->position, stream.getCompressionVector(),
                                         0.0099999998f);
        }
        else
        {
            unsigned int selector = 0;                  
            stream.writeBits(&selector, 2);
            stream.writeBits(&rec->position.x, 32);
            stream.writeBits(&rec->position.y, 32);
            stream.writeBits(&rec->position.z, 32);
        }
    }

    if (mask & 0x1)
        stream.writeUnitQuaternion(rec->rotation, 12);

    if (mask & 0x4)
    {
        unsigned int flag = rec->detonate ? 1u : 0u;
        stream.writeBits(&flag, 1);
    }
    if (mask & 0x4)
    {
        if (rec->detonate == 1)
        {
            const int value = rec->field1C4;
            if (value < 0)
            {
                unsigned int sign = 1;
                stream.writeBits(&sign, 1);
#if DEDICATED && !defined(_MSC_VER)
                unsigned int magnitude=0u-static_cast<unsigned>(value);
#else
                unsigned int magnitude = static_cast<unsigned int>(-value);
#endif
                stream.writeBits(&magnitude, 15);
            }
            else
            {
                unsigned int sign = 0;
                stream.writeBits(&sign, 1);
                unsigned int magnitude = static_cast<unsigned int>(value);
                stream.writeBits(&magnitude, 15);
            }
            stream.writeHighCompressedVector(rec->vector1CC, Vec3::getZero(), 0.0099999998f);
            {
                unsigned int flag = rec->hasTargetNetworkable ? 1u : 0u;
                stream.writeBits(&flag, 1);
            }
            if (rec->hasTargetNetworkable)
            {
                unsigned int targetId = static_cast<unsigned int>(rec->targetNetworkableId);
                stream.writeBits(&targetId, 16);
            }
        }
    }

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(L::armorComponent(m_object));
    if (armor && (mask & 0x10))
    {
         
#if DEDICATED && !defined(_MSC_VER)
        namespace a=object_network_arithmetic;
        const int wreck=a::truncated(armor->getMaxWreckHitPoints());
        const int value=a::addInteger(rec->hitPointsCeil,wreck);
        const int negative=a::truncated(-armor->getMaxWreckHitPoints());
        const int positive=a::truncated(armor->getMaxWreckHitPoints());
        const int lower=a::addInteger(negative,positive);
        const int maximum=a::truncated(armor->getMaxHitPoints());
        const int wreckMaximum=a::truncated(armor->getMaxWreckHitPoints());
        const int upper=a::addInteger(maximum,wreckMaximum);
        if (static_cast<unsigned>(value)>=static_cast<unsigned>(lower)&&static_cast<unsigned>(value)<=static_cast<unsigned>(upper))
#else
        const int value = rec->hitPointsCeil + static_cast<int>(armor->getMaxWreckHitPoints());
        const int lower = static_cast<int>(-armor->getMaxWreckHitPoints())
                        + static_cast<int>( armor->getMaxWreckHitPoints());
        const int upper = static_cast<int>( armor->getMaxHitPoints())
                        + static_cast<int>( armor->getMaxWreckHitPoints());
        if (value >= lower && value <= upper)
#endif
        {
#if DEDICATED && !defined(_MSC_VER)
            const unsigned int range=static_cast<unsigned>(upper)-static_cast<unsigned>(lower);
#else
            const unsigned int range = static_cast<unsigned int>(upper - lower);
#endif
#if DEDICATED && !defined(_MSC_VER)
            const unsigned bits=a::rangeBits(range);
#else
            unsigned int bits = 0;
            if (range != 0xFFFFFFFFu)
            {
                do
                    ++bits;
                while (range + 1 > (1u << (bits & 31u)) - 1);
            }
#endif
#if DEDICATED && !defined(_MSC_VER)
            unsigned int scratch=static_cast<unsigned>(value)-static_cast<unsigned>(lower);
#else
            unsigned int scratch = static_cast<unsigned int>(value - lower);
#endif
            stream.writeBits(&scratch, bits);
        }
        else
        {
            stream.setError(4);
            Debug(DEBUGTYPE_7, "IO/BitStream.inl", 59, "")
                << "(fatal error) Value out of bounds val: " << value
                << " lower " << lower << " upper: " << upper;
        }
    }

    if (stream.hasError())
    {
        stream.clearError();
        return false;
    }
    m_stats.m_writeBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    if (world::tv_missile_trace::armed())
        world::tv_missile_trace::log(m_object, "encode_candidate",
            "stream=%p mask=%u pos=%.9g,%.9g,%.9g quat=%.9g,%.9g,%.9g,%.9g "
            "bit_start=%u bit_end=%u",
            static_cast<void*>(&stream), mask, rec->position.x, rec->position.y, rec->position.z,
            rec->rotation.x, rec->rotation.y, rec->rotation.z, rec->rotation.w,
            m_updateStartBitPos, stream.getBitPosition());
    if (world::grenade_trace::armed() && world::grenade_trace::begin(m_object))
    {
        const Vec3& reference = stream.getCompressionVector();
        world::grenade_trace::log(m_object, "net_send",
            "mask=%u pos_requested=%u rot_requested=%u pos=%.9g,%.9g,%.9g "
            "quat=%.9g,%.9g,%.9g,%.9g record_time=%.9g "
            "compression=%u reference=%.9g,%.9g,%.9g bit_start=%u bit_end=%u",
            mask, (mask & 2u) ? 1u : 0u, (mask & 1u) ? 1u : 0u,
            rec->position.x, rec->position.y, rec->position.z,
            rec->rotation.x, rec->rotation.y, rec->rotation.z, rec->rotation.w,
            rec->time, stream.hasCompressionVector() ? 1u : 0u,
            reference.x, reference.y, reference.z,
            m_updateStartBitPos, stream.getBitPosition());
    }
    return true;
}

 
 
void GenericProjectileNetworkable::setNetUpdate(io::BitStream& stream, float updateTime,
                                                bool ghostActive, io::BaseLineData*  ,
                                                int  )
/* RECON: different 33:57065 */ {
    typedef world::object_detail::LayoutAccess L;
    world::GenericProjectile* const projectile =
        static_cast<world::GenericProjectile*>(m_object);
    world::IPhysicsNode* const physicsNode =
        static_cast<world::IPhysicsNode*>(L::physicsNode(projectile));

    m_updateStartBitPos = stream.getBitPosition();                     

    const bool isFullUpdate = makeRoomForNextUpdate(ghostActive);
    Record* const rec = &m_records[m_next];
    if (m_prev != m_next)
        *rec = m_records[m_prev];                                      
    rec->time = updateTime;

    unsigned int mask = 0;
    stream.readBits(&mask, 5);

    if (mask & 0x2)
        rec->position = stream.readCompressedVector(stream.getCompressionVector(), 0.0099999998f);

    if (mask & 0x1)
        rec->rotation = stream.readUnitQuaternion(12);

    if (mask & 0x4)
    {
        unsigned int flag = 0;
        stream.readBits(&flag, 1);
        rec->detonate = (flag == 1);
    }
    if ((mask & 0x4) && rec->detonate == 1)
    {
        unsigned int sign = 0;
        stream.readBits(&sign, 1);
        if (sign == 1)
        {
            unsigned int magnitude = 0;
            stream.readBits(&magnitude, 15);
            rec->field1C4 = -static_cast<int>(magnitude);
        }
        else
        {
            unsigned int magnitude = 0;
            stream.readBits(&magnitude, 15);
            rec->field1C4 = static_cast<int>(magnitude);
        }
        rec->vector1CC = stream.readHighCompressedVector(Vec3::getZero(), 0.0099999998f);
        unsigned int hasTarget = 0;
        stream.readBits(&hasTarget, 1);
        rec->hasTargetNetworkable = (hasTarget == 1);
        if (rec->hasTargetNetworkable)
        {
            unsigned int targetId = 0;
            stream.readBits(&targetId, 16);
            rec->targetNetworkableId = static_cast<int>(targetId);
        }
    }

    world::ArmorGLComp* const armor =
        static_cast<world::ArmorGLComp*>(L::armorComponent(projectile));
    if (armor && (mask & 0x10))
    {
         
#if DEDICATED && !defined(_MSC_VER)
        namespace a=object_network_arithmetic;
        const int negative=a::truncated(-armor->getMaxWreckHitPoints());
        const int positive=a::truncated(armor->getMaxWreckHitPoints());
        const int lower=a::addInteger(negative,positive);
        const int maximum=a::truncated(armor->getMaxHitPoints());
        const int wreckMaximum=a::truncated(armor->getMaxWreckHitPoints());
        const unsigned range=static_cast<unsigned>(a::addInteger(maximum,wreckMaximum))-static_cast<unsigned>(lower);
#else
        const int lower = static_cast<int>(-armor->getMaxWreckHitPoints())
                        + static_cast<int>( armor->getMaxWreckHitPoints());
        const int range = static_cast<int>( armor->getMaxHitPoints())
                        + static_cast<int>( armor->getMaxWreckHitPoints()) - lower;
#endif
#if DEDICATED && !defined(_MSC_VER)
        const unsigned bits=a::rangeBits(range);
#else
        unsigned int bits = 0;
        if (range != -1)
        {
            do
                ++bits;
            while (static_cast<unsigned int>(range) + 1 > (1u << (bits & 31u)) - 1);
        }
#endif
        unsigned int raw = 0;
        stream.readBits(&raw, bits);
#if DEDICATED && !defined(_MSC_VER)
        const int wreck=a::truncated(armor->getMaxWreckHitPoints());
        rec->hitPointsCeil=a::subtractInteger(a::addInteger(static_cast<int>(raw),lower),wreck);
#else
        rec->hitPointsCeil = static_cast<int>(raw) + lower
                           - static_cast<int>(armor->getMaxWreckHitPoints());
#endif
    }

    if (stream.hasError())
    {
         
        Debug(DEBUGTYPE_6, "Game/Objects/Networkables/GenericProjectileNetworkable.cpp", 265,
              __FUNCTION__) << formatString("error READING data");
        stream.clearError();
        return;
    }

    m_stats.m_readBits += static_cast<int>(stream.getBitPosition() - m_updateStartBitPos);
    if (world::grenade_trace::armed() && world::grenade_trace::begin(m_object))
    {
        const Vec3& reference = stream.getCompressionVector();
        world::grenade_trace::log(m_object, "net_receive",
            "mask=%u pos_requested=%u rot_requested=%u pos=%.9g,%.9g,%.9g "
            "quat=%.9g,%.9g,%.9g,%.9g record_time=%.9g full=%u "
            "compression=%u reference=%.9g,%.9g,%.9g bit_start=%u bit_end=%u",
            mask, (mask & 2u) ? 1u : 0u, (mask & 1u) ? 1u : 0u,
            rec->position.x, rec->position.y, rec->position.z,
            rec->rotation.x, rec->rotation.y, rec->rotation.z, rec->rotation.w,
            rec->time, isFullUpdate ? 1u : 0u, stream.hasCompressionVector() ? 1u : 0u,
            reference.x, reference.y, reference.z,
            m_updateStartBitPos, stream.getBitPosition());
    }

     
    if (isFullUpdate)
    {
        m_predictTime = -1.0f;                                         
        if (!getIsAttached(physicsNode, projectile))
        {
            const Mat4 transform = recordTransform(*rec);
            if (L::parent(projectile))
                projectile->setRelativeTransformation(transform);
            else
                projectile->setAbsoluteTransformation(transform);

            if (physicsNode)
            {
#if DEDICATED && !defined(_MSC_VER)
                stopPhysicsNode(physicsNode);
#else
                world::PointPhysicsNode* const node =
                    static_cast<world::PointPhysicsNode*>(physicsNode);
                Vec3 zero;
                zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
                node->setPositionalSpeed(zero);                        
                node->setPositionalAcceleration(zero);                 
                node->setRotationalSpeed(zero);                        
                node->setRotationalAcceleration(zero);                 
                node->setRotationalFriction(zero);                     
                node->setPositionalFriction(zero);                     
#endif
            }
        }
    }

    if ((mask & 0x4) && rec->detonate == 1)
    {
        if (physicsNode)
        {
            if (!getIsAttached(physicsNode, projectile))
            {
                const Mat4 transform = recordTransform(*rec);
                if (L::parent(projectile))
                    projectile->setRelativeTransformation(transform);
                else
                    projectile->setAbsoluteTransformation(transform);
            }
            projectile->m_dword1C4 = rec->field1C4;                    
            projectile->m_vector1CC = rec->vector1CC;                  
            projectile->m_tick1C8 = WorldPref::getTickCount();         

            if (rec->hasTargetNetworkable)
            {
                world::IObject* const target = io::networkManager->getObject(
                    static_cast<unsigned short>(rec->targetNetworkableId));
                if (target)
                {
                     
                    WeakPtr<world::IObject> weak = target->getWeakPtr();
                    void* const block = weak.m_ctrl;
                    if (block)
                        ++*static_cast<int*>(block);
                    void* const old = projectile->m_targetObjectWeak;
                    if (old)
                    {
                        int* refCount = static_cast<int*>(old);
                        if ((*refCount)-- == 1)
                            ::operator delete(old);
                    }
                    projectile->m_targetObjectWeak = block;
                }
            }
        }
         
        BF2_FX_TRACE("net detonate: %s tick=%u material=%d target=%d physicsNode=%d",
                     projectile->getTemplate()->getName().c_str(), WorldPref::getTickCount(),
                     rec->field1C4, rec->hasTargetNetworkable ? 1 : 0, physicsNode ? 1 : 0);
        projectile->detonate(true);                                    
    }

    if (armor && (mask & 0x10))
#if DEDICATED && !defined(_MSC_VER)
        armor->setHitPoints(((float)((rec->hitPointsCeil))));
#else
        armor->setHitPoints(static_cast<float>(rec->hitPointsCeil));
#endif
}

 
 
 
void GenericProjectileNetworkable::predict(float time)
/* RECON: different 33:19592 */ {
    typedef world::object_detail::LayoutAccess L;

    world::GenericProjectile* const projectile =
        static_cast<world::GenericProjectile*>(m_object);                           
    world::GenericProjectile* const localProjectile =
        static_cast<world::GenericProjectile*>(projectile->getLocalPredictedProjectile());
    world::IPhysicsNode* const physicsNode =
        static_cast<world::IPhysicsNode*>(L::physicsNode(projectile));
    m_next = m_head;

    if (getIsAttached(physicsNode, projectile))
    {
        if (localProjectile)
            world::objectManager->destroyObject(localProjectile);                   
        projectile->updateFlags(2u, 0);
        return;
    }

    (void)findArmor(projectile);                      

    if (m_forceFullUpdate)
        return;

    if (localProjectile)
    {
        projectile->stopEffects();
        projectile->updateFlags(0, 0x100u);
        projectile->updateFlags(0, 2u);
    }
    else
    {
        projectile->updateFlags(2u, 0);
    }

    if (localProjectile)
    {
        const float now = static_cast<float>(g_system->getExactTime());            
#if DEDICATED && !defined(_MSC_VER)
        if ((((((*g_localPredictionMinDelay))+((localProjectile->m_exactLaunchTime))))>((now))))
#else
        if (*g_localPredictionMinDelay + localProjectile->m_exactLaunchTime > now)
#endif
            return;
    }

#if DEDICATED && !defined(_MSC_VER)
    
    namespace a=object_network_arithmetic;
    const float lerpTime=((float)((((1000))*((*g_localPredictionLerpTime)))));
#else
    const float lerpTime = 1000.0f * *g_localPredictionLerpTime;                   
#endif
    if (m_predictTime < 0.0f)
    {
        m_predictTime = time;
        if (localProjectile)
        {
             
             
             
             
            WeakPtr<world::IObject> proxyWeak =
                createInterpolationProxy(localProjectile)->getWeakPtr();
            WeakPtr<world::IObject>::Ctrl* const incoming = proxyWeak.m_ctrl;
            if (incoming)
                ++incoming->refCount;
            WeakPtr<world::IObject>::Ctrl* const held =
                static_cast<WeakPtr<world::IObject>::Ctrl*>(localProjectile->m_interpolationProxyWeak);
            if (held && held->refCount-- == 1)
                ::operator delete(held);
            localProjectile->m_interpolationProxyWeak = incoming;
        }
    }
#if DEDICATED && !defined(_MSC_VER)
    const float blend=((float)((((((time))-((m_predictTime))))/((lerpTime)))));
#else
    const float blend = (time - m_predictTime) / lerpTime;
#endif

    switch (m_networkableInfo->getPredictionMode())                                 
    {
    case io::PMNone:
    {
        const Record& rec = m_records[m_next];
        applyTransform(projectile, rec.rotation, rec.position);
        if (physicsNode)                              
            stopPhysicsNode(physicsNode);
        break;
    }

    case io::PMLinear:
    {
#if DEDICATED && !defined(_MSC_VER)
        const double predictTime=((double)((((time))-((static_cast<uint64_t>(static_cast<unsigned>(io::networkManager->getInterpolationTime())))))));
#else
        const double predictTime = static_cast<double>(time)
            - static_cast<double>(
                  static_cast<unsigned int>(io::networkManager->getInterpolationTime()));    
#endif
        float deltaTime = 0.0f;

        if (physicsNode && physicsNode->getIsMobile())                              
        {
            Record& rec = m_records[m_next];
            if (static_cast<unsigned int>(m_count) > 1u)
            {
                const Record& prev = m_records[(static_cast<unsigned int>(m_next) + 3) & 3];
#if DEDICATED && !defined(_MSC_VER)
                const float span=(((rec.time))-((prev.time)));
                deltaTime=((float)(span));
                rec.predictVelocity=a::velocity(rec.position,prev.position,span);
#else
                deltaTime = rec.time - prev.time;
                if (deltaTime > 0.0f)
                {
                    const float perSecond = 1.0f / (deltaTime / 1000.0f);
                    rec.predictVelocity.x = (rec.position.x - prev.position.x) * perSecond;
                    rec.predictVelocity.y = (rec.position.y - prev.position.y) * perSecond;
                    rec.predictVelocity.z = (rec.position.z - prev.position.z) * perSecond;
                }
                else
                {
                    rec.predictVelocity.x = 0.0f;
                    rec.predictVelocity.y = 0.0f;
                    rec.predictVelocity.z = 0.0f;
                }
#endif
            }
            else
            {
                rec.predictVelocity.x = 0.0f;
                rec.predictVelocity.y = 0.0f;
                rec.predictVelocity.z = 0.0f;
            }

            physicsNode->setPositionalSpeed(rec.predictVelocity);                   
            Vec3 zero;
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            physicsNode->setPositionalAcceleration(zero);                           
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            physicsNode->setRotationalSpeed(zero);                                  
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            physicsNode->setRotationalAcceleration(zero);                           
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            physicsNode->setRotationalFriction(zero);                               
            zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
            physicsNode->setPositionalFriction(zero);                               
        }

        const Record& rec = m_records[m_next];
        if (predictTime > rec.time)
        {
             
#if DEDICATED && !defined(_MSC_VER)
            const float over=(((predictTime))-((rec.time)));
#else
            const double over = predictTime - rec.time;
#endif
            const unsigned int extrapolationTime =
                static_cast<unsigned int>(io::networkManager->getExtrapolationTime());    
#if DEDICATED && !defined(_MSC_VER)
            if ((((static_cast<uint64_t>(extrapolationTime)))>=(over)))
#else
            if (static_cast<double>(extrapolationTime) >= over)
#endif
            {
                if (deltaTime == 0.0f)
#if DEDICATED && !defined(_MSC_VER)
                    deltaTime=((float)((static_cast<uint64_t>(extrapolationTime))));
                const Vec3 position=a::extrapolateMotion(rec.position,rec.predictVelocity,((float)((predictTime))),rec.time,(deltaTime));
#else
                    deltaTime = static_cast<float>(extrapolationTime);
                const float fraction =
                    (static_cast<float>(predictTime) - rec.time) / deltaTime;
                const float span = deltaTime / 1000.0f;
                Vec3 position;
                position.x = rec.position.x + rec.predictVelocity.x * span * fraction;
                position.y = rec.position.y + rec.predictVelocity.y * span * fraction;
                position.z = rec.position.z + rec.predictVelocity.z * span * fraction;
#endif
                applyTransform(projectile, rec.rotation, position);
                break;
            }
        }
        else
        {
             
            unsigned int lo;
            unsigned int hi;
            if (deltaTime < 500.0f
                && findEmbracingIndices(static_cast<float>(predictTime), &lo, &hi))
            {
#if DEDICATED && !defined(_MSC_VER)
                const float span=(((m_records[hi].time))-((m_records[lo].time)));
                deltaTime=((float)(span));
#else
                deltaTime = m_records[hi].time - m_records[lo].time;
#endif
                if (deltaTime > 0.0f && deltaTime < 500.0f)
                {
#if DEDICATED && !defined(_MSC_VER)
                    const float fraction = (span <= 1.0f)
                        ? 1.0f
                        : (static_cast<float>(predictTime) - m_records[lo].time) / span;
#else
                    const float fraction = (deltaTime <= 1.0f)
                        ? 1.0f
                        : (static_cast<float>(predictTime) - m_records[lo].time) / deltaTime;
#endif

                    Quat rotation;
                    rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f; rotation.w = 1.0f;
                    rotation.slerp(m_records[lo].rotation, m_records[hi].rotation, fraction);

                    const Vec3& from = m_records[lo].position;
                    const Vec3& to   = m_records[hi].position;
                    Vec3 position;
#if DEDICATED && !defined(_MSC_VER)
                    position.x=a::interpolate(from.x,to.x,fraction);
                    position.y=a::interpolate(from.y,to.y,fraction);
                    position.z=a::interpolate(from.z,to.z,fraction);
#else
                    position.x = from.x + (to.x - from.x) * fraction;
                    position.y = from.y + (to.y - from.y) * fraction;
                    position.z = from.z + (to.z - from.z) * fraction;
#endif
                    applyTransform(projectile, rotation, position);
                    break;
                }
            }
        }

         
        applyTransform(projectile, rec.rotation, rec.position);
        break;
    }

    case io::PMCubic:
    case io::PMUsePhysics:
        break;
    }

    if (!localProjectile)
        return;

    if (blend < 1.0f)
    {
        Quat standInRotation;
        standInRotation.x = 0.0f; standInRotation.y = 0.0f; standInRotation.z = 0.0f;
        standInRotation.w = 1.0f;
        Vec3 proxyPosition;
        proxyPosition.x = 0.0f; proxyPosition.y = 0.0f; proxyPosition.z = 0.0f;

        Quat networkRotation;
        networkRotation.x = 0.0f; networkRotation.y = 0.0f; networkRotation.z = 0.0f;
        networkRotation.fromMat(projectile->getAbsoluteTransformation());

        Quat rotation;
        rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f; rotation.w = 1.0f;

        world::GenericProjectile* const proxy =
            weakProjectile(localProjectile->m_interpolationProxyWeak);
        if (proxy)
        {
            proxyPosition = proxy->getAbsolutePosition();                           
            standInRotation.fromMat(localProjectile->getAbsoluteTransformation());  
            proxy->stopEffects();
            proxy->setPlayedImpactEffectAtTick(WorldPref::getTickCount());
        }

        rotation.slerp(standInRotation, networkRotation, blend);

        const Vec3& networkPosition = projectile->getAbsolutePosition();
        Vec3 position;
#if DEDICATED && !defined(_MSC_VER)
        position.x=a::interpolate(proxyPosition.x,networkPosition.x,blend);
        position.y=a::interpolate(proxyPosition.y,networkPosition.y,blend);
        position.z=a::interpolate(proxyPosition.z,networkPosition.z,blend);
#else
        position.x = proxyPosition.x + (networkPosition.x - proxyPosition.x) * blend;
        position.y = proxyPosition.y + (networkPosition.y - proxyPosition.y) * blend;
        position.z = proxyPosition.z + (networkPosition.z - proxyPosition.z) * blend;
#endif

        if (world::IPhysicsNode* const node =
                static_cast<world::IPhysicsNode*>(L::physicsNode(localProjectile)))
            stopPhysicsNode(node);
        applyTransform(localProjectile, rotation, position);
    }
    else
    {
        localProjectile->setAbsoluteTransformation(projectile->getAbsoluteTransformation());
         
         
        if (weakProjectile(localProjectile->m_interpolationProxyWeak))
            world::objectManager->destroyObject(
                weakProjectile(localProjectile->m_interpolationProxyWeak));
        if (world::IPhysicsNode* const node =
                static_cast<world::IPhysicsNode*>(L::physicsNode(localProjectile)))
            stopPhysicsNode(node);
        localProjectile->setAbsoluteTransformation(projectile->getAbsoluteTransformation());
    }

     
     
    world::IArmorGLComp* const source = findArmor(projectile);
    if (!source)
        return;
    world::IArmorGLComp* const target = findArmor(localProjectile);
    target->setHitPoints(source->getHitPoints());                                   
}

 
 
static inline world::IPhysicsNode* physicsNodeOf(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<world::IPhysicsNode*>(
        world::object_detail::LayoutAccess::physicsNode(object));
}

world::GenericProjectile* GenericProjectileNetworkable::createInterpolationProxy(
    world::GenericProjectile* projectile)
/* RECON: different 33:36138 */ {
    world::GenericProjectile* const proxy =
        static_cast<world::GenericProjectile*>(projectile->getTemplate()->createObject());    
    proxy->setLocalPredict(true);                                                   
    proxy->init();                                                                  
    if (world::IPhysicsNode* proxyNode = physicsNodeOf(proxy))
        proxyNode->setIsAwake();
    proxy->setTeam(projectile->getTeam());                                          
    proxy->activate();                                                              
    proxy->stopEffects();

    world::IPhysicsNode* node = physicsNodeOf(proxy);
    world::IPhysicsNode* sourceNode = physicsNodeOf(projectile);
    if (node && sourceNode)
    {
        node->reset(true);
        node->setPositionalSpeed(sourceNode->getPositionalSpeed());
    }

    proxy->setAbsoluteTransformation(projectile->getAbsoluteTransformation());      
    proxy->updateFlags(2u, 0x402u);
    proxy->setPlayer(projectile->getPlayer());                                      
    proxy->m_byte206 = false;                                                       
    return proxy;
}

}  
}  
