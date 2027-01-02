/* RECON: partial 33:2403 */ #line 1 "Game/Objects/Weapons/SoundComponents/DefaultSoundComp.cpp"
 
 
 
 
#include <iostream>
#include "DefaultSoundComp.h"

#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../Base/SimpleObjectTemplate.h"
#include "../../GenericFireArmTemplate.h"
#include "../../ICameraObject.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../../Sound/BfSound.h"
#include "../../../../Sound/NullSound.h"
#include "../../../../Sound/ObjectSoundNode.h"
#include "../../../../Sound/SoundObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

const char* const kSoundNames[DefaultSoundComp::SoundCount] =
{
    "Fire1P",
    "Fire1P_Outdoor",
    "Fire3P",
    "BoltClick",
    "TriggerClick",
    "SwitchFireRate",
    "Reload1P",
    "Reload3P",
    "Deploy1P",
    "Deploy3P",
    "Zoom"
};

SoundObjectTemplate* addSound(SimpleObjectTemplate* objectTemplate, const char* name)
/* RECON: unverified */ {
    return static_cast<SoundObjectTemplate*>(
        objectTemplate->addSoundTemplate(std::string(name)));
}

}  

DefaultSoundComp::DefaultSoundComp(DefaultSoundCompTemplate* objectTemplate)
    : WeaponComp()
    , m_refCount(1)
    , m_template(objectTemplate)
    , m_alternateParent(0)
    , m_soundNode(0)
    , m_soundsUntilNextPlay(0)
    , m_reloadSampleState(0)
    , m_playBoltClick(true)
    , m_lowRoundsPerMinute(false)
    , m_continuousFirePlaying(false)
    , m_hadFourSampleStart(false)
    , m_enabled(false)
    , m_lastEnableTick(0)
{
     
     

    for (int i = 0; i < SoundCount; ++i)
        m_sounds[i] = 0;
}

void DefaultSoundComp::initComponent(WeaponInitEvent& event)
{
    IObject* const owner = m_initObject;
    m_soundNode = std::auto_ptr<ObjectSoundNode>(new ObjectSoundNode(owner));
    m_lowRoundsPerMinute = event.roundsPerMinute <= 300;

    m_sounds[Fire1P] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Fire1P", owner));
    m_sounds[Fire1POutdoor] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Fire1P_Outdoor", owner));
    m_sounds[Fire3P] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Fire3P", owner));
    m_sounds[BoltClick] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("BoltClick", owner));
    m_sounds[TriggerClick] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("TriggerClick", owner));
    m_sounds[SwitchFireRate] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("SwitchFireRate", owner));
    m_sounds[Reload1P] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Reload1P", owner));
    m_sounds[Reload3P] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Reload3P", owner));
    m_sounds[Deploy1P] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Deploy1P", owner));
    m_sounds[Deploy3P] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Deploy3P", owner));
    m_sounds[Zoom] = static_cast<ISound*>(
        event.firearmTemplate->createSoundFromTemplate("Zoom", owner));

     
     
    if (!m_sounds[Fire1P])
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Missing sound Fire1P"; // [CHOSEN, not recovered] removed diagnostic, text guessed
        m_sounds[Fire1P] = m_sounds[Fire1POutdoor];
        m_sounds[Fire1POutdoor] = 0;
    }

    for (int i = 0; i < SoundCount; ++i)
    {
        if (m_sounds[i])
            m_sounds[i]->setParent(m_soundNode.get());
    }
}

DefaultSoundComp::~DefaultSoundComp()
/* RECON: different 33:27245 33:31837 33:51350 */ {
    for (int i = 0; i < SoundCount; ++i)
    {
        if (m_sounds[i])
            m_sounds[i]->release();
    }
}
void DefaultSoundComp::updateComponent(float, unsigned int) {}

void DefaultSoundComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:17758 */ {
    if (m_soundsUntilNextPlay > 0)
    {
        --m_soundsUntilNextPlay;
        return;
    }
    if (m_continuousFirePlaying)
        return;

    Vec3 position = Vec3::getZero();
    IPlayer* const player = firearm()->getPlayer();
    if (player)
    {
        ICameraObject* const camera = player->getCamera();
        IObject* const cameraObject = camera
            ? static_cast<IObject*>(camera->queryInterface(IID_IObject))
            : 0;
         
         
        position = cameraObject->getAbsolutePosition();
    }

    ISound* sound = m_sounds[Fire3P];
    if ((m_sounds[Fire1P] || m_sounds[Fire1POutdoor]) && is1P())
    {
        sound = (!m_sounds[Fire1POutdoor] || !g_bfSound->isOutdoors(position))
            ? m_sounds[Fire1P]
            : m_sounds[Fire1POutdoor];
    }

    if (!sound)
        return;

    int sampleCount = 0;
    sound->getTemplate()->getFilenames(&sampleCount);
    if (sampleCount == 1)
    {
        const bool continuous = static_cast<int>(event.fireRate) == 2;
        m_continuousFirePlaying = continuous;

        int playCount = event.maxProjectilesToFire;
        if (continuous)
        {
            playCount = 0;
        }
        else if (playCount > 1)
        {
            if (m_lowRoundsPerMinute)
                playCount = 1;
            else
                m_soundsUntilNextPlay = playCount - 1;
        }
        sound->play(playCount);
    }
    else if (sampleCount == 4)
    {
        int sample = 0;
        if (event.componentState)
        {
            m_hadFourSampleStart = true;
            sample = 1;
        }
        else
        {
            if (m_hadFourSampleStart)
                sample = event.fireStrength >= 0.5f ? 3 : 2;
            m_hadFourSampleStart = false;
        }
        sound->playSample(sample, 1);
    }
}

void DefaultSoundComp::stop() { fireStop(false); }

void DefaultSoundComp::fireStop(bool)
{
    if (!m_continuousFirePlaying)
        return;

    if (m_sounds[Fire1POutdoor])
        m_sounds[Fire1POutdoor]->stop();
    if (m_sounds[Fire1P])
        m_sounds[Fire1P]->stop();
    if (m_sounds[Fire3P])
        m_sounds[Fire3P]->stop();
    m_continuousFirePlaying = false;
}

bool DefaultSoundComp::requestFire(bool, bool alternate)
{
    if (alternate)
        fireStop(alternate);
    return true;
}

void DefaultSoundComp::reload(ReloadState state)
{
    const int stateValue = static_cast<int>(state);
    if (stateValue == 2)
        return;

    int soundIndex = is1P() ? Reload1P : Reload3P;
    if (m_sounds[soundIndex])
    {
        int sampleCount = 0;
        m_sounds[soundIndex]->getTemplate()->getFilenames(&sampleCount);

        if (stateValue == 7)
        {
            if (sampleCount == 2)
                m_sounds[soundIndex]->playSample(1, 1);
        }
        else if (sampleCount == 1 || sampleCount == 2)
        {
            if (!m_sounds[soundIndex]->isPlaying())
                m_sounds[soundIndex]->playSample(0, 1);
        }
        else if (sampleCount == 3)
        {
            int sample = -1;
            switch (stateValue)
            {
            case 3:
                break;
            case 4:
                m_reloadSampleState = 1;
                sample = 0;
                break;
            case 5:
                sample = 1;
                break;
            case 6:
                sample = m_reloadSampleState != 0 ? 1 : 0;
                m_reloadSampleState = 2;
                break;
            default:
                Debug(DEBUGTYPE_6,
                      "Game/Objects/Weapons/SoundComponents/DefaultSoundComp.cpp", 265, "").getStream()
                    << "Unhandled reload state";
                break;
            }

            if (sample >= 0)
                m_sounds[soundIndex]->playSample(sample, 1);
        }
    }

    m_playBoltClick = true;
    m_soundsUntilNextPlay = 0;
}
static int stub_10(int*) /* RECON: stub 33:21322 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; } void DefaultSoundComp::postReload()
{
    if (m_reloadSampleState != 2)
        return;

    int soundIndex = is1P() ? Reload1P : Reload3P;
    if (m_sounds[soundIndex])
    {
        int sampleCount = 0;
        m_sounds[soundIndex]->getTemplate()->getFilenames(&sampleCount);
        if (sampleCount == 3)
            m_sounds[soundIndex]->playSample(2, 1);
    }
    m_reloadSampleState = 0;
}
void DefaultSoundComp::outOfAmmo(bool triggerClick)
/* RECON: different 33:32876 */ {
    stop();
    if (is1P())
    {
        ISound* sound = 0;
        if (m_playBoltClick)
            sound = m_sounds[BoltClick];
        else if (triggerClick)
            sound = m_sounds[TriggerClick];

        if (sound)
            sound->play();
    }
    m_playBoltClick = false;
}
static int stub_12(int*) /* RECON: stub 33:32876 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }
void DefaultSoundComp::enable()
{
    if (m_enabled)
        return;

    m_enabled = true;
    if (!isBackstepping())
    {
        if (WorldPref::getTickCount() - m_lastEnableTick > 9)
        {
            ISound* const deploy = m_sounds[is1P() ? Deploy1P : Deploy3P];
            if (deploy)
            {
                deploy->play();
            }
            else
            {
                char message[336];
                (void)message;
            }
        }
         
        m_lastEnableTick = WorldPref::getTickCount();
    }

    m_soundsUntilNextPlay = 0;
    m_hadFourSampleStart = false;
    m_reloadSampleState = 0;
    m_continuousFirePlaying = false;
    m_playBoltClick = false;
}

void DefaultSoundComp::toggleCamera()
{
    if (is1P() && m_sounds[Zoom])
        m_sounds[Zoom]->play();
}

void DefaultSoundComp::postSwitchFireRate(FireRate)
{
    if (is1P() && m_sounds[SwitchFireRate])
        m_sounds[SwitchFireRate]->play();
    m_soundsUntilNextPlay = 0;
}

void DefaultSoundComp::disable()
{
    if (!m_enabled)
        return;

    m_enabled = false;
    fireStop(false);

    if (m_sounds[Reload1P])
        m_sounds[Reload1P]->forceStop();
    if (m_sounds[Reload3P])
        m_sounds[Reload3P]->forceStop();

    if (!isBackstepping())
    {
        if (m_sounds[Deploy1P])
            m_sounds[Deploy1P]->forceStop();
        if (m_sounds[Deploy3P])
            m_sounds[Deploy3P]->forceStop();
    }

    if (m_sounds[Zoom])
        m_sounds[Zoom]->forceStop();
}

bool DefaultSoundComp::is1P()
/* RECON: different 33:20490 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    return player && player->hasFirstPersonView();
}

bool DefaultSoundComp::isBackstepping() const
/* RECON: different 33:23042 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    return player && player->testFlags(g_playerFlagBit3);
}

bool DefaultSoundComp::getNoisy() const
{
    return m_template->getNoisy();
}

int DefaultSoundComp::getMaxSoundsPerBurst() const
{
    return m_template->getMaxSoundsPerBurst();
}

DefaultSoundCompTemplate::DefaultSoundCompTemplate()
    : m_refCount(1)
    , m_noisy(true)
    , m_maxSoundsPerBurst(-1)
{
}

IObjectComponent* DefaultSoundCompTemplate::createComponent()
{
    return new DefaultSoundComp(this);
}
void DefaultSoundCompTemplate::setTemplate(IObjectTemplate* objectTemplate)
{
    initTemplates(static_cast<SimpleObjectTemplate*>(objectTemplate), 0u);
}
void DefaultSoundCompTemplate::initTemplates(
    SimpleObjectTemplate* objectTemplate, unsigned int flags)
/* RECON: different 33:35618 */ {
    IObjectTemplate* const active = objectTemplateManager->getActiveObjectTemplate();

    SoundObjectTemplate* sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Fire1P]);
    sound->impl()->setIs3dSound(false);
    sound->impl()->setLoopCount(0);

    if ((flags & 2u) == 0)
    {
        sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Fire1POutdoor]);
        sound->impl()->setIs3dSound(false);
        sound->impl()->setLoopCount(0);
    }

    sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Fire3P]);
    sound->impl()->setIs3dSound(true);
    sound->impl()->setMinDistance(2.0f);
    sound->impl()->setLoopCount(0);

    if ((flags & 1u) == 0)
    {
        sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::BoltClick]);
        sound->impl()->setIs3dSound(false);
        sound->impl()->setLoopCount(1);
        sound->impl()->setReverbLevel(0.5f);

        sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::TriggerClick]);
        sound->impl()->setIs3dSound(false);
        sound->impl()->setLoopCount(1);
        sound->impl()->setReverbLevel(0.3f);

        sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::SwitchFireRate]);
        sound->impl()->setIs3dSound(false);
        sound->impl()->setLoopCount(1);
        sound->impl()->setReverbLevel(0.3f);
    }

    sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Reload1P]);
    sound->impl()->setIs3dSound(false);
    sound->impl()->setLoopCount(1);

    sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Reload3P]);
    sound->impl()->setIs3dSound(true);
    sound->impl()->setLoopCount(1);
    sound->impl()->setMinDistance(0.5f);

    sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Deploy1P]);
    sound->impl()->setIs3dSound(false);
    sound->impl()->setLoopCount(1);
    sound->impl()->setStopType(0);

    sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Deploy3P]);
    sound->impl()->setIs3dSound(true);
    sound->impl()->setLoopCount(1);
    sound->impl()->setMinDistance(0.5f);
    sound->impl()->setStopType(0);

    sound = addSound(objectTemplate, kSoundNames[DefaultSoundComp::Zoom]);
    sound->impl()->setIs3dSound(false);
    sound->impl()->setLoopCount(1);

    objectTemplateManager->setActiveObjectTemplate(active);
}

bool DefaultSoundCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!m_noisy)
        script << "ObjectTemplate.sound.noisy " << m_noisy << std::endl;
    if (m_maxSoundsPerBurst != -1)
        script << "ObjectTemplate.sound.maxSoundsPerBurst " << m_maxSoundsPerBurst << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void DefaultSoundComp::addRef() { ++m_refCount; }

int DefaultSoundComp::getRef() { return m_refCount; }
int DefaultSoundComp::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}
void* DefaultSoundComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return static_cast<IObjectComponent*>(const_cast<DefaultSoundComp*>(this));
    if (iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<DefaultSoundComp*>(this));
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponSoundComp*>(const_cast<DefaultSoundComp*>(this));
    return iid == IID_IWeaponSoundComp
        ? static_cast<IWeaponSoundComp*>(const_cast<DefaultSoundComp*>(this))
        : 0;
}
unsigned int DefaultSoundComp::getInterfaceID() const
{
    return IID_IWeaponSoundComp;
}
bool DefaultSoundComp::preUpdate() { return false; }
bool DefaultSoundComp::isSelectable() const { return true; }

void DefaultSoundComp::fireComplete(unsigned int) {}

bool DefaultSoundComp::requestReload(bool) { return true; }

void DefaultSoundComp::stoppedTracking() {}

void DefaultSoundComp::postChangeTarget(IObject*) {}

GenericFireArm* DefaultSoundComp::firearm() const
/* RECON: unverified */ {
    return m_alternateParent
        ? m_alternateParent
        : static_cast<GenericFireArm*>(m_initObject);
}

void DefaultSoundComp::projectileWasReset(IObject*) {}

bool DefaultSoundComp::busy() { return false; }

void DefaultSoundComp::exit() {}

void DefaultSoundComp::destroy() {}
void DefaultSoundComp::pickup() {}

void DefaultSoundComp::reset() {}

void DefaultSoundComp::setAlternateParent(GenericFireArm* firearmObject)
{
    m_alternateParent = firearmObject;
}

void DefaultSoundCompTemplate::addRef() { ++m_refCount; }

int DefaultSoundCompTemplate::getRef() { return m_refCount; }

int DefaultSoundCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* DefaultSoundCompTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return static_cast<IWeaponCompTemplate*>(const_cast<DefaultSoundCompTemplate*>(this));
    if (iid == IID_IObjectTemplateComponent)
        return static_cast<IWeaponCompTemplate*>(const_cast<DefaultSoundCompTemplate*>(this));
    if (iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(const_cast<DefaultSoundCompTemplate*>(this));
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<DefaultSoundCompTemplate*>(this))
        : 0;
}
unsigned int DefaultSoundCompTemplate::getInterfaceID()
{
    return IID_IWeaponSoundCompTemplate;
}

void DefaultSoundCompTemplate::objectCreated(IObject*) {}

void DefaultSoundCompTemplate::objectDestroyed(IObject*) {}

void* DefaultSoundCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == CID_DefaultSoundCompTemplate ? this : 0;
}

unsigned int DefaultSoundCompTemplate::getClassID() const
{
    return CID_DefaultSoundCompTemplate;
}

}  
}  
}  
/* RECON: missing 33:19324 dice::hfe::world::IWeaponSoundComp::~IWeaponSoundComp */
/* RECON: missing 33:46523 dice::hfe::world::IWeaponSoundComp::~IWeaponSoundComp */
