/* RECON: partial 33:3206 */ #line 1 "Animation/BoneAnimation/RagDoll.cpp"
 

#include "RagDoll.h"
#include "RagDollTemplate.h"
#include "Skeleton.h"
#include "RagDollConstraintArithmetic.h"
#include "RagDollSimulationArithmetic.h"
#include "RagDollSkeletonArithmetic.h"
#include "RagDollAxisArithmetic.h"

#include <cfloat>        
#include <cmath>         
#include <cstdio>
#include <cstdlib>       
#include <list>
#include <string>
#include <vector>

#include "../../Core/Ids.h"                         
#include "../../Game/Utility/Vars.h"                
#include "../../Game/Objects/IObject.h"
#include "../../Game/Objects/IObjectTemplate.h"
#include "../../Game/Objects/GeometryPartAccess.h"
#include "../../Game/Objects/ObjectLayoutAccess.h"  
#include "../../Scene/Object/ObjectManager.h"       
#include "../../Scene/Object/ObjectPredicator.h" // [CHOSEN, not recovered] retain existing predicator include
#include "../../Core/Debug.h" // [CHOSEN, not recovered] header for the disabled log
#include "../../Physics/ICollisionMesh.h"
#include "../../Physics/IPhysicsNode.h"
#include "../../Physics/IResponsePhysics.h"
#include "../../Physics/HeightmapCluster.h"         
#include "../../Physics/GeomUtil.h"                 
#include "../../Math/LocalBoundingBox.h"
#include "../../Physics/ResponseArithmetic.h"
#include "../../IO/BitStream.h"
#include "../../Core/IBase.h"
#include "../../Core/SmartItf.h"                  
#include "../../Core/ClassManager.h"
#include "../../GeomMisc/DebugRenderer.h"

namespace std {

// Vector elements are copied by component, like every other Vec3 copy of the rag doll.
template <>
inline void _Construct(dice::hfe::Vec3* p, const dice::hfe::Vec3& value)
/* RECON: unverified */ {
    new (static_cast<void*>(p)) dice::hfe::Vec3(value.x, value.y, value.z);
}

}

namespace {

using dice::hfe::Vars;




float* rd_maxInheritSpeed     = Vars::getFloat("ragdoll-max-inherit-speed", 40.0f);
int*   rd_netDebug             = Vars::getInt  ("ragdoll_net_debug", 0);
int*   rd_netBoneEnable        = Vars::getInt  ("ragdoll_net_boneEnable", 15);
float* rd_netInterpolate       = Vars::getFloat("ragdoll_net_interpolate", 0.1f);
float* rd_gravityOverTime      = Vars::getFloat("ragdoll_gravityOverTime", 0.5f);
float* rd_dT                   = Vars::getFloat("ragdoll_dT", 0.011111111f);
 
float* rd_slowMotion           = Vars::getFloat("ragdoll_slowMotion", 1.0f);
int*   rd_enableForce          = Vars::getInt  ("ragdoll_enableForce", 1);
int*   rd_iterations           = Vars::getInt  ("ragdoll_iterations", 2);
float* rd_clientMaxUpdateTime  = Vars::getFloat("ragdoll_clientMaxUpdateTime", 0.002f);
float* rd_sleep                = Vars::getFloat("ragdoll_sleep", 2.5f);
float* rd_sleepDelta           = Vars::getFloat("ragdoll_sleepDelta", 0.02f);
int*   rd_useObjectCollision   = Vars::getInt  ("ragdoll_useObjectCollision", 1);
int*   rd_useCapsuleCollision  = Vars::getInt  ("ragdoll_useCapsuleCollision", 1);
float* rd_completeCollRadius   = Vars::getFloat("ragdoll_completeCollRadius", 1.5f);
int*   rd_useLandCollision     = Vars::getInt  ("ragdoll_useLandCollision", 1);
int*   rd_useConstraints       = Vars::getInt  ("ragdoll_useConstraints", 1);
int*   rd_useAngularConstraints= Vars::getInt  ("ragdoll_useAngularConstraints", 1);
float* rd_expRotateForce       = Vars::getFloat("ragdoll_expRotateForce", 13.0f);
float* rd_boneSize             = Vars::getFloat("ragdoll_boneSize", 0.1f);
float* rd_kneeBoneSize         = Vars::getFloat("ragdoll_kneeBoneSize", 0.05f);
float* rd_bodyBoneSize         = Vars::getFloat("ragdoll_bodyBoneSize", 0.12f);
float* rd_collMid              = Vars::getFloat("ragdoll_collMid", 0.9999f);
float* rd_legBackAngle         = Vars::getFloat("ragdoll_legBackAngle", -0.1f);
float* rd_legForwardAngle      = Vars::getFloat("ragdoll_legForwardAngle", 10.0f);
float* rd_legForwardFactor     = Vars::getFloat("ragdoll_legForwardFactor", 0.0f);
float* rd_legPointForwardAngle = Vars::getFloat("ragdoll_legPointForwardAngle", 0.5f);
float* rd_legPointForwardFactor= Vars::getFloat("ragdoll_legPointForwardFactor", 0.01f);

}

namespace dice {


namespace hfe { namespace world { extern IBase* heightmapCluster; } }




class RagDollObjectPredicator : public hfe::world::ObjectFlagPredicator
{
public:
    explicit RagDollObjectPredicator(unsigned int flags) : hfe::world::ObjectFlagPredicator(flags) /* RECON: unverified */ {}
    virtual bool predicate(hfe::world::IObject* object);
};

bool RagDollObjectPredicator::predicate(hfe::world::IObject* object)
/* RECON: different 33:32254 */ {
    typedef hfe::world::object_detail::LayoutAccess L;

    if (!object->hasCollisionLod(2))
        return false;
    hfe::world::IResponsePhysics* const response =
        static_cast<hfe::world::IResponsePhysics*>(L::responsePhysics(object));
    if (!response)
        return false;
    if (response->getCollisionGroups() & 0x10u)
        return false;
    return (object->getFlags() & m_flags) == m_flags;
}

namespace anim {

namespace {

using hfe::Vec3;
using hfe::Mat4;


inline void normalizeShipped(Vec3& v)
/* RECON: unverified */ {
    const float len2 = v.z * v.z + v.y * v.y + v.x * v.x;
    if (fabsf(len2 - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(len2) >= FLT_EPSILON)
        {
            const float inv = 1.0f / sqrtf(len2);
            v.x *= inv;
            v.y *= inv;
            v.z *= inv;
        }
        else
        {
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = 0.0f;
        }
    }
}

inline void setVec(Vec3& v, float x, float y, float z) /* RECON: unverified */ { v.x = x; v.y = y; v.z = z; }
inline void setComponents(float* v, float x, float y, float z) /* RECON: unverified */ { v[0] = x; v[1] = y; v[2] = z; }  // [CHOSEN, not recovered] invented helper for the vector copy
inline Vec3 vecTimes(const Vec3& v, float s) /* RECON: unverified */ { return Vec3(v.x * s, v.y * s, v.z * s); }  // [CHOSEN, not recovered] invented helper for the scaled vector
inline void vecAddTo(Vec3& a, const Vec3& b) /* RECON: unverified */ { a.x += b.x; a.y += b.y; a.z += b.z; }
inline void addComponents(float* a, const Vec3& b) /* RECON: unverified */ { a[0] += b.x; a[1] += b.y; a[2] += b.z; }  // [CHOSEN, not recovered] invented helper for the vector sum
inline Vec3 vecDelta(const Vec3& a, const Vec3& b) /* RECON: unverified */ { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }  // [CHOSEN, not recovered] invented helper for the vector difference
inline void vecCopy(Vec3& a, const Vec3& b) /* RECON: unverified */ { a.x = b.x; a.y = b.y; a.z = b.z; }
inline float vecDot3(const Vec3& a, const Vec3& b) /* RECON: unverified */ { return a.x * b.x + a.y * b.y + a.z * b.z; }

 
inline float defaultBoneSize() /* RECON: unverified */ { return *rd_boneSize; }

}
std::vector<hfe::world::IObject*> RagDoll::m_objects;


 
 

template <class T>
inline T tweakValue(T* const& value)
/* RECON: unverified */ {
    return *value;
}

RagDoll::RagDoll(RagDollTemplate& templ)
    : m_byte00(false),
      m_template(&templ),
      m_forceApplied(false),
      m_awake(true),
      m_hasCollision(false),
      m_collisionTimer(2.0f * templ.m_particleCollisionCriteria2),
      m_stepAccumulator(0.0f),
      m_gravityOverTime(tweakValue(rd_gravityOverTime)),
      m_gravityTime(0.0f),
      m_updateMode(0),
      m_clientTimer(0.0f),
      m_exited(false),
      m_isClient(false),
      m_firstNetState(true),
      m_settled(false)
/* RECON: different 33:22161 33:54480 */ {
    wakeUp();
}

RagDoll::~RagDoll()
{
    m_template->removeInstance(this);
}


 
 

RagDoll::Particle::Particle()
    : m_position(0.0f, 0.0f, 0.0f),
      m_oldPosition(0.0f, 0.0f, 0.0f),
      m_acceleration(0.0f, 0.0f, 0.0f),
      m_lastMove(0.0f, 0.0f, 0.0f),
      m_netPosition(0.0f, 0.0f, 0.0f),
      m_force(0.0f, 0.0f, 0.0f),
      m_bone(-1),
      m_mass(1.0f),
      m_size(defaultBoneSize()),
      m_netControlled(false)
/* RECON: different 33:20902 33:52753 */ {
}

 
RagDoll::Particle::Particle(const Vec3& position, int bone, float mass, float size)
    : m_position(position.x, position.y, position.z),
      m_oldPosition(position.x, position.y, position.z),
      m_bone(bone),
      m_mass(mass),
      m_size(size),
      m_netControlled(false)
/* RECON: different 33:31863 33:59172 */ {
}

void RagDoll::wakeUp()
/* RECON: different 33:49093 */ {
    m_sleepTimer = *rd_sleep;
    if (!m_awake)
        m_awake = true;
}


 
 

void RagDoll::addForce(int bone, const Vec3& force)
/* RECON: different 33:27661 */ {
    if (!*rd_enableForce)
        return;
    if (m_forceApplied)
        return;
    m_forceApplied = true;
    wakeUp();

    const float x = force.x;
    const Vec3 f(x, force.y, force.z);
    Vec3 forward;

    if (bone >= 0)
    {
        const int index = m_template->findParticleIndex(bone);
        if (index >= 0)
        {
            Vec3& fo = m_particles[index].m_force;
            fo.x += x;
            fo.y += f.y;
            fo.z += f.z;
        }
    }
    else
    {
        const Vec3 ahead = getForward();
        const Vec3 back = vecTimes(ahead, *rd_expRotateForce);
        for (size_t i = 0; i < m_particles.size(); ++i)
        {
            Particle& p = m_particles[i];
            const int b = p.m_bone;
            if (b == 4 || b == 9 || b == 2 || b == 7 || b == 1 || b == 6)
            {
                Vec3& fo = p.m_force;
                fo.x -= back.x;
                fo.y -= back.y;
                fo.z -= back.z;
            }
            else
            {
                vecAddTo(p.m_force, vecTimes(f, *rd_expRotateForce));
            }
        }
    }
}

 
const RagDoll::ParticleCollision* RagDoll::getParticleCollision()
/* RECON: different 33:41074 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (!(((m_template->m_particleCollisionCriteria1))>=((0))))
#else
    if (m_template->m_particleCollisionCriteria1 < 0.0f)
#endif
        return 0;
    if (!m_hasCollision)
        return 0;
    m_hasCollision = false;
    m_collisionTimer = 0.0f;
    return &m_particleCollision;
}

void RagDoll::accumulateForces()
{
    float gravityFraction = 1.0f;
    if (m_gravityOverTime > 0.0f)
        gravityFraction = m_gravityTime / m_gravityOverTime;

    for (size_t i = 0; i < m_particles.size(); ++i)
    {
        Particle& p = m_particles[i];
        const float invMass = 1.0f / p.m_mass;
        addComponents(&p.m_acceleration.x, vecTimes(p.m_force, invMass));
        p.m_acceleration.y += m_template->m_gravity * gravityFraction;
    }
}

 
 
 
void RagDoll::addHitImpact(Particle& particle, const Vec3& normal, int material)
{
    const float impact = -vecDot3(particle.m_lastMove, normal);
    if (m_collisionTimer >= m_template->m_particleCollisionCriteria2
        && impact >= m_template->m_particleCollisionCriteria1)
    {
        if (!m_hasCollision)
        {
            m_hasCollision = true;
            m_particleCollision.m_strength = 0.0f;
        }
        if (impact > m_particleCollision.m_strength)
        {
            m_particleCollision.m_strength = impact;
            m_particleCollision.m_material = material;
        }
    }
}


 

void RagDoll::checkCapsuleConstraints()
/* RECON: different 33:67628 */ {
    const int ia = m_template->findParticleIndex(2);
    const int ib = m_template->findParticleIndex(4);
    const int ic = m_template->findParticleIndex(7);
    const int id = m_template->findParticleIndex(9);
    Vec3& a = m_particles[ia].m_position;
    Vec3& b = m_particles[ib].m_position;
    Vec3& c = m_particles[ic].m_position;
    Vec3& d = m_particles[id].m_position;

    Vec3 contact;
    setVec(contact, 0.0f, 0.0f, 0.0f);
    Vec3 normal;
    setVec(normal, 0.0f, 0.0f, 0.0f);
    float depth = 0.0f;

    if (hfe::world::capsuleVsCapsuleCollision(a, b, c, d, *rd_boneSize, contact, normal, depth))
    {
        const Vec3 p = vecTimes(vecTimes(vecTimes(normal, 0.5f), -depth), 0.5f);
        vecAddTo(a, p);
        vecAddTo(b, p);
        c.x -= p.x; c.y -= p.y; c.z -= p.z;
        d.x -= p.x; d.y -= p.y; d.z -= p.z;
    }
}


 
 

void RagDoll::verlet(float dt) // [CHOSEN, not recovered] placement for scratch registers, parameter name kept
/* RECON: different 33:40642 */ {
    for (size_t i = 0; i < m_particles.size(); ++i) // [CHOSEN, not recovered] existing unsigned loop form kept
    {
        BF_ASSERT(i < m_particles.size()); // [CHOSEN, not recovered] removed diagnostic, text guessed
        Particle& p = m_particles[i]; // [CHOSEN, not recovered] named reference for particle address
        if (m_isClient && p.m_netControlled) // [CHOSEN, not recovered] combine the two flag tests
        {
            const Vec3 cur = p.m_position; // [CHOSEN, not recovered] copy constructor for saved position
            const Vec3& net = p.m_netPosition; // [CHOSEN, not recovered] reference before interpolation factor load
            const float k = *rd_netInterpolate; // [CHOSEN, not recovered] existing global and local names
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
            setComponents(&p.m_position.x, cur.x, cur.y, cur.z); // [CHOSEN, not recovered] existing helper for three position stores
            addComponents(&p.m_position.x, vecDelta(net, p.m_position).scaledBy(k)); // [CHOSEN, not recovered] existing helpers and vector scale method
#else // [CHOSEN, not recovered] retain alternate build calculations
            p.m_position.x = (net.x - cur.x) * k + cur.x; // [CHOSEN, not recovered] preserve untested alternate calculation
            p.m_position.y = (net.y - cur.y) * k + cur.y; // [CHOSEN, not recovered] preserve untested alternate calculation
            p.m_position.z = (net.z - cur.z) * k + cur.z; // [CHOSEN, not recovered] preserve untested alternate calculation
#endif // [CHOSEN, not recovered] retain existing platform split
            setComponents(&p.m_oldPosition.x, cur.x, cur.y, cur.z); // [CHOSEN, not recovered] existing helper for ordered position stores
        }
        else
        {
            const Vec3 cur = p.m_position; // [CHOSEN, not recovered] copy constructor for saved position
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
            const float* pos = &p.m_position.x; // [CHOSEN, not recovered] component access for observed subtracts
            const float* old = &p.m_oldPosition.x; // [CHOSEN, not recovered] component access for grouped loads
            const float* acc = &p.m_acceleration.x; // [CHOSEN, not recovered] component access for grouped loads
            const Vec3 d = Vec3(pos[0] - old[0], pos[1] - old[1], pos[2] - old[2]).plus( // [CHOSEN, not recovered] construct differences before vector addition
                Vec3(acc[0] * dt, acc[1] * dt, acc[2] * dt).scaledBy(dt)); // [CHOSEN, not recovered] constructor and scale for successive products
            const float* last = &p.m_lastMove.x; // [CHOSEN, not recovered] component access for grouped loads
            addComponents(&p.m_position.x, // [CHOSEN, not recovered] existing helper for component additions
                          vecTimes(Vec3(last[0] + d.x, last[1] + d.y, last[2] + d.z), 0.5f)); // [CHOSEN, not recovered] existing helper and presumed half scale
#else // [CHOSEN, not recovered] retain alternate build calculations
            Vec3 d; // [CHOSEN, not recovered] keep alternate displacement local
            d.x = cur.x - p.m_oldPosition.x + p.m_acceleration.x * dt * dt; // [CHOSEN, not recovered] preserve untested alternate calculation
            d.y = cur.y - p.m_oldPosition.y + p.m_acceleration.y * dt * dt; // [CHOSEN, not recovered] preserve untested alternate calculation
            d.z = cur.z - p.m_oldPosition.z + p.m_acceleration.z * dt * dt; // [CHOSEN, not recovered] preserve untested alternate calculation
            p.m_position.x = cur.x + (d.x + p.m_lastMove.x) * 0.5f; // [CHOSEN, not recovered] keep alternate calculation and half scale
            p.m_position.y = cur.y + (d.y + p.m_lastMove.y) * 0.5f; // [CHOSEN, not recovered] keep alternate calculation and half scale
            p.m_position.z = cur.z + (d.z + p.m_lastMove.z) * 0.5f; // [CHOSEN, not recovered] keep alternate calculation and half scale
#endif // [CHOSEN, not recovered] retain existing platform split
            setComponents(&p.m_oldPosition.x, cur.x, cur.y, cur.z); // [CHOSEN, not recovered] existing helper for ordered position stores
            setComponents(&p.m_lastMove.x, d.x, d.y, d.z); // [CHOSEN, not recovered] existing helper for ordered displacement stores
        }
        setComponents(&m_particles[i].m_acceleration.x, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] existing helper for indexed clear
        setComponents(&m_particles[i].m_force.x, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] existing helper for indexed clear
    }
}

void RagDoll::getCollidingObjects()
/* RECON: different 33:35088 */ {
    typedef hfe::world::object_detail::LayoutAccess L; // [CHOSEN, not recovered] existing accessor for protected mesh field

    m_objects.resize(0); // [CHOSEN, not recovered] resize matches both vector paths

    const int centreIndex = m_template->findParticleIndex(6); // [CHOSEN, not recovered] local follows getCenter lookup
    if (centreIndex == -1)
    {
        using namespace hfe; // [CHOSEN, not recovered] scope for the disabled log
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Missing rag doll centre particle " << centreIndex; // [CHOSEN, not recovered] removed diagnostic, text guessed
        std::abort();
    }
    const Vec3& centre = m_particles[centreIndex].m_position; // [CHOSEN, not recovered] reference for reused particle position

    RagDollObjectPredicator predicator(0x100u); // [CHOSEN, not recovered] named local for observed vtable
    hfe::world::objectManager->getObjectsFromGrid(centre, *rd_completeCollRadius, m_objects, &predicator);

    for (std::vector<hfe::world::IObject*>::iterator it = m_objects.begin(); it != m_objects.end(); ++it) // [CHOSEN, not recovered] iterator spelling follows update
    {
        hfe::world::IObject* const object = *it; // [CHOSEN, not recovered] named object as in update
        if (!object->hasCollisionLod(2)) // [CHOSEN, not recovered] early rejection shares null store
        {
            *it = 0;
            continue; // [CHOSEN, not recovered] resume at iterator increment
        }
        hfe::world::ICollisionMesh* const mesh = static_cast<hfe::world::ICollisionMesh*>(L::collisionMesh(object)); // [CHOSEN, not recovered] existing accessor for offset 0x40
        const hfe::LocalBoundingBox* const box = mesh->getBoundingBox(2); // [CHOSEN, not recovered] named pointer for saved box
        const Mat4& abs = object->getAbsoluteTransformation(); // [CHOSEN, not recovered] named reference to first transform
        const Mat4& inv = object->getInvAbsoluteTransformation(); // [CHOSEN, not recovered] named reference to second transform
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
        Vec3 local; // [CHOSEN, not recovered] default construction for three zero stores
        const float* pos = &abs.getTranslation().x; // [CHOSEN, not recovered] component access for observed load order
        const float* point = &centre.x; // [CHOSEN, not recovered] parallel access to particle components
        const float dy = point[1] - pos[1]; // [CHOSEN, not recovered] local follows first translation load
        const float dz = point[2] - pos[2]; // [CHOSEN, not recovered] local follows second translation load
        const float dx = point[0] - pos[0]; // [CHOSEN, not recovered] local follows third translation load
        const Vec3 delta(dx, dy, dz); // [CHOSEN, not recovered] constructor for the three differences
        local.set(inv.m[0] * delta.x + inv.m[4] * delta.y + inv.m[8] * delta.z, // [CHOSEN, not recovered] set groups the three sums
                  inv.m[1] * delta.x + inv.m[5] * delta.y + inv.m[9] * delta.z, // [CHOSEN, not recovered] product order inferred from loads
                  inv.m[2] * delta.x + inv.m[6] * delta.y + inv.m[10] * delta.z); // [CHOSEN, not recovered] product order inferred from loads
#else // [CHOSEN, not recovered] retain existing alternate calculation
        const float dy = centre.y - abs.m[13]; // [CHOSEN, not recovered] preserve untested alternate build
        const float dx = centre.x - abs.m[12]; // [CHOSEN, not recovered] preserve untested alternate build
        const float dz = centre.z - abs.m[14]; // [CHOSEN, not recovered] preserve untested alternate build
        Vec3 local; // [CHOSEN, not recovered] preserve untested alternate build
        local.x = inv.m[4] * dy + inv.m[0] * dx + inv.m[8] * dz; // [CHOSEN, not recovered] preserve untested alternate build
        local.y = inv.m[5] * dy + inv.m[1] * dx + inv.m[9] * dz; // [CHOSEN, not recovered] preserve untested alternate build
        local.z = dy * inv.m[6] + dx * inv.m[2] + dz * inv.m[10]; // [CHOSEN, not recovered] preserve untested alternate build
#endif // [CHOSEN, not recovered] retain existing platform split
        if (!box->intersectSphere(local, *rd_completeCollRadius))
            *it = 0;
    }
}

static int stub_22(int*) /* RECON: stub 33:35088 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }  
void RagDoll::restoreCollidingObjects()
{
    m_objects.resize(0);
}


 
 

void RagDoll::checkCollisionConstraints()
/* RECON: different 33:62882 */ {
    typedef hfe::world::object_detail::LayoutAccess L;

    if (m_updateMode <= 1)
        checkCapsuleConstraints();

    if (*rd_useObjectCollision)
    {
        for (size_t i = 0; i < m_particles.size(); ++i)
        {
            Particle& p = m_particles[i];
            p.m_collided = false;
            if (m_updateMode > 1)
            {
                const int b = p.m_bone;
                if (b == 2 || b == 7 || b == 16 || b == 32 || b == 47)
                    continue;
            }
            if (m_isClient && p.m_netControlled)
                continue;

            const float radius = p.m_size;
            for (size_t o = 0; o < m_objects.size(); ++o)
            {
                hfe::world::IObject* const object = m_objects[o];
                if (!object)
                    continue;
                if (object->hasCollisionLod(2) != true)
                    continue;
                hfe::world::ICollisionMesh* const mesh =
                    static_cast<hfe::world::ICollisionMesh*>(L::collisionMesh(object));

#if DEDICATED && !defined(_MSC_VER)
                const constraint_arithmetic::Motion motion=constraint_arithmetic::motion(p.m_oldPosition,p.m_position,radius,false);
                const Vec3& start=motion.start;
                const Vec3& n=motion.normal;
                const Vec3& sweep=motion.sweep;
                const Vec3& rayEnd=motion.end;
#else
                Vec3 start = p.m_oldPosition;
                const Vec3 end = p.m_position;
                Vec3 dir;
                dir.x = end.x - start.x;
                dir.y = end.y - start.y;
                dir.z = end.z - start.z;
                if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z <= FLT_EPSILON)
                {
                    start.x = end.x;
                    start.y = radius * 0.5f + end.y;
                    start.z = end.z;
                    dir.x = end.x - start.x;
                    dir.y = end.y - start.y;
                    dir.z = end.z - start.z;
                }
                Vec3 n = dir;
                normalizeShipped(n);
                Vec3 sweep;                               
                sweep.x = dir.x + radius * n.x;
                sweep.y = dir.y + radius * n.y;
                sweep.z = dir.z + radius * n.z;
                Vec3 rayEnd;
                rayEnd.x = end.x + radius * n.x;
                rayEnd.y = radius * n.y + end.y;
                rayEnd.z = end.z + radius * n.z;
#endif

                Vec3 normal;
                Vec3 point;
                float planeDist = 0.0f;
                float along = 0.0f;
                int material = 0;
#if DEDICATED && !defined(_MSC_VER)
                const Mat4& inv=object->getInvAbsoluteTransformation();
                const Mat4& abs=object->getAbsoluteTransformation();
#else
                const Mat4& abs = object->getAbsoluteTransformation();
                const Mat4& inv = object->getInvAbsoluteTransformation();
#endif
                const bool hit = mesh->getDistance(2, false, abs, inv, start, sweep, normal, point,
                                                   planeDist, along, &material, 0, true, true);
#if DEDICATED && !defined(_MSC_VER)
                if (hit && (((0))>(constraint_arithmetic::dot(normal,n))))
#else
                if (hit && 0.0f > normal.y * n.y + normal.x * n.x + normal.z * n.z)
#endif
                {
                    p.m_collided = true;
#if DEDICATED && !defined(_MSC_VER)
                    p.m_position=constraint_arithmetic::collisionPosition(rayEnd,normal,along,radius,n);
#else
                    Vec3 hitPos;
                    hitPos.x = rayEnd.x - normal.x * along;
                    hitPos.y = rayEnd.y - normal.y * along;
                    hitPos.z = rayEnd.z - normal.z * along;
                    p.m_position.x = hitPos.x - radius * n.x;
                    p.m_position.y = hitPos.y - radius * n.y;
                    p.m_position.z = hitPos.z - radius * n.z;
#endif
                    p.m_oldPosition = p.m_position;
                    m_settled = true;
                    addHitImpact(p, normal, material);
                    break;                                           
                }
                if (!m_awake)
                    wakeUp();
            }
        }
    }

    if (*rd_useLandCollision)
    {
        hfe::world::IHeightmapCluster* const cluster =
            reinterpret_cast<hfe::world::IHeightmapCluster*>(hfe::world::heightmapCluster);
        for (size_t i = 0; i < m_particles.size(); ++i)
        {
            Particle& p = m_particles[i];
            if (p.m_collided)
            {
                p.m_collided = false;
                continue;
            }
            if (m_isClient && p.m_netControlled)
                continue;

            const float radius = p.m_size;
#if DEDICATED && !defined(_MSC_VER)
            const constraint_arithmetic::Motion motion=constraint_arithmetic::motion(p.m_oldPosition,p.m_position,radius,true);
            const Vec3& start=motion.start;
            const Vec3& n=motion.normal;
            const Vec3& rayEnd=motion.end;
#else
            Vec3 start = p.m_oldPosition;
            const Vec3 end = p.m_position;
            Vec3 dir;
            dir.x = end.x - start.x;
            dir.y = end.y - start.y;
            dir.z = end.z - start.z;
            if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z <= FLT_EPSILON)
            {
                start.x = end.x;
                start.y = radius * 0.5f + end.y;
                start.z = end.z;
                dir.x = end.x - start.x;
                dir.y = end.y - start.y;
                dir.z = end.z - start.z;
            }
            Vec3 n = dir;
            normalizeShipped(n);
            Vec3 rayEnd;
            rayEnd.x = end.x + radius * n.x;
            rayEnd.y = radius * n.y + end.y;
            rayEnd.z = end.z + radius * n.z;
#endif

            Vec3 hitPoint;
            float fraction = 0.0f;
            Vec3 normal;
            unsigned char material = 0;
            const bool hit = cluster->intersectRayInWorldCoords(start, rayEnd, hitPoint, fraction,
                                                                normal, material, true);
            if (hit && material != 1)
            {
#if DEDICATED && !defined(_MSC_VER)
                if ((((0))>(constraint_arithmetic::dot(n,normal))))
#else
                if (0.0f > n.y * normal.y + n.x * normal.x + n.z * normal.z)
#endif
                {
#if DEDICATED && !defined(_MSC_VER)
                    p.m_position=constraint_arithmetic::collisionPosition(rayEnd,normal,fraction,radius,n);
#else
                    Vec3 hitPos;
                    hitPos.x = rayEnd.x - normal.x * fraction;
                    hitPos.y = rayEnd.y - normal.y * fraction;
                    hitPos.z = rayEnd.z - normal.z * fraction;
                    p.m_position.x = hitPos.x - radius * n.x;
                    p.m_position.y = hitPos.y - radius * n.y;
                    p.m_position.z = hitPos.z - radius * n.z;
#endif
                    p.m_oldPosition = p.m_position;
                    m_settled = true;
                    addHitImpact(p, normal, material);
                    continue;
                }
            }

            const float waterLevel = cluster->getWaterLevelInWorldCoords(p.m_position);
#if DEDICATED && !defined(_MSC_VER)
            if (!(((waterLevel))>((p.m_position.y))))
#else
            if (waterLevel <= p.m_position.y)
#endif
                continue;
             
#if DEDICATED && !defined(_MSC_VER)
            constraint_arithmetic::waterMove(p.m_position,waterLevel);
#else
            p.m_position.y += (waterLevel - p.m_position.y) * 0.01f;
#endif
            p.m_oldPosition = p.m_position;
        }
    }

    if (m_updateMode <= 1)
        checkCollisionCapsulesAgainstObjects();
}


 

void RagDoll::checkDistanceConstraints()
/* RECON: different 33:18114 */ {
#if DEDICATED && !defined(_MSC_VER)
    using namespace constraint_arithmetic;
    __typeof__(m_template->m_distanceConstraints) &constraints = m_template->m_distanceConstraints;
    for (__typeof__(constraints.begin()) it = constraints.begin();it!=constraints.end();++it) {
        Particle& a=m_particles[it->m_a];
        Particle& b=m_particles[it->m_b];
        if (m_isClient&&a.m_netControlled&&b.m_netControlled) continue;
        const Pair p=pair(a.m_position,b.m_position);
         
        if ((((0.0001f))>=(p.length))) continue;
        const float inverseA=(((1))/((a.m_mass)));
        const float inverseB=(((1))/((b.m_mass)));
        const float f=factor(p.length,it->m_length,inverseA,inverseB);
        if (!(m_isClient&&a.m_netControlled)) move(a.m_position,p.delta,f,inverseA,false);
        if (!(m_isClient&&b.m_netControlled)) move(b.m_position,p.delta,f,inverseB,true);
    }
#else
    std::list<RagDollTemplate::Constraint>& constraints = m_template->m_distanceConstraints;
    for (std::list<RagDollTemplate::Constraint>::iterator it = constraints.begin(); it != constraints.end(); ++it)
    {
        Particle& a = m_particles[it->m_a];
        Particle& b = m_particles[it->m_b];
        if (m_isClient && a.m_netControlled && b.m_netControlled)
            continue;

        const float dx = b.m_position.x - a.m_position.x;
        const float dy = b.m_position.y - a.m_position.y;
        const float dz = b.m_position.z - a.m_position.z;
        const float len = sqrtf(dy * dy + dx * dx + dz * dz);
        if (len > 0.0001f)
        {
            const float invA = 1.0f / a.m_mass;
            const float invB = 1.0f / b.m_mass;
            const float f = (len - it->m_length) / (len * (invA + invB));
            if (!(m_isClient && a.m_netControlled))
            {
                a.m_position.x += dx * f * invA;
                a.m_position.y += dy * f * invA;
                a.m_position.z += dz * f * invA;
            }
            if (!(m_isClient && b.m_netControlled))
            {
                b.m_position.x -= dx * f * invB;
                b.m_position.y -= dy * f * invB;
                b.m_position.z -= dz * f * invB;
            }
        }
    }
#endif
}

 
 
void RagDoll::checkDistanceLessThanConstraints()
/* RECON: different 33:59072 */ {
#if DEDICATED && !defined(_MSC_VER)
    using namespace constraint_arithmetic;
    __typeof__(m_template->m_distanceLessThanConstraints) &constraints = m_template->m_distanceLessThanConstraints;
    for (__typeof__(constraints.begin()) it = constraints.begin();it!=constraints.end();++it) {
        Particle& a=m_particles[it->m_a];
        Particle& b=m_particles[it->m_b];
        if (m_isClient&&a.m_netControlled&&b.m_netControlled) continue;
        const Pair p=pair(a.m_position,b.m_position);
        if ((((0.0001f))>=(p.length))) continue;
        if (!(((it->m_minDistance))>(p.length))) continue;
        const float inverseA=(((1))/((a.m_mass)));
        const float inverseB=(((1))/((b.m_mass)));
        const float f=factor(p.length,it->m_minDistance,inverseA,inverseB);
        if (!(m_isClient&&a.m_netControlled)) move(a.m_position,p.delta,f,inverseA,false);
        if (!(m_isClient&&b.m_netControlled)) move(b.m_position,p.delta,f,inverseB,true);
    }
#else
    std::list<RagDollTemplate::DistanceLessThanConstraint>& constraints = m_template->m_distanceLessThanConstraints;
    for (std::list<RagDollTemplate::DistanceLessThanConstraint>::iterator it = constraints.begin();
         it != constraints.end(); ++it)
    {
        Particle& a = m_particles[it->m_a];
        Particle& b = m_particles[it->m_b];
        if (m_isClient && a.m_netControlled && b.m_netControlled)
            continue;

        const float dx = b.m_position.x - a.m_position.x;
        const float dy = b.m_position.y - a.m_position.y;
        const float dz = b.m_position.z - a.m_position.z;
        const float len = sqrtf(dy * dy + dx * dx + dz * dz);
        if (len > 0.0001f && it->m_minDistance > len)
        {
            const float invA = 1.0f / a.m_mass;
            const float invB = 1.0f / b.m_mass;
            const float f = (len - it->m_minDistance) / (len * (invA + invB));
            if (!(m_isClient && a.m_netControlled))
            {
                a.m_position.x += dx * f * invA;
                a.m_position.y += dy * f * invA;
                a.m_position.z += dz * f * invA;
            }
            if (!(m_isClient && b.m_netControlled))
            {
                b.m_position.x -= dx * f * invB;
                b.m_position.y -= dy * f * invB;
                b.m_position.z -= dz * f * invB;
            }
        }
    }
#endif
}

 
 
namespace {

 
 
 
void setDebugCylinderColour(void* mesh, const hfe::Vec4& colour)
/* RECON: unverified */ {
    typedef void (*SetColour)(void*, const hfe::Vec4&);
    hfe::world::geometry_part::slot<SetColour>(mesh, 0xF8, 0xFC)(mesh, colour);
}

const unsigned int kDebugCylinderTemplate = 81016u;  
const unsigned int kIDebugCylinderMesh = 80007u;    

hfe::geom::IDebugRenderer* debugRenderer()
/* RECON: unverified */ {
     
    return static_cast<hfe::geom::IDebugRenderer*>(hfe::classManager->getSingleton(std::string("DebugRenderer")));
}

 
 
 
void queueSegment(hfe::geom::IDebugRenderer* renderer, const hfe::Vec3& from, const hfe::Vec3& to,
                  const hfe::Vec4& colour, bool constraint = false)
/* RECON: unverified */ {
    hfe::Vec3 d;
    d.x = to.x - from.x;
    d.y = to.y - from.y;
    d.z = to.z - from.z;

    hfe::Mat4 transform = hfe::Mat4::getIdentity();
    hfe::Vec3 thickness;
    thickness.x = 0.002f;
    thickness.y = 0.002f;
#if DEDICATED && !defined(_MSC_VER)
     
    if (constraint) {
        
        thickness.z=((float)(constraint_arithmetic::rootAcross((((((((d.x))*((d.x))))+((((d.y))*((d.y))))))+((((d.z))*((d.z))))))));
    } else
#endif
    thickness.z = std::sqrt(d.z * d.z + d.y * d.y + d.x * d.x);
    transform.scale(thickness);

     
    hfe::Vec3 right; right.x = 1.0f; right.y = 0.0f; right.z = 0.0f;
    hfe::Vec3 up;    up.x    = 0.0f; up.y    = 1.0f; up.z    = 0.0f;
    hfe::Vec3 forward = d;
    up.makeOrthonormalBasis(forward, right);
    hfe::Mat4 basis = hfe::Mat4::getIdentity();
    basis.m[0]  = right.x;   basis.m[1]  = right.y;   basis.m[2]  = right.z;
    basis.m[4]  = up.x;      basis.m[5]  = up.y;      basis.m[6]  = up.z;
    basis.m[8]  = forward.x; basis.m[9]  = forward.y; basis.m[10] = forward.z;
#if DEDICATED && !defined(_MSC_VER)
    if (constraint) {
        
         
        basis.m[12]=((float)((((((d.x))*((0.5f))))+((from.x)))));
        basis.m[13]=((float)((((((d.y))*((0.5f))))+((from.y)))));
        basis.m[14]=((float)((((((0.5f))*((d.z))))+((from.z)))));
    } else {
#endif
    basis.m[12] = d.x * 0.5f + from.x;
    basis.m[13] = d.y * 0.5f + from.y;
    basis.m[14] = d.z * 0.5f + from.z;
#if DEDICATED && !defined(_MSC_VER)
    }
#endif

    const hfe::Mat4 scaled = transform;
    transform.mult(scaled, basis);

     
    renderer->queueGeometry(kDebugCylinderTemplate, transform, std::string(""));
    hfe::IBase* geometry = static_cast<hfe::IBase*>(renderer->acquireGeometry(kDebugCylinderTemplate));
    void* mesh = geometry->queryInterface(kIDebugCylinderMesh);
    if (mesh)
        setDebugCylinderColour(mesh, colour);
}

}  

 
 
void RagDoll::drawDebugLine(const Vec3& from, const Vec3& to, const hfe::Vec4& colour)
/* RECON: different 33:14791 */ {
    queueSegment(debugRenderer(), from, to, colour);
}


 
 
 

void RagDoll::checkAngularConstraints()
/* RECON: different 33:58960 */ {
    if (!*rd_useAngularConstraints)
        return;

#if DEDICATED && !defined(_MSC_VER)
     
     
    using namespace constraint_arithmetic;
    const float epsilon=(0.0001f);
    for (__typeof__((m_template->m_angularConstraints).begin()) ir18_6061=(m_template->m_angularConstraints).begin(), er18_6061=(m_template->m_angularConstraints).end(); ir18_6061!=er18_6061; ++ir18_6061) if (bool fr18_6061=false) {} else for (__typeof__(*ir18_6061)& constraint=*ir18_6061; !fr18_6061; fr18_6061=true) {
        Particle& a=m_particles[constraint.m_a];
        Particle& c=m_particles[constraint.m_c];
        const Pair ac=pair(a.m_position,c.m_position,0,0,0,true);
        if (((epsilon)>=(ac.length))) continue;
        const float target=(((constraint.m_distAC))<((0))) ? -constraint.m_distAC : constraint.m_distAC;
        const float low=(((constraint.m_distAC))<((0))) ? (0) : (target);
        const float high=(((constraint.m_distAC))<((0))) ? (target) : (9999);
        if (!(((low)>(ac.length)) || ((ac.length)>(high)))) continue;
        float inverseA=(((1))/((a.m_mass)));
        float inverseC=(((1))/((c.m_mass)));
        float sum=((inverseA)+(inverseC));
        const float f=((((ac.length)-((target))))/(((sum)*(ac.length))));
        if (!(m_isClient && a.m_netControlled)) move(a.m_position,ac.delta,f,inverseA,false);
        if (!(m_isClient && c.m_netControlled)) move(c.m_position,ac.delta,f,inverseC,true);

        Particle& b=m_particles[constraint.m_b];
        const Pair ab=pair(b.m_position,a.m_position,&inverseA,&inverseC,&sum);
        if (((epsilon)>=(ab.length))) continue;
        const float fab=((((ab.length)-((constraint.m_distAB))))/(((sum)*(ab.length))));
        if (!(m_isClient && b.m_netControlled)) move(b.m_position,ab.delta,fab,inverseC,false);
        if (!(m_isClient && a.m_netControlled)) move(a.m_position,ab.delta,fab,inverseA,true);

        const Pair cb=pair(c.m_position,b.m_position,&inverseC);
        if (((epsilon)>=(cb.length))) continue;
        const float fcb=factor(cb.length,constraint.m_distBC,inverseC,inverseC);
        if (!(m_isClient && c.m_netControlled)) move(c.m_position,cb.delta,fcb,inverseC,false);
        if (!(m_isClient && b.m_netControlled)) move(b.m_position,cb.delta,fcb,inverseC,true);
    }
#else
    std::list<RagDollTemplate::AngleConstraint>& constraints = m_template->m_angularConstraints;
    for (std::list<RagDollTemplate::AngleConstraint>::iterator it = constraints.begin(); it != constraints.end(); ++it)
    {
        Particle& a = m_particles[it->m_a];
        Particle& c = m_particles[it->m_c];
        Particle& b = m_particles[it->m_b];

        const float dx = c.m_position.x - a.m_position.x;
        const float dy = c.m_position.y - a.m_position.y;
        const float dz = c.m_position.z - a.m_position.z;
        const float len = sqrtf(dz * dz + dy * dy + dx * dx);
        if (len <= 0.0001f)
            continue;

        float lo, hi, target;
        if (it->m_distAC >= 0.0f)
        {
            lo = it->m_distAC;
            target = lo;
            hi = 9999.0f;
        }
        else
        {
            lo = 0.0f;
            hi = -it->m_distAC;
            target = hi;
        }
        if (!(lo > len || len > hi))
            continue;

        const float invA = 1.0f / a.m_mass;
        const float invC = 1.0f / c.m_mass;
        const float sum = invA + invC;
        const float f = (len - target) / (len * sum);
        if (!(m_isClient && a.m_netControlled))
        {
            a.m_position.x += dx * f * invA;
            a.m_position.y += dy * f * invA;
            a.m_position.z += dz * f * invA;
        }
        if (!(m_isClient && c.m_netControlled))
        {
            c.m_position.x -= dx * f * invC;
            c.m_position.y -= dy * f * invC;
            c.m_position.z -= dz * f * invC;
        }

         
        const float ex = a.m_position.x - b.m_position.x;
        const float ey = a.m_position.y - b.m_position.y;
        const float ez = a.m_position.z - b.m_position.z;
        const float len2 = sqrtf(ez * ez + ey * ey + ex * ex);
        if (len2 > 0.0001f)
        {
            const float f2 = (len2 - it->m_distAB) / (len2 * sum);
            if (!(m_isClient && b.m_netControlled))
            {
                b.m_position.x += ex * f2 * invC;
                b.m_position.y += ey * f2 * invC;
                b.m_position.z += ez * f2 * invC;
            }
            if (!(m_isClient && a.m_netControlled))
            {
                a.m_position.x -= ex * f2 * invA;
                a.m_position.y -= ey * f2 * invA;
                a.m_position.z -= ez * f2 * invA;
            }

             
            const float gx = b.m_position.x - c.m_position.x;
            const float gy = b.m_position.y - c.m_position.y;
            const float gz = b.m_position.z - c.m_position.z;
            const float len3 = sqrtf(gz * gz + gy * gy + gx * gx);
            if (0.0001f < len3)
            {
                const float f3 = (len3 - it->m_distBC) / (len3 * (invC + invC));
                if (!(m_isClient && c.m_netControlled))
                {
                    c.m_position.x += gx * f3 * invC;
                    c.m_position.y += gy * f3 * invC;
                    c.m_position.z += gz * f3 * invC;
                }
                if (!(m_isClient && b.m_netControlled))
                {
                    b.m_position.x -= gx * f3 * invC;
                    b.m_position.y -= gy * f3 * invC;
                    b.m_position.z -= gz * f3 * invC;
                }
            }
        }
    }
#endif
}


 

void RagDoll::checkLegAngularConstraints()
/* RECON: different 33:45012 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    using namespace constraint_arithmetic;
    const Vec3 forward=getForward();
    const Vec3 right=getRight();
    static const int legBones[2]={1,6};
    for (int i=0;i<2;++i) {
        const int bone=legBones[i];
        const int ia=m_template->findParticleIndex(bone);
        const int ib=m_template->findParticleIndex(bone+1);
        const int ic=m_template->findParticleIndex(bone+3);
        Particle& a=m_particles[ia];
        Particle& b=m_particles[ib];
        Particle& c=m_particles[ic];
        const Vector delta={(((b.m_position.x))-((a.m_position.x))),
            (((b.m_position.y))-((a.m_position.y))),(((b.m_position.z))-((a.m_position.z)))};
        const Vector cross={(((((right.y))*(delta.z)))-((((right.z))*(delta.y)))),
            (((((right.z))*(delta.x)))-(((delta.z)*((right.x))))),
            (((((right.x))*(delta.y)))-((((right.y))*(delta.x))))};
        const Vec3 side=normalised(cross,false);
        const Vec3 leg=normalised(delta,true);
        const float dot=(((((((forward.y))*((leg.y))))+((((forward.x))*((leg.x))))))+((((forward.z))*((leg.z)))));
        float correction=(0);
        const float factor=(*rd_legForwardFactor);
        if (factor!=(0)) {
            if ((((*rd_legBackAngle))>(dot))) correction=(((((*rd_legBackAngle))-(dot)))*(factor));
            else if (((dot)>((*rd_legForwardAngle)))) correction=(((((*rd_legForwardAngle))-(dot)))*(factor));
        }
        if (correction!=(0)) legMove(a.m_position,b.m_position,side,correction,true);
        if (*rd_legPointForwardFactor!=0.0f) {
            const Vector shinDelta={(((c.m_position.x))-((b.m_position.x))),
                (((c.m_position.y))-((b.m_position.y))),(((c.m_position.z))-((b.m_position.z)))};
            const Vec3 shin=normalised(shinDelta,false);
            const float dot2=-(((((((shin.y))*((side.y))))+((((shin.x))*((side.x))))))+((((shin.z))*((side.z)))));
            if ((((*rd_legPointForwardAngle))>(dot2))) {
                const float k=(((((*rd_legPointForwardAngle))-(dot2)))*((*rd_legPointForwardFactor)));
                legMove(b.m_position,c.m_position,side,k,false);
            }
        }
    }
#else
    static const int leg[2] = { 1, 6 };

    const Vec3 forward = getForward();
    const Vec3 right = getRight();

    for (int i = 0; i < 2; ++i)
    {
        const int bone = leg[i];
        Particle& a = m_particles[m_template->findParticleIndex(bone)];
        Particle& b = m_particles[m_template->findParticleIndex(bone + 1)];
        Particle& c = m_particles[m_template->findParticleIndex(bone + 3)];

        const float lx = b.m_position.x - a.m_position.x;
        const float ly = b.m_position.y - a.m_position.y;
        const float lz = b.m_position.z - a.m_position.z;

        Vec3 side;                                           
        side.x = right.y * lz - right.z * ly;
        side.y = right.z * lx - lz * right.x;
        side.z = right.x * ly - right.y * lx;
        normalizeShipped(side);

        Vec3 legN;
        setVec(legN, lx, ly, lz);
        normalizeShipped(legN);

        const float d = forward.z * legN.z + forward.y * legN.y + forward.x * legN.x;
        const float factor = *rd_legForwardFactor;
        float correction = 0.0f;
        if (factor != 0.0f)
        {
            if (*rd_legBackAngle > d)
                correction = (*rd_legBackAngle - d) * factor;
            else if (d > *rd_legForwardAngle)
                correction = (*rd_legForwardAngle - d) * factor;
        }
        if (correction != 0.0f)
        {
            const float px = side.x * correction;
            const float py = side.y * correction;
            const float pz = side.z * correction;
            a.m_position.x -= px; a.m_position.y -= py; a.m_position.z -= pz;
            b.m_position.x += px; b.m_position.y += py; b.m_position.z += pz;
        }

        const float factor2 = *rd_legPointForwardFactor;
        if (factor2 != 0.0f)
        {
            Vec3 shin;
            shin.x = c.m_position.x - b.m_position.x;
            shin.y = c.m_position.y - b.m_position.y;
            shin.z = c.m_position.z - b.m_position.z;
            normalizeShipped(shin);
            const float d2 = -(shin.y * side.y + shin.x * side.x + shin.z * side.z);
            if (*rd_legPointForwardAngle > d2)
            {
                const float k = (*rd_legPointForwardAngle - d2) * factor2;
                const float px = side.x * k;
                const float py = side.y * k;
                const float pz = side.z * k;
                b.m_position.x += px; b.m_position.y += py; b.m_position.z += pz;
                c.m_position.x -= px; c.m_position.y -= py; c.m_position.z -= pz;
            }
        }
    }
#endif
}


 
 

void RagDoll::checkDihedralAngleConstraints()
/* RECON: different 33:52485 */ {
    if (!*rd_useAngularConstraints)
        return;

#if DEDICATED && !defined(_MSC_VER)
     
     
    using namespace constraint_arithmetic;
    const float epsilon=(0.0001f);
    for (__typeof__((m_template->m_dihedralAngleConstraints).begin()) ir14_6426=(m_template->m_dihedralAngleConstraints).begin(), er14_6426=(m_template->m_dihedralAngleConstraints).end(); ir14_6426!=er14_6426; ++ir14_6426) if (bool fr14_6426=false) {} else for (__typeof__(*ir14_6426)& constraint=*ir14_6426; !fr14_6426; fr14_6426=true) {
        Particle& a=m_particles[constraint.m_a];
        Particle& b=m_particles[constraint.m_b];
        Particle& c=m_particles[constraint.m_c];
        Particle& d=m_particles[constraint.m_d];
        const Pair w=dihedral(a.m_position,b.m_position,c.m_position,d.m_position);
        if (((epsilon)>=(w.length)) || !(((constraint.m_targetAD))>(w.length))) continue;
        const float inverseB=((float)((((1))/((b.m_mass)))));
        float inverseA=(((1))/((a.m_mass)));
        const float inverseC=((float)((((1))/((c.m_mass)))));
        float inverseD=(((1))/((d.m_mass)));
        const float f=factor(w.length,constraint.m_targetAD,inverseA,inverseD);
        if (!(m_isClient && a.m_netControlled)) move(a.m_position,w.delta,f,inverseA,false);
         
        if (!(m_isClient && c.m_netControlled)) move(d.m_position,w.delta,f,inverseD,true);

        const Pair ab=pair(b.m_position,a.m_position,&inverseA,&inverseD);
        if (((epsilon)>=(ab.length))) continue;
        const float fab=factor(ab.length,constraint.m_distAB,(inverseB),inverseA);
        if (!(m_isClient && b.m_netControlled)) move(b.m_position,ab.delta,fab,(inverseB),false);
        if (!(m_isClient && a.m_netControlled)) move(a.m_position,ab.delta,fab,inverseA,true);

        const Pair cd=pair(d.m_position,c.m_position,&inverseD,0,0,true);
        if (((epsilon)>=(cd.length))) continue;
        const float fcd=factor(cd.length,constraint.m_distCD,(inverseC),inverseD);
        if (!(m_isClient && d.m_netControlled)) move(d.m_position,cd.delta,fcd,inverseD,false);
        if (!(m_isClient && c.m_netControlled)) move(c.m_position,cd.delta,fcd,(inverseC),true);

        const Pair bc=pair(c.m_position,b.m_position);
        if (((epsilon)>=(bc.length))) continue;
        const float fbc=factor(bc.length,constraint.m_distBC,(inverseB),(inverseC));
        if (!(m_isClient && c.m_netControlled)) move(c.m_position,bc.delta,fbc,(inverseC),false);
        if (!(m_isClient && b.m_netControlled)) move(b.m_position,bc.delta,fbc,(inverseB),true);
    }
#else
    std::list<RagDollTemplate::DihedralAngleConstraint>& constraints = m_template->m_dihedralAngleConstraints;
    for (std::list<RagDollTemplate::DihedralAngleConstraint>::iterator it = constraints.begin();
         it != constraints.end(); ++it)
    {
        Particle& a = m_particles[it->m_a];
        Particle& b = m_particles[it->m_b];
        Particle& c = m_particles[it->m_c];
        Particle& d = m_particles[it->m_d];

        const float wy = d.m_position.y - c.m_position.y + b.m_position.y - a.m_position.y;
        const float wx = d.m_position.x - c.m_position.x + b.m_position.x - a.m_position.x;
        const float wz = d.m_position.z - c.m_position.z + b.m_position.z - a.m_position.z;
        const float len = sqrtf(wz * wz + wy * wy + wx * wx);
        if (len <= 0.0001f)
            continue;
        const float target = it->m_targetAD;
        if (!(target > len))
            continue;

        const float invB = 1.0f / b.m_mass;
        const float invC = 1.0f / c.m_mass;
        const float invD = 1.0f / d.m_mass;
        const float invA = 1.0f / a.m_mass;
        const float f = (len - target) / (len * (invA + invD));
        if (!(m_isClient && a.m_netControlled))
        {
            a.m_position.x += wx * f * invA;
            a.m_position.y += wy * f * invA;
            a.m_position.z += wz * f * invA;
        }
        if (!(m_isClient && d.m_netControlled))
        {
            d.m_position.x -= wx * f * invD;
            d.m_position.y -= wy * f * invD;
            d.m_position.z -= wz * f * invD;
        }

         
        const float ex = a.m_position.x - b.m_position.x;
        const float ey = a.m_position.y - b.m_position.y;
        const float ez = a.m_position.z - b.m_position.z;
        const float len1 = sqrtf(ez * ez + ey * ey + ex * ex);
        if (len1 <= 0.0001f)
            continue;
        const float f1 = (len1 - it->m_distAB) / (len1 * (invB + invA));
        if (!(m_isClient && b.m_netControlled))
        {
            b.m_position.x += ex * f1 * invB;
            b.m_position.y += ey * f1 * invB;
            b.m_position.z += ez * f1 * invB;
        }
        if (!(m_isClient && a.m_netControlled))
        {
            a.m_position.x -= ex * f1 * invA;
            a.m_position.y -= ey * f1 * invA;
            a.m_position.z -= ez * f1 * invA;
        }

         
        const float gx = c.m_position.x - d.m_position.x;
        const float gy = c.m_position.y - d.m_position.y;
        const float gz = c.m_position.z - d.m_position.z;
        const float len2 = sqrtf(gz * gz + gy * gy + gx * gx);
        if (!(0.0001f < len2))
            continue;
        const float f2 = (len2 - it->m_distCD) / (len2 * (invC + invD));
        if (!(m_isClient && d.m_netControlled))
        {
            d.m_position.x += gx * f2 * invD;
            d.m_position.y += gy * f2 * invD;
            d.m_position.z += gz * f2 * invD;
        }
        if (!(m_isClient && c.m_netControlled))
        {
            c.m_position.x -= gx * f2 * invC;
            c.m_position.y -= gy * f2 * invC;
            c.m_position.z -= gz * f2 * invC;
        }

         
        const float hx = b.m_position.x - c.m_position.x;
        const float hy = b.m_position.y - c.m_position.y;
        const float hz = b.m_position.z - c.m_position.z;
        const float len3 = sqrtf(hz * hz + hy * hy + hx * hx);
        if (!(0.0001f < len3))
            continue;
        const float f3 = (len3 - it->m_distBC) / (len3 * (invB + invC));
        if (!(m_isClient && c.m_netControlled))
        {
            c.m_position.x += hx * f3 * invC;
            c.m_position.y += hy * f3 * invC;
            c.m_position.z += hz * f3 * invC;
        }
        if (!(m_isClient && b.m_netControlled))
        {
            b.m_position.x -= hx * f3 * invB;
            b.m_position.y -= hy * f3 * invB;
            b.m_position.z -= hz * f3 * invB;
        }
    }
#endif
}


 
 

void RagDoll::satisfyConstraints()
/* RECON: different 33:66533 */ {
    std::vector<Vec3> netPositions;
    if (m_isClient)
    {
        for (size_t i = 0; i < m_particles.size(); ++i)
        {
            const Particle& p = m_particles[i];
            if (!p.m_netControlled)
                continue;
            netPositions.push_back(p.m_position);
        }
    }

    if (*rd_useObjectCollision || *rd_useCapsuleCollision)
        getCollidingObjects();

    for (int round = 0; round < *rd_iterations; ++round)
    {
        if (*rd_useConstraints)
        {
            checkAngularConstraints();
            checkDihedralAngleConstraints();
            checkLegAngularConstraints();
            checkDistanceLessThanConstraints();
            checkDistanceConstraints();
        }
        checkCollisionConstraints();

        if (m_isClient)
        {
            size_t k = 0;
            for (size_t i = 0; i < m_particles.size(); ++i)
            {
                Particle& p = m_particles[i];
                if (!p.m_netControlled)
                    continue;
                const Vec3& net = netPositions[k++];
                const float x = net.x;
                const float y = net.y;
                const float z = net.z;
                setComponents(&p.m_position.x, x, y, z);
                setComponents(&p.m_oldPosition.x, x, y, z);
            }
        }
    }

    restoreCollidingObjects();
}




void RagDoll::drawConstraints()
/* RECON: different 33:13457 */ {
    hfe::geom::IDebugRenderer* renderer = debugRenderer();
    hfe::Vec4 red;
    red.x = 1.0f; red.y = 0.0f; red.z = 0.0f; red.w = 1.0f;
    for (std::list<RagDollTemplate::Constraint>::iterator it = m_template->m_distanceConstraints.begin();
         it != m_template->m_distanceConstraints.end(); ++it)
        queueSegment(renderer, m_particles[it->m_a].m_position, m_particles[it->m_b].m_position, red, true);
}







Vec3 RagDoll::getForward()
{
    const int is = m_template->findParticleIndex(31);
    const int i1 = m_template->findParticleIndex(1);
    const int i6 = m_template->findParticleIndex(6);
    const Vec3& ps = m_particles[is].m_position;
    const Vec3 s(ps.x, ps.y, ps.z);
    const Vec3& p1 = m_particles[i1].m_position;
    const Vec3 h1(p1.x, p1.y, p1.z);
    const Vec3& p6 = m_particles[i6].m_position;
    const Vec3 h6(p6.x, p6.y, p6.z);

    const Vec3 u(h6.x - s.x, h6.y - s.y, h6.z - s.z);
    const Vec3 w(s.x - h1.x, s.y - h1.y, s.z - h1.z);

    Vec3 forward;
    forward.x = u.y * w.z - u.z * w.y;
    forward.y = u.z * w.x - w.z * u.x;
    forward.z = u.x * w.y - u.y * w.x;
    const float len = forward.x * forward.x + forward.y * forward.y + forward.z * forward.z;
    if (!(fabsf(len - 1.0f) < FLT_EPSILON))
    {
        if (fabsf(len) < FLT_EPSILON)
        {
            forward.x = 0.0f;
            forward.y = 0.0f;
            forward.z = 0.0f;
        }
        else
        {
            const float inv = 1.0f / sqrtf(len);
            forward.x *= inv;
            forward.y *= inv;
            forward.z *= inv;
        }
    }
    return forward;
}

Vec3 RagDoll::getRight()
/* RECON: different 33:61457 */ {
    const Particle& h1 = m_particles[m_template->findParticleIndex(1)];
    const Particle& h6 = m_particles[m_template->findParticleIndex(6)];
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace constraint_arithmetic;
     
    return ragdoll_axis_arithmetic::normalised((((h1.m_position.x))-((h6.m_position.x))),
        (((h1.m_position.y))-((h6.m_position.y))),(((h1.m_position.z))-((h6.m_position.z))));
#else
    Vec3 right;
    right.x = h1.m_position.x - h6.m_position.x;
    right.y = h1.m_position.y - h6.m_position.y;
    right.z = h1.m_position.z - h6.m_position.z;
    normalizeShipped(right);
    return right;
#endif
}

Vec3 RagDoll::getUp()
/* RECON: different 33:60250 */ {
    const Vec3 right = getRight();
    const Vec3 forward = getForward();
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace constraint_arithmetic;
     
    return ragdoll_axis_arithmetic::normalised((((((right.y))*((forward.z))))-((((right.z))*((forward.y))))),
        (((((right.z))*((forward.x))))-((((right.x))*((forward.z))))),
        (((((forward.y))*((right.x))))-((((forward.x))*((right.y))))));
#else
    Vec3 up;
    up.x = right.y * forward.z - right.z * forward.y;
    up.y = right.z * forward.x - forward.z * right.x;
    up.z = forward.y * right.x - forward.x * right.y;
    normalizeShipped(up);
    return up;
#endif
}


 
 

void RagDoll::reset(const Mat4& transform, const Vec3& velocity)
/* RECON: different 33:28264 */ {
    m_template->m_active = false;
    m_particles.clear();

    Vec3 inherit;
    inherit.x = velocity.x * 0.015f;
    inherit.y = velocity.y * 0.015f;
    inherit.z = velocity.z * 0.015f;

    const std::vector<Particle>& source = m_template->m_particles;
    const int mask = *rd_netBoneEnable;
    for (size_t k = 0; k < source.size(); ++k)
    {
        const int bone = source[k].m_bone;
        const Mat4& boneMat = bone < 0 ? Mat4::getIdentity() : m_skeleton->m_transforms[bone];
        const float bx = boneMat.m[12];
        const float by = boneMat.m[13];
        const float bz = boneMat.m[14];
        const float* const t = transform.m;
        Vec3 world;
#if DEDICATED && !defined(_MSC_VER)
        const __typeof__(simulation_arithmetic::worldPoint(t,Vec3(bx,by,bz))) live = simulation_arithmetic::worldPoint(t,Vec3(bx,by,bz));
        world=Vec3(((float)(live.x)),((float)(live.y)),((float)(live.z)));
#else
        world.y = t[9] * bz + t[5] * by + t[1] * bx + t[13];
        world.x = t[4] * by + t[0] * bx + t[8] * bz + t[12];
        world.z = bz * t[10] + bx * t[2] + by * t[6] + t[14];
#endif

        Particle p = source[k];
        p.m_position = world;
#if DEDICATED && !defined(_MSC_VER)
        p.m_oldPosition=Vec3(((float)(((live.x)-((inherit.x))))),
            ((float)(((live.y)-((inherit.y))))),
            ((float)(((live.z)-((inherit.z))))));
#else
        p.m_oldPosition.x = world.x - inherit.x;
        p.m_oldPosition.y = world.y - inherit.y;
        p.m_oldPosition.z = world.z - inherit.z;
#endif
        if ((bone == 1 && (mask & 1)) || (bone == 6 && (mask & 2))
            || (bone == 15 && (mask & 4)) || (bone == 31 && (mask & 8)))
            p.m_netControlled = true;
        m_particles.push_back(p);
    }
}


 
 

const Vec3& RagDoll::update(float dt)
/* RECON: different 33:36301 */ {
    typedef hfe::world::object_detail::LayoutAccess L; // [CHOSEN, not recovered] existing accessor for protected node field

    float step = *rd_dT; // [CHOSEN, not recovered] global and local names kept
    if (m_updateMode > 0)
        step = *rd_dT * 1.5f; // [CHOSEN, not recovered] constant kept, operand not named
    dt *= *rd_slowMotion; // [CHOSEN, not recovered] global name kept

    if (m_template->m_distanceConstraints.empty())
    {
        using namespace hfe; // [CHOSEN, not recovered] scope for the disabled log
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Rag doll without distance constraints " << m_updateMode; // [CHOSEN, not recovered] removed diagnostic, text guessed
        return m_position;
    }

    if (dt < 0.0f || m_exited || (m_isClient && m_firstNetState)) // [CHOSEN, not recovered] one test for the shared exit
    {
        m_position.set(&getCenter().m_position.x); // [CHOSEN, not recovered] set gives loads before stores
        return m_position;
    }

    if (m_isClient && m_awake && m_clientTimer > 0.0f) // [CHOSEN, not recovered] repeated client test form guessed
    {
        m_clientTimer -= dt;
        if (m_clientTimer <= 0.0f)
        {
            m_clientTimer = 0.0f;
            setIsClient(false);
        }
    }

    if (m_awake) // [CHOSEN, not recovered] member test instead of a local
    {
        m_stepAccumulator += dt;
        m_collisionTimer += dt;
        if (m_stepAccumulator >= step)
        {
            const int n = static_cast<int>(m_stepAccumulator / step); // [CHOSEN, not recovered] local name and cast form kept
            m_stepAccumulator -= static_cast<float>(n) * step; // [CHOSEN, not recovered] cast form kept
            for (int i = 0; i < n; ++i) // [CHOSEN, not recovered] loop form kept
            {
                if (m_gravityOverTime > 0.0f)
                {
                    m_gravityTime += step;
                    if (m_gravityTime >= m_gravityOverTime)
                        m_gravityTime = m_gravityOverTime;
                }
                accumulateForces();
                verlet(step);
                satisfyConstraints();
            }
        }

        const Vec3 centre = getCenter().m_position; // [CHOSEN, not recovered] local name kept
        if (*rd_sleep > 0.0f) // [CHOSEN, not recovered] global name kept
        {
            const Vec3 delta = vecDelta(centre, m_position); // [CHOSEN, not recovered] existing invented difference helper
            if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z > // [CHOSEN, not recovered] written out square length
                *rd_sleepDelta * *rd_sleepDelta) // [CHOSEN, not recovered] global name kept, no local
            {
                wakeUp();
            }
            else
            {
                m_sleepTimer -= dt;
                if (m_sleepTimer <= 0.0f)
                {
                    m_sleepTimer = 0.0f;
                    if (m_awake)
                        m_awake = false;
                }
            }
        }
        else
        {
            m_awake = true;
        }
        m_position.set(&centre.x); // [CHOSEN, not recovered] set gives loads before stores
    }
    else
    {
        m_stepAccumulator += dt;
        if (m_stepAccumulator >= 0.033333335f) // [CHOSEN, not recovered] constant kept, operand not named
        {
            m_stepAccumulator = 0.0f;
            getCollidingObjects();
            for (std::vector<hfe::world::IObject*>::iterator it = m_objects.begin(); // [CHOSEN, not recovered] iterator loop form kept
                 it != m_objects.end(); ++it)
            {
                hfe::world::IObject* const object = *it; // [CHOSEN, not recovered] local name kept
                if (!object)
                    continue;
                if (object->getTemplate()->getClassID() == hfe::world::CID_TriggerableTargetTemplate)
                    wakeUp();
                hfe::world::IPhysicsNode* const node =
                    static_cast<hfe::world::IPhysicsNode*>(L::physicsNode(object)); // [CHOSEN, not recovered] existing accessor for offset 0x44
                if (!node)
                    continue;
                if (node->getIsSleeping())
                    continue;
                if (!node->getIsMobile())
                    continue;
                const Vec3 speed = node->getPositionalSpeed(); // [CHOSEN, not recovered] local name kept
                if (speed.x * speed.x + speed.y * speed.y + speed.z * speed.z < 0.001f) // [CHOSEN, not recovered] constant kept, operand not named
                    continue;
                wakeUp();
            }
            restoreCollidingObjects();
        }
    }

    if (m_template->m_drawConstraints)
        drawConstraints();
    return m_position;
}


 

void RagDoll::setIsClient(bool isClient)
/* RECON: different 33:28919 */ {
    if (m_isClient == isClient)
        return;
    if (!isClient)
    {
        if (m_isClient && !m_firstNetState)
        {
            for (size_t i = 0; i < m_particles.size(); ++i)
            {
                Particle& p = m_particles[i];
                if (!p.m_netControlled)
                    continue;
                const Vec3 cur = p.m_position;
                char text[300];  // [CHOSEN, not recovered] unused buffer for stack size
                p.m_position = p.m_netPosition;
                p.m_oldPosition = cur;
                setVec(m_particles[i].m_acceleration, 0.0f, 0.0f, 0.0f);
                setVec(m_particles[i].m_force, 0.0f, 0.0f, 0.0f);
            }
            satisfyConstraints();
        }
        m_clientTimer = 0.0f;
    }
    m_isClient = isClient;
}


 
 

void RagDoll::skipCurrentState(hfe::io::BitStream* stream)
/* RECON: different 33:39609 */ {
    unsigned int payloadBits = 0;
    stream->readBits(&payloadBits, 9);
    stream->skipBits(payloadBits);
}

void RagDoll::writeCurrentState(hfe::io::BitStream* stream)
/* RECON: different 33:66952 */ {
    hfe::io::BSPosition mark;
    mark.m_unknown00 = 0;
    mark.m_unknown08 = 0;
    if (stream->m_readWriteSwitch == 1)
    {
        mark.m_readWriteSwitch = 1;
        mark.m_position = stream->getBitPosition();
    }
    else
    {
        mark.m_readWriteSwitch = stream->m_readWriteSwitch;
        mark.m_position = stream->getBitPosition();
    }
    stream->skipBits(9);
    const unsigned int start = stream->getBitPosition();

    const Vec3* reference = 0;
    for (size_t i = 0; i < m_particles.size(); ++i)
    {
        const Particle& p = m_particles[i];
        if (!p.m_netControlled)
            continue;
        if (i)
        {
            stream->writeCompressedVector2(p.m_position, *reference, 0.01f);
        }
        else
        {
            reference = &p.m_position;
            stream->writeBits(&p.m_position.x, 32);
            stream->writeBits(&p.m_position.y, 32);
            stream->writeBits(&p.m_position.z, 32);
        }
    }

    unsigned int payloadBits = stream->getBitPosition() - start;
    stream->setWritePosition(mark);
    stream->writeBits(&payloadBits, 9);
    stream->resetWritePosition();
}

void RagDoll::readCurrentState(hfe::io::BitStream* stream)
/* RECON: different 33:25738 */ {
    m_clientTimer = 0.3f;
    setIsClient(true);
    wakeUp();

    unsigned int payloadBits = 0;
    stream->readBits(&payloadBits, 9);

    const Vec3* reference = 0;
    for (size_t i = 0; i < m_particles.size(); ++i)
    {
        Particle& p = m_particles[i];
        if (!p.m_netControlled)
            continue;
        if (i)
        {
            p.m_netPosition = stream->readCompressedVector2(*reference, 0.01f);
        }
        else
        {
            Vec3 v;
            setVec(v, 0.0f, 0.0f, 0.0f);
            stream->readBits(&v.x, 32);
            stream->readBits(&v.y, 32);
            stream->readBits(&v.z, 32);
            p.m_netPosition = v;
            reference = &p.m_netPosition;
        }
        if (m_firstNetState)
            p.m_position = p.m_netPosition;
    }
    m_firstNetState = false;
}

 
RagDoll::Particle& RagDoll::getCenter()
/* RECON: different 33:20487 */ {
    const int index = m_template->findParticleIndex(6);
    if (index == -1)
        std::abort();
    return m_particles[index];
}


 

void RagDoll::applyOnSkeleton()
/* RECON: different 33:33796 */ {
    static std::vector<Vec3> localSpaceCoords;

    RagDollTemplate* const t = m_template;
    const int centreIndex = t->findParticleIndex(6);
    if (centreIndex == -1)
        std::abort();
    const Vec3 centre = m_particles[centreIndex].m_position;

    for (size_t i = 0; i < m_particles.size(); ++i)
    {
        Vec3 l;
        l.x = m_particles[i].m_position.x - centre.x;
        l.y = m_particles[i].m_position.y - centre.y;
        l.z = m_particles[i].m_position.z - centre.z;
        localSpaceCoords.push_back(l);
    }

    const Vec3 forward = getForward();
    const Vec3 right = getRight();
    Vec3 legPlaneNormal;
    setVec(legPlaneNormal, 1.0f, 0.0f, 0.0f);
    Vec3 upHint;
    setVec(upHint, 1.0f, 0.0f, 0.0f);

    Skeleton* const sk = m_skeleton;
    const std::vector<RagDollTemplate::BoneMapping>& mappings = t->m_boneMappings;
    for (size_t k = 0; k < mappings.size(); ++k)
    {
        const int bone = mappings[k].m_bone;
        const int partA = mappings[k].m_partA;
        const int partB = mappings[k].m_partB;

        Mat4 boneMat = bone < 0 ? Mat4::getIdentity() : sk->m_transforms[bone];
        Vec3 translation;
        setVec(translation, boneMat.m[12], boneMat.m[13], boneMat.m[14]);

        const int ia = t->findParticleIndex(bone < 0 ? -bone : bone);
        const int ib = t->findParticleIndex(partA < 0 ? -partA : partA);
        const int ic = t->findParticleIndex(partB < 0 ? -partB : partB);

        Vec3 dir;
        if (ia < 0)
        {
            Vec3 pa, pb;
            if (ib < 0)
            {
                const int j = partA < 0 ? -partA : partA;
                const Mat4& mA = j < 0 ? Mat4::getIdentity() : sk->m_transforms[j];
                setVec(pa, mA.m[12], mA.m[13], mA.m[14]);
            }
            else
                pa = localSpaceCoords[ib];
            if (ic < 0)
            {
                const int j = partB < 0 ? -partB : partB;
                const Mat4& mB = j < 0 ? Mat4::getIdentity() : sk->m_transforms[j];
                setVec(pb, mB.m[12], mB.m[13], mB.m[14]);
            }
            else
                pb = localSpaceCoords[ic];

#if DEDICATED && !defined(_MSC_VER)
            dir=skeleton_arithmetic::normal(skeleton_arithmetic::difference(pb,pa));
#else
            dir.x = pb.x - pa.x;
            dir.y = pb.y - pa.y;
            dir.z = pb.z - pa.z;
            normalizeShipped(dir);
#endif
            if (!(partA < 0 || partB < 0))
            {
#if DEDICATED && !defined(_MSC_VER)
                translation=skeleton_arithmetic::translate(pa,dir,t->getBoneDistance(partA,bone < 0 ? -bone : bone));
#else
                const float dist = t->getBoneDistance(partA, bone < 0 ? -bone : bone);
                translation.x = pa.x + dir.x * dist;
                translation.y = pa.y + dir.y * dist;
                translation.z = pa.z + dir.z * dist;
#endif
            }
        }
        else
        {
            if (partA >= 0 && partB >= 0)
                translation = localSpaceCoords[ia];
#if DEDICATED && !defined(_MSC_VER)
            dir=skeleton_arithmetic::normal(skeleton_arithmetic::difference(localSpaceCoords[ic],localSpaceCoords[ib]));
#else
            dir.x = localSpaceCoords[ic].x - localSpaceCoords[ib].x;
            dir.y = localSpaceCoords[ic].y - localSpaceCoords[ib].y;
            dir.z = localSpaceCoords[ic].z - localSpaceCoords[ib].z;
            normalizeShipped(dir);
#endif

            if (bone == 1 || bone == 6)
            {
                const int i2 = t->findParticleIndex(bone + 1);
                const int i4 = t->findParticleIndex(bone + 3);
#if DEDICATED && !defined(_MSC_VER)
                legPlaneNormal=skeleton_arithmetic::legNormal(localSpaceCoords[i2],localSpaceCoords[i4],translation);
#else
                const float ax = localSpaceCoords[i2].x - translation.x;
                const float ay = localSpaceCoords[i2].y - translation.y;
                const float az = localSpaceCoords[i2].z - translation.z;
                const float bx = localSpaceCoords[i4].x - translation.x;
                const float by = localSpaceCoords[i4].y - translation.y;
                const float bz = localSpaceCoords[i4].z - translation.z;
                legPlaneNormal.x = by * az - ay * bz;
                legPlaneNormal.y = bz * ax - az * bx;
                legPlaneNormal.z = bx * ay - ax * by;
                normalizeShipped(legPlaneNormal);
#endif
            }
        }

        if ((bone > 5 && bone <= 9) || (bone > 0 && bone <= 4))
            upHint = legPlaneNormal;
        if (bone == 0 || bone == 11 || bone == 12 || bone == 13 || bone == 45 || bone == 46 || bone == 47)
            setVec(upHint, -right.x, -right.y, -right.z);
        if (bone == 30)
            upHint = forward;
        if (bone == 14)
            setVec(upHint, -forward.x, -forward.y, -forward.z);
        if (bone >= 31 && bone <= 34)
        {
            const int i31 = t->findParticleIndex(31);
            const int i32 = t->findParticleIndex(32);
            const int i34 = t->findParticleIndex(34);
#if DEDICATED && !defined(_MSC_VER)
            const Vec3 n=skeleton_arithmetic::armNormal(localSpaceCoords[i32],localSpaceCoords[i34],localSpaceCoords[i31]);
            upHint=skeleton_arithmetic::hint(n,dir);
#else
            const float ax = localSpaceCoords[i32].x - localSpaceCoords[i31].x;
            const float ay = localSpaceCoords[i32].y - localSpaceCoords[i31].y;
            const float az = localSpaceCoords[i32].z - localSpaceCoords[i31].z;
            const float bx = localSpaceCoords[i34].x - localSpaceCoords[i31].x;
            const float by = localSpaceCoords[i34].y - localSpaceCoords[i31].y;
            const float bz = localSpaceCoords[i34].z - localSpaceCoords[i31].z;
            Vec3 n;
            n.x = az * by - bz * ay;
            n.y = bz * ax - az * bx;
            n.z = ay * bx - ax * by;
            normalizeShipped(n);
            upHint.x = n.y * dir.z - n.z * dir.y;
            upHint.y = n.z * dir.x - dir.z * n.x;
            upHint.z = dir.y * n.x - dir.x * n.y;
#endif
        }
        if (bone >= 15 && bone <= 19)
        {
            const int i15 = t->findParticleIndex(15);
            const int i16 = t->findParticleIndex(16);
            const int i19 = t->findParticleIndex(19);
#if DEDICATED && !defined(_MSC_VER)
            const Vec3 n=skeleton_arithmetic::armNormal(localSpaceCoords[i16],localSpaceCoords[i19],localSpaceCoords[i15]);
            upHint=skeleton_arithmetic::hint(n,dir);
#else
            const float ax = localSpaceCoords[i16].x - localSpaceCoords[i15].x;
            const float ay = localSpaceCoords[i16].y - localSpaceCoords[i15].y;
            const float az = localSpaceCoords[i16].z - localSpaceCoords[i15].z;
            const float bx = localSpaceCoords[i19].x - localSpaceCoords[i15].x;
            const float by = localSpaceCoords[i19].y - localSpaceCoords[i15].y;
            const float bz = localSpaceCoords[i19].z - localSpaceCoords[i15].z;
            Vec3 n;
            n.x = az * by - bz * ay;
            n.y = bz * ax - az * bx;
            n.z = ay * bx - ax * by;
            normalizeShipped(n);
            upHint.x = n.y * dir.z - n.z * dir.y;
            upHint.y = n.z * dir.x - dir.z * n.x;
            upHint.z = dir.y * n.x - dir.x * n.y;
#endif
        }

        Vec3 row0 = upHint;                        
        Vec3 row1 = dir;
        Vec3 row2;
        setVec(row2, 0.0f, 0.0f, 0.0f);
        row2.makeOrthonormalBasis(row0, row1);

        if (partA == partB)
        {
             
            const Skeleton::Bone& leaf = sk->m_bones[partA];
            const int parent = sk->m_boneTemplates[partA].m_parentIndex;
            const Mat4& parentMat = parent < 0 ? Mat4::getIdentity() : sk->m_transforms[parent];
            Mat4 world;
            world.mult(leaf.m_transform, parentMat);
            for (int c = 0; c < 12; ++c)
                boneMat.m[c] = world.m[c];
        }
        else
        {
            boneMat.m[0] = row0.x; boneMat.m[1] = row0.y; boneMat.m[2]  = row0.z;
            boneMat.m[4] = row1.x; boneMat.m[5] = row1.y; boneMat.m[6]  = row1.z;
            boneMat.m[8] = row2.x; boneMat.m[9] = row2.y; boneMat.m[10] = row2.z;
        }
        boneMat.m[12] = translation.x;
        boneMat.m[13] = translation.y;
        boneMat.m[14] = translation.z;
        sk->m_transforms[bone] = boneMat;
    }

    for (int i = 0; i < sk->m_boneCount; ++i)
    {
        if (!t->m_lockedBones[i])
            continue;
        const Mat4 local = sk->m_bones[i].m_transform;
        const int parent = sk->m_boneTemplates[i].m_parentIndex;
        Mat4 absolute;
        if (parent < 0)
            absolute = (i + 1 < 0) ? Mat4::getIdentity() : sk->m_transforms[i + 1];    
        else
            absolute.mult(local, sk->m_transforms[parent]);
        sk->m_transforms[i] = absolute;
    }

    localSpaceCoords.clear();
}

 
Vec3 RagDoll::getLowestVisiblePosition() const
/* RECON: different 33:58150 */ {
    char text[320];  // [CHOSEN, not recovered] unused buffer for stack size
    const int i9 = m_template->findParticleIndex(9);
    const Particle* const particles = &m_particles[0];
    const Vec3* lowest = &particles[i9].m_position;
    const Vec3* foot4 = &particles[m_template->findParticleIndex(4)].m_position;
    if (lowest->y > foot4->y)
        lowest = foot4;
    const Vec3* head = &particles[m_template->findParticleIndex(47)].m_position;
    if (lowest->y > head->y)
        lowest = head;
    const float x = lowest->x;
    const float y = lowest->y;
    const float z = lowest->z;
    return Vec3(x, y, z);
}


void RagDoll::checkCollisionCapsulesAgainstObjects()  // [CHOSEN, not recovered] place after applyOnSkeleton explains __tcf numbers
/* RECON: different 33:62077 */ {
    typedef hfe::world::object_detail::LayoutAccess L;

    if (!*rd_useCapsuleCollision)
        return;

    static std::vector<Vec3>  intersectNormal;
    intersectNormal.resize(0);
    static std::vector<Vec3>  intersectionPoint;
    intersectionPoint.resize(0);
    static std::vector<float> vecPassedByProjectedOnNormal;
    vecPassedByProjectedOnNormal.resize(0);

    for (std::vector<hfe::world::IObject*>::iterator o = m_objects.begin(); o != m_objects.end(); ++o)
    {
        hfe::world::IObject* const object = *o;
        if (!object)
            continue;
        if (!object->hasCollisionLod(2))
            continue;
        hfe::world::ICollisionMesh* const mesh =
            static_cast<hfe::world::ICollisionMesh*>(L::collisionMesh(object));

        std::list<RagDollTemplate::Constraint>::iterator it(0);  // [CHOSEN, not recovered] zero start is seen, spelling guessed
        for (it = m_template->m_capsuleConstraints.begin(); it != m_template->m_capsuleConstraints.end(); ++it)
        {
            Particle& a = m_particles[it->m_a];
            Particle& b = m_particles[it->m_b];
            const Vec3 axis = vecDelta(b.m_position, a.m_position);  // [CHOSEN, not recovered] helper stands for the vector difference

            intersectNormal.resize(0);
            intersectionPoint.resize(0);
            vecPassedByProjectedOnNormal.resize(0);

            mesh->getDistanceToCapsules(2, object->getAbsoluteTransformation(), object->getInvAbsoluteTransformation(),
                                        a.m_position, axis, a.m_size,
                                        intersectNormal, intersectionPoint, vecPassedByProjectedOnNormal);

            int i = 0;
            std::vector<Vec3>::iterator n;  // [CHOSEN, not recovered] declared apart, like the list iterator
            for (n = intersectNormal.begin(); n != intersectNormal.end(); ++n, ++i)
            {
                const Vec3& normal = *n;  // [CHOSEN, not recovered] reference at the loop top guessed
                const float depth = vecPassedByProjectedOnNormal[i];
                if (depth >= 0.0f)
                    continue;

                const Vec3 correction = vecTimes(normal, -depth);  // [CHOSEN, not recovered] helper stands for the scaled vector
                addComponents(&a.m_position.x, correction);  // [CHOSEN, not recovered] helper stands for the vector sum
                setComponents(&a.m_oldPosition.x, a.m_position.x, a.m_position.y, a.m_position.z);  // [CHOSEN, not recovered] helper stands for the vector copy
                addComponents(&b.m_position.x, correction);  // [CHOSEN, not recovered] helper stands for the vector sum
                setComponents(&b.m_oldPosition.x, b.m_position.x, b.m_position.y, b.m_position.z);  // [CHOSEN, not recovered] helper stands for the vector copy
            }
        }
    }
}


const Vec3& RagDoll::getParticleSpeed(int bone)  // [CHOSEN, not recovered] place in file guessed from data order
/* RECON: unverified 33:61035 */ {
    if (bone < 0)
        return Vec3::getZero();
    const int index = m_template->findParticleIndex(bone);
    if (index < 0)
        return Vec3::getZero();

    static Vec3 tmp;
    const Particle& p = m_particles[index];
    vecCopy(tmp, vecDelta(p.m_position, p.m_oldPosition));
    return tmp;
}

}  
}  
/* RECON: missing 33:11367 std::list::insert */
/* RECON: missing 33:11685 std::__uninitialized_fill_n_aux */
/* RECON: missing 33:12976 std::_Rb_tree::_M_erase */
/* RECON: missing 33:14142 std::_Rb_tree::_M_erase */
/* RECON: missing 33:18343 std::_Rb_tree::insert_unique */
/* RECON: missing 33:18850 std::_Rb_tree::erase */
/* RECON: missing 33:21486 std::_List_base::__clear */
/* RECON: missing 33:22422 std::_Rb_tree::insert_unique */
/* RECON: missing 33:23270 std::_Rb_tree::erase */
/* RECON: missing 33:25754 std::_Rb_tree::_M_insert */
/* RECON: missing 33:30018 std::__uninitialized_copy_aux */
/* RECON: missing 33:31454 std::__uninitialized_copy_aux */
/* RECON: missing 33:32025 std::_Rb_tree::_M_insert */
/* RECON: missing 33:33072 std::__uninitialized_copy_aux */
/* RECON: missing 33:34673 std::list::insert */
/* RECON: missing 33:37253 std::_Rb_tree::upper_bound */
/* RECON: missing 33:40838 std::list::insert */
/* RECON: missing 33:41599 std::__uninitialized_fill_n_aux */
/* RECON: missing 33:42330 std::vector::_M_insert_aux */
/* RECON: missing 33:42857 std::_List_base::__clear */
/* RECON: missing 33:45514 std::list::erase */
/* RECON: missing 33:45599 std::_List_base::__clear */
/* RECON: missing 33:50238 std::_Rb_tree::lower_bound */
/* RECON: missing 33:51780 std::fill */
/* RECON: missing 33:57595 std::vector::_M_fill_insert */
/* RECON: missing 33:58693 std::_List_base::__clear */
/* RECON: missing 33:62772 std::list::insert */
