/* RECON: partial 33:2616 */ #line 1 "Game/Objects/Weapons/ZoomComponents/DefaultZoomComp.cpp"
 
 
 
 
#include <iostream>
#include "DefaultZoomComp.h"
#include "../../TickConversion.h"
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
 
#include "../../../../Geom/NativeGeometrySlots.h"
#endif

#include <cstddef>
#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../Game/Soldier.h"
#include "../../IObject.h"
#include "../../IPlayer.h"
#include "../../IWeaponHudComp.h"
#include "../../WeaponHudCompTemplate.h"    
#include "../../ObjectLayoutAccess.h"
#include "../../GeometryPartAccess.h"
#include "../../../../Core/EventManager.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

 
 
 
#if defined(_MSC_VER)
typedef int (__thiscall *GeometryGetIntFn)(void*);
typedef void (__thiscall *GeometrySetLodFn)(void*, int);
typedef void* (__thiscall *GeometryGetTemplateFn)(void*);
const std::size_t kGeometryGetTemplateSlot = 0x38 / 4;
const std::size_t kGeometryGetSubgeomSlot = 0x70 / 4;
const std::size_t kGeometrySetLodSlot = 0x78 / 4;
const std::size_t kGeometryGetLodSlot = 0x7C / 4;
const std::size_t kGeometryGetLodCountSlot = 0x80 / 4;
#endif

#if defined(_MSC_VER)
void** geometryVtable(void* geometry)
/* RECON: unverified */ {
    return *reinterpret_cast<void***>(geometry);
}

int geometryGetSubgeom(void* geometry)
/* RECON: unverified */ {
    return ((GeometryGetIntFn)(
        geometryVtable(geometry)[kGeometryGetSubgeomSlot]))(geometry);
}

void geometrySetLod(void* geometry, int lod)
/* RECON: unverified */ {
    ((GeometrySetLodFn)(
        geometryVtable(geometry)[kGeometrySetLodSlot]))(geometry, lod);
}

int geometryGetLod(void* geometry)
/* RECON: unverified */ {
    return ((GeometryGetIntFn)(
        geometryVtable(geometry)[kGeometryGetLodSlot]))(geometry);
}

int geometryGetLodCount(void* geometry)
/* RECON: unverified */ {
    return ((GeometryGetIntFn)(
        geometryVtable(geometry)[kGeometryGetLodCountSlot]))(geometry);
}

void* geometryGetTemplate(void* geometry)
/* RECON: unverified */ {
    return ((GeometryGetTemplateFn)(
        geometryVtable(geometry)[kGeometryGetTemplateSlot]))(geometry);
}

inline int geometryCallGetSubgeom(void* geometry) /* RECON: unverified */ { return geometryGetSubgeom(geometry); }
inline int geometryCallGetLod(void* geometry) /* RECON: unverified */ { return geometryGetLod(geometry); }
#else
typedef int (*GeometryVirtualIntFn)(void*);

inline int geometryCallGetSubgeom(void* geometry)
/* RECON: unverified */ {
    return ((GeometryVirtualIntFn)((*reinterpret_cast<void***>(geometry))[0x74 / 4]))(geometry);
}

inline int geometryCallGetLod(void* geometry)
/* RECON: unverified */ {
    return ((GeometryVirtualIntFn)((*reinterpret_cast<void***>(geometry))[0x80 / 4]))(geometry);
}
 
int geometryGetSubgeom(void* geometry) /* RECON: unverified */ { return geometry_part::getSubgeom(geometry); }
void geometrySetLod(void* geometry, int lod) /* RECON: unverified */ { geometry_part::setLod(geometry, lod); }
int geometryGetLod(void* geometry) /* RECON: unverified */ { return geometry_part::getLod(geometry); }
int geometryGetLodCount(void* geometry) /* RECON: unverified */ { return geometry_part::getLodCount(geometry); }
void* geometryGetTemplate(void* geometry) /* RECON: unverified */ { return geometry_part::getTemplate(geometry); }
#endif

}  

DefaultZoomComp::DefaultZoomComp(DefaultZoomCompTemplate* objectTemplate)
    : ZoomComp(objectTemplate)
    , m_refCount(1)
    , m_currentZoom(0)
    , m_changeTick(0)
    , m_pendingZoomLod(false)
    , m_signalToggle(false)
    , m_pendingFov(false)
    , m_dword28(0)
    , m_waitingForBusy(false)
    , m_defaultTemplate(objectTemplate)
{
}

DefaultZoomComp::~DefaultZoomComp()
{
}

void DefaultZoomComp::updateComponent(float, unsigned int)
/* RECON: different 33:37622 */ {
    IPlayer* const player = firearm()->getPlayer();

    if (m_pendingZoomLod)
    {
        const unsigned int completesAt =
            m_changeTick + static_cast<unsigned int>(m_defaultTemplate->getZoomDelayInTicks());
        if (completesAt <= static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            setZoomLod(m_defaultTemplate->getZoomLod());
            m_pendingZoomLod = false;
        }
    }

    if (m_pendingFov)
    {
        const unsigned int completesAt =
            m_changeTick + static_cast<unsigned int>(m_defaultTemplate->getChangeFovDelayInTicks());
        if (completesAt <= static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            if (player)
                player->setFov(m_defaultTemplate->getZoomFactors()[m_currentZoom], 0.0f);
            m_pendingFov = false;
        }
    }

    if (player && !player->getOverheadCameraEnabled())
    {
        if (!m_pendingFov
            && player->getEndFov() != m_defaultTemplate->getZoomFactors()[m_currentZoom])
        {
            player->setFov(m_defaultTemplate->getZoomFactors()[m_currentZoom], 0.0f);
        }

        const int lod = getZoomLod();
        if (!m_pendingZoomLod && m_currentZoom != 0 && lod != -1
            && lod != m_defaultTemplate->getZoomLod())
        {
            setZoomLod(m_defaultTemplate->getZoomLod());
        }
    }

    if (m_waitingForBusy)
    {
        if (!firearm()->busyExcept(static_cast<IWeaponZoomComp*>(this), false))
        {
            m_signalToggle = true;
            m_waitingForBusy = false;
        }
    }
}

void DefaultZoomComp::toggle(TemplateMessage message)
/* RECON: different 33:20410 */ {
    if (message != static_cast<TemplateMessage>(7))
        return;

    const std::vector<float>& factors = m_defaultTemplate->getZoomFactors();
    if (factors.size() <= 1)
        return;

     
    for (unsigned int i = 0; i < factors.size(); ++i)
    {
        if (static_cast<int>(i) == m_currentZoom)
        {
            ++i;
            if (i < factors.size())
                changeZoom(static_cast<int>(i), false);
            else
                changeZoom(0, false);
        }
    }
}

bool DefaultZoomComp::busy()
/* RECON: different 33:17387 */ {
    bool result = false;
    if (m_pendingZoomLod || m_waitingForBusy)
        result = true;
    else
    {
        const unsigned int delay = static_cast<unsigned int>(m_defaultTemplate->getZoomDelayInTicks());
        const unsigned int completesAt = delay + m_changeTick;
        if (completesAt > static_cast<unsigned int>(WorldPref::getTickCount()))
            result = true;
    }
    return result;
}

void DefaultZoomComp::changeZoom(int camera, bool immediate)
/* RECON: different 33:40344 */ {
    IPlayer* const player = firearm()->getPlayer();
    if (!player || camera == m_currentZoom)
        return;

    m_changeTick = static_cast<unsigned int>(WorldPref::getTickCount());
    if (immediate)
    {
        player->setFov(m_defaultTemplate->getZoomFactors()[camera], 0.0f);
    }
    else if (m_defaultTemplate->getChangeFovDelay() == -1.0f)
    {
        player->setFov(m_defaultTemplate->getZoomFactors()[camera],
                       m_defaultTemplate->getZoomDelay());
    }
    else if (camera == 0)
    {
        player->setFov(m_defaultTemplate->getZoomFactors()[0], 0.0f);
    }
    else
    {
        m_pendingFov = true;
    }

    m_currentZoom = camera;
    if (m_defaultTemplate->getZoomLod() > 0)
    {
        if (camera != 0)
        {
            if (m_defaultTemplate->getZoomDelayInTicks() != 0 && !immediate)
                m_pendingZoomLod = true;
            else
                setZoomLod(m_defaultTemplate->getZoomLod());
        }
        else
        {
            setZoomLod(0);
        }
    }

     
     
     
     
     
    IWeaponHudComp* const weaponHud = static_cast<IWeaponHudComp*>(
        object_detail::LayoutAccess::weaponHudComponent(firearm()));
    if (is1P() && weaponHud && weaponHud->getHudInfo()->altGuiIndex != -1)
        eventManager->postEvent(ECHud, 31, this, 0.0f);
}

void DefaultZoomComp::reset()
/* RECON: different 33:61832 */ {
    m_pendingZoomLod = false;
    IPlayer* const player = firearm()->getPlayer();
    if (!player || m_currentZoom == 0)
        return;

    m_currentZoom = 0;
    player->setFov(m_defaultTemplate->getZoomFactors()[0], m_defaultTemplate->getZoomDelay());
    if (m_defaultTemplate->getZoomLod() > 0)
        setZoomLod(0);
    if (is1P())
        eventManager->postEvent(ECHud, 31, this, 0.0f);
}

 
void DefaultZoomComp::postFire(WeaponFireEvent&)
{
}

void DefaultZoomComp::fireComplete(unsigned int)
{
    if (m_defaultTemplate->getZoomOutAfterFire() && m_currentZoom != 0)
        m_waitingForBusy = true;
}

float DefaultZoomComp::getMouseSpeedMod()
{
    return m_currentZoom > 0 ? m_defaultTemplate->getMouseSpeedMod() : 1.0f;
}

void DefaultZoomComp::setZoomLod(int lod)
/* RECON: different 33:31819 */ {
    if (lod != 0 && !is1P())
        return;

    void* const geometry = object_detail::LayoutAccess::geometry(
        static_cast<IObject*>(firearm()));
    if (!geometry || geometryGetSubgeom(geometry) != 0)
        return;
    if (lod >= geometryGetLodCount(geometry))
        return;

    if (lod == 0
        && geometryGetTemplate(geometry)
        && geometryGetLodCount(geometry) > 2
        && firearm()->getWeaponState() <= 0
        && geometry_part::templateNameEquals(geometryGetTemplate(geometry), "insgr_rpg"))
    {
        geometrySetLod(geometry, 2);
    }
    else
    {
        geometrySetLod(geometry, lod);
    }
}

int DefaultZoomComp::getZoomLod()
{
    void* const geometry = object_detail::LayoutAccess::geometry(
        static_cast<IObject*>(firearm()));
    if (geometry && geometryCallGetSubgeom(geometry) == 0)
        return geometryCallGetLod(geometry);
    return -1;
}

void DefaultZoomComp::changeViewMode()
{
    if (m_currentZoom == 0)
        return;
    if (is1P())
        return;
    changeZoom(0, false);
}

void DefaultZoomComp::setCameraNr(int camera)
{
    changeZoom(camera, true);
}

void DefaultZoomComp::reload(ReloadState)
{
    if (m_currentZoom != 0)
        changeZoom(0, false);
}

bool DefaultZoomComp::is1P() const
/* RECON: different 33:60056 */ {
    IPlayer* const player = firearm()->getPlayer();
    if (!player)
        return false;
    if (player != playerManager->getLocalHumanPlayer())
        return false;
    if (player->hasFirstPersonView())
        return true;
    return false;
}

float DefaultZoomComp::getZoomFactor(unsigned int index) const
/* RECON: different 33:31471 */ {
    const std::vector<float>& factors = m_defaultTemplate->getZoomFactors();
    if (index < factors.size())
        return factors[index];
    return -1.0f;
}

bool DefaultZoomComp::allowEffects() const
{
    if (m_defaultTemplate->getDisableMuzzleWhenZoomed() == true
        && m_currentZoom != 0 && is1P() == true)
        return false;
    return true;
}

DefaultZoomCompTemplate::DefaultZoomCompTemplate()
    : ZoomCompTemplate()
    , m_refCount(1)
    , m_zoomLod(0)
    , m_zoomOutAfterFire(false)
    , m_mouseSpeedMod(1.0f)
    , m_disableMuzzleWhenZoomed(false)
{
    m_zoomFactors.push_back(0.0f);
    setZoomDelay(0.5f);
    setChangeFovDelay(-1.0f);
}
static int stub_34(int*) /* RECON: stub 33:67727 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_34(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_34(a); } return x+y+z; }
IObjectComponent* DefaultZoomCompTemplate::createComponent()
{
    return new DefaultZoomComp(this);
}

void DefaultZoomCompTemplate::addZoomFactor(float value)
{
    for (unsigned int i = 0; i < m_zoomFactors.size(); ++i)
    {
        if (m_zoomFactors[i] == value)
            return;
    }
    m_zoomFactors.push_back(value);
}

void DefaultZoomCompTemplate::setZoomDelay(float value)
{
     
    m_zoomDelay = value;
    m_zoomDelayInTicks = tick_conversion::stored(value);
}

void DefaultZoomCompTemplate::setChangeFovDelay(float value)
{
     
    m_changeFovDelay = value;
    m_changeFovDelayInTicks = tick_conversion::stored(value);
}

bool DefaultZoomCompTemplate::makeScript(io::IStream* stream)
{
    if (!ZoomCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    if (m_zoomDelay != 0.5f)
        script << "ObjectTemplate.zoom.zoomDelay " << m_zoomDelay << std::endl;
    if (m_zoomLod != 0)
        script << "ObjectTemplate.zoom.zoomLod " << m_zoomLod << std::endl;
    for (unsigned int i = 0; i < m_zoomFactors.size(); ++i)
        script << "ObjectTemplate.zoom.addZoomFactor " << m_zoomFactors[i] << std::endl;
    if (m_changeFovDelay != -1.0f)
        script << "ObjectTemplate.zoom.changeFovDelay " << m_changeFovDelay << std::endl;
    if (m_zoomOutAfterFire)
        script << "ObjectTemplate.zoom.zoomOutAfterFire " << m_zoomOutAfterFire << std::endl;
    if (m_mouseSpeedMod != 1.0f)
        script << "ObjectTemplate.zoom.mouseSpeedMod " << m_mouseSpeedMod << std::endl;
    if (m_disableMuzzleWhenZoomed)
        script << "ObjectTemplate.zoom.disableMuzzleWhenZoomed " << m_disableMuzzleWhenZoomed;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void DefaultZoomComp::addRef()
{
    ++m_refCount;
}

int DefaultZoomComp::getRef()
{
    return m_refCount;
}

int DefaultZoomComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* DefaultZoomComp::queryInterface(unsigned int iid) const
/* RECON: different 33:40966 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return const_cast<DefaultZoomComp*>(this);
    if (iid == IID_IWeaponComp)
    {
        return static_cast<IWeaponZoomComp*>(
            const_cast<DefaultZoomComp*>(this));
    }
    return iid == IID_IWeaponZoomComp
        ? static_cast<IWeaponZoomComp*>(const_cast<DefaultZoomComp*>(this))
        : 0;
}

unsigned int DefaultZoomComp::getInterfaceID() const
{
    return IID_IWeaponZoomComp;
}

bool DefaultZoomComp::requestFire(bool, bool)
{
    return true;
}

bool DefaultZoomComp::getSignalToggle()
{
    const bool result = m_signalToggle;
    m_signalToggle = false;
    return result;
}

int DefaultZoomComp::getCameraNr() const
{
    return m_currentZoom;
}

void DefaultZoomComp::changeTarget(int)
{
}

void DefaultZoomCompTemplate::addRef()
{
    ++m_refCount;
}

int DefaultZoomCompTemplate::getRef()
{
    return m_refCount;
}

DefaultZoomCompTemplate::~DefaultZoomCompTemplate()
/* RECON: unverified */ {
}

int DefaultZoomCompTemplate::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
void* DefaultZoomCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:20589 */ {
    DefaultZoomCompTemplate* const self = const_cast<DefaultZoomCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return self;
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(self)
        : 0;
}

 
void* DefaultZoomCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_DefaultZoomCompTemplate)
        return this;
    return classId == CID_ZoomCompTemplate ? static_cast<void*>(this) : 0;
}

unsigned int DefaultZoomCompTemplate::getClassID() const
{
    return CID_DefaultZoomCompTemplate;
}

}  
}  
}  
/* RECON: missing 33:12968 _ZThn16_N4dice3hfe5world8ZoomComp16postChangeTargetEPNS1_7IObjectE */
/* RECON: missing 33:15244 _ZThn16_N4dice3hfe5world8ZoomComp18projectileWasResetEPNS1_7IObjectE */
/* RECON: missing 33:15779 _ZThn16_N4dice3hfe5world8ZoomComp18postSwitchFireRateENS1_8FireRateE */
/* RECON: missing 33:16237 _ZThn16_N4dice3hfe5world8ZoomComp6pickupEv */
/* RECON: missing 33:18948 _ZThn16_NK4dice3hfe5world8ZoomComp15allowTargetSeekEv */
/* RECON: missing 33:19452 dice::hfe::world::ZoomComp::isSelectable */
/* RECON: missing 33:21094 dice::hfe::world::ZoomComp::preUpdate */
/* RECON: missing 33:25368 dice::hfe::world::ZoomCompTemplate::objectDestroyed */
/* RECON: missing 33:27376 _ZThn16_N4dice3hfe5world8ZoomComp9preUpdateEv */
/* RECON: missing 33:27975 dice::hfe::world::ZoomComp::projectileWasReset */
/* RECON: missing 33:31028 dice::hfe::world::ZoomComp::pickup */
/* RECON: missing 33:31428 dice::hfe::world::ZoomComp::allowTargetSeek */
/* RECON: missing 33:31546 _ZThn16_N4dice3hfe5world8ZoomComp4exitEv */
/* RECON: missing 33:33413 dice::hfe::world::ZoomComp::getZoomFactor */
/* RECON: missing 33:34623 dice::hfe::world::ZoomComp::stoppedTracking */
/* RECON: missing 33:35609 dice::hfe::world::ZoomComp::postSwitchFireRate */
/* RECON: missing 33:36707 _ZThn16_N4dice3hfe5world8ZoomComp4stopEv */
/* RECON: missing 33:38090 dice::hfe::world::ZoomComp::postReload */
/* RECON: missing 33:38145 _ZThn16_N4dice3hfe5world8ZoomComp8fireStopEb */
/* RECON: missing 33:38340 _ZThn16_N4dice3hfe5world8ZoomComp7destroyEv */
/* RECON: missing 33:39384 dice::hfe::world::ZoomComp::destroy */
/* RECON: missing 33:40186 _ZThn16_N4dice3hfe5world8ZoomComp9outOfAmmoEb */
/* RECON: missing 33:40936 _ZThn16_N4dice3hfe5world8ZoomComp13requestReloadEb */
/* RECON: missing 33:40949 dice::hfe::world::ZoomComp::stop */
/* RECON: missing 33:41608 dice::hfe::world::ZoomComp::initComponent */
/* RECON: missing 33:42736 dice::hfe::world::ZoomComp::getPrevCameraId */
/* RECON: missing 33:42742 dice::hfe::world::ZoomComp::fireStop */
/* RECON: missing 33:45382 _ZThn16_NK4dice3hfe5world8ZoomComp15getPrevCameraIdEv */
/* RECON: missing 33:47354 dice::hfe::world::ZoomComp::postChangeTarget */
/* RECON: missing 33:47461 _ZThn16_N4dice3hfe5world8ZoomComp6enableEv */
/* RECON: missing 33:47517 dice::hfe::world::ZoomComp::exit */
/* RECON: missing 33:50122 dice::hfe::world::ZoomCompTemplate::getInterfaceID */
/* RECON: missing 33:51885 _ZThn16_N4dice3hfe5world8ZoomComp13initComponentERNS1_15WeaponInitEventE */
/* RECON: missing 33:52532 _ZThn16_N4dice3hfe5world8ZoomComp10postReloadEv */
/* RECON: missing 33:52616 dice::hfe::world::ZoomCompTemplate::objectCreated */
/* RECON: missing 33:52711 dice::hfe::world::ZoomComp::getChangeCameraId */
/* RECON: missing 33:52819 _ZThn16_N4dice3hfe5world8ZoomComp15stoppedTrackingEv */
/* RECON: missing 33:54011 _ZThn16_NK4dice3hfe5world8ZoomComp12isSelectableEv */
/* RECON: missing 33:54321 dice::hfe::world::ZoomComp::requestReload */
/* RECON: missing 33:66040 dice::hfe::world::ZoomCompTemplate::setTemplate */
/* RECON: missing 33:67476 dice::hfe::world::ZoomComp::outOfAmmo */
/* RECON: missing 33:67558 _ZThn16_NK4dice3hfe5world8ZoomComp17getChangeCameraIdEv */
/* RECON: missing 33:68083 dice::hfe::world::ZoomComp::enable */
