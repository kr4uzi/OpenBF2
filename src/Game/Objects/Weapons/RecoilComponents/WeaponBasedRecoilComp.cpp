/* RECON: partial 33:2476 */ #line 1 "Game/Objects/Weapons/RecoilComponents/WeaponBasedRecoilComp.cpp"
 
 
 

#include "WeaponBasedRecoilComp.h"
#include "../../../../Platform/X87Compat.h"
#include "../../TickConversion.h"

#include <cmath>
#include <sstream>
#include <string>

#include "../../Base/Camera.h"
#include "../../IObject.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../GameLogic/GameLogicExplosion.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Math/Mat4.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

const float kTicksPerSecond = 30.0f;
const std::vector<float> g_emptyRecoilVector;

#if DEDICATED && !defined(_MSC_VER)
float recoilSeconds(unsigned int ticks)
/* RECON: unverified */ {
     
     
    return ((float)((((static_cast<float>(((int)(ticks)))))/((30)))));
}
float recoilDisplacement(float lane, float size)
/* RECON: unverified */ {
     
     
    return (((((((lane))*((size))))*((0.050000001f))))*((-0.5f)));
}
#endif
}  

IWeaponRecoilComp::~IWeaponRecoilComp()
/* RECON: different 33:12538 33:21620 */ {
}

RecoilComp::RecoilComp(RecoilCompTemplate* objectTemplate)
    : m_recoilRefCount(1)
    , m_defaultDistribution()
    , m_recoilTemplate(objectTemplate)
/* RECON: different 33:57115 33:64232 */ {
     
     
    WeaponComp::m_refCount = 1;
}

 
RecoilComp::~RecoilComp()
/* RECON: different 33:11570 33:24560 33:49569 */ {
}

void RecoilComp::addRef() { ++m_recoilRefCount; }
int RecoilComp::getRef() { return m_recoilRefCount; }

int RecoilComp::release()
{
    int remaining = m_recoilRefCount; --remaining; m_recoilRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* RecoilComp::queryInterface(unsigned int iid) const
/* RECON: different 33:34576 */ {
    RecoilComp* const self = const_cast<RecoilComp*>(this);
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IWeaponComp || iid == IID_IWeaponRecoilComp)
        return static_cast<IWeaponRecoilComp*>(self);
    return 0;
}

unsigned int RecoilComp::getInterfaceID() const { return IID_IWeaponRecoilComp; }
void RecoilComp::initComponent(WeaponInitEvent&) {}
bool RecoilComp::preUpdate() { return false; }
void RecoilComp::updateComponent(float, unsigned int) {}
bool RecoilComp::isSelectable() const { return true; }
void RecoilComp::fireStop(bool) {}
bool RecoilComp::requestFire(bool, bool) { return true; }
void RecoilComp::postFire(WeaponFireEvent&) {}
void RecoilComp::fireComplete(unsigned int) {}
void RecoilComp::postSwitchFireRate(FireRate) {}
bool RecoilComp::requestReload(bool) { return true; }
void RecoilComp::reload(ReloadState) {}
void RecoilComp::postReload() {}
void RecoilComp::outOfAmmo(bool) {}
void RecoilComp::stoppedTracking() {}
void RecoilComp::postChangeTarget(IObject*) {}
void RecoilComp::projectileWasReset(IObject*) {}
void RecoilComp::enable() {}
void RecoilComp::disable() {}
void RecoilComp::stop() {}
bool RecoilComp::busy() { return false; }
void RecoilComp::exit() {}
void RecoilComp::destroy() {}
void RecoilComp::pickup() {}
void RecoilComp::reset() {}
void RecoilComp::setZoom(int) {}
float RecoilComp::getRecoilForceModifier() const { return 1.0f; }
float RecoilComp::getPitchRecoil() { return 0.0f; }
float RecoilComp::getYawRecoil() { return 0.0f; }
const RandomDistribution& RecoilComp::getRandomRecoilForceLeftRight() const
{
    return m_defaultDistribution;
}
const RandomDistribution& RecoilComp::getRandomRecoilForceUp() const
{
    return m_defaultDistribution;
}
bool RecoilComp::getGoBackOnRecoil() const { return false; }
bool RecoilComp::getHasRandomRecoilForce() const { return false; }
const std::vector<float>& RecoilComp::getRecoilVector() const
/* RECON: different 33:48920 */ {
    return g_emptyRecoilVector;
}

WeaponBasedRecoilComp::WeaponBasedRecoilComp(WeaponBasedRecoilCompTemplate* objectTemplate)
    : RecoilComp(objectTemplate)
    , m_weaponRefCount(1)
    , m_savedRelativePosition(Vec3::getZero())
    , m_recoilEndTick(0)
    , m_returnEndTick(0)
    , m_weaponTemplate(objectTemplate)
/* RECON: different 33:15113 33:63937 */ {
}

 
WeaponBasedRecoilComp::~WeaponBasedRecoilComp()
{
}

void WeaponBasedRecoilComp::addRef() { ++m_weaponRefCount; }
int WeaponBasedRecoilComp::getRef() { return m_weaponRefCount; }

int WeaponBasedRecoilComp::release()
{
    int remaining = m_weaponRefCount; --remaining; m_weaponRefCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* WeaponBasedRecoilComp::queryInterface(unsigned int iid) const
/* RECON: different 33:13859 */ {
    WeaponBasedRecoilComp* const self = const_cast<WeaponBasedRecoilComp*>(this);
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IWeaponComp || iid == IID_IWeaponRecoilComp)
        return static_cast<IWeaponRecoilComp*>(self);
    return 0;
}

unsigned int WeaponBasedRecoilComp::getInterfaceID() const
{
    return IID_IWeaponRecoilComp;
}

void WeaponBasedRecoilComp::initComponent(WeaponInitEvent&)
{
}

 
 
 
void WeaponBasedRecoilComp::updateComponent(float, unsigned int)
/* RECON: different 33:51193 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!(((m_weaponTemplate->getRecoilSpeed()))>((0)))
        || m_recoilEndTick == 0)
#else
     
    if (!(((m_weaponTemplate->getRecoilSpeed()))>((0)))
        || m_recoilEndTick == 0)
#endif
        return;

    if (m_recoilEndTick < static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        if (m_returnEndTick < static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            Mat4 transform = m_initObject->getRelativeTransformation();
            transform.m[12] = m_savedRelativePosition.x;
            transform.m[13] = m_savedRelativePosition.y;
            transform.m[14] = m_savedRelativePosition.z;
            m_initObject->setRelativeTransformation(transform);
            m_recoilEndTick = 0;
            m_returnEndTick = 0;
            return;
        }

#if DEDICATED && !defined(_MSC_VER)
        const float seconds = recoilSeconds(m_returnEndTick -
            static_cast<unsigned int>(WorldPref::getTickCount()));
        Mat4 transform = m_initObject->getRelativeTransformation();
        const __typeof__(recoilDisplacement(transform.m[8],m_weaponTemplate->getRecoilSize())) x = recoilDisplacement(transform.m[8],m_weaponTemplate->getRecoilSize());
        const __typeof__(recoilDisplacement(transform.m[9],m_weaponTemplate->getRecoilSize())) y = recoilDisplacement(transform.m[9],m_weaponTemplate->getRecoilSize());
        const __typeof__(recoilDisplacement(transform.m[10],m_weaponTemplate->getRecoilSize())) z = recoilDisplacement(transform.m[10],m_weaponTemplate->getRecoilSize());
        const __typeof__((((seconds))/((m_weaponTemplate->getRecoilSpeedGBPeriod())))) phase = (((seconds))/((m_weaponTemplate->getRecoilSpeedGBPeriod())));
         
         
        transform.m[12] = ((float)(((((x)*(phase)))+((m_savedRelativePosition.x)))));
        transform.m[13] = ((float)(((((y)*(phase)))+((m_savedRelativePosition.y)))));
        transform.m[14] = ((float)(((((z)*(phase)))+((m_savedRelativePosition.z)))));
#else
        const float seconds = static_cast<float>(
            m_returnEndTick - static_cast<unsigned int>(WorldPref::getTickCount()))
            / kTicksPerSecond;
        Mat4 transform = m_initObject->getRelativeTransformation();
        const float phase = seconds / m_weaponTemplate->getRecoilSpeedGBPeriod();

        float x = transform.m[8] * m_weaponTemplate->getRecoilSize();
        float y = transform.m[9] * m_weaponTemplate->getRecoilSize();
        float z = transform.m[10] * m_weaponTemplate->getRecoilSize();
        x *= 0.050000001f;
        y *= 0.050000001f;
        z *= 0.050000001f;
        x *= -0.5f;
        y *= -0.5f;
        z *= -0.5f;

        transform.m[12] = m_savedRelativePosition.x + x * phase;
        transform.m[13] = m_savedRelativePosition.y + y * phase;
        transform.m[14] = m_savedRelativePosition.z + z * phase;
#endif
        m_initObject->setRelativeTransformation(transform);
        return;
    }

#if DEDICATED && !defined(_MSC_VER)
    const float seconds = recoilSeconds(m_recoilEndTick -
        static_cast<unsigned int>(WorldPref::getTickCount()));
    Mat4 transform = m_initObject->getRelativeTransformation();
     
     
     
     
    const float x = ((float)(recoilDisplacement(transform.m[8],m_weaponTemplate->getRecoilSize())));
    const float y = ((float)(recoilDisplacement(transform.m[9],m_weaponTemplate->getRecoilSize())));
    const float z = ((float)(recoilDisplacement(transform.m[10],m_weaponTemplate->getRecoilSize())));
    const float argument = ((float)((((((((0.5f))*((m_weaponTemplate->getRecoilSpeedPeriod()))))+((seconds))))*((m_weaponTemplate->getRecoilSpeed())))));
    const __typeof__((sinf(argument))) phase = (sinf(argument));  
    transform.m[12] = ((float)((((((x))*(phase)))+((m_savedRelativePosition.x)))));
    transform.m[13] = ((float)((((((y))*(phase)))+((m_savedRelativePosition.y)))));
    transform.m[14] = ((float)((((((z))*(phase)))+((m_savedRelativePosition.z)))));
#else
    const float seconds = static_cast<float>(
        m_recoilEndTick - static_cast<unsigned int>(WorldPref::getTickCount()))
        / kTicksPerSecond;
    Mat4 transform = m_initObject->getRelativeTransformation();

    float x = transform.m[8] * m_weaponTemplate->getRecoilSize();
    float y = transform.m[9] * m_weaponTemplate->getRecoilSize();
    float z = transform.m[10] * m_weaponTemplate->getRecoilSize();
    x *= 0.050000001f;
    y *= 0.050000001f;
    z *= 0.050000001f;
    x *= -0.5f;
    y *= -0.5f;
    z *= -0.5f;

    const float phase = sinf(
        (0.5f * m_weaponTemplate->getRecoilSpeedPeriod() + seconds)
        * m_weaponTemplate->getRecoilSpeed());
    transform.m[12] = m_savedRelativePosition.x + x * phase;
    transform.m[13] = m_savedRelativePosition.y + y * phase;
    transform.m[14] = m_savedRelativePosition.z + z * phase;
#endif
    m_initObject->setRelativeTransformation(transform);
}

 
 
 
void WeaponBasedRecoilComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:47157 */ {
    IObject* const root = getRootParent(m_initObject);
    if (m_weaponTemplate->getRecoilForce() > 0.0f)
    {
        IPhysicsNode* const physics = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(root));
        physics->setIsAwake();

        const Mat4& transform = m_initObject->getAbsoluteTransformation();
        const float force = m_weaponTemplate->getRecoilForce();
        Vec3 acceleration;
        acceleration.x = -transform.m[8] * force;
        acceleration.y = -transform.m[9] * force;
        acceleration.z = -transform.m[10] * force;
        physics->addAccelerationAtAbsolutePosition(
            m_initObject->getAbsolutePosition(), acceleration);

        const float explosionForce = m_weaponTemplate->getRecoilForce();
        if (explosionForce > 5.0f)
        {
            const float explosionRadius = explosionForce > 12.0f ? 12.0f : explosionForce;
            const Vec3& position = m_initObject->getAbsolutePosition();
            GameLogicExplosion::handleExplosion(
                position, explosionRadius, 0, 0.0f,
                0, 0, 0, 0, 0, m_weaponTemplate->getRecoilForce(), 0, 0, 1.0f, true, false);
        }
    }

    if (m_recoilEndTick == 0 && m_returnEndTick == 0)
    {
        const Mat4& transform = m_initObject->getRelativeTransformation();
        m_savedRelativePosition.x = transform.m[12];
        m_savedRelativePosition.y = transform.m[13];
        m_savedRelativePosition.z = transform.m[14];
    }

     
     

    const unsigned int tick = static_cast<unsigned int>(WorldPref::getTickCount());
    const unsigned int recoilTicks = tick_conversion::recoil(m_weaponTemplate->getRecoilSpeedPeriod());
    m_recoilEndTick = tick + recoilTicks;
    const unsigned int returnTicks = tick_conversion::recoilReturn(m_weaponTemplate->getRecoilSpeedGBPeriod());
    m_returnEndTick = m_recoilEndTick + returnTicks;

    IPlayerControlObject* pco = 0;
    for (IObject* object = m_initObject; object; object = object_detail::LayoutAccess::parent(object))
    {
        pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            break;
    }

    if (pco)
    {
        ICameraObject* const cameraInterface = pco->getActiveCamera();
        Camera* const camera = cameraInterface
            ? static_cast<Camera*>(cameraInterface)
            : 0;
        if (camera && m_weaponTemplate->getCameraRecoilSize() > 0.0f)
        {
            camera->addRecoilImpulse(m_weaponTemplate->getCameraRecoilSpeed(),
                                     m_weaponTemplate->getCameraRecoilSize());
        }
    }
}

RecoilCompTemplate::RecoilCompTemplate()
{
}

RecoilCompTemplate::~RecoilCompTemplate()
/* RECON: different 33:30898 33:53044 */ {
}

unsigned int RecoilCompTemplate::getClassID() const { return CID_RecoilCompTemplate; }
unsigned int RecoilCompTemplate::getInterfaceID() { return IID_IWeaponRecoilCompTemplate; }
void RecoilCompTemplate::objectCreated(IObject*) {}
void RecoilCompTemplate::objectDestroyed(IObject*) {}
void RecoilCompTemplate::setTemplate(IObjectTemplate*) {}

void* RecoilCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == CID_RecoilCompTemplate ? this : 0;
}

 
bool RecoilCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:46099 */ {
    const std::string text;
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

 
WeaponBasedRecoilCompTemplate::WeaponBasedRecoilCompTemplate()
    : RecoilCompTemplate()
    , m_refCount(1)
    , m_recoilForce(0.0f)
    , m_recoilSpeed(0.0f)
    , m_recoilSpeedGB(0.0f)
    , m_recoilSize(0.0f)
    , m_recoilSpeedPeriod(0.0f)
    , m_recoilSpeedGBPeriod(0.0f)
    , m_cameraRecoilSpeed(0.0f)
    , m_cameraRecoilSize(0.0f)
/* RECON: different 33:15467 33:39259 */ {
     
    setRecoilSpeed(0.0f);
    setRecoilSpeedGB(0.0f);
}

 
WeaponBasedRecoilCompTemplate::~WeaponBasedRecoilCompTemplate()
/* RECON: different 33:10493 33:63457 */ {
}

void WeaponBasedRecoilCompTemplate::addRef() { ++m_refCount; }
int WeaponBasedRecoilCompTemplate::getRef() { return m_refCount; }

int WeaponBasedRecoilCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* WeaponBasedRecoilCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:68342 */ {
    WeaponBasedRecoilCompTemplate* const self =
        const_cast<WeaponBasedRecoilCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int WeaponBasedRecoilCompTemplate::getClassID() const
{
    return CID_WeaponBasedRecoilCompTemplate;
}

IObjectComponent* WeaponBasedRecoilCompTemplate::createComponent()
{
    return new WeaponBasedRecoilComp(this);
}

void* WeaponBasedRecoilCompTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:51778 */ {
    if (classId == CID_WeaponBasedRecoilCompTemplate || classId == CID_RecoilCompTemplate)
        return this;
    return 0;
}

void WeaponBasedRecoilCompTemplate::setRecoilSpeed(float value)
/* RECON: different 33:15382 */ {
    m_recoilSpeed = value;
    m_recoilSpeedPeriod = value != 0.0f ? 3.1400001f / value : 0.0f;
}

void WeaponBasedRecoilCompTemplate::setRecoilSpeedGB(float value)
{
    m_recoilSpeedGB = value;
    if (value == 0.0f)
        m_recoilSpeedGBPeriod = 0.0f;
    else
        m_recoilSpeedGBPeriod = 1.57f / value;
} 

/* RECON_SIMILAR 33:14186 -> 33:38248 dice::hfe::world::DeviationCompTemplate::makeScript(dice::hfe::io::IStream*) [184/299] */ bool WeaponBasedRecoilCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_recoilSize != 0.0f)
        script << "ObjectTemplate.recoil.recoilSize " << m_recoilSize << std::endl;
    if (m_recoilSpeed != 0.0f)
        script << "ObjectTemplate.recoil.recoilSpeed " << m_recoilSpeed << std::endl;

    if (m_recoilSpeedGBPeriod != 0.0f)
        script << "ObjectTemplate.recoil.recoilSpeedGB " << m_recoilSpeedGB << std::endl;
    if (m_recoilForce != 0.0f)
        script << "ObjectTemplate.recoil.recoilForce " << m_recoilForce << std::endl;
    if (m_cameraRecoilSpeed != 0.0f)
        script << "ObjectTemplate.recoil.cameraRecoilSpeed " << m_cameraRecoilSpeed << std::endl;
    if (m_cameraRecoilSize != 0.0f)
        script << "ObjectTemplate.recoil.cameraRecoilSize " << m_cameraRecoilSize << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} 

}  
}  
}  
