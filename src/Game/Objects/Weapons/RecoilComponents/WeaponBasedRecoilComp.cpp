/* RECON: partial 33:2476 */ #line 1 "Game/Objects/Weapons/RecoilComponents/WeaponBasedRecoilComp.cpp"
 
 
 
#include <iostream>
#include "WeaponBasedRecoilComp.h"
#include "../../../../Platform/X87Compat.h"
#include "../../TickConversion.h"

#include <algorithm>
#include <cmath>
#include <cstring>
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

const std::vector<float> dummyVec;
const Vec3 zeroVec(0.0f, 0.0f, 0.0f);

namespace {

const float kTicksPerSecond = 30.0f;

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
/* RECON: unverified */ {
}

RecoilComp::RecoilComp(RecoilCompTemplate* objectTemplate)
    : m_recoilRefCount(1)
    , m_defaultDistribution()
    , m_recoilTemplate(objectTemplate)
{
     
     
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
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<RecoilComp*>(this));
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponRecoilComp*>(const_cast<RecoilComp*>(this));
    return iid == IID_IWeaponRecoilComp
        ? static_cast<IWeaponRecoilComp*>(const_cast<RecoilComp*>(this)) : 0;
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
    return dummyVec;
}

WeaponBasedRecoilComp::WeaponBasedRecoilComp(WeaponBasedRecoilCompTemplate* objectTemplate)
    : RecoilComp(objectTemplate)
    , m_weaponRefCount(1)
    , m_savedRelativePosition()
    , m_recoilEndTick(0)
    , m_returnEndTick(0)
    , m_weaponTemplate(objectTemplate)
{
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
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<WeaponBasedRecoilComp*>(this));
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponRecoilComp*>(const_cast<WeaponBasedRecoilComp*>(this));
    return iid == IID_IWeaponRecoilComp
        ? static_cast<IWeaponRecoilComp*>(const_cast<WeaponBasedRecoilComp*>(this)) : 0;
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

 
 
 
inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] invented row store helper
    row[0] = x; // [CHOSEN, not recovered] invented row store helper
    row[1] = y; // [CHOSEN, not recovered] invented row store helper
    row[2] = z; // [CHOSEN, not recovered] invented row store helper
    row[3] = w; // [CHOSEN, not recovered] invented row store helper
} // [CHOSEN, not recovered] invented row store helper

struct RowMatrix // [CHOSEN, not recovered] invented type, Mat4 lacks row constructor
{ // [CHOSEN, not recovered] invented row matrix type
    Vec4 rows[4]; // [CHOSEN, not recovered] invented row matrix type

    explicit RowMatrix(const Mat4& source) // [CHOSEN, not recovered] invented row matrix copy
    /* RECON: unverified */ { // [CHOSEN, not recovered] invented row matrix copy
        setRow(&rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] call of invented row helper
        setRow(&rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] call of invented row helper
        setRow(&rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] call of invented row helper
        setRow(&rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] call of invented row helper
    } // [CHOSEN, not recovered] invented row matrix copy
}; // [CHOSEN, not recovered] invented row matrix type

inline IPlayerControlObject* findPlayerControlObject(IObject* object) // [CHOSEN, not recovered] inlined parent search, name guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] inlined parent search helper
    while (object) // [CHOSEN, not recovered] inlined parent search helper
    { // [CHOSEN, not recovered] inlined parent search helper
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>( // [CHOSEN, not recovered] inlined parent search helper
            object->queryInterface(IID_IPlayerControlObject)); // [CHOSEN, not recovered] inlined parent search helper
        if (pco) // [CHOSEN, not recovered] inlined parent search helper
            return pco; // [CHOSEN, not recovered] inlined parent search helper
        object = object_detail::LayoutAccess::parent(object); // [CHOSEN, not recovered] inlined parent search helper
    } // [CHOSEN, not recovered] inlined parent search helper
    return 0; // [CHOSEN, not recovered] inlined parent search helper
} // [CHOSEN, not recovered] inlined parent search helper

void WeaponBasedRecoilComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:47157 */ {
    IObject* const root = getRootParent(m_initObject);
    if (m_weaponTemplate->getRecoilForce() > 0.0f)
    {
        IPhysicsNode* const physics = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(root));
        physics->setIsAwake();

        const Mat4& transform = m_initObject->getAbsoluteTransformation();
        const Vec3& axis = *reinterpret_cast<const Vec3*>(&transform.m[8]); // [CHOSEN, not recovered] row view by cast, form guessed
        physics->addAccelerationAtAbsolutePosition(
            m_initObject->getAbsolutePosition(),
            Vec3(-axis.x, -axis.y, -axis.z).scaledBy(m_weaponTemplate->getRecoilForce())); // [CHOSEN, not recovered] negate and scale form guessed

        const float explosionForce = m_weaponTemplate->getRecoilForce();
        if (explosionForce > 5.0f)
        {
            const float explosionRadius = explosionForce > 12.0f ? 12.0f : explosionForce; // [CHOSEN, not recovered] minimum written as conditional expression
            const Vec3& position = m_initObject->getAbsolutePosition();
            GameLogicExplosion::handleExplosion(
                position, explosionRadius, 0, 0.0f,
                0, 0, 0, 0, 0, m_weaponTemplate->getRecoilForce(), 0, 0, 1.0f, true, false); // [CHOSEN, not recovered] getter kept, direct read breaks makeScript
        }
    }

    if (m_recoilEndTick == 0 && m_returnEndTick == 0)
    {
        const RowMatrix transform(m_initObject->getRelativeTransformation()); // [CHOSEN, not recovered] local of invented matrix type
        Vec3* savedPosition = &m_savedRelativePosition; // [CHOSEN, not recovered] pointer local for the destination
        *savedPosition = *reinterpret_cast<const Vec3*>(&transform.rows[3]); // [CHOSEN, not recovered] position row view by cast
    }

     
     

    const unsigned int tick = static_cast<unsigned int>(WorldPref::getTickCount());
    const unsigned int recoilTicks = static_cast<unsigned int>(
        m_weaponTemplate->getRecoilSpeedPeriod() * kTicksPerSecond * 0.5);
    m_recoilEndTick = tick + recoilTicks;
    const unsigned int returnTicks = tick_conversion::recoilReturn(m_weaponTemplate->getRecoilSpeedGBPeriod());
    m_returnEndTick = m_recoilEndTick + returnTicks;

    IPlayerControlObject* const pco = findPlayerControlObject(m_initObject); // [CHOSEN, not recovered] call of guessed inline helper
    if (pco)
    {
        ICameraObject* const cameraInterface = pco->getActiveCamera();
        Camera* const camera = cameraInterface
            ? static_cast<Camera*>(cameraInterface)
            : 0;
        if (camera && m_weaponTemplate->getCameraRecoilSize() > 0.0f)
        {
            camera->addRecoilImpulse(m_weaponTemplate->m_cameraRecoilSpeed, // [CHOSEN, not recovered] direct member read through friend
                                     m_weaponTemplate->m_cameraRecoilSize); // [CHOSEN, not recovered] direct member read through friend
        }
    }
}

RecoilCompTemplate::RecoilCompTemplate()
{
}

RecoilCompTemplate::~RecoilCompTemplate()
/* RECON: unverified */ {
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
    , m_cameraRecoilSpeed(0.0f)
    , m_cameraRecoilSize(0.0f)
{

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
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(const_cast<WeaponBasedRecoilCompTemplate*>(this));
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<WeaponBasedRecoilCompTemplate*>(this)) : 0;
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
{
    if (classId == CID_WeaponBasedRecoilCompTemplate)
        return this;
    return classId == CID_RecoilCompTemplate ? this : 0;
}

void WeaponBasedRecoilCompTemplate::setRecoilSpeed(float value)
{
    m_recoilSpeed = value;
    if (value == 0.0f)
        m_recoilSpeedPeriod = 0.0f;
    else
        m_recoilSpeedPeriod = 3.1400001f / value;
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
