/* RECON: partial 33:2600 */ #line 1 "Game/Objects/Projectiles/RicochetComponents/DefaultRicochetComp.cpp"
 

#include "DefaultRicochetComp.h"
#include "../../../../Platform/FloatPrecision.h"
#include "../../../../Core/RandomSample.h"

#include <cfloat>        
#include <cmath>
#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../GenericProjectile.h"
#include "../ProjectileFrame.h"
#include "../../IObject.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Math/Mat4.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Scene/Object/ObjectManager.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

 
 
 
 
 
int g_ricochetRandomState = 0;                                  

unsigned int ricochetRandomHalfStep(unsigned int value, int factor, bool maskHigh)
/* RECON: unverified */ {
     
     
        const unsigned int low = (value & 0xFFFFu) * static_cast<unsigned int>(factor);
        const int high = (static_cast<int>(maskHigh ? value & 0x7FFFFFFFu : value) >> 16) * factor;
        const int carry = static_cast<int>(low >> 16) + high;
        const unsigned int next = (low & 0xFFFFu)
            + ((static_cast<unsigned int>(carry) & 0x7FFFu) << 16)
            + static_cast<unsigned int>(carry >> 15);
        const int reduced = static_cast<int>(next - 0x7FFFFFFFu);
        return reduced < 0 ? next : static_cast<unsigned int>(reduced);
}

int ricochetRandomStep(int seed)
/* RECON: unverified */ {
    return static_cast<int>(ricochetRandomHalfStep(ricochetRandomHalfStep(
        static_cast<unsigned int>(seed), 24112, true), 26143, false));
}

 
 
 
const float kRicochetConeScale = 0.2f;

RandomSample ricochetRandomDeviation(int state)
/* RECON: unverified */ {
    const float raw = static_cast<float>(((state >> 7) | 1) + 1);
#if DEDICATED
     
     
    return (((((0.5f))-((((raw))*((5.9604645e-8f))))))*((kRicochetConeScale)));
#else
    return (0.5f - raw * 5.9604645e-8f) * kRicochetConeScale;
#endif
}

}  

 
 
DefaultRicochetComp::DefaultRicochetComp(DefaultRicochetCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
/* RECON: different 33:24661 33:32653 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
}

 
DefaultRicochetComp::~DefaultRicochetComp() /* RECON: different 33:23709 33:26912 33:29352 */ {}

void DefaultRicochetComp::addRef() { ++m_refCount; }
int  DefaultRicochetComp::getRef() { return m_refCount; }

int DefaultRicochetComp::release()
/* RECON: different 33:48520 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

void* DefaultRicochetComp::queryInterface(unsigned int iid) const
/* RECON: different 33:52577 */ {
    DefaultRicochetComp* const self = const_cast<DefaultRicochetComp*>(this);

    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IProjectileComp || iid == IID_IProjectileRicochetComp)
        return static_cast<IProjectileRicochetComp*>(self);
    return 0;
}

bool DefaultRicochetComp::hasUpdate() const { return false; }

void DefaultRicochetComp::updateComponent(float, unsigned int) {}
void DefaultRicochetComp::activate() {}
unsigned int DefaultRicochetComp::getInterfaceID() const
{
    return IID_IProjectileRicochetComp;
}

 
 
 
 
bool DefaultRicochetComp::ricochet(const Vec3& impactOffset,
                                   const Vec3& incomingVelocity,
                                   const Vec3& surfaceNormal,
                                   float retainedFraction,
                                   float baseProjectileDamage,
                                   float sampledLifetime,
                                   float& lastRicochetTime,
                                   Vec3& ricochetWorldPosition,
                                   float& currentDamage)
/* RECON: different 33:18295 */ {
    IObject* const projectile = m_initObject;

     
    const Vec3 here = projectile->getAbsolutePosition();
    currentDamage =
        static_cast<GenericProjectile*>(projectile)->getDamage(here) * retainedFraction;

    if (baseProjectileDamage * 0.1f > currentDamage)
        return false;

    IPhysicsNode* const node = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(projectile));

     
    namespace F = projectile_frame;
    const F::Registers v = F::load(incomingVelocity), n = F::load(surfaceNormal);
    F::Real along;
#if DEDICATED && !defined(_MSC_VER)
     
    along = v.y * n.y + n.x * v.x + v.z * n.z;
#else
     
     
    along = F::Real(F::store(F::add(F::add(F::mul(v.y,n.y),F::mul(v.z,n.z)),F::mul(v.x,n.x))));
#endif
    F::Real px = (n.x + n.x) * along;
#if !(DEDICATED && !defined(_MSC_VER))
    px = F::Real(F::store(px));
#endif
    Vec3 direction;
    direction.x = static_cast<float>(v.x - px);
    direction.y = static_cast<float>(v.y - (n.y + n.y) * along);
    F::Real doubledZ = n.z + n.z;
#if !(DEDICATED && !defined(_MSC_VER))
    doubledZ = F::Real(F::store(doubledZ));
#endif
    direction.z = static_cast<float>(v.z - doubledZ * along);

    const Vec3& nodeSpeed = node->getPositionalSpeed();
    direction.x = static_cast<float>((F::Real(nodeSpeed.x) - v.x) + F::Real(direction.x));
    direction.y = static_cast<float>((F::Real(nodeSpeed.y) - v.y) + F::Real(direction.y));
     
    F::Real dz = F::Real(nodeSpeed.z) - v.z;
#if !(DEDICATED && !defined(_MSC_VER))
    dz = F::Real(F::store(dz));
#endif
    direction.z = static_cast<float>(dz + F::Real(direction.z));

     
     
    Mat4 frame = projectile->getAbsoluteTransformation();

    Vec3 row2 = direction;
#if DEDICATED && !defined(_MSC_VER)
    F::normalise(row2,F::lengthZYX(F::load(direction)),true);
#else
    F::normalisePe(row2);
#endif

    Vec3 row1;
    row1.x = frame.m[4]; row1.y = frame.m[5]; row1.z = frame.m[6];

    const F::Registers initialRight = F::cross(F::load(row1),F::load(row2));
    Vec3 row0 = F::stored(initialRight);
#if DEDICATED && !defined(_MSC_VER)
     
    row1 = F::stored(F::cross(F::load(row2),initialRight));
#else
     
    const F::Registers peRight = F::load(row0), peForward = F::load(row2);
    const F::Registers initialUp = {
        F::sub(F::mul(peForward.y,initialRight.z),F::mul(peForward.z,peRight.y)),
        F::sub(F::mul(peForward.z,peRight.x),F::mul(peForward.x,peRight.z)),
        F::sub(F::mul(peForward.x,peRight.y),F::mul(peForward.y,peRight.x))};
    row1 = F::stored(initialUp);
#endif

     
    const F::Registers d = F::load(direction);
#if DEDICATED && !defined(_MSC_VER)
    const float speed = F::speed(F::lengthZYX(d));
#else
    const float speed = F::speed(F::add(F::add(F::mul(d.x,d.x),F::mul(d.z,d.z)),F::mul(d.y,d.y)));
#endif

    const unsigned int tick = static_cast<unsigned int>(WorldPref::getTickCount());
    const int first = ricochetRandomStep(static_cast<int>(tick % 0x3FF));
    const int second = ricochetRandomStep(first);
    g_ricochetRandomState = second;

    const __typeof__(ricochetRandomDeviation(first)) deviationA = ricochetRandomDeviation(first);
    const __typeof__(ricochetRandomDeviation(second)) deviationB = ricochetRandomDeviation(second);

#if DEDICATED && !defined(_MSC_VER)
     
     
    const float partialX = ((float)((((((row0.x))*(deviationA)))+((row2.x)))));
    const F::Registers perturbed = {
        F::Real(row1.x) * deviationB + F::Real(partialX),
        F::Real(row0.y) * deviationA + F::Real(row2.y) + F::Real(row1.y) * deviationB,
        F::Real(row0.z) * deviationA + F::Real(row2.z) + F::Real(row1.z) * deviationB};
    row2 = F::stored(perturbed);
    F::normalise(row2,F::lengthZYX(perturbed),false);
#else
     
     
    for (int i = 0; i != 3; ++i) {
        F::Real a = F::mul(F::Real((&row0.x)[i]),deviationA);
        F::Real b = F::mul(F::Real((&row1.x)[i]),deviationB);
        if (i) { a = F::Real(F::store(a)); b = F::Real(F::store(b)); }
        const float partial = F::store(F::add(F::Real((&row2.x)[i]),a));
        (&row2.x)[i] = F::store(F::add(F::Real(partial),b));
    }
    F::normalisePe(row2);
#endif
    F::rebuild(row0,row1,row2,false);

    frame.m[0] = row0.x; frame.m[1] = row0.y; frame.m[2] = row0.z;
    frame.m[4] = row1.x; frame.m[5] = row1.y; frame.m[6] = row1.z;
    frame.m[8] = row2.x; frame.m[9] = row2.y; frame.m[10] = row2.z;

     
    Vec3 newSpeed;
    newSpeed.x = static_cast<float>(F::Real(row2.x) * F::Real(speed));
    newSpeed.y = static_cast<float>(F::Real(row2.y) * F::Real(speed));
    newSpeed.z = static_cast<float>(F::Real(row2.z) * F::Real(speed));

    const Vec3& current = projectile->getAbsolutePosition();
    Vec3 world;
    world.x = impactOffset.x + current.x;
    world.y = impactOffset.y + current.y;
    world.z = impactOffset.z + current.z;

     
     
    frame.m[12] = world.x;
    frame.m[13] = world.y;
    frame.m[14] = world.z;
    projectile->setAbsoluteTransformation(frame);
    node->setPositionalSpeed(newSpeed);

    ricochetWorldPosition = world;

     
     
     
    const float total = static_cast<float>(
        F::Real(sampledLifetime) * F::Real(retainedFraction)
        + F::Real(static_cast<GenericProjectile*>(projectile)->getWorldLaunchTime()));
#if DEDICATED && !defined(_MSC_VER)
    const float remaining = ((float)((((total))-((static_cast<float>(WorldPref::getWorldTime()))))));
#elif DEDICATED
     
    const float remaining = static_cast<float>(static_cast<double>(total) - WorldPref::getWorldTime());
#else
     
    const float remaining = bf2fp24::sub(total, WorldPref::getWorldTime());
#endif
    objectManager->postMessage(projectile, static_cast<TemplateMessage>(29), remaining);

    lastRicochetTime = static_cast<float>(g_system->getExactTime());
    return true;
}

 
 
 
static int stub_14(int*) /* RECON: stub 33:18295 */ { int a[40]; a[0] = 0; stub_14(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_14(a); } return x+y+z; }  
DefaultRicochetCompTemplate::DefaultRicochetCompTemplate()
    : m_refCount(1)
{
}

 
 
 
IObjectComponent* DefaultRicochetCompTemplate::createComponent()
{
    return new DefaultRicochetComp(this);
}
bool DefaultRicochetCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void DefaultRicochetCompTemplate::addRef() { ++m_refCount; }

int DefaultRicochetCompTemplate::getRef() { return m_refCount; }

int DefaultRicochetCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* DefaultRicochetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:32135 */ {
    DefaultRicochetCompTemplate* const self =
        const_cast<DefaultRicochetCompTemplate*>(this);
    if (iid == IID_IBase
        || iid == IID_IObjectTemplateComponent
        || iid == IID_IProjectileCompTemplate)
    {
        return self;
    }
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int DefaultRicochetCompTemplate::getInterfaceID()
{
    return IID_IProjectileRicochetCompTemplate;
}

void DefaultRicochetCompTemplate::objectCreated(IObject*) {}
void DefaultRicochetCompTemplate::objectDestroyed(IObject*) {}
void DefaultRicochetCompTemplate::setTemplate(IObjectTemplate*) {}

unsigned int DefaultRicochetCompTemplate::getClassID() const
{
    return CID_DefaultRicochetCompTemplate;
}

void* DefaultRicochetCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

}  
}  
}  
/* RECON: missing 33:33632 dice::hfe::world::IProjectileRicochetComp::~IProjectileRicochetComp */
/* RECON: missing 33:42466 dice::hfe::world::IProjectileRicochetComp::~IProjectileRicochetComp */
