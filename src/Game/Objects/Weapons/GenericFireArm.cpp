/* RECON: partial 33:2273 */ #line 1 "Game/Objects/Weapons/GenericFireArm.cpp"
 
 
 
 
#include <iostream>
#include "GenericFireArm.h"
#include "../../../Platform/X87Compat.h"
#include "../GeometryPartAccess.h"    
#include "../Game/TriggerManager.h"
#include "FireComponents/FireComp.h"
#include "AmmoComponents/AmmoComp.h"            
#include "AnimationComponents/AnimationComp.h"
#include "RecoilComponents/WeaponBasedRecoilComp.h"
#include "RecoilComponents/SoldierBasedRecoilComp.h"
#include <typeinfo>
#include "ZoomComponents/ZoomComp.h"

#include "../../../AI/AIInterface/AIInstance.h"
#include "../GenericFireArmTemplate.h"
#include "../Game/Soldier.h"
#include "../TemplateLeaves.h"
#include "../GameLogicComp/IRadioGLComp.h"
#include "../IItemContainerObject.h"
#include "../IObject.h"
#include "../IWeaponHudComp.h"                  
#include "../ObjectLayoutAccess.h"
#include "../IPlayer.h"
#include "../Game/RotationalBundle.h"
#include "../Projectiles/GenericProjectile.h"
#include "../../IGameLogic.h"
#include "../../Utility/Vars.h"
#include "../../../Animation/BoneAnimation/AnimationSystem.h"
#include "../../../Core/Debug.h"
#include "../../../Core/EventManager.h"
#include "../../../Core/Ids.h"
#include "../Base/SimpleObjectTemplate.h"                     
#include "../../../AI/AIInterface/BFKnowledge/WeaponTemplateManager.h"   
#include "../../../AI/AIInterface/BFKnowledge/WeaponTemplate.h"          
#include "../../../AI/AIInterface/BFKnowledge/IWeapon.h"                 
#include "../../../Core/StringUtil.h"
#include "../../../Core/System.h"                                      
#include "../../../IO/Console/IConsoleSaveable.h"
#include "../../../IO/Input/PlayerInput.h"
#include "../../../Math/Mat4.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/SoldierResponse.h"
#include "../Projectiles/ProjectileCompTemplates.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Scene/Object/PlayerScoreData.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <vector>

#include "../../../AI/AIInterface/BFKnowledge/BFCollisionHandler.h"
#include "../../../AI/AIDLL/AI/Main/CommonSingletonServer.h"

namespace dice {
namespace hfe {
extern bool g_godMode; // [CHOSEN, not recovered] boolean type inferred from byte test
namespace world {

 
void GenericFireArmTemplate::templateInitialize() {}

 
extern IBase* heightmapCluster;

namespace {

const float kTicksPerSecond   = 30.0f;    
const float kRedeployInterval =  2.0f;    
 
const bool g_damageDebugLocalPlayer = false;

 
 
int* const g_weaponDelayTicks        = Vars::getInt("wp-delay-ticks", 15);
int* const g_weaponDelayReloadFactor = Vars::getInt("wp-delay-reloadfactor", 1);
int* const g_weaponDelayPingFactor   = Vars::getInt("wp-delay-pingfactor", 2);
const std::vector<float> g_emptyRecoilVector;

}  

 
 
 
GenericFireArm::GenericFireArm(const GenericFireArmTemplate* objectTemplate)
    : AnimatedBundle(objectTemplate)
    , m_refCount(1)
    , m_byte164(false)
    , m_blockInputRotBundle(0)
    , m_alternateDisplayObject(0)
    , m_activeDisplayObject(0)
    , m_heat(0.0f)
    , m_float1A4(0.0f)
    , m_heatSetTick(0)
    , m_itemType(objectTemplate->m_itemType)           
    , m_networkSafeItemIndex(-1)                       
    , m_itemEnabled(false)
    , m_deployDoneTick(0)
    , m_lastCoolTick(0)
    , m_showHudIcon(false)
    , m_dword1C4(0)
    , m_float1C8(10.0f)
    , m_template(objectTemplate)
    , m_byte1D4(false)
    , m_acceptStateSyncAtTick(0)
    , m_pendingActiveWeapon(0)
    , m_byte208(false)
    , m_enableTick(0)
    , m_byte210(false)
{
     
     
    updateFlags(0x802, 0);

    m_fireComp = 0;
    m_dword170 = 0;
    m_zoomComp = 0;
    m_soundComp = 0;
    m_ammoComp = 0;
    m_recoilComp = 0;
    m_targetComp = 0;
    m_deviationComp = 0;
    m_animationComp = 0;
    m_defaultSoundComp = 0;
    m_defaultAnimationComp = 0;


    if (ObjectTemplate::getIsPreCaching())
        m_template->preCache();                        
}

 
 
 
 
GenericFireArm::~GenericFireArm()
{
}

 
 
void GenericFireArm::init()
/* RECON: different 33:67366 */ {
     
     
    if (hfe::ai::g_aiInstance && hfe::ai::aiInstance()->isBotsGame())
    {
        const SimpleObjectTemplate* const simpleTemplate =
            static_cast<const SimpleObjectTemplate*>(
                const_cast<GenericFireArmTemplate*>(m_template)
                    ->queryImplementation(CID_SimpleObjectTemplate));    
         
         
        if (ai::WeaponTemplate* const weaponTemplate =
                ai::WeaponTemplateManager::m_instance->getTemplate(
                    std::string(simpleTemplate->m_aiTemplate)))
        {
            ai::IWeapon* const weapon = weaponTemplate->createWeapon(this);
            setComponent(ai::IID_IWeapon, weapon);
            weapon->release();
        }
    }

    m_fireComp = static_cast<IWeaponFireComp*>(
        queryComponent(IID_IWeaponFireComp, IID_IWeaponFireComp));
    m_ammoComp = static_cast<IWeaponAmmoComp*>(
        queryComponent(IID_IWeaponAmmoComp, IID_IWeaponAmmoComp));
    m_deviationComp = static_cast<IWeaponDeviationComp*>(
        queryComponent(IID_IWeaponDeviationComp, IID_IWeaponDeviationComp));
    m_recoilComp = static_cast<IWeaponRecoilComp*>(
        queryComponent(IID_IWeaponRecoilComp, IID_IWeaponRecoilComp));
    m_soundComp = static_cast<IWeaponSoundComp*>(
        queryComponent(IID_IWeaponSoundComp, IID_IWeaponSoundComp));
    m_zoomComp = static_cast<IWeaponZoomComp*>(
        queryComponent(IID_IWeaponZoomComp, IID_IWeaponZoomComp));
    m_targetComp = static_cast<IWeaponTargetComp*>(
        queryComponent(IID_IWeaponTargetComp, IID_IWeaponTargetComp));
    m_animationComp = static_cast<IWeaponAnimationComp*>(
        queryComponent(IID_IWeaponAnimationComp, IID_IWeaponAnimationComp));
    m_defaultSoundComp = m_soundComp;
    m_defaultAnimationComp = m_animationComp;

    Bundle::init();
    initComponents();

     
    if (m_template->m_canInternalHandleMessage)
        internalHandleMessage(static_cast<TemplateMessage>(8), 0);

     
     
     
    if (IObjectComponent* const weapon = static_cast<IObjectComponent*>(
            queryComponent(ai::IID_IWeapon, ai::IID_IWeapon)))
        weapon->init(this);
}

void GenericFireArm::destroy(bool force)
{
    resetFirearm();
    SimpleObject::destroy(force);
}
void GenericFireArm::resetFirearm()
{
    IObject* projectile = 0;
    while ((projectile = getLocalPredictedProjectile()) != 0)
        objectManager->destroyObject(projectile);

    if (m_fireComp)
        m_fireComp->destroy();
    if (m_targetComp)
        m_targetComp->destroy();
}
void GenericFireArm::disableCachedObject()
{
    resetFirearm();
    SimpleObject::disableCachedObject();

    m_fireComp = 0;
    m_ammoComp = 0;
    m_deviationComp = 0;
    m_recoilComp = 0;
    m_soundComp = 0;
    m_zoomComp = 0;
    m_targetComp = 0;
    m_animationComp = 0;
    m_defaultSoundComp = 0;
    m_defaultAnimationComp = 0;
}

 
 
 

void GenericFireArm::enableCachedObject()
/* RECON: different 33:41899 */ {
    Bundle::enableCachedObject();

     
     
    if (hfe::ai::g_aiInstance && hfe::ai::aiInstance()->isBotsGame())
    {
        const SimpleObjectTemplate* const simpleTemplate =
            static_cast<const SimpleObjectTemplate*>(
                const_cast<GenericFireArmTemplate*>(m_template)
                    ->queryImplementation(CID_SimpleObjectTemplate));    

        if (ai::WeaponTemplate* const weaponTemplate =
                ai::WeaponTemplateManager::m_instance->getTemplate(
                    std::string(simpleTemplate->m_aiTemplate)))
        {
            ai::IWeapon* const weapon = weaponTemplate->createWeapon(this);
            setComponent(ai::IID_IWeapon, weapon);
            weapon->release();
        }
    }

    m_fireComp = static_cast<IWeaponFireComp*>(
        queryComponent(IID_IWeaponFireComp, IID_IWeaponFireComp));
    m_ammoComp = static_cast<IWeaponAmmoComp*>(
        queryComponent(IID_IWeaponAmmoComp, IID_IWeaponAmmoComp));
    m_deviationComp = static_cast<IWeaponDeviationComp*>(
        queryComponent(IID_IWeaponDeviationComp, IID_IWeaponDeviationComp));
    m_recoilComp = static_cast<IWeaponRecoilComp*>(
        queryComponent(IID_IWeaponRecoilComp, IID_IWeaponRecoilComp));
    m_soundComp = static_cast<IWeaponSoundComp*>(
        queryComponent(IID_IWeaponSoundComp, IID_IWeaponSoundComp));
    m_zoomComp = static_cast<IWeaponZoomComp*>(
        queryComponent(IID_IWeaponZoomComp, IID_IWeaponZoomComp));
    m_targetComp = static_cast<IWeaponTargetComp*>(
        queryComponent(IID_IWeaponTargetComp, IID_IWeaponTargetComp));
    m_animationComp = static_cast<IWeaponAnimationComp*>(
        queryComponent(IID_IWeaponAnimationComp, IID_IWeaponAnimationComp));
    m_defaultSoundComp = m_soundComp;
    m_defaultAnimationComp = m_animationComp;

    initComponents();
     
     
    if (IObjectComponent* const weapon = static_cast<IObjectComponent*>(
            queryComponent(ai::IID_IWeapon, ai::IID_IWeapon)))
        weapon->init(this);
}

 
 
void GenericFireArm::initComponents()
{
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/Objects/Weapons/GenericFireArm.cpp", __LINE__)
            << "initComponents";

    WeaponInitEvent event;
    event.firearmTemplate = m_template;
    event.roundsPerMinute = 0;

    if (m_fireComp)
    {
        event.roundsPerMinute = m_fireComp->getRoundsPerMinute();
        m_fireComp->initComponent(event);

        IObject* alternate = m_fireComp->getAlternateObject();
        if (alternate)
        {
            m_alternateDisplayObject = alternate;
            setAlternateDisplayObject(this, static_cast<AlternateDisplayMode>(1));
        }
    }

    if (m_ammoComp)
        m_ammoComp->initComponent(event);

    if (m_soundComp)
    {
        m_soundComp->initComponent(event);
        if (m_alternateDisplayObject)
        {
            IWeaponSoundComp* alternateSound = static_cast<IWeaponSoundComp*>(
                m_alternateDisplayObject->queryComponent(IID_IWeaponSoundComp,
                                                         IID_IWeaponSoundComp));
            event.firearmTemplate = static_cast<const GenericFireArmTemplate*>(
                m_alternateDisplayObject->getTemplate());
            if (alternateSound)
            {
                alternateSound->initComponent(event);
                alternateSound->setAlternateParent(this);
            }
        }
    }

     
     
    if (m_targetComp)
        m_targetComp->initComponent(event);
    if (m_recoilComp)
        m_recoilComp->initComponent(event);
}

 
void GenericFireArm::setActiveAnimationSystem(int index)
{
    m_activeAnimationSystemIndex = index;
    if (m_animationComp)
        m_animationComp->setActiveAnimationSystem(m_animationSystems[index]);
    if (m_activeDisplayObject && m_animationComp != m_defaultAnimationComp)
    {
        IAnimatedBundle* const animated = static_cast<IAnimatedBundle*>(
            m_alternateDisplayObject->queryInterface(IID_IAnimatedBundle));
        animated->setActiveAnimationSystem(index);
        m_animationComp->setActiveAnimationSystem(
            static_cast<anim::IAnimationSystem*>(animated->getActiveAnimationSystem()));
    }
}

void* GenericFireArm::getActiveAnimationSystem()
{
    if (!m_activeDisplayObject || m_animationComp == m_defaultAnimationComp)
        return m_animationSystems[m_activeAnimationSystemIndex];
    IAnimatedBundle* const animated = static_cast<IAnimatedBundle*>(
        m_alternateDisplayObject->queryInterface(IID_IAnimatedBundle));
    return animated->getActiveAnimationSystem();
}

void GenericFireArm::setLocalPredictedProjectile(IObject* projectile)
/* RECON: different 33:43269 */ {
    if (!projectile)
        return;
    m_projectiles.push_back(projectile->getWeakPtr());
}

IObject* GenericFireArm::getLocalPredictedProjectile()
{
    while (m_projectiles.size() > 0)
    {
        IObject* projectile = m_projectiles.front().get();
        m_projectiles.pop_front();
        if (projectile)
            return projectile;
    }
    return 0;
}

void GenericFireArm::addRef()  { ++m_refCount; }

 
int  GenericFireArm::getRef()  { return m_refCount; }

int  GenericFireArm::release()
{
    int count = m_refCount;
    --count;
    m_refCount = count;
    if (count == 0)
        delete this;
    return count;
}

void* GenericFireArm::queryInterface(unsigned int iid) const
/* RECON: different 33:32974 */ {
    if (iid == IID_IBase || iid == IID_IObject)
        return const_cast<IObject*>(static_cast<const IObject*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return const_cast<io::IConsoleSaveable*>(static_cast<const io::IConsoleSaveable*>(this));
    if (iid == IID_IAnimatedBundle)
        return const_cast<IAnimatedBundle*>(static_cast<const IAnimatedBundle*>(this));
    if (iid == IID_IItemObject)
        return const_cast<IItemObject*>(static_cast<const IItemObject*>(this));
    if (iid == IID_IWeaponObject)
        return const_cast<IWeaponObject*>(static_cast<const IWeaponObject*>(this));
    if (iid == IID_IKitPart)
        return const_cast<IKitPart*>(static_cast<const IKitPart*>(this));
    return 0;
}

void GenericFireArm::updateGeometry()
{
    if (m_geometry && m_activeDisplayObject)
    {
         
         
         
#if defined(_MSC_VER)
#if defined(_M_IX86)
        typedef void (__thiscall* SetTransformation)(void*, const Mat4&);
#else
        typedef void (*SetTransformation)(void*, const Mat4&);
#endif
        reinterpret_cast<SetTransformation>(
            (*static_cast<void***>(m_geometry))[0x50 / 4])(
                m_geometry, Mat4::getZero());
#else
        typedef void (*SetTransformation)(void*, const Mat4*);
        const Mat4& zero = Mat4::getZero();
        void* geometry = m_geometry;
        (*reinterpret_cast<SetTransformation**>(geometry))[0x50 / 4](geometry, &zero);
#endif
    }
    else
    {
        Object::updateGeometry();
    }
}

 
 
 
 
 
void GenericFireArm::setOwnerId(int)
{
}

 
 
 
int GenericFireArm::getOwnerId()
{
    if (!getPlayer())                                        
        return -1;
    return getPlayer()->getId();                             
}

 

 
 
 
 
IObject* findClosestParentHavingNetworkable(IObject* object);

namespace {
inline IPlayerControlObject* findParentPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    while (object)
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
        object = object->getParent();
    }
    return 0;
}
}

void GenericFireArm::handleUpdate(float deltaTime, unsigned int flags)
{
    if (flags & 4u)
    {
        if (m_recoilComp)
            m_recoilComp->updateComponent(deltaTime, flags);
        return;
    }

    if (m_template->m_canInternalHandleMessage)
        internalHandleMessage(static_cast<TemplateMessage>(8), 0);

    IPlayer* player = getPlayer();
    if (player && m_byte210 && player == playerManager->getLocalHumanPlayer())
    {
        if (player->getCurrentFiringButton() != getAltFireInput()
            || player->getIsManDown()
            || !player->getIsAlive())
        {
            eventManager->postEvent(ECHud, 31, this, 0.0f);
            m_byte210 = false;
        }
    }

    if (m_itemEnabled)
    {
        if (player)
        {
            static const io::PlayerInputMap firingButtons[3] = {
                io::PIFire, io::PIAltFire, io::PIFlareFire
            };
            for (int i = 0; i < 3; ++i)
            {
                player->setCurrentFiringButton(firingButtons[i]);
                internalHandleMessage(
                    static_cast<TemplateMessage>(m_fireButtons[i].handleUpdate()), player);
            }
        }

        if (m_byte1D4
            && static_cast<unsigned int>(WorldPref::getTickCount()) > m_acceptStateSyncAtTick
            && !busy(false))
        {
            processStateSyncedData();
        }
    }

    if (m_pendingActiveWeapon)
    {
        IPlayer* owner = getPlayer();
        if (owner)
        {
            IObject* closest = findClosestParentHavingNetworkable(this);
            if (closest && closest->getTemplate()->getClassID() == CID_SoldierTemplate)
            {
                IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
                    closest->queryInterface(IID_IPlayerControlObject));
                 
                pco->setActiveWeapon(m_pendingActiveWeapon, 0);
            }
        }
        m_pendingActiveWeapon = 0;
        return;
    }

    IPlayerControlObject* pco = findParentPlayerControlObject(this);
    if (!busy(false))
    {
        const bool weaponIsActive = pco && pco->getOccupingPlayer()
            && (pco->getActiveWeapon(0) == this || pco->getActiveWeapon(1) == this);
        if (!weaponIsActive)
            m_float1C8 -= deltaTime;
    }

    if (m_float1C8 < 0.0f)
    {
        updateFlags(0, 0x800);
        if (m_soundComp)
            m_soundComp->fireStop(false);
    }

    if (!m_itemEnabled)
        return;

    bool canFire = true;
    int ammoInMag = 0;
    int magazines = 0;
    FireState fireState = static_cast<FireState>(0);

    if (m_ammoComp)
    {
        ammoInMag = getAmmoInMag(0);
        magazines = getCurrentNrOfMags();
        (void)m_ammoComp->getIsReloading();
    }

    if (m_fireComp)
    {
        m_fireComp->setMaxShots(ammoInMag, magazines);
        (void)m_fireComp->getFireRate();
        fireState = m_fireComp->getFireState();
    }

    if (m_zoomComp)
        canFire = m_zoomComp->allowTargetSeek();

    if (m_fireComp && m_fireComp->preUpdate())
        doFire(fireState, false);

    if (m_animationComp)
    {
        m_animationComp->updateOnZooming(getZoom());
        m_animationComp->updateOnFiring(static_cast<FireState>(getFireState()));
    }

    if (getFireState() == 0)
        coolWeapon(deltaTime);

    if (m_ammoComp)
    {
        m_ammoComp->updateComponent(deltaTime, flags);

        if (m_ammoComp->getSignalReloadComplete())
        {
            if (m_fireComp)      m_fireComp->postReload();
            if (m_ammoComp)      m_ammoComp->postReload();
            if (m_animationComp) m_animationComp->postReload();
            if (m_soundComp)     m_soundComp->postReload();
            IRadioGLComp* radio = static_cast<IRadioGLComp*>(m_radioGLComponent);
            if (radio)
                radio->setFailMessageEnabled(true);
        }

        if (m_ammoComp->getSignalReload()
            && (!m_fireComp || m_fireComp->requestReload(false))
            && (!m_zoomComp || m_zoomComp->requestReload(false))
            && (!m_targetComp || m_targetComp->requestReload(false)))
        {
            doReload();
            updateAcceptStateSyncAtTick(true);
        }
    }

    if (m_fireComp)
    {
        m_fireComp->updateComponent(deltaTime, flags);

        if (m_fireComp->getSignalComplete())
        {
            const unsigned int completedAt = m_fireComp->getSignalCompleteAtTick();
            if (m_ammoComp)      m_ammoComp->fireComplete(completedAt);
            if (m_zoomComp)      m_zoomComp->fireComplete(completedAt);
            if (m_animationComp) m_animationComp->fireComplete(completedAt);
        }

        if (m_fireComp->getSignalFire() && !busy(false))
        {
            if (m_ammoComp && m_ammoComp->requestFire(false, false))
                doFire(fireState, true);
            else
                m_fireComp->outOfAmmo(true);
            updateAcceptStateSyncAtTick(false);
        }
    }

    if (m_zoomComp)
    {
        m_zoomComp->updateComponent(deltaTime, flags);
        if (m_zoomComp->getSignalToggle())
            toggleCamera(static_cast<TemplateMessage>(7));

        const int zoom = getZoom();
        if (m_recoilComp)
            m_recoilComp->setZoom(zoom);
        if (m_deviationComp)
            m_deviationComp->setZoom(zoom);
        if (m_targetComp)
            m_targetComp->setZoom(zoom);
    }
    if (m_recoilComp)
        m_recoilComp->updateComponent(deltaTime, flags);
    if (m_ammoComp)
        m_ammoComp->updateComponent(deltaTime, flags);
    if (m_targetComp)
    {
        m_targetComp->setAllowTargetSeek(canFire);
        m_targetComp->updateComponent(deltaTime, flags);
    }
    if (m_animationComp)
    {
        m_animationComp->updateComponent(deltaTime, flags);
        if (m_animationComp->getSignalDelayShiftStarted() && m_soundComp)
            m_soundComp->reload(static_cast<ReloadState>(7));
    }

    (void)canFire;
    SimpleObject::handleUpdate(deltaTime, flags);
    (void)getAbsoluteTransformation();
}

 
 
void GenericFireArm::handlePickup(IPlayer* player, IObject* container)
/* RECON: different 33:47681 */ {
    if (player)
        m_player = player->getWeakPtr();
    else
        m_player = WeakPtr<IPlayer>();

    const int index = getItemIndex();                        

    IItemContainerObject* itemContainer = 0;
    if (container)
        itemContainer = static_cast<IItemContainerObject*>(
            container->queryInterface(IID_IItemContainerObject));

     
     
     
    itemContainer->addItem(static_cast<IObject*>(this), index);           

    if (m_fireComp)
        m_fireComp->pickup();
}

 
 
void GenericFireArm::handleDrop(IPlayer*, IObject* container)
{
    if (m_deviationComp) m_deviationComp->setAIDeviation(0.0f);
    if (m_fireComp)      m_fireComp->stop();
    if (m_ammoComp)      m_ammoComp->stop();
    if (m_soundComp)     m_soundComp->stop();

    disableItem();
    const int index = getItemIndex();

    IItemContainerObject* itemContainer = 0;
    if (container)
        itemContainer = static_cast<IItemContainerObject*>(
            container->queryInterface(IID_IItemContainerObject));

     
    itemContainer->removeItem(index);
    m_player = WeakPtr<IPlayer>();
}

 
void GenericFireArm::setItemType(int type) { m_itemType = type; }

int  GenericFireArm::getItemType() const   { return m_itemType; }
bool GenericFireArm::isReadyToUse() { return !busy(false); }

void GenericFireArm::initNetworkableComp()
{
}

 
bool GenericFireArm::enableItem()
/* RECON: different 33:42908 */ {
    if (m_itemEnabled)
        return false;
    if (!m_fireComp)
        return false;
    if (!m_fireComp->isSelectable())
        return false;

    if (!m_fireComp->preEnable())
    {
        const unsigned int elapsedTicks = static_cast<unsigned int>(WorldPref::getTickCount())
                                        - static_cast<unsigned int>(m_enableTick);
        const float elapsedSeconds = static_cast<float>(elapsedTicks) / kTicksPerSecond;
        if (m_soundComp && elapsedSeconds > kRedeployInterval)
        {
            m_soundComp->disable();
            m_soundComp->enable();
            m_enableTick = WorldPref::getTickCount();
        }
        return false;
    }

    enableWeapon();
    m_itemEnabled = true;
    return true;
}

 
void GenericFireArm::setPlayer(IPlayer* player)
/* RECON: different 33:45525 */ {
    if (m_soundComp && player != m_player.get())
        m_soundComp->stop();
    if (player)
        m_player = player->getWeakPtr();
    else
        m_player = WeakPtr<IPlayer>();
}

 

 
IPlayer* GenericFireArm::getPlayer()
{
    IPlayer* player = m_player.get();
    if (player && player->getIsAIPlayer())
        return player;
    return m_itemEnabled ? player : 0;
}

 
 
IPlayer* GenericFireArm::getPlayerByForce() const
{
    return m_player.get();
}
void GenericFireArm::handleMessage(TemplateMessage message, IPlayer*, bool remote)
/* RECON: different 33:13484 */ {
    if (remote || !m_itemEnabled)
        return;

    IPlayer* player = getPlayer();
    if (player && message == static_cast<TemplateMessage>(6))
    {
        switch (player->getCurrentFiringButton())
        {
        case io::PIFire:
            message = static_cast<TemplateMessage>(m_fireButtons[0].translateMessage(static_cast<TemplateMessage>(6)));
            break;
        case io::PIAltFire:
            message = static_cast<TemplateMessage>(m_fireButtons[1].translateMessage(static_cast<TemplateMessage>(6)));
            break;
        case io::PIFlareFire:
            message = static_cast<TemplateMessage>(m_fireButtons[2].translateMessage(static_cast<TemplateMessage>(6)));
            break;
        default:
            break;
        }
    }

    internalHandleMessage(message, player);
}

 

 
 
 
int GenericFireArm::getWeaponState() const
{
    if (!m_fireComp)
        return 0;
    return static_cast<int>(m_fireComp->getWeaponState());
}

bool GenericFireArm::isSelectable() const
/* RECON: different 33:35768 */ {
    if (m_template->m_isSelectable
        && (!m_fireComp || m_fireComp->isSelectable()))
    {
        if (!m_ammoComp || m_ammoComp->isSelectable()
            || (m_fireComp && !m_fireComp->launchesProjectiles(-1)))
            return true;
    }
    return false;
}

bool GenericFireArm::isUnselectable() const
/* RECON: different 33:55010 */ {
    if (!m_fireComp)
        return true;
    if (static_cast<int>(m_fireComp->getFireState()) <= 0)
        return true;
    if (static_cast<int>(m_fireComp->getFireState()) > 3)
        return true;
    return false;
}

int GenericFireArm::getFlags() const
/* RECON: different 33:42744 */ {
    int flags = 0;
    if (m_fireComp)
    {
        if (m_fireComp->getFireStartDelay())
            flags |= 1;
        flags |= static_cast<int>(m_fireComp->getWeaponState() << 1);
    }
    if (m_targetComp)
        flags |= static_cast<int>(m_targetComp->getWeaponState() << 1);
    return flags;
}

float GenericFireArm::getHeat() const
/* RECON: different 33:31499 */ {
    if (m_template->m_inheritHeatFromPrimary)
    {
        IPlayerControlObject* playerControlObject = 0;
        IObject* parent = m_parent;
        while (parent)
        {
            playerControlObject = static_cast<IPlayerControlObject*>(
                parent->queryInterface(IID_IPlayerControlObject));
            if (playerControlObject)
                break;
            parent = parent->getParent();
        }

        if (playerControlObject)
        {
            IObject* primary = playerControlObject->getActiveWeapon(0);
            if (primary)
                return static_cast<GenericFireArm*>(primary)->getHeat();
        }
        return 0.0f;
    }
    return m_heat;
}

int GenericFireArm::getItemIndex()     { return m_template->m_itemIndex; }

void GenericFireArm::disableItem()
{
    if (m_itemEnabled)
    {
        m_pendingActiveWeapon = 0;
        disableWeapon();
        m_itemEnabled = false;
    }
}

 
 
 
int GenericFireArm::getMagSize()
{
    if (!m_ammoComp)
        return 0;
    return m_ammoComp->getMagSize();
}

 
int GenericFireArm::getKitPartIndex()  { return m_template->m_itemIndex; }

io::PlayerInputMap GenericFireArm::getFireInput() const
{
    if (!m_fireComp)
        return io::PINone;
    return m_fireComp->getFireInput();
}

 
 
FireRate GenericFireArm::getFireRate()
{
    if (!m_fireComp)
        return static_cast<FireRate>(0);
    return m_fireComp->getFireRate();
}

 
int GenericFireArm::getZoom()
{
    if (!m_zoomComp)
        return 0;
    return m_zoomComp->getCameraNr();
}

 
 
float GenericFireArm::getMouseSpeedMod()
{
    if (!m_zoomComp)
        return 1.0f;
    return m_zoomComp->getMouseSpeedMod();
}

int GenericFireArm::getAmmoInMag(unsigned int mag) const
{
    if (!m_ammoComp)
        return -1;

     
     
    if (static_cast<int>(mag) < 0)
        mag = 0;

    const std::vector<int>* const ammo = m_ammoComp->getAmmo();
    if (mag < ammo->size())
        return (*ammo)[mag];
    return 0;
}

 
 
int GenericFireArm::getCurrentNrOfMags() const
{
    if (!m_ammoComp)
        return 0;
    return m_ammoComp->getMagVectorSize();
}

 
 
 
int GenericFireArm::getMaxNrOfMags() const
{
    if (!m_ammoComp)
        return 0;
    return m_ammoComp->getMaxNrOfMags();
}

 
bool GenericFireArm::canBeRefilled()
{
    if (!m_ammoComp)
        return false;
    return m_ammoComp->canBeRefilled();
}

 
float GenericFireArm::reloadAmmoPercent(float percent, bool full)
{
    if (!m_ammoComp)
        return percent;
    return m_ammoComp->refillPercent(percent, full);
}

 
bool GenericFireArm::getWorksInWater() const
{
    if (!m_template)
        return true;
    return m_template->m_worksInWater;
}

 
 
 
int GenericFireArm::getRank() const { return 0; }

 
 
 
 
 
 
namespace {
bool gfaFireRateTraceArmed()
/* RECON: unverified */ {
    static int armed = -1;
    if (armed < 0)
        armed = std::getenv("BF2_TRACE_FIRERATE") ? 1 : 0;
    return armed != 0;
}
}  

void GenericFireArm::internalHandleMessage(TemplateMessage message, IPlayer* player)
/* RECON: different 33:12135 */ {
    const int messageValue = static_cast<int>(message);

    const bool frTrace = messageValue == 11 && gfaFireRateTraceArmed();
    if (frTrace)
    {
        std::fprintf(stderr,
                     "[FRTRACE] TM11 tick=%d weapon=%s itemEnabled=%d fireComp=%d\n",
                     WorldPref::getTickCount(),
                     m_template ? m_template->getName().c_str() : "?",
                     m_itemEnabled ? 1 : 0, m_fireComp ? 1 : 0);
        std::fflush(stderr);
    }

    if (!m_itemEnabled || messageValue == 71)
        return;

     
    if (messageValue >= 44 && messageValue <= 53)
    {
        Bundle::handleMessage(message, player, false);
        return;
    }

    io::PlayerInputMap firingButton = io::PINone;
    if (player)
    {
        firingButton = player->getCurrentFiringButton();
        IObject* vehicle = player->getVehicle();
        if (vehicle
            && vehicle->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate)
        {
            IPlayerControlObject* pco = 0;
            for (IObject* object = vehicle; object && !pco; object = object->getParent())
            {
                pco = static_cast<IPlayerControlObject*>(
                    object->queryInterface(IID_IPlayerControlObject));
            }
            if (pco && firingButton != io::PINone
                && pco->checkSpecialToggleLastUpdate(firingButton))
                return;
        }
    }

    updateFlags(0x800, 0);
    m_float1C8 = 10.0f;

    FireRate fireRate = static_cast<FireRate>(0);
    if (m_fireComp)
    {
        fireRate = m_fireComp->getFireRate();
        (void)m_fireComp->getFireState();
        if (messageValue == 7 || messageValue == 8)
        {
            m_fireComp->setFirebuttonLastHeldAtTick(
                firingButton, static_cast<unsigned int>(WorldPref::getTickCount()));
        }
    }

    if (busy(false))
    {
        if (frTrace)
        {
            std::fprintf(stderr,
                         "[FRTRACE] TM11 DROPPED by busy(): deployDone=%u tick=%d ammo=%d fire=%d"
                         " zoom=%d anim=%d heat=%d\n",
                         static_cast<unsigned int>(m_deployDoneTick), WorldPref::getTickCount(),
                         m_ammoComp ? (m_ammoComp->busy() ? 1 : 0) : -1,
                         m_fireComp ? (m_fireComp->busy() ? 1 : 0) : -1,
                         m_zoomComp ? (m_zoomComp->busy() ? 1 : 0) : -1,
                         m_animationComp ? (m_animationComp->busy() ? 1 : 0) : -1,
                         getHasHeat() ? 1 : 0);
            std::fflush(stderr);
        }

        if (m_fireComp && (messageValue == 9 || getHasHeat()))
        {
            if (firingButton == m_fireComp->getFireInput()
                || firingButton == m_fireComp->getAltFireInput())
                fireStop(firingButton);
        }

        if (m_ammoComp && messageValue == 7
            && (m_ammoComp->getMag0Size() == -1
                || m_ammoComp->getMaxNrOfMags() == -1)
            && !g_damageDebugLocalPlayer
            && m_radioGLComponent)
        {
            static_cast<IRadioGLComp*>(m_radioGLComponent)->playFailMessage(true);
        }
        return;
    }

    switch (messageValue)
    {
    case 3:
        if (m_deviationComp)
            m_deviationComp->setAIDeviation(0.0f);
        setZoom(0);
        break;

    case 7:
    case 8:
        m_byte164 = true;
        if (m_fireComp)
        {
            if ((m_fireComp->getFireInput() == firingButton || m_byte208)
                && requestFire(messageValue == 8, false))
            {
                doFire(m_fireComp->getFireState(), false);
            }

            if (m_fireComp && m_fireComp->getAltFireInput() == firingButton
                && requestFire(messageValue == 8, true))
            {
                doFire(m_fireComp->getFireState(), false);
            }
        }
        if (m_zoomComp && m_zoomComp->canZoom()
            && m_zoomComp->getInput() == firingButton)
        {
            toggleCamera(message);
        }
        updateAcceptStateSyncAtTick(false);
        break;

    case 9:
        m_byte164 = false;
        fireStop(firingButton);
        updateAcceptStateSyncAtTick(false);
        break;

    case 10:
        if (m_ammoComp
            && static_cast<int>(m_ammoComp->getReloadState()) != 2
            && requestReload(true))
        {
            doReload();
        }
        updateAcceptStateSyncAtTick(true);
        break;

    case 11:
        if (m_fireComp)
            m_fireComp->switchFireRate();
        if (m_animationComp)
            m_animationComp->postSwitchFireRate(fireRate);
        if (m_soundComp)
            m_soundComp->postSwitchFireRate(fireRate);
        updateAcceptStateSyncAtTick(false);
        break;

    case 12:
    case 66:
        updateAcceptStateSyncAtTick(false);
        break;

    case 27:
        if (m_fireComp)
            m_fireComp->exit();
        break;

    case 28:
        if (m_zoomComp)
            m_zoomComp->changeViewMode();
        break;

    default:
        break;
    }

    Bundle::handleMessage(message, player, false);
}

 
 
 
 
bool GenericFireArm::requestFire(bool continuing, bool alternate)
{
    bool accepted = true;
    if (m_ammoComp && !m_ammoComp->requestFire(continuing, alternate))
    {
        if (!m_fireComp || m_fireComp->launchesProjectiles(alternate ? 1 : 0))
        {
            fireStop(alternate ? m_fireComp->getAltFireInput() : m_fireComp->getFireInput());
            if (m_soundComp)
                m_soundComp->outOfAmmo(!continuing);
            IRadioGLComp* radio = static_cast<IRadioGLComp*>(m_radioGLComponent);
            if (radio)
                radio->playFailMessage(!continuing);
            accepted = false;
        }
    }

    if (m_fireComp && !m_fireComp->requestFire(continuing, alternate))
        accepted = false;
    else if (m_zoomComp && !m_zoomComp->requestFire(continuing, alternate))
        accepted = false;
    else if (m_targetComp && !m_targetComp->requestFire(continuing, alternate))
        accepted = false;
    else if (m_animationComp && !m_animationComp->requestFire(continuing, alternate))
        accepted = false;

    Soldier* soldier = 0;
    if (m_parent->getTemplate()->getClassID() == CID_SoldierTemplate)
        soldier = static_cast<Soldier*>(m_parent);

    bool canFire = true;
    if (soldier)
        canFire = soldier->getCanFireWeapon();
    if (m_radioGLComponent && canFire)
    {
        static_cast<IRadioGLComp*>(m_radioGLComponent)->playUseMessage(!continuing);
    }
    return accepted;
}

 
 
 
bool GenericFireArm::checkAreaToFireZipline(Soldier* soldier,
                                             const ZiplineTemplate* ziplineTemplate)
/* RECON: different 33:38684 */ {
    SoldierResponsePhysics* responsePhysics = 0;
    if (soldier)
    {
        responsePhysics = static_cast<SoldierResponsePhysics*>(
            object_detail::LayoutAccess::responsePhysics(soldier));
    }

    bool currentGroundContact = false;
    if (responsePhysics)
        currentGroundContact = responsePhysics->m_byteFA;
    bool previousGroundContact = false;
    if (responsePhysics)
        previousGroundContact = responsePhysics->m_byteF9;
    if (!currentGroundContact &&
        (!previousGroundContact ||
         (m_fireComp && m_fireComp->isFireLaunchDelay())))
    {
        return false;
    }

    if (soldier->m_byte398)
    {
         
         
#if DEDICATED && !defined(_MSC_VER)
         
        const float terrainHeight = ((float)(static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(
                soldier->getAbsolutePosition().x,
                soldier->getAbsolutePosition().z)));
#else
        const float terrainHeight =
            static_cast<IHeightmapCluster*>(heightmapCluster)->getHeightInWorldCoords(
                soldier->getAbsolutePosition().x,
                soldier->getAbsolutePosition().z);
#endif
        if (soldier->getAbsolutePosition().y - terrainHeight > 1.5f)
            return false;
    }

     
    IObject* const defaultVehicle = getPlayer()->getDefaultVehicle();
    if (defaultVehicle != getPlayer()->getVehicle())
        return false;

    if (m_fireComp &&
        (soldier->getPose() == SoldierPose_Prone ||
         soldier->getPose() == SoldierPose_Crouch) &&
        ziplineTemplate->checkForVerticalObstruction(soldier))
    {
        return false;
    }

    ObjectFlagPredicator downwardPredicator(0x100u);
    IObject* hitObject = 0;
    Vec3 hitPoint(0.0f, 0.0f, 0.0f);
    Vec3 hitNormal(0.0f, 0.0f, 0.0f);
    int hitPart;  
    const Vec3 downward( 0.0f, -2.0f, 0.0f );
    objectManager->intersectLine(
        hitObject, hitPoint, hitNormal, hitPart, soldier->getAbsolutePosition(), downward,
        &downwardPredicator, true, false, false, true, CID_SoldierTemplate);
    if (hitObject &&
        hitObject->getTemplate()->getClassID() == CID_TriggerableTargetTemplate)
    {
        return false;
    }

    std::vector<IObject*> nearbyObjects;
    ObjectFlagPredicator nearbyPredicator(0x200u);
    const Vec3 centre = soldier->getAbsolutePosition();
    objectManager->getObjectsFromGrid(centre, ziplineTemplate->m_entryRadius,
                                      nearbyObjects, &nearbyPredicator);

    for (std::vector<IObject*>::iterator it = nearbyObjects.begin();
         it != nearbyObjects.end(); ++it)
    {
        if ((*it)->getTemplate()->getClassID() == CID_ZiplineTemplate)
        {
            const Vec3& position = (*it)->getAbsolutePosition();
            const Vec3 delta(position.x - centre.x,
                             position.y - centre.y,
                             position.z - centre.z);
            if (std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z)
                <= ziplineTemplate->m_entryRadius)
                return false;
        }
    }
    return true;
}

 
 
 
 
void GenericFireArm::doFire(FireState requestedState, bool followup) // [CHOSEN, not recovered] parameter names and placement for register state
{
    int dummyShots = 0; // [CHOSEN, not recovered] local name follows existing source
    int fireCount = 0; // [CHOSEN, not recovered] local name follows existing source
    unsigned int sequence = 0; // [CHOSEN, not recovered] local name and unsigned type retained
    std::vector<IObject*>* firedProjectiles = 0; // [CHOSEN, not recovered] local name follows existing source
    Vec3 start; // [CHOSEN, not recovered] default constructor for zero start
    Vec3 end; // [CHOSEN, not recovered] default constructor for zero end
    bool allowEffects = true; // [CHOSEN, not recovered] local name follows existing source

    IObjectTemplate* secondary = getSecondaryProjectileTemplate(); // [CHOSEN, not recovered] local name follows existing source
    Soldier* soldier = 0; // [CHOSEN, not recovered] local name follows existing source
     
    if (m_parent->getTemplate()->getClassID() == CID_SoldierTemplate) // [CHOSEN, not recovered] direct parent access as in requestFire
        soldier = static_cast<Soldier*>(m_parent); // [CHOSEN, not recovered] cast form follows requestFire

     
     
    if (secondary && // [CHOSEN, not recovered] short circuit grouping retained
        m_parent->getTemplate()->getClassID() == CID_SoldierTemplate) // [CHOSEN, not recovered] direct parent access as in requestFire
    {
        const ZiplineTemplate* const ziplineTemplate = // [CHOSEN, not recovered] local name and constness retained
            static_cast<const ZiplineTemplate*>(secondary); // [CHOSEN, not recovered] downcast syntax follows existing source

         
        if (m_fireComp && getPlayer() && // [CHOSEN, not recovered] check alternate input before fallback
            getPlayer()->getCurrentFiringButton() == getAltFireInput()) // [CHOSEN, not recovered] positive comparison for alternate input
        {
            if (static_cast<int>(requestedState) == 0) // [CHOSEN, not recovered] numeric state cast syntax retained
            {
                Vec3 endpoint; // [CHOSEN, not recovered] default constructor for zero endpoint
                if (ziplineTemplate->checkForRopeCreation( // [CHOSEN, not recovered] short circuit grouping retained
                        getPlayer(), m_fireComp->getProjectileOrigin(), // [CHOSEN, not recovered] inline arguments follow existing source
                        soldier->getAbsolutePosition(), endpoint, true, 0) && // [CHOSEN, not recovered] inline arguments follow existing source
                    checkAreaToFireZipline(soldier, ziplineTemplate)) // [CHOSEN, not recovered] area test shares rope condition
                {
                    eventManager->postEvent(static_cast<EventCategory>(2), 81u, this, 0.0f); // [CHOSEN, not recovered] event category cast syntax retained
                }
                else
                {
                    eventManager->postEvent(static_cast<EventCategory>(2), 80u, this, 0.0f); // [CHOSEN, not recovered] event category cast syntax retained
                }
                m_byte210 = true; // [CHOSEN, not recovered] common assignment after both events
            }
            return;
        }
        if (!checkAreaToFireZipline(soldier, ziplineTemplate)) // [CHOSEN, not recovered] fallback after alternate path returns
        {
            eventManager->postEvent(static_cast<EventCategory>(2), 79u, this, 0.0f); // [CHOSEN, not recovered] event category cast syntax retained
            return;
        }
    }

    const bool allowFire = static_cast<int>(requestedState) == 2 // [CHOSEN, not recovered] named state test before soldier check
                        || static_cast<int>(requestedState) == 3; // [CHOSEN, not recovered] equality pair expresses range check
    if (soldier && !soldier->getCanFireWeapon() && !allowFire) // [CHOSEN, not recovered] grouped condition for stopping sound
    {
        if (m_soundComp)
            m_soundComp->fireStop(false);
        return;
    }

    if (m_targetComp)
        (void)m_targetComp->getTargetObject(); // [CHOSEN, not recovered] explicit discard of unused result
    if (m_zoomComp)
        allowEffects = m_zoomComp->allowEffects(); // [CHOSEN, not recovered] local name follows existing source

    int maxShots; // [CHOSEN, not recovered] local assigned in both branches
    int magazines; // [CHOSEN, not recovered] local assigned in both branches
    if (m_ammoComp)
    {
        maxShots = getAmmoInMag(0); // [CHOSEN, not recovered] reuse local for ammo count
        if (maxShots == -1) // [CHOSEN, not recovered] test sentinel after first getter
            maxShots = 99; // [CHOSEN, not recovered] assign fallback in separate statement
        magazines = getCurrentNrOfMags(); // [CHOSEN, not recovered] reuse local for magazine count
        if (magazines == -1) // [CHOSEN, not recovered] test sentinel after second getter
            magazines = 99; // [CHOSEN, not recovered] assign fallback in separate statement
    }
    else // [CHOSEN, not recovered] group missing component defaults
    {
        maxShots = 99; // [CHOSEN, not recovered] fallback when component missing
        magazines = 99; // [CHOSEN, not recovered] share second getter fallback
    }

    if (m_fireComp)
    {
        m_fireComp->setMaxShots(maxShots, magazines); // [CHOSEN, not recovered] argument names follow existing source
        m_fireComp->setAllowEffects(allowEffects); // [CHOSEN, not recovered] argument name follows existing source
        fireCount = m_fireComp->fire(followup, -1); // [CHOSEN, not recovered] local and parameter names retained
        dummyShots = m_fireComp->getDummyShotsFired(); // [CHOSEN, not recovered] local name follows existing source
        firedProjectiles = m_fireComp->getFiredProjectiles(); // [CHOSEN, not recovered] local name follows existing source
        sequence = m_fireComp->getSequenceNr(); // [CHOSEN, not recovered] local name follows existing source
        start = m_fireComp->getStartPos(); // [CHOSEN, not recovered] local name follows existing source
        end = m_fireComp->getEndPos(); // [CHOSEN, not recovered] local name follows existing source

        if (fireCount > 0 && !followup && m_soundComp // [CHOSEN, not recovered] short circuit grouping retained
            && m_soundComp->getNoisy() && TriggerManager::m_instance) // [CHOSEN, not recovered] singleton check shares noise condition
        {
            TriggerManager::m_instance->handleEvent(TriggerType_Weapon, this, -1); // [CHOSEN, not recovered] trigger enum spelling follows existing source
        }
    }

    postFire(requestedState, fireCount, dummyShots, static_cast<int>(sequence), // [CHOSEN, not recovered] sequence cast and local names retained
             firedProjectiles, start, end); // [CHOSEN, not recovered] argument names follow existing source
}

 
 
 
void GenericFireArm::postFire(FireState requestedState, // [CHOSEN, not recovered] parameter name follows doFire
                              int fireCount, // [CHOSEN, not recovered] parameter name follows doFire
                              int dummyShots, // [CHOSEN, not recovered] parameter name follows doFire
                              int sequence, // [CHOSEN, not recovered] parameter name follows doFire
                              std::vector<IObject*>* firedProjectiles, // [CHOSEN, not recovered] parameter name follows doFire
                              Vec3& start, // [CHOSEN, not recovered] parameter name follows doFire
                              Vec3& end) // [CHOSEN, not recovered] parameter name follows doFire
{
    WeaponFireEvent event; // [CHOSEN, not recovered] event name follows existing source
    int currentState = 0; // [CHOSEN, not recovered] local name and integer representation retained
    event.fireRate = static_cast<FireRate>(0); // [CHOSEN, not recovered] enum cast and initialization order chosen
    event.start.set(&start.x); // [CHOSEN, not recovered] use vector setter for grouped loads
    event.end.set(&end.x); // [CHOSEN, not recovered] use vector setter for grouped loads
    event.requestedStateAboveTwo = static_cast<int>(requestedState) > 2; // [CHOSEN, not recovered] numeric state cast spelling retained
    event.fireCount = fireCount; // [CHOSEN, not recovered] event initialization order inferred
    event.fireStrength = 1.0f; // [CHOSEN, not recovered] event initialization order inferred
    event.componentState = false; // [CHOSEN, not recovered] event initialization order inferred
    event.dummyProjectile = false; // [CHOSEN, not recovered] event initialization order inferred
    event.sequenceNumber = sequence; // [CHOSEN, not recovered] event initialization order inferred

    if (m_fireComp)
    {
        event.fireRate = m_fireComp->getFireRate();
        currentState = static_cast<int>(m_fireComp->getFireState()); // [CHOSEN, not recovered] integer state cast retained
        event.fireStrength = m_fireComp->getFireStrength();
    }

    bool alternateStateFour = false; // [CHOSEN, not recovered] local name follows existing source
    if (currentState == 4)
    {
        if (static_cast<int>(requestedState) != 3) // [CHOSEN, not recovered] branch scope inferred from flag store
            alternateStateFour = true; // [CHOSEN, not recovered] conditional assignment spelling chosen

        if (!g_godMode) // [CHOSEN, not recovered] guard limited to heat increment
        {
            m_heat += m_template->m_heatAddWhenFire;
        }

        if (m_heat > 1.0f && !m_template->m_inheritHeatFromPrimary) // [CHOSEN, not recovered] short circuit grouping retained
        {
            m_heat = m_template->m_overheatPenalty;
            if (m_soundComp)
                m_soundComp->fireStop(false);
        }
        m_float1A4 = m_heat;
        m_heatSetTick = WorldPref::getTickCount();

        if (firedProjectiles)
        {
            for (unsigned int i = 0; // [CHOSEN, not recovered] index name follows existing source
                 i < firedProjectiles->size();
                 ++i) // [CHOSEN, not recovered] index name and increment form retained
            {
                event.projectileIndex = static_cast<int>(i); // [CHOSEN, not recovered] explicit index cast retained
                const bool dummy = i >= firedProjectiles->size() - dummyShots; // [CHOSEN, not recovered] local name and unsigned subtraction spelling
                event.dummyProjectile = dummy; // [CHOSEN, not recovered] local retained across component calls
                event.projectile = (*firedProjectiles)[i]; // [CHOSEN, not recovered] subscript spelling follows existing source

                if (m_deviationComp)
                    m_deviationComp->postFire(event);

                IProjectileObject* projectileFace = event.projectile // [CHOSEN, not recovered] local name and ternary spelling retained
                    ? static_cast<IProjectileObject*>( // [CHOSEN, not recovered] cast spelling follows existing source
                        event.projectile->queryInterface(IID_IProjectileObject))
                    : 0; // [CHOSEN, not recovered] ternary null fallback spelling retained
                if (projectileFace)
                {
                    projectileFace->setCountHit(!dummy);
                }

                if (!dummy) // [CHOSEN, not recovered] group callbacks for real projectiles
                {
                    if (m_recoilComp)
                        m_recoilComp->postFire(event);

                    if (m_targetComp)
                        m_targetComp->postFire(event);

                    if (m_zoomComp)
                        m_zoomComp->postFire(event);

                    ai::IBFCollisionHandler* const collision = static_cast<ai::IBFCollisionHandler*>( // [CHOSEN, not recovered] local name and cast form retained
                        ai::CommonSingletonServer::m_iBFCollisionHandler);
                    if (collision && event.projectile) // [CHOSEN, not recovered] short circuit grouping retained
                    {
                        collision->handleProjectileFire( // [CHOSEN, not recovered] inline interface query retained
                            static_cast<IProjectileObject*>( // [CHOSEN, not recovered] cast spelling follows existing source
                                event.projectile->queryInterface(IID_IProjectileObject)),
                            event.projectile);
                    }
                }
            }

            if (getPlayer())
            {
                IPlayer* owner = getPlayer(); // [CHOSEN, not recovered] local name and statement split retained
                PlayerScoreData* score = owner->getScoreData(); // [CHOSEN, not recovered] local name follows existing source
                if (score)
                {
                    score->addBulletsFired( // [CHOSEN, not recovered] inline arguments follow existing source
                        getTemplate()->getId(), // [CHOSEN, not recovered] base template accessor spelling chosen
                        firedProjectiles->size() - dummyShots); // [CHOSEN, not recovered] implicit conversion to signed count
                }
            }
        }
    }

    if (currentState > 1 && m_ammoComp) // [CHOSEN, not recovered] short circuit grouping retained
        m_ammoComp->postFire(event);

    if (currentState == 3 // [CHOSEN, not recovered] state test grouping retained
        || (alternateStateFour && currentState == 4)) // [CHOSEN, not recovered] state test grouping retained
    {
        event.componentState = static_cast<unsigned int>(currentState - 2) <= 1u; // [CHOSEN, not recovered] unsigned range expression retained
        if (m_animationComp)
        {
            int ammoLeft = 0; // [CHOSEN, not recovered] local name and default placement retained
            if (m_ammoComp)
                ammoLeft = *m_ammoComp->getAmmo()->begin(); // [CHOSEN, not recovered] first element access spelling retained

            m_animationComp->setAmmoLeft(ammoLeft);
            m_animationComp->postFire(event);
        }
    }

    const bool soundFallback = static_cast<int>(requestedState) == 0 // [CHOSEN, not recovered] named condition and cast retained
                            && (currentState == 2 || currentState == 4); // [CHOSEN, not recovered] paired state test retained
    if (!m_soundComp || (fireCount <= 0 && !soundFallback)) // [CHOSEN, not recovered] early return grouping retained
        return;

    if (soundFallback && fireCount == 0) // [CHOSEN, not recovered] combined fallback condition retained
        fireCount = 1; // [CHOSEN, not recovered] overwriting the parameter is chosen form

    event.maxProjectilesToFire = getMaxProjectilesToFire(fireCount);
    const int maxSounds = m_soundComp->getMaxSoundsPerBurst(); // [CHOSEN, not recovered] local name and constness retained
    if (maxSounds >= 0) // [CHOSEN, not recovered] nested limit checks retained
    {
        if (sequence >= maxSounds) // [CHOSEN, not recovered] early return form retained
            return;
        if (maxSounds <= event.maxProjectilesToFire) // [CHOSEN, not recovered] conditional minimum spelling retained
            event.maxProjectilesToFire = maxSounds;
    }

    event.componentState = currentState == 2;
    m_soundComp->postFire(event);
}

 
 
 
bool GenericFireArm::requestReload(bool requested)
{
    if (!m_ammoComp)
        return false;
    if (m_fireComp && !m_fireComp->requestReload(requested))
        return false;
    if (m_zoomComp && !m_zoomComp->requestReload(requested))
        return false;
    if (m_targetComp && !m_targetComp->requestReload(requested))
        return false;
    if (m_ammoComp->requestReload(requested))
        return true;

    const ReloadState state = m_ammoComp->getReloadState();
    if (m_animationComp)
        m_animationComp->reload(state);
    return false;
}

 
 
void GenericFireArm::doReload()
{
    m_ammoComp->reload();
    const ReloadState state = m_ammoComp->getReloadState();
    if (m_fireComp)      m_fireComp->reload(state);
    if (m_zoomComp)      m_zoomComp->reload(state);
    if (m_soundComp)     m_soundComp->reload(state);
    if (m_animationComp) m_animationComp->reload(state);
    if (m_targetComp)    m_targetComp->reload(state);
}

 
 
void GenericFireArm::fireStop(io::PlayerInputMap input)
{
    if (!m_fireComp
        || (m_fireComp->getFireInput() != input && m_fireComp->getAltFireInput() != input))
        return;

    const bool alternate = m_fireComp->getAltFireInput() == input;
    (void)m_fireComp->getFireState();
    m_fireComp->fireStop(alternate);
    if (m_ammoComp)      m_ammoComp->fireStop(alternate);
    if (m_soundComp)     m_soundComp->fireStop(alternate);
    if (m_targetComp)    m_targetComp->fireStop(alternate);
    if (m_animationComp) m_animationComp->fireStop(alternate);
    if (m_radioGLComponent)
        static_cast<IRadioGLComp*>(m_radioGLComponent)->setUseMessageEnabled(true);
}

 
 
void GenericFireArm::updateDeviation(io::PlayerInput input, bool movementState)
/* RECON: different 33:65954 */ {
    if (m_deviationComp)
        m_deviationComp->updateDeviation(input, movementState, getFireState() != 0);
}

 
 
static int stub_62(int*) /* RECON: stub 33:55010 */ { int a[40]; a[0] = 0; a[1] = 0; stub_62(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_62(a); } return x+y+z; }  
void GenericFireArm::enableWeapon()
{
    if (m_itemEnabled)
        return;

    updateFlags(0x800, 1);
    m_float1C8 = 10.0f;
    m_deployDoneTick = WorldPref::getTickCount() + m_template->m_delayToUseTimes30;    
    m_byte1D4 = false;

    const int stowedTicks = WorldPref::getTickCount() - m_lastCoolTick;
    if (stowedTicks > 0)
        coolWeapon(static_cast<float>(stowedTicks) / kTicksPerSecond);

    if (m_ammoComp)      m_ammoComp->enable();
    if (m_targetComp)    m_targetComp->enable();
    if (m_fireComp)      m_fireComp->enable();
    if (m_soundComp)     m_soundComp->enable();
    if (m_zoomComp)      m_zoomComp->enable();
    if (m_animationComp) m_animationComp->enable();

     
     
    if (m_template->m_blockInputOnRotBundle != "")
        setBlockRotBundleInput(true);

    m_itemEnabled = true;

    if (is1P())
        eventManager->postEvent(ECHud, 31, this, 0.0f);
}

 
void GenericFireArm::disableWeapon()
/* RECON: different 33:19806 */ {
    if (!m_itemEnabled)
        return;

    if (m_alternateDisplayObject)
        setAlternateDisplayObject(
            static_cast<IObject*>(queryInterface(IID_IObject)),
            static_cast<AlternateDisplayMode>(2));

    for (int i = 0; i != 3; ++i)
        m_fireButtons[i].reset();

    if (m_animationSystems[0])
        static_cast<anim::IAnimationSystem*>(m_animationSystems[0])->disable(true);
    if (m_animationSystems[1])
        static_cast<anim::IAnimationSystem*>(m_animationSystems[1])->disable(true);
    if (m_animationComp)
        m_animationComp->disable();

    if (!m_parent || m_parent->getTemplate()->getClassID() == CID_SoldierTemplate)
        updateFlags(1, 0);

    if (m_soundComp)  m_soundComp->disable();
    if (m_targetComp) m_targetComp->disable();
    if (m_fireComp)   m_fireComp->disable();
    if (m_ammoComp)   m_ammoComp->disable();
    if (m_zoomComp)   m_zoomComp->disable();
    if (m_recoilComp) m_recoilComp->disable();

     
     
    IObject* const objectFace = static_cast<IObject*>(queryInterface(IID_IObject));
    if (objectFace)
    {
         
         
         
        IObjectComponent* const hudComp =
            object_detail::LayoutAccess::weaponHudComponent(objectFace);          
        if (hudComp)
            static_cast<IWeaponHudComp*>(hudComp)->setLockState(
                static_cast<WarningState>(0));                                    
    }

    if (m_template->m_blockInputOnRotBundle.compare("") != 0)
        setBlockRotBundleInput(false);

    m_lastCoolTick = WorldPref::getTickCount();
    m_itemEnabled = false;

    if (is1P())
        eventManager->postEvent(ECHud, 31, this, 0.0f);
}

 
 
 
int GenericFireArm::getMaxProjectilesToFire(int fireCount)
/* RECON: different 33:66260 */ {
    if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        Debug(DEBUGTYPE_6, "Game/Objects/Weapons/GenericFireArm.cpp", __LINE__)
            << "getMaxProjectilesToFire";

    int result = 0;
    FireRate fireRate = static_cast<FireRate>(0);
    const int burstSize = m_fireComp->getBurstSize();
    if (m_fireComp)
        fireRate = m_fireComp->getFireRate();

    if (m_ammoComp)
    {
        std::vector<int>* ammo = m_ammoComp->getAmmo();
        const int magSize = m_ammoComp->getMagSize();
        if (ammo && ammo->size() > 0)
        {
            const int total = (*ammo)[0] + fireCount;
            const int rate = static_cast<int>(fireRate);
            if (rate == 1)
                result = burstSize;
            else if (rate <= 1)
            {
                if (rate == 0)
                    result = 1;
            }
            else if (rate == 2)
            {
                result = INT_MAX;
                if (total >= 0)
                    result = magSize;
            }

            if (total - fireCount >= 0 && total <= result)
                result = total;
        }
    }
    return result;
}

 
 
bool GenericFireArm::is1P()
/* RECON: different 33:18965 */ {
    bool result = false;
    if (getPlayer())
    {
        if (getPlayer()->hasFirstPersonView())
            result = true;
    }
    return result;
}

 
bool GenericFireArm::busyExcept(IWeaponComp* excluded, bool exceptSelf)
{
    if (!exceptSelf
        && static_cast<unsigned int>(m_deployDoneTick)
           > static_cast<unsigned int>(WorldPref::getTickCount()))
        return true;

    if (m_ammoComp && m_ammoComp != excluded && m_ammoComp->busy())
        return true;
    if (m_fireComp && static_cast<IWeaponComp*>(m_fireComp) != excluded && m_fireComp->busy())
        return true;
    if (m_zoomComp
        && static_cast<IWeaponComp*>(m_zoomComp) != excluded
        && m_zoomComp->busy())
        return true;
    if (m_animationComp && m_animationComp != excluded && m_animationComp->busy())
        return true;

    if (!excluded && getHasHeat())
        return true;
    return false;
}

 
 
void GenericFireArm::projectileWasReset(IObject* projectile)
{
    if (m_fireComp)
        m_fireComp->projectileWasReset(projectile);
    if (m_targetComp)
        m_targetComp->projectileWasReset(projectile);
}

 
void GenericFireArm::setAlternateDisplayObject(IObject* object, AlternateDisplayMode mode) // [CHOSEN, not recovered] position in file chosen by register state
/* RECON: different 33:54680 */ {
    const bool keepCurrent = (mode == 1);
    IObject* self = static_cast<IObject*>(queryInterface(IID_IObject));
    const int modeValue = static_cast<int>(mode);

    if (object == self)
    {
        if (!m_alternateDisplayObject)
            return;

        updateFlags(2, 0);
        m_alternateDisplayObject->updateFlags(1, 2);

        if (m_soundComp && m_soundComp != m_defaultSoundComp)
        {
            if (!keepCurrent)
                m_soundComp->disable();
            m_soundComp = m_defaultSoundComp;
            if (modeValue == 0)
                m_soundComp->enable();
        }

        if (m_animationComp && m_animationComp != m_defaultAnimationComp)
        {
            if (!keepCurrent)
                m_animationComp->disable();
            m_animationComp = m_defaultAnimationComp;
            if (!keepCurrent)
                m_animationComp->enable();
        }

        IAnimatedBundle* alternateAnimated = static_cast<IAnimatedBundle*>(
            m_alternateDisplayObject->queryInterface(IID_IAnimatedBundle));
        anim::IAnimationSystem* alternateAnimationSystem =
            static_cast<anim::IAnimationSystem*>(alternateAnimated->getActiveAnimationSystem());
        alternateAnimationSystem->disable(true);
        m_activeDisplayObject = 0;
        return;
    }

    updateFlags(2, 0);
    object->updateFlags(2, 1);

    IWeaponSoundComp* alternateSound = static_cast<IWeaponSoundComp*>(
        object->queryComponent(IID_IWeaponSoundComp, IID_IWeaponSoundComp));
    if (alternateSound)
    {
        if (!keepCurrent && m_soundComp)
            m_soundComp->disable();
        m_soundComp = alternateSound;
        if (modeValue == 0)
            alternateSound->enable();
    }

    IWeaponAnimationComp* alternateAnimation = static_cast<IWeaponAnimationComp*>(
        object->queryComponent(IID_IWeaponAnimationComp, IID_IWeaponAnimationComp));
    if (alternateAnimation)
    {
        if (!keepCurrent && m_animationComp)
            m_animationComp->disable();
        m_animationComp = alternateAnimation;
        if (!keepCurrent)
            alternateAnimation->enable();
    }

    IAnimatedBundle* animated = static_cast<IAnimatedBundle*>(
        queryInterface(IID_IAnimatedBundle));
    anim::IAnimationSystem* animationSystem =
        static_cast<anim::IAnimationSystem*>(animated->getActiveAnimationSystem());
    animationSystem->disable(true);
    m_activeDisplayObject = object;
}

bool GenericFireArm::busy(bool exceptSelf)
{
    return busyExcept(0, exceptSelf);
}

 
 
void GenericFireArm::coolWeapon(float)
{
    const unsigned int elapsedTicks =
        static_cast<unsigned int>(WorldPref::getTickCount())
        - static_cast<unsigned int>(m_heatSetTick);
#if DEDICATED && !defined(_MSC_VER)
     
    const float heat = m_float1A4
                     - (elapsedTicks / kTicksPerSecond) * m_template->m_coolDownPerSec;
    m_heat = heat;
    if (heat < 0.0f)
        m_heat = 0.0f;
#else
    m_heat = m_float1A4
           - (static_cast<float>(elapsedTicks) / kTicksPerSecond) * m_template->m_coolDownPerSec;
    if (m_heat < 0.0f)
        m_heat = 0.0f;
#endif

    if (gameLogic->isServer())
    {
        m_float1A4 = m_heat;
        m_heatSetTick = WorldPref::getTickCount();
    }
}

 
static int stub_71(int*) /* RECON: stub 33:30849 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_71(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_71(a); } return x+y+z; }  
void GenericFireArm::setBlockRotBundleInput(bool enabled)
{
    if (!m_blockInputRotBundle)
    {
        std::vector<IObject*> children;
        getChilds(getRootParent(this), children, 0, 0);
        for (std::vector<IObject*>::iterator it = children.begin(); it != children.end(); ++it)
        {
            IObject* child = *it;
            if (!compareIgnoreCase(child->getTemplate()->getName(),
                                   m_template->m_blockInputOnRotBundle))
            {
                m_blockInputRotBundle = static_cast<RotationalBundle*>(child);
                break;
            }
        }

        if (!m_blockInputRotBundle)
        {
            IObject* root = getRootParent(this);
            Debug(DEBUGTYPE_6, "Game/Objects/Weapons/GenericFireArm.cpp", 1572)
                << "Template " << m_template->m_blockInputOnRotBundle
                << " not found in object hierarchy."
                << " RootObject:"
                << root->getTemplate()->getName();
        }
    }

    if (m_blockInputRotBundle)
        m_blockInputRotBundle->m_inputOwner = enabled ? m_player.get() : 0;
}

 
 
 
 
unsigned int GenericFireArm::updateAcceptStateSyncAtTick(bool includeDelays)
/* RECON: different 33:55196 */ {
    if (*g_weaponDelayTicks <= 0)
    {
        m_acceptStateSyncAtTick = 0;
        return 0;
    }

    float pingDelay = 0.0f;
    if (includeDelays && m_player.get())
    {
        const unsigned int weightedPing =
            static_cast<unsigned int>(*g_weaponDelayPingFactor) * m_player.get()->getPing();
        pingDelay = static_cast<float>(weightedPing) / 1000.0f;
    }

    float componentDelay = 0.0f;
    if (includeDelays)
    {
        if (m_ammoComp)
            componentDelay += m_ammoComp->getAcceptDelay(true);
        if (m_fireComp)
            componentDelay += m_fireComp->getAcceptDelay(true);
    }

    const unsigned int previous = m_acceptStateSyncAtTick;
    const unsigned int now = static_cast<unsigned int>(WorldPref::getTickCount());
    int delayTicks = static_cast<int>(pingDelay * kTicksPerSecond + componentDelay * kTicksPerSecond);
    if (*g_weaponDelayTicks >= delayTicks)
        delayTicks = *g_weaponDelayTicks;

    unsigned int next = now + static_cast<unsigned int>(delayTicks);
    if (previous >= next)
        next = previous;
    m_acceptStateSyncAtTick = next;

    if (m_acceptStateSyncAtTick - static_cast<unsigned int>(WorldPref::getTickCount()) > 300u)
    {
        m_acceptStateSyncAtTick = static_cast<unsigned int>(*g_weaponDelayTicks)
                                + static_cast<unsigned int>(WorldPref::getTickCount());
    }
    return m_acceptStateSyncAtTick;
}

bool GenericFireArm::shouldReload() const
{
    return m_ammoComp ? m_ammoComp->shouldReload() : false;
}

bool GenericFireArm::getHasHeat() const  { return getHeat() >= 1.0f; }

bool GenericFireArm::getUsesHeat() const { return m_template->m_heatAddWhenFire > 0.0f; }

void* GenericFireArm::getAbilityObjectList() const
{
    return m_ammoComp ? m_ammoComp->getAbilityObjectList() : 0;
}
bool GenericFireArm::getAbilityWorking() const
{
    return m_ammoComp ? m_ammoComp->getAbilityWorking() : false;
}
float GenericFireArm::getAbility() const
{
    return m_ammoComp ? m_ammoComp->getAbility() : 0.0f;
}
float GenericFireArm::getReloadTimeLeftInPercent() const
{
    return m_ammoComp ? m_ammoComp->getReloadTimeLeftInPercent() : 0.0f;
}

float GenericFireArm::getTotalReloadTimeLeftInPercent() const
{
    return m_ammoComp ? m_ammoComp->getTotalReloadTimeLeftInPercent() : 0.0f;
}

 
 
 
int GenericFireArm::getMag0Size()
{
    return m_ammoComp ? m_ammoComp->getMag0Size() : 0;
}

bool GenericFireArm::getGoBackOnRecoil()
{
    if (!m_recoilComp)
        return false;
    return static_cast<IWeaponRecoilComp*>(
        m_recoilComp->queryInterface(IID_IWeaponRecoilComp))->getGoBackOnRecoil();
}
static int stub_83(int*) /* RECON: stub 33:63069 */ { int a[40]; a[0] = 0; stub_83(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_83(a); } return x+y+z; }
const RandomDistribution& GenericFireArm::getRecoilForceLeftRight()
{
    if (m_recoilComp)
        return static_cast<IWeaponRecoilComp*>(
            m_recoilComp->queryInterface(IID_IWeaponRecoilComp))
            ->getRandomRecoilForceLeftRight();

    Debug(DEBUGTYPE_6, "Game/Objects/Weapons/GenericFireArm.cpp", 2257)
        << "Just avoiding warning temporarily";
    return *new RandomDistribution();
}

 
 
const RandomDistribution& GenericFireArm::getRecoilForceUp()
/* RECON: different 33:25358 */ {
    if (m_recoilComp)
        return static_cast<IWeaponRecoilComp*>(
            m_recoilComp->queryInterface(IID_IWeaponRecoilComp))
            ->getRandomRecoilForceUp();

    Debug(DEBUGTYPE_6, "Game/Objects/Weapons/GenericFireArm.cpp", 2267)
        << "Just avoiding warning temporarily";
    return *new RandomDistribution();
}

bool GenericFireArm::getHasRecoilForce()
{
    if (!m_recoilComp)
        return false;
    return static_cast<IWeaponRecoilComp*>(
        m_recoilComp->queryInterface(IID_IWeaponRecoilComp))->getHasRandomRecoilForce();
}

float GenericFireArm::getRecoilForceModifier() const
{
    return m_recoilComp ? m_recoilComp->getRecoilForceModifier() : 1.0f;
}

float GenericFireArm::getReloadTime() const
{
    return m_ammoComp ? m_ammoComp->getReloadTime() : 0.0f;
}

io::PlayerInputMap GenericFireArm::getAltFireInput() const
{
    return m_fireComp ? m_fireComp->getAltFireInput() : io::PINone;
}

float GenericFireArm::getMinDeviation()
{
    return m_deviationComp ? m_deviationComp->getMinDeviation() : 0.0f;
}

float GenericFireArm::getMaxDeviation()
{
    return m_deviationComp ? m_deviationComp->getMaxDeviation() : 0.0f;
}

bool GenericFireArm::getAutoReload() const
{
    return m_ammoComp ? m_ammoComp->getAutoReload() : true;
}
static int stub_92(int*) /* RECON: stub 33:15704 */ { int a[40]; a[0] = 0; stub_92(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_92(a); } return x+y+z; }
bool GenericFireArm::isReloading() const
{
    return m_ammoComp ? m_ammoComp->getIsReloading() : false;
}

 
 
bool GenericFireArm::isFiring() const
{
    if (!m_fireComp)
        return false;
    return static_cast<int>(m_fireComp->getFireState()) > 0;
}

const Mat4& GenericFireArm::getProjectileOrigin()
{
    if (m_fireComp)
        return m_fireComp->getProjectileOrigin();

    Debug(DEBUGTYPE_6, "Game/Objects/Weapons/GenericFireArm.cpp", 2458) << "Output dummy";
    Mat4* result = new Mat4;
    float* p = result->m;
    int n = 4;
    while (n--)
    {
        p[0] = 0.0f;
        p[1] = 0.0f;
        p[2] = 0.0f;
        p[3] = 0.0f;
        p += 4;
    }
    result->m[0] = result->m[5] = result->m[10] = result->m[15] = 1.0f;
    return *result;
}

float GenericFireArm::getDeviation()
{
    return m_deviationComp ? m_deviationComp->getDeviation() : 0.0f;
}

int GenericFireArm::getTotalAmmo() const
{
    const int mags = getCurrentNrOfMags();
    if (mags == -1)
        return -1;

    int total = 0;
    for (unsigned int i = 0; i < static_cast<unsigned int>(mags); ++i)
    {
        const int ammo = getAmmoInMag(i);
        if (ammo == -1)
            return -1;
        total += ammo;
    }
    return total;
}

bool GenericFireArm::needsReload() const
{
    return m_ammoComp ? m_ammoComp->needsReload() : false;
}

int GenericFireArm::getFireAtTick() const
{
    return m_fireComp ? static_cast<int>(m_fireComp->getFireAtTick()) : 0;
}

 
 
 
int GenericFireArm::getAmmoType() { return 0; }

bool GenericFireArm::isReadyToUseFire() { return !busy(false); }

float GenericFireArm::getTimeToNotAllowChange() { return 1.0f; }        

float GenericFireArm::getDevMod() { return 1.0f; }

bool GenericFireArm::getShowHudIcon() const { return m_showHudIcon; }

extern std::vector<float> dummyVec;

float GenericFireArm::getPitchRecoil()
{
    return m_recoilComp ? m_recoilComp->getPitchRecoil() : 0.0f;
}

float GenericFireArm::getYawRecoil()
{
    return m_recoilComp ? m_recoilComp->getYawRecoil() : 0.0f;
}

const std::vector<float>& GenericFireArm::getRecoilVector() const
/* RECON: different 33:39300 */ {
    return m_recoilComp ? m_recoilComp->getRecoilVector() : dummyVec;
}

#if DEDICATED && !defined(_MSC_VER)
float GenericFireArm::getRecoilExtended(bool pitch)
/* RECON: unverified */ {
     
     
     
     
     
    if (!m_recoilComp) return (0);
    if (typeid(*m_recoilComp)==typeid(SoldierBasedRecoilComp))
        return static_cast<SoldierBasedRecoilComp*>(m_recoilComp)->getRecoilExtended(pitch);
    return (pitch ? m_recoilComp->getPitchRecoil() : m_recoilComp->getYawRecoil());
}
#endif

float GenericFireArm::getZoomFactor(unsigned int index) const
{
    return m_zoomComp ? m_zoomComp->getZoomFactor(index) : -1.0f;
}

void GenericFireArm::toggleCamera(TemplateMessage message)
{
    if (!m_zoomComp)
        return;

    const int previous = m_zoomComp->getCameraNr();
    m_zoomComp->toggle(message);
    if (previous != m_zoomComp->getCameraNr() && m_soundComp)
        m_soundComp->toggleCamera();
}

void GenericFireArm::setCamera(int camera)
{
    if (!m_zoomComp || camera == m_zoomComp->getCameraNr())
        return;

    m_zoomComp->setCameraNr(camera);
    if (m_soundComp)
        m_soundComp->toggleCamera();
}

void GenericFireArm::setWeaponState(unsigned int state)
{
    if (m_fireComp)
        m_fireComp->setWeaponState(state);
}

void GenericFireArm::setZoom(int camera)
{
    if (m_zoomComp)
        m_zoomComp->setCameraNr(camera);
}

bool GenericFireArm::isWaitingForMissileConfirm() const
{
    if (m_fireComp)
        return m_fireComp->isWaitingForMissileConfirm();
    return false;
}

void GenericFireArm::setCurrentProjectile(IObject* projectile)
{
    if (m_targetComp)
        m_targetComp->setCurrentProjectile(projectile);
    if (m_fireComp)
        m_fireComp->setCurrentProjectile(projectile);
}

void GenericFireArm::setFlags(unsigned int flags)
{
    setSyncedFlags(flags);
    setAsyncFlags(flags);
}

 
 
 
void GenericFireArm::setSyncedFlags(unsigned int flags)
{
    if (m_fireComp)
    {
        m_fireComp->setFireStartDelay(static_cast<unsigned char>(flags & 1));
        m_fireComp->setWeaponState((flags & 2u) >> 1);
    }
}

void GenericFireArm::setAsyncFlags(unsigned int flags)
{
    if (m_targetComp)
        m_targetComp->setWeaponState((flags & 2u) >> 1);
}
void GenericFireArm::setHeat(float heat)
{
    m_heat = heat;
    m_float1A4 = heat;
    m_heatSetTick = WorldPref::getTickCount();
}

void GenericFireArm::setStateSync(const WeaponState& state)
/* RECON: different 33:23253 */ {
    const int maxMagsForBound = getMaxNrOfMags();
    const int nrOfMags = state.currentNrOfMags;
    if (nrOfMags > maxMagsForBound)
        return;
    const int maxMagsForSign = getMaxNrOfMags();
    if (!((nrOfMags < 0 && maxMagsForSign < 0)
          || (nrOfMags > 0 && maxMagsForSign > 0)
          || nrOfMags == 0 || maxMagsForSign == 0))
        return;

    const int magSizeForBound = getMagSize();
    const int ammo = state.ammoInMag;
    if (ammo > magSizeForBound)
        return;
    const int magSizeForSign = getMagSize();
    if (!((ammo < 0 && magSizeForSign < 0)
          || (ammo > 0 && magSizeForSign > 0)
          || ammo == 0 || magSizeForSign == 0))
        return;

    if (m_fireComp && !m_fireComp->isFireRateValid(state.fireRate))
        return;

    // the m_synced* members are laid out as a WeaponState
    *reinterpret_cast<WeaponState*>(&m_syncedAmmoInMag) = state;
    m_byte1D4 = true;
    setHeat(m_syncedHeat);
    setAsyncFlags(m_syncedFlags);
}

int GenericFireArm::getFireState()
{
    return m_fireComp ? static_cast<int>(m_fireComp->getFireState()) : 0;
}

int GenericFireArm::getReloadState()
{
    if (m_ammoComp)
        return static_cast<int>(m_ammoComp->getReloadState());
    return 0;
}

void* GenericFireArm::getActiveWeaponGeometry() const
{
    if (m_activeDisplayObject)
        return object_detail::LayoutAccess::geometry(m_activeDisplayObject);
    return m_geometry;
}

int GenericFireArm::getNetworkSafeItemIndex() const
{
    if (m_networkSafeItemIndex != -1)
        return m_networkSafeItemIndex;
    return m_template->m_itemIndex;
}

int GenericFireArm::getBurstSize() const
{
    return m_fireComp ? m_fireComp->getBurstSize() : 0;
}

bool GenericFireArm::launchesProjectile(int magazine) const
{
    if (!m_fireComp)
        return false;
    return m_fireComp->launchesProjectiles(magazine);
}

Vec3 GenericFireArm::deviatePosition(Vec3& position, int projectileIndex)
{
    if (!m_deviationComp)
        return Vec3(0.0f, 0.0f, 0.0f);
    return m_deviationComp->deviatePosition(position, projectileIndex);
}

void GenericFireArm::setProjectileDeviationFixed(Vec3& direction, int projectileIndex)
{
    if (m_deviationComp)
        m_deviationComp->setProjectileDeviationFixed(direction, projectileIndex);
}

float GenericFireArm::getVelocity() const
{
    if (m_targetComp)
    {
        const float dynamicVelocity = m_targetComp->getDynamicVelocity();
        if (dynamicVelocity != -1.0f)
            return dynamicVelocity;
    }
    return m_template->m_velocity;
}
int GenericFireArm::getWeaponClass() const { return m_template->m_weaponClass; }
bool GenericFireArm::isAnimationReadyToUse() { return true; }

IObjectTemplate* GenericFireArm::getProjectileTemplate() const
{
    return const_cast<GenericFireArmTemplate*>(m_template)->getProjectileTemplate();
}
 
 
 
 
 
IObjectTemplate* GenericFireArm::getSecondaryProjectileTemplate() const
{
    return const_cast<GenericFireArmTemplate*>(m_template)->getSecondaryProjectileTemplate();
}

void GenericFireArm::setAmmoInMag(unsigned int mag, int rounds)
/* RECON: different 33:39951 */ {
    int index = static_cast<int>(mag);
    if (index < 0)
        index = 0;

    if (!m_ammoComp)
        return;

    if (static_cast<unsigned int>(index) >= m_ammoComp->getAmmo()->size())
        return;

    (*m_ammoComp->getAmmo())[index] = rounds;

    if (m_animationComp)
        m_animationComp->setAmmoLeft(rounds);
}

void GenericFireArm::setCurrentNrOfMags(int count)
/* RECON: different 33:34596 */ {
    if (!m_ammoComp)
        return;

    if (count > getMaxNrOfMags())
        return;
    const int maxMags = getMaxNrOfMags();

    const bool signsAgree = (count < 0 && maxMags < 0) ||
                            (count > 0 && maxMags > 0) ||
                            count == 0 || maxMags == 0;
    if (!signsAgree)
        return;

    int minNrOfMags = 1;
    if (count > 0)
    {
        std::vector<int>* ammo = m_ammoComp->getAmmo();
        int fill = m_ammoComp->getMagSize();
        ammo->resize(count, fill);
    }
    else
    {
        std::vector<int>* ammo = m_ammoComp->getAmmo();
        int fill = m_ammoComp->getMagSize();
        ammo->resize(minNrOfMags, fill);
    }
}

void GenericFireArm::setFireRate(FireRate rate)
{
    if (m_fireComp)
        m_fireComp->setFireRate(rate);
}

 
 
unsigned int GenericFireArm::reloadAmmo(unsigned int amount, bool testOnly)
{
    if (m_ammoComp)
        return m_ammoComp->refillAbsolute(amount, testOnly);
    return amount;
}

 
 
 
IObject* GenericFireArm::getTargetObject() const
{
    return m_targetComp ? m_targetComp->getTargetObject() : 0;
}

 
 
 
 
 
 
void GenericFireArm::setTargetObject(IObject* target)
{
    if (m_targetComp)
        m_targetComp->setTargetObject(target, true, getRootParent(target));
}

bool GenericFireArm::hasTargetLock() const
{
    return m_targetComp ? m_targetComp->hasTargetLock() : false;
}

bool GenericFireArm::hasMissileConnection() const
{
    return m_targetComp ? m_targetComp->hasMissileConnection() : false;
}

void GenericFireArm::setTargetDirection(Vec3 from, Vec3 to)
{
    if (m_targetComp)
        m_targetComp->setTargetDirection(from, to);
}

 
int GenericFireArm::getLastFiredProjectileId() const
{
    return m_fireComp ? m_fireComp->getLastFiredProjectileId() : -1;
}

float GenericFireArm::getMaxTargetDistance() const
{
    return m_targetComp ? m_targetComp->getMaxTargetDistance() : 0.0f;
}

float GenericFireArm::getMaxTargetAngle() const
{
    IObjectTemplate* projectile = getProjectileTemplate();
    if (projectile)
    {
        SeekClosestTargetCompTemplate* seek = static_cast<SeekClosestTargetCompTemplate*>(
            projectile->getComponentFromClassID(CID_SeekClosestTargetCompTemplate));
        if (seek)
            return seek->getMaxAngleLock();
    }
    return 0.0f;
}

int GenericFireArm::getPrevCameraId() const
{
    return m_zoomComp ? m_zoomComp->getPrevCameraId() : 0;
}

int GenericFireArm::getChangeCameraId() const
{
    return m_zoomComp ? m_zoomComp->getChangeCameraId() : -1;
}

bool GenericFireArm::ownsProjectile(IObject* projectile) const
{
    if (!m_fireComp)
        return false;
    return m_fireComp->ownsProjectile(projectile);
}
 
 
 
bool GenericFireArm::releaseProjectile(IObject* projectile)
{
    if (!m_fireComp)
        return false;
    return m_fireComp->releaseProjectile(projectile);
}

 
 
void GenericFireArm::addProjectileReference(IObject* projectile)
{
    if (m_fireComp)
        m_fireComp->addProjectileReference(projectile);
}
int GenericFireArm::getTargetSystemType() const
{
    return m_targetComp ? m_targetComp->getTargetSystem() : 0;
}

IObject* GenericFireArm::getProjectile() const
{
    return m_targetComp ? m_targetComp->getProjectile() : 0;
}

 
static int stub_152(int*) /* RECON: stub 33:60347 */ { int a[40]; a[0] = 0; a[1] = 0; stub_152(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_152(a); } return x+y+z; }  
bool GenericFireArm::getNoisy() const
{
    return m_soundComp ? m_soundComp->getNoisy() : false;
}

void GenericFireArm::processStateSyncedData()
{
    setCurrentNrOfMags(m_syncedCurrentNrOfMags);
    setAmmoInMag(0, m_syncedAmmoInMag);
    if (m_fireComp)
        m_fireComp->setFireRate(m_syncedFireRate);
    setSyncedFlags(m_syncedFlags);
    setCamera(m_syncedCamera);
    m_byte1D4 = false;
}

 
void GenericFireArm::setNetworkSafeItemIndex(int index) { m_networkSafeItemIndex = index; }

bool GenericFireArm::getUseScope() { return false; }

void GenericFireArm::detonateProjectiles() {}                             

bool GenericFireArm::getDisableOnFire() { return false; }

void GenericFireArm::addNetworkableParts() {}                             

 
 
 
void GenericFireArm::removeNetworkableParts() {}                          

void GenericFireArm::setAIDeviation(float deviation)
{
    if (m_deviationComp)
        m_deviationComp->setAIDeviation(deviation);
}

}  
}  
}  
/* RECON: missing 33:12408 _ZThn404_NK4dice3hfe5world22GenericFireArmTemplate14queryInterfaceEj */
/* RECON: missing 33:17199 dice::hfe::world::GenericFireArmTemplate::setItemType */
/* RECON: missing 33:17868 dice::hfe::world::GenericFireArmTemplate::setItemIndex */
/* RECON: missing 33:18271 dice::hfe::world::GenericFireArmTemplate::~GenericFireArmTemplate */
/* RECON: missing 33:22784 _ZThn404_NK4dice3hfe5world22GenericFireArmTemplate12getItemIndexEv */
/* RECON: missing 33:25737 _ZThn8_N4dice3hfe5world22GenericFireArmTemplate6addRefEv */
/* RECON: missing 33:26009 _ZThn404_N4dice3hfe5world22GenericFireArmTemplate11setItemTypeEi */
/* RECON: missing 33:27626 _ZThn8_N4dice3hfe5world22GenericFireArmTemplate6getRefEv */
/* RECON: missing 33:28425 dice::hfe::world::GenericFireArmTemplate::getRef */
/* RECON: missing 33:28732 _ZThn404_N4dice3hfe5world22GenericFireArmTemplate6getRefEv */
/* RECON: missing 33:29171 _ZThn404_NK4dice3hfe5world22GenericFireArmTemplate11getItemTypeEv */
/* RECON: missing 33:37965 dice::hfe::world::GenericFireArmTemplate::release */
/* RECON: missing 33:40927 dice::hfe::world::GenericFireArmTemplate::getClassID */
/* RECON: missing 33:41152 _ZThn356_NK4dice3hfe5world22GenericFireArmTemplate14queryInterfaceEj */
/* RECON: missing 33:41406 _ZThn356_N4dice3hfe5world22GenericFireArmTemplate6addRefEv */
/* RECON: missing 33:43058 dice::hfe::world::GenericFireArmTemplate::getItemType */
/* RECON: missing 33:43243 dice::hfe::world::GenericFireArmTemplate::queryInterface */
/* RECON: missing 33:44126 _ZThn404_N4dice3hfe5world22GenericFireArmTemplate7releaseEv */
/* RECON: missing 33:45615 dice::hfe::world::GenericFireArmTemplate::queryImplementation */
/* RECON: missing 33:46186 _ZThn404_N4dice3hfe5world22GenericFireArmTemplate12setItemIndexEi */
/* RECON: missing 33:47355 _ZThn356_N4dice3hfe5world22GenericFireArmTemplate6getRefEv */
/* RECON: missing 33:48985 _ZThn48_N4dice3hfe5world22GenericFireArmTemplate7releaseEv */
/* RECON: missing 33:56139 _ZThn48_NK4dice3hfe5world22GenericFireArmTemplate14queryInterfaceEj */
/* RECON: missing 33:58876 _ZThn8_N4dice3hfe5world22GenericFireArmTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:59126 _ZThn48_N4dice3hfe5world22GenericFireArmTemplate6getRefEv */
/* RECON: missing 33:59704 _ZThn8_N4dice3hfe5world22GenericFireArmTemplate7releaseEv */
/* RECON: missing 33:61340 dice::hfe::world::GenericFireArmTemplate::getItemIndex */
/* RECON: missing 33:61837 _ZThn404_N4dice3hfe5world22GenericFireArmTemplate6addRefEv */
/* RECON: missing 33:61912 dice::hfe::world::GenericFireArmTemplate::addRef */
/* RECON: missing 33:61978 _ZThn48_N4dice3hfe5world22GenericFireArmTemplate6addRefEv */
/* RECON: missing 33:63190 _ZThn8_NK4dice3hfe5world22GenericFireArmTemplate14queryInterfaceEj */
/* RECON: missing 33:65758 _ZThn356_N4dice3hfe5world22GenericFireArmTemplate7releaseEv */
/* RECON: missing 33:67615 dice::hfe::world::GenericFireArmTemplate::~GenericFireArmTemplate */
