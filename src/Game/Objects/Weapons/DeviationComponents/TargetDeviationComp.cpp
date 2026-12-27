/* RECON: partial 33:2339 */ #line 1 "Game/Objects/Weapons/DeviationComponents/TargetDeviationComp.cpp"
 
 
 
#include <iostream>
#include "TargetDeviationComp.h"
#include "../../../../Platform/X87Compat.h"

#include <cmath>
#include <sstream>
#include <string>

#include "../../ObjectLayoutAccess.h"
#include "../../IObject.h"
#include "../../../../Core/IBase.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../IO/Input/PlayerInput.h"
#include "../../../../Physics/HeightmapCluster.h"
#include "../../../../Physics/IPhysicsNode.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;

Vec3 zeroVec(0.0f, 0.0f, 0.0f);

namespace {

float rawUnit(Random& random)
/* RECON: unverified */ {
    const unsigned int raw = ((random.getRaw() >> 7) | 1u) + 1u;
    return static_cast<float>(static_cast<int>(raw)) * 0.000000059604645f;
}

#if DEDICATED && !defined(_MSC_VER)
struct TargetPositionOffsets {
    float x, z;
    float liveX, liveZ;
};
TargetPositionOffsets targetPositionOffsets(Random& random, const TargetDeviationCompTemplate& objectTemplate)
/* RECON: unverified */ {
     
     
    
    const float first=rawUnit(random);
    const float rawX=((((first)+(first)))+((-1)));
    float clamped=rawX;
    if ((((-1))>(rawX))) clamped=(-1);
    else if (((rawX)>((1)))) clamped=(1);
    const float savedX=((float)(rawX));
    const float angle=acosf(((float)(clamped)));  
    const float halfChord=(sinf(angle));  
    const float lower=-halfChord;
    const float chord=((((((halfChord)-(lower)))*(rawUnit(random))))+(lower));
    const float radius=objectTemplate.getRadius();
    const float x=(((savedX))*((radius)));
    const float z=((chord)*((radius)));
    { TargetPositionOffsets ret_={((float)(x)),((float)(z)),x,z}; return ret_; }
}
#endif

}  

TargetDeviationComp::TargetDeviationComp(TargetDeviationCompTemplate* objectTemplate)
    : DeviationComp(objectTemplate)
    , m_targetRefCount(1)
    , m_targetRandom()
    , m_aiDeviation(0.0f)
    , m_fixedDeviations()
    , m_targetTemplate(objectTemplate)
{
}

TargetDeviationComp::~TargetDeviationComp()
{
}

void TargetDeviationComp::updateDeviation(io::PlayerInput, bool, bool) {}
void TargetDeviationComp::addRef() { ++m_targetRefCount; }

int TargetDeviationComp::getRef() { return m_targetRefCount; }

int TargetDeviationComp::release()
{
    int remaining = m_targetRefCount; --remaining; m_targetRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* TargetDeviationComp::queryInterface(unsigned int iid) const
/* RECON: different 33:42942 */ {
    void* result = const_cast<TargetDeviationComp*>(this);
    if (iid != IID_IBase && iid != IID_IObjectComponent)
    {
        if (iid == IID_IWeaponComp)
            result = static_cast<IWeaponDeviationComp*>(const_cast<TargetDeviationComp*>(this));
        else
            result = iid == IID_IWeaponDeviationComp
                ? static_cast<IWeaponDeviationComp*>(const_cast<TargetDeviationComp*>(this)) : 0;
    }
    return result;
}

unsigned int TargetDeviationComp::getInterfaceID() const
{
    return IID_IWeaponDeviationComp;
}
void TargetDeviationComp::updateComponent(float, unsigned int) {}

 
 
 
Vec3 TargetDeviationComp::deviatePosition(Vec3& position, int projectileIndex)
/* RECON: different 33:55582 */ {
    IObject* const object = static_cast<IObject*>(
        m_initObject->queryInterface(IID_IObject));
    const unsigned int objectId=object->getObjectId();
    const unsigned int seed = static_cast<unsigned int>(projectileIndex)
                   + (static_cast<unsigned int>(WorldPref::getTickCount()) & 0x3FFu)
                   + (objectId & 0x3FFu) + 3323u;
    m_targetRandom.m_seed = seed & 0x7FFFFFFFu;

#if DEDICATED && !defined(_MSC_VER)
    
    const TargetPositionOffsets offset=targetPositionOffsets(m_targetRandom,*m_targetTemplate);
    const float x=((float)(((offset.liveX)+((position.x)))));
    const float z=((float)(((offset.liveZ)+((position.z)))));
    IHeightmapCluster* const cluster=static_cast<IHeightmapCluster*>(heightmapCluster);
    const float heightDelta=(((cluster->getHeightInWorldCoords(x,z)))-((position.y)));
     
    return Vec3(((float)((((position.x))+((offset.x))))),
            ((float)(((heightDelta)+((position.y))))),
            ((float)((((position.z))+((offset.z))))));
#else
    const float rawX = rawUnit(m_targetRandom) * 2.0f - 1.0f;
    float clampedX = rawX;
    if (clampedX < -1.0f)
        clampedX = -1.0f;
    else if (clampedX > 1.0f)
        clampedX = 1.0f;

    const float halfChord = std::sin(std::acos(clampedX));
    const float chordPosition = -halfChord + (halfChord * 2.0f) * rawUnit(m_targetRandom);
    const float radius = m_targetTemplate->getRadius();
    const float x = position.x + rawX * radius;
    const float z = position.z + chordPosition * radius;

    IHeightmapCluster* const cluster = static_cast<IHeightmapCluster*>(heightmapCluster);
    const float heightDelta = cluster->getHeightInWorldCoords(x, z) - position.y;
    Vec3 result( x, position.y + heightDelta, z );
    return result;
#endif
}

void TargetDeviationComp::setProjectileDeviationFixed(Vec3& direction, int projectileIndex)
/* RECON: different 33:62665 */ {
    m_fixedDeviations[projectileIndex] = direction;
}

void TargetDeviationComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:51283 */ {
    if (!event.projectile)
        return;

     
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(event.projectile));
    const Vec3& velocity = node->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
     
     
    
    const float squared = (((((((velocity.y))*((velocity.y))))+((((velocity.x))*((velocity.x))))))+((((velocity.z))*((velocity.z)))));
    float root = sqrtf(squared);
    if (((root)!=(root))) root = (std::sqrt(((float)(squared))));
    const float speed = ((float)(root));
#else
    const float speed = std::sqrt(velocity.x * velocity.x
                                + velocity.y * velocity.y
                                + velocity.z * velocity.z);
#endif
    const Vec3& direction = m_fixedDeviations[event.sequenceNumber];
    Vec3 redirected( direction.x * speed, direction.y * speed, direction.z * speed );
    node->setPositionalSpeed(redirected);
}
static int stub_14(int*) /* RECON: stub 33:51283 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_14(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_14(a); } return x+y+z; }
float TargetDeviationComp::getMaxDeviation() const
{
    return m_targetTemplate->getMinDev() + m_targetTemplate->getFireDevMax();
}

TargetDeviationCompTemplate::TargetDeviationCompTemplate()
    : DeviationCompTemplate()
    , m_targetRefCount(1)
    , m_radius(0.0f)
{
}

IObjectComponent* TargetDeviationCompTemplate::createComponent()
{
    return new TargetDeviationComp(this);
}

bool TargetDeviationCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_radius != 0.0f)
        script << "ObjectTemplate.deviation.radius " << m_radius << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}
void TargetDeviationComp::setAIDeviation(float deviation)
{
    m_aiDeviation = deviation;
}

void TargetDeviationCompTemplate::addRef() { ++m_targetRefCount; }

int TargetDeviationCompTemplate::getRef() { return m_targetRefCount; }

TargetDeviationCompTemplate::~TargetDeviationCompTemplate()
/* RECON: different 33:21036 33:67231 */ {
}

int TargetDeviationCompTemplate::release()
{
    int remaining = m_targetRefCount; --remaining; m_targetRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* TargetDeviationCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:55600 */ {
    void* result = const_cast<TargetDeviationCompTemplate*>(this);
    if (iid != IID_IBase && iid != IID_IObjectTemplateComponent
        && iid != IID_IWeaponCompTemplate)
        result = iid == io::IID_IConsoleSaveable
            ? static_cast<io::IConsoleSaveable*>(const_cast<TargetDeviationCompTemplate*>(this)) : 0;
    return result;
}

unsigned int TargetDeviationCompTemplate::getInterfaceID()
{
    return IID_IWeaponDeviationCompTemplate;
}
void TargetDeviationCompTemplate::objectCreated(IObject*) {}
void TargetDeviationCompTemplate::objectDestroyed(IObject*) {}

void TargetDeviationCompTemplate::setTemplate(IObjectTemplate*) {}

 
void* TargetDeviationCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_TargetDeviationCompTemplate)
        return this;
    if (classId == CID_DeviationCompTemplate)
        return this;
    return 0;
}

unsigned int TargetDeviationCompTemplate::getClassID() const
{
    return CID_TargetDeviationCompTemplate;
}

}  
}  
}  
