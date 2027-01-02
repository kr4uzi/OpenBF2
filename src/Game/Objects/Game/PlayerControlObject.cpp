/* RECON: partial 33:1435 */ #line 1 "Game/Objects/Game/PlayerControlObject.cpp"
 
#include <iostream>
#include "PlayerControlObject.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Physics/SoldierInputArithmetic.h"
#include "../../../Physics/SoldierContactArithmetic.h"
#include "ExitArithmetic.h"
#include "RemoteControlledObject.h"                  
#include "LadderContainer.h"                         
#include "GrapplingHookRopeContainer.h"              
#include "GrapplingHookRope.h"

#include "../../../Core/Ids.h"
#include "../../IGameLogic.h"                      
#include "../../IGame.h"                           
#include "../ObjectSpawnerTemplate.h"              
#include "../GameLogicComp/ArmorGLCompTemplate.h"     
#include "../../../Scene/Object/PlayerManager.h"  
#include "../../GameLogic/SpawnSystem/SpawnManager.h"    
#include "../../GameLogic/SpawnSystem/SpawnGroup.h"      
#include "../IPlayer.h"                              
#include "../IWeaponObject.h"
#include "../IItemObject.h"                         
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"   
#include "../Base/SimpleObjectTemplate.h"          
#include "../PlayerControlObjectTemplate.h"        
#include "../TemplateLeaves.h"                     
 
#include "../Fx/DecalTemplate.h"                   
#include "../../../Geom/DecalSystem/DecalObjectAccess.h"
#include <map>                                     
#include <cstring>                                 
#include "../../../Scene/Object/ObjectUtil.h"      
#include "../../../Scene/Object/ObjectManager.h"   
#include "../../../Scene/Object/ObjectPredicator.h"
#include "Soldier.h"                               
#include "Kit.h"
#include "GroundContactSound.h"
#include "../../Main/Game.h"
#include "../GameLogicComp/IArmorGLComp.h"
#include "../WarningHudCompTemplate.h"
#include "../../../Physics/MaterialManager.h"
#include "../../../Sound/SoundObjectTemplate.h"
#include "../../../Core/EventManager.h"            
#include <cstdio>                                   
#include <cstdlib>                                  
#include <cfloat>                                   
#include <cmath>                                    
#include "../ICameraObject.h"
#include "../../../Core/Debug.h"             
#include "../ObjectLayoutAccess.h"                  
#include "../../GameServer/ServerSettings.h"        
#include "../../../IO/Input/PlayerInput.h"          
#include "../../../Physics/IPhysicsNode.h"          
#include "../../../Physics/BasicPhysicsSystem.h"    
#include "../../../Physics/PlayerControlMotionArithmetic.h"
#include "../../../Physics/HeightmapCluster.h"      
#include "../../../Physics/ICollisionMesh.h"        
#include "../../../Physics/PhysicsUtil.h"           
#include "../../../Math/LocalBoundingBox.h"         
#include "../../../Math/Ray3.h"                     
#include "../../../Animation/BoneAnimation/AnimationSystem.h"  
#include "../../../Core/SettingsRepostitory.h"      
#include "../../../Sound/BfSound.h"                 
#include "../../Utility/Vars.h"                     
#include "../../../Core/Random.h"                   
#include "../../../Core/System.h"                   
 
#include "../SpawnPoint.h"                           
#include "../../../AI/AIInterface/AIInstance.h"      
#include "../../../AI/AIInterface/BFKnowledge/IAIObject.h"    
#include "RotationalBundle.h"                        

namespace dice { namespace hfe { namespace world { namespace {  // [CHOSEN, not recovered] preserve scope and settings initialization order
    int* const pcoMinimumPlayingTicks = Vars::getInt("pco-min-playing-ticks", 20);  // [CHOSEN, not recovered] moved to preserve settings initialization order
} } } }  // [CHOSEN, not recovered] end original settings scope
namespace {  // [CHOSEN, not recovered] global scope inferred from internal symbols
    float* const g_randomInputTime = dice::hfe::Vars::getFloat("pco-unmanned-random-input-time", 10.0f);  // [CHOSEN, not recovered] retained setting key and default
    float* const g_randomInputMinorMax = dice::hfe::Vars::getFloat("pco-unmanned-max-minor-axis", 0.4f);  // [CHOSEN, not recovered] retained setting key and default
    float* const g_randomInputMajorMin = dice::hfe::Vars::getFloat("pco-unmanned-min-major-axis", 0.6f);  // [CHOSEN, not recovered] retained setting key and default
}  // [CHOSEN, not recovered] end global settings group
namespace dice {
namespace hfe {
FireButtonState::FireButtonState()
{
    reset();
}

int FireButtonState::translateMessage(world::TemplateMessage message)
{
    if (message != 6)
        return message;
    const int wasFiring = m_count > 0;
    m_count = 2;
    return wasFiring + 7;
}

int FireButtonState::handleUpdate()
{
    return (--m_count == 0) ? 9 : 71;
}

void FireButtonState::reset()
{
    m_count = 0;
}

SprintState::SprintState()
{
    m_constant0 = 0.0f;
    m_constant1 = 0.0f;
    m_staminaDissipationFactor = 1.0f;            
    m_constant2 = 0.0f;
    m_stamina = 1.0f;                             
    reset();                                      
}
void SprintState::handleTMSprint(bool arg)
{
    m_sprintRequested = true;                     
    if (arg && !m_isSprinting)
        m_sprintRequested = false;
}
void SprintState::reset()
{
    m_sprintRequested = false;                    
    _byte15 = false;                              
    m_isSprinting = false;                        
}
void SprintState::setStamina(float stamina)
{
    m_stamina = stamina;
}
void SprintState::setConstants(float a, float b, float c)
/* RECON: different 33:35538 */ {
    m_constant0 = a; m_constant1 = b; m_constant2 = c;
}

class ISpawnPoint;
ISpawnPoint* getSpawnPoint(world::IObject* object);
extern IBase* spawnManager;                       
namespace world {
extern IBase* materialManager;  
extern IBase* heightmapCluster;                   

static inline void clearAltExitPosition(float* position)  // [CHOSEN, not recovered] helper name and signature inferred
/* RECON: unverified */ {  // [CHOSEN, not recovered] inferred helper for position initialization
    position[0] = 0.0f;  // [CHOSEN, not recovered] component access through array inferred
    position[1] = 0.0f;  // [CHOSEN, not recovered] component access through array inferred
    position[2] = 0.0f;  // [CHOSEN, not recovered] component access through array inferred
}  // [CHOSEN, not recovered] end of inferred initialization helper

PlayerControlObject::PlayerControlObject(const PlayerControlObjectTemplate* objectTemplate)  // [CHOSEN, not recovered] parameter name and function placement inferred
    : Bundle(objectTemplate),  // [CHOSEN, not recovered] parameter name from existing source
      m_refCount(1),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_template(objectTemplate),  // [CHOSEN, not recovered] parameter name from existing source
      m_handleUpdateTimeout(-1.0f),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_entered(false),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_pcoId(objectTemplate->m_pcoId),  // [CHOSEN, not recovered] template access form inferred
      m_occupyingPlayer(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      m_occupyingObject(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      _dword16C(0),  // [CHOSEN, not recovered] existing field name retained
      m_activeCamera(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      m_spawnGroupId(-1),  // [CHOSEN, not recovered] member initializer syntax inferred
      _dword1E0(0),  // [CHOSEN, not recovered] existing field name retained
      m_team(0),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_defaultTeam(0),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_timeToLiveUnused(-1.0f),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_timeToLiveUnusedReset(-1.0f),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_timeSpawned(-1.0f),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_objectSpawnerId(-1),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_objectSpawnerHolding(false),  // [CHOSEN, not recovered] member initializer syntax inferred
      _byte20C((clearAltExitPosition(m_altExitPosition),  // [CHOSEN, not recovered] call guessed vector initialization helper
                false)),  // [CHOSEN, not recovered] flag initialization grouped with position
      m_driverDecalObject((reinterpret_cast<float&>(_dword21C) = 0.0f,  // [CHOSEN, not recovered] shared float zero suggests field type
                           m_vehicleMods[7] = m_vehicleMods[6] =  // [CHOSEN, not recovered] adjacent zero fields grouped together
                           m_vehicleMods[5] = m_vehicleMods[4] =  // [CHOSEN, not recovered] chained assignment form inferred
                           m_vehicleMods[3] = m_vehicleMods[2] =  // [CHOSEN, not recovered] chained assignment form inferred
                           m_vehicleMods[1] = m_vehicleMods[0] = 0,  // [CHOSEN, not recovered] chained assignment form inferred
                           static_cast<IObject*>(0))),  // [CHOSEN, not recovered] grouped initialization before decal vectors
      m_specialTogglePressed(false),  // [CHOSEN, not recovered] member initializer syntax inferred
      _dword278(-1),  // [CHOSEN, not recovered] existing field name retained
      m_ambientSoundFromTemplate2(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      m_ambientSoundFromTemplate(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      m_ambientDamagedSoundFromTemplate(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      m_listener3DObstruction(0.0f),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_groundContactSound(0),  // [CHOSEN, not recovered] null pointer syntax inferred
      m_isDucking(false),  // [CHOSEN, not recovered] member initializer syntax inferred
      m_unresolved291(0),  // [CHOSEN, not recovered] existing field name retained
      m_ammoStatus(15),  // [CHOSEN, not recovered] original constant name unknown
      m_unmannedInputTick(0)  // [CHOSEN, not recovered] member initializer syntax inferred
{
    io::PlayerInput& input = m_unmannedInput;  // [CHOSEN, not recovered] local reference and name inferred
    input.mappingFlags = 0;  // [CHOSEN, not recovered] combined flag clear inferred
    input.dword0 = 0;  // [CHOSEN, not recovered] separate input field stores inferred
    input.dword1 = 0;  // [CHOSEN, not recovered] separate input field stores inferred
    input.flag = 0;  // [CHOSEN, not recovered] existing flag name retained
    for (unsigned int i = 0; i < 64; ++i)  // [CHOSEN, not recovered] loop variable name inferred
        input.inputs[i] = 0.0f;  // [CHOSEN, not recovered] local reference use inferred

    m_giveUnmannedInput = false;  // [CHOSEN, not recovered] body assignment placement inferred
    _byte3B9 = false;  // [CHOSEN, not recovered] existing field name retained
    m_firstGhost = true;  // [CHOSEN, not recovered] body assignment placement inferred

    m_seatParentObject = 0;  // [CHOSEN, not recovered] pointer assignment order inferred
    m_activeAnimationSystem = 0;  // [CHOSEN, not recovered] pointer assignment order inferred

    reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] vector access follows neighboring functions
        objectTemplate->m_altSoldierExitPosition.x,  // [CHOSEN, not recovered] component access form inferred
        objectTemplate->m_altSoldierExitPosition.y,  // [CHOSEN, not recovered] component access form inferred
        objectTemplate->m_altSoldierExitPosition.z);  // [CHOSEN, not recovered] component access form inferred

    for (int i = 0; i < 3; ++i)  // [CHOSEN, not recovered] loop variable name inferred
        m_activeWeapons[i] = 0;  // [CHOSEN, not recovered] null pointer syntax inferred
}

void debug(IObject* object)
/* RECON: different 33:31271 */ {
    if (object_detail::LayoutAccess::sibling(object))
        debug(object_detail::LayoutAccess::sibling(object));
    if (object->getChild())
        debug(object->getChild());
}

 
void damageAllAttachedSoldiers(IObject* object, float damage)
/* RECON: different 33:63862 */ {
    if (object && gameLogic->isServer())
    {
        do
        {
            if (object_detail::LayoutAccess::objectTemplate(object)->getClassID()
                == CID_SoldierTemplate)
            {
                const Vec3 direction(0.0f, 1.0f, 0.0f);
                const Vec3 position = object->getAbsolutePosition();
                gameLogic->giveDamage(object, damage, 0, 0, 0, -1, 0, 0,
                                      position, direction, -1, false, true, false);
            }
            damageAllAttachedSoldiers(object->getChild(), damage);
            object = object_detail::LayoutAccess::sibling(object);
        } while (object);
    }
}

 
int PlayerControlObject::getContactMaterial() const
{
    return m_groundContactSound ? m_groundContactSound->m_material : 0;
}


 
void postInitPcoId(IObject* root);
void postInitCameras(IObject* root);                                  
void findPlayerControlObjects(IObject* root,
                              std::map<int, IPlayerControlObject*>& out);
void findSpawnPoints(IObject* root, std::vector<IObject*>& out);
void collectWeapons(IPlayerControlObject* pco);                       
void findPlayerInputObjects(IObject* root, std::list<IObject*>& out, bool stopAtMatchingRoot);    
IObject* findObjectHavingTemplateId(IObject* root, unsigned int templateId);
void setSleepTimeoutRecursive(IObject* root, int timeout);
void disablePhysicsOnSoldier(IObject* object);                        
                                                                      
void reenablePhysicsOnSoldier(IObject* object);

 
 
 
 
 
 

 
PlayerControlObject::~PlayerControlObject()
/* RECON: different 33:15202 33:19797 33:58470 */ {
    delete m_activeAnimationSystem;
    if (m_ambientSoundFromTemplate)
        static_cast<ISound*>(m_ambientSoundFromTemplate)->release();
    if (m_ambientDamagedSoundFromTemplate)
        static_cast<ISound*>(m_ambientDamagedSoundFromTemplate)->release();
    GroundContactSound* sound = m_groundContactSound;
    if (sound)
    {
        sound->m_sound->stop();
        sound->m_sound->release();
        delete sound;
    }
    if (m_occupyingObject && --*m_occupyingObject == 0)      
        ::operator delete(m_occupyingObject);
    m_occupyingObject = 0;
    if (m_occupyingPlayer && --*m_occupyingPlayer == 0)  
        ::operator delete(m_occupyingPlayer);
    m_occupyingPlayer = 0;
     
     
}

void PlayerControlObject::initNetworkableComp()
/* RECON: different 33:45379 */ {
    const PlayerControlObjectTemplate* objectTemplate =
        static_cast<const PlayerControlObjectTemplate*>(object_detail::LayoutAccess::objectTemplate(this));
    if (m_parent)                                                               
    {
        if (objectTemplate && objectTemplate->getNetworkableInfo().compare("") != 0)    
            setNetworkableComp(this, CID_PlayerControlObjectNetworkable);       
    }
    else
    {
        SimpleObject::initNetworkableComp();
    }
}
void PlayerControlObject::addRef()  { ++m_refCount; }
int  PlayerControlObject::getRef()  { return m_refCount; }

 
 
int  PlayerControlObject::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
void* PlayerControlObject::queryInterface(unsigned int iid) const
/* RECON: different 33:62573 */ {
    if (iid == IID_IBase || iid == world::IID_IObject)
        return const_cast<PlayerControlObject*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<PlayerControlObject*>(this));
    if (iid == world::IID_IPlayerControlObject)
        return static_cast<IPlayerControlObject*>(const_cast<PlayerControlObject*>(this));    
    if (iid == world::IID_IAnimatedBundle)
        return static_cast<IAnimatedBundle*>(const_cast<PlayerControlObject*>(this));    
    return 0;
}

static int stub_18(int*) /* RECON: stub 33:10815 */ { int a[40]; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }  
void PlayerControlObject::enableCachedObject()
{
    if (m_spawnPoints.size() > 0)
    {
        m_spawnGroupId =
            static_cast<SpawnManager*>(spawnManager)->createDynamicSpawnGroup();       
        if (m_spawnGroupId != -1)
        {
            ISpawnGroup* const group =
                static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(m_spawnGroupId);    
            if (group)
            {
                group->setActive(true);                           
                for (int i = 0; i < static_cast<int>(m_spawnPoints.size()); ++i)
                    static_cast<SpawnManager*>(spawnManager)->addSpawnPoint(
                        getSpawnPoint(m_spawnPoints[i]), m_spawnGroupId);               
            }
        }
        setTeam(m_team);                                          
    }

    if (!getParent())
        gameLogic->addPco(this);                                  

    aiObjectCreate();                                             
    hfe::ai::IAIObject* const aiObject =
        static_cast<hfe::ai::IAIObject*>(m_aiObject);             
    Bundle::enableCachedObject();
    findDriveWheels(&m_driveWheelFirst, &m_driveWheelSecond, this);       
    if (aiObject)
        aiObject->init();                                         
    setSprintStamina(1.0f);                                       
}

 
void PlayerControlObject::init()  // [CHOSEN, not recovered] placed after enableCachedObject for register state only
{
    aiObjectCreate();

    hfe::ai::IAIObject* const aiObject =
        static_cast<hfe::ai::IAIObject*>(object_detail::LayoutAccess::aiObject(this));
    if (aiObject)
        aiObject->lockInit();

    Bundle::init();

    if (!getParent())
    {
        postInitPcoId(this);
        postInitCameras(this);
        findPlayerControlObjects(this, m_pcos);
        findSpawnPoints(this, m_spawnPoints);
        if (m_spawnPoints.size() > 0)
        {

            m_spawnGroupId = static_cast<SpawnManager*>(spawnManager)->createDynamicSpawnGroup();
            if (m_spawnGroupId != -1)
            {
                ISpawnGroup* group =
                    static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(m_spawnGroupId);
                if (group)
                {
                    group->setActive(true);

                    for (int i = 0; i < static_cast<int>(m_spawnPoints.size()); ++i)  // [CHOSEN, not recovered] signed loop counter and cast guessed
                        static_cast<SpawnManager*>(spawnManager)->addSpawnPoint(
                            getSpawnPoint(m_spawnPoints[i]), m_spawnGroupId);
                }
            }
            setTeam(m_team);
        }
    }

    collectWeapons(static_cast<IPlayerControlObject*>(this));
    findPlayerInputObjects(this, m_playerInputObjects, true);
    std::list<IObject*>::iterator it = 0;  // [CHOSEN, not recovered] zero store proven, initialiser form inferred
    for (it = m_playerInputObjects.begin(); it != m_playerInputObjects.end(); ++it)
    {

        m_playerInputIds.push_back((*it)->getObjectId());  // [CHOSEN, not recovered] push_back inferred from inlined insert
    }

    if (!m_template->m_seatParent.seatInformation.empty())
    {
        IObjectTemplate* seatTemplate = objectTemplateManager->getTemplate(
            m_template->m_seatParent.seatInformation);
        BF_ASSERT(seatTemplate);  // [CHOSEN, not recovered] removed diagnostic, text guessed
        m_seatParentObject = findObjectHavingTemplateId(this, seatTemplate->getId());
    }



    if (m_template->getClassID() == CID_LadderContainerTemplate)
    {
        LadderContainer* ladderContainer = static_cast<LadderContainer*>(this);
        if (ladderContainer->m_ladder)
        {
            anim::IAnimationSystemTemplate* animationTemplate =
                ladderContainer->m_ladder->m_template->m_seatAnimationSystem;
            if (animationTemplate)
                m_activeAnimationSystem = animationTemplate->makeInstance();
        }
    }

    if (m_template->getClassID() == CID_GrapplingHookRopeContainerTemplate)
    {
        GrapplingHookRopeContainer* ropeContainer =
            static_cast<GrapplingHookRopeContainer*>(this);
        if (ropeContainer->m_rope)
        {
            anim::IAnimationSystemTemplate* animationTemplate =
                ropeContainer->m_rope->m_ropeTemplate->m_seatAnimationSystem;
            if (animationTemplate)
                m_activeAnimationSystem = animationTemplate->makeInstance();
        }
    }

    if (!m_activeAnimationSystem)
    {

        if (m_template->m_seatParent.seatAnimationSystem)  // [CHOSEN, not recovered] direct member test inferred from layout
            m_activeAnimationSystem =
                m_template->m_seatParent.seatAnimationSystem->makeInstance();  // [CHOSEN, not recovered] direct member use inferred
    }

    if (aiObject)
    {
        aiObject->unlockInit();
        aiObject->init();
    }

    m_ambientSoundFromTemplate = m_template->createSoundFromTemplate(std::string("Ambient"), 0);  // [CHOSEN, not recovered] sound owner argument 0 guessed
    if (m_ambientSoundFromTemplate)
        static_cast<ISound*>(m_ambientSoundFromTemplate)->setVolumeEvaluator(0, &m_listener3DObstruction);  // [CHOSEN, not recovered] call and its arguments guessed
    m_ambientDamagedSoundFromTemplate = m_template->createSoundFromTemplate(std::string("AmbientDamaged"), 0);  // [CHOSEN, not recovered] sound owner argument 0 guessed
    if (m_ambientDamagedSoundFromTemplate)
        static_cast<ISound*>(m_ambientDamagedSoundFromTemplate)->setVolumeEvaluator(0, &m_listener3DObstruction);  // [CHOSEN, not recovered] call and its arguments guessed
    m_ambientSoundFromTemplate2 = m_ambientSoundFromTemplate;

    if (!getParent())
        gameLogic->addPco(this);
#if !DEDICATED

    if (!object_detail::LayoutAccess::parent(this) && !isDedicated()
        && m_template->m_groundContactVolume > FLT_EPSILON)
    {
        m_groundContactSound = new GroundContactSound(this, m_template->m_groundContactVolume);
        findDriveWheels(&m_driveWheelFirst, &m_driveWheelSecond, this);
    }
#endif
    setSleepTimeoutRecursive(this, 90);
}








void PlayerControlObject::reset()  // [CHOSEN, not recovered] moved along with init for register state only
/* RECON: different 33:12515 */ {
    if (!getParent())
        gameLogic->removePco(this);

    disableWeapons();

    if (m_pcoId == 0 && getParent())
    {
        IObject* walk = const_cast<IObject*>(getParent());
        IPlayerControlObject* pcoInterface = 0;
        while (walk)
        {
            pcoInterface = static_cast<IPlayerControlObject*>(walk->queryInterface(world::IID_IPlayerControlObject));
            if (pcoInterface)
                break;
            walk = const_cast<IObject*>(walk->getParent());
        }
        if (pcoInterface)
            pcoInterface->exit();
    }

    if (m_activeAnimationSystem)
        m_activeAnimationSystem->reset();

    m_objectSpawnerHolding = false;
    m_timeToLiveUnused = -1.0f;
    m_timeToLiveUnusedReset = -1.0f;
    m_handleUpdateTimeout = -1.0f;
    m_timeSpawned = -1.0f;
    m_unresolved291 = 0;
    m_team = 0;
    m_unmannedInputTick = 0;
    m_objectSpawnerId = -1;
    _byte3B9 = false;
    m_isDucking = false;
    m_firstGhost = true;
    m_ammoStatus = 15;
    m_entered = false;
    m_defaultTeam = 0;
    m_giveUnmannedInput = false;

    if (m_occupyingObject && --*m_occupyingObject == 0)
        ::operator delete(m_occupyingObject);
    m_occupyingObject = 0;
}



void PlayerControlObject::disableCachedObject()  // [CHOSEN, not recovered] moved along with init for register state only
/* RECON: different 33:10815 */ {
    if (m_entered)
        std::abort();
    if (m_occupyingPlayer && reinterpret_cast<WeakPtr<IPlayer>::Ctrl*>(m_occupyingPlayer)->target)
        std::abort();

    reset();
    if (m_spawnGroupId != -1)
        static_cast<SpawnManager*>(spawnManager)->removeGroup(m_spawnGroupId);
    SimpleObject::disableCachedObject();
}


namespace {

inline void weaponObjectSetPlayer(void* w, IPlayer* player) /* RECON: unverified */ { static_cast<IWeaponObject*>(w)->setPlayer(player); }
inline void weaponObjectEnableWeapon(void* w)               /* RECON: unverified */ { static_cast<IWeaponObject*>(w)->enableWeapon(); }
inline void weaponObjectDisableWeapon(void* w)              /* RECON: unverified */ { static_cast<IWeaponObject*>(w)->disableWeapon(); }
inline int  itemObjectGetItemIndex(void* i)                 /* RECON: unverified */ { return static_cast<IItemObject*>(i)->getItemIndex(); }

}  

 
 
void* PlayerControlObject::getActiveAnimationSystem()  { return m_activeAnimationSystem; }    

IPlayer* PlayerControlObject::getOccupingPlayer() const
{
    return m_occupyingPlayer ? reinterpret_cast<WeakPtr<IPlayer>::Ctrl*>(m_occupyingPlayer)->target : 0;
}

 
 
int  PlayerControlObject::getPcoId() const           { return m_pcoId; }

 
void PlayerControlObject::setPcoId(int id)           { if (m_pcoId == -1) m_pcoId = id; }
 
 
std::map<int, ICameraObject*>* PlayerControlObject::getOwnCameras() { return &m_ownCameras; }
std::map<int, IPlayerControlObject*>* PlayerControlObject::getPcos() { return &m_pcos; }

 
 
int  PlayerControlObject::getDefaultTeam()           { return m_defaultTeam; }

 
 
 
 
 
 
void PlayerControlObject::destroy(bool force)
{
    reset();
    if (m_spawnGroupId != -1)
        static_cast<SpawnManager*>(spawnManager)->removeGroup(m_spawnGroupId);    
    SimpleObject::destroy(force);
}

 
 
 
 
inline IPlayerControlObject* findPlayerControlObjectUpwards(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}
static int stub_32(int*) /* RECON: stub 33:48487 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_32(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_32(a); } return x+y+z; }
void PlayerControlObject::nextCamera()
{
    IObject* const firstOccupying = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
    if (firstOccupying && m_ownCameras.empty())
    {
        IObject* const occupying = m_occupyingObject
            ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
        findPlayerControlObjectUpwards(occupying)->nextCamera();
        return;
    }

    int cameraId = _dword16C + 1;
    if (cameraId >= static_cast<int>(m_ownCameras.size()))
        cameraId = 0;
    setActiveCamera(cameraId);
}

std::map<int, ICameraObject*>* PlayerControlObject::getCameras()
/* RECON: different 33:43908 */ {
    IObject* occupying = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;    
    if (!occupying)
        return &m_ownCameras;
    if (!m_ownCameras.empty())                                                   
        return &m_ownCameras;
    IPlayerControlObject* pco = 0;
    for (IObject* o = occupying; o; o = o->getParent())                          
    {
        pco = static_cast<IPlayerControlObject*>(o->queryInterface(IID_IPlayerControlObject));
        if (pco)
            break;
    }
    return pco->getCameras();                                                    
}

void PlayerControlObject::addExternalCamera(ICameraObject* camera)
{
    m_ownCameras.insert(std::make_pair(camera->getCameraId(), camera));
}
void PlayerControlObject::removeExternalCamera(ICameraObject* camera)
/* RECON: different 33:42651 */ {
    m_ownCameras.erase(camera->getCameraId());
}

 
 
 
 
bool PlayerControlObject::handleCollision(IObject* other, const Vec3& position, const Vec3& normal,
                                          const Vec3& velocity, int material, int otherMaterial,
                                          CollisionFaceInfo* faceA, CollisionFaceInfo* faceB)
/* RECON: different 33:68250 */ {
    if (otherMaterial != 666)
        return Bundle::handleCollision(other, position, normal, velocity, material, otherMaterial,
                                       faceA, faceB);
    if (gameLogic->isServer())
    {
        Vec3 zero; zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        Vec3 up;   up.x = 0.0f;   up.y = 1.0f;   up.z = 0.0f;
        gameLogic->giveDamage(this, 1.0e10f, 0, 0, 0, -1, 0, 0, zero, up, -1, false, true, false);    
    }
    return true;
}

 

 
 

void PlayerControlObject::addWeapon(IObject* weapon)
/* RECON: different 33:51355 */ {
    IWeaponObject* weaponObject = 0;
    if (weapon)
        weaponObject = static_cast<IWeaponObject*>(weapon->queryInterface(IID_IWeaponObject));

    if (weaponObject)
        weaponObject->setNetworkSafeItemIndex(static_cast<int>(m_weapons.size()));    

    m_weapons.push_back(weapon);

    if (!weaponObject)
        return;

    if (weaponObject->getFireInput() == io::PIFire)                   
        m_slotWeapons[0].push_back(weapon);
    else if (weaponObject->getFireInput() == io::PIAltFire)           
        m_slotWeapons[1].push_back(weapon);
    else if (weaponObject->getFireInput() == io::PIFlareFire)         
        m_slotWeapons[2].push_back(weapon);
}

 
void PlayerControlObject::addPlayerInputObject(IObject* object)
{
    std::list<IObject*>::iterator it;
    for (it = m_playerInputObjects.begin(); it != m_playerInputObjects.end(); ++it)
    {
        if (*it == object)
            return;
    }
    m_playerInputObjects.push_back(object);
}

 
 
void PlayerControlObject::removePlayerInputObject(IObject* object)
{
    std::list<IObject*>::iterator it;
    for (it = m_playerInputObjects.begin(); it != m_playerInputObjects.end(); ++it)
    {
        if (*it == object)
        {
            m_playerInputObjects.erase(it);
            return;
        }
    }
}

 
void* PlayerControlObject::getWeapons(int index)
{
    if (isChildSoldierActive())
    {

    IObject* const occupant = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
    return static_cast<Soldier*>(occupant)->getWeapons(index);
    }
    return &m_slotWeapons[index];
}

 
IObject* PlayerControlObject::getActiveWeapon(int index) const
{
    if (isChildSoldierActive())
    {

    IObject* const occupant = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
    return static_cast<Soldier*>(occupant)->getActiveWeapon(index);
    }
    return m_activeWeapons[index];
}

 
inline IPlayer* weakPlayerTarget(int* ctrl) // [CHOSEN, not recovered] invented accessor function
/* RECON: unverified */ {
    return ctrl ? reinterpret_cast<WeakPtr<IPlayer>::Ctrl*>(ctrl)->target : 0;
}

void PlayerControlObject::setActiveWeapon(IObject* newWeapon, int slot)
/* RECON: different 33:55982 */ {
    if (isChildSoldierActive())
    {
        IObject* const occupant = m_occupyingObject
            ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
        static_cast<Soldier*>(occupant)->setActiveWeapon(newWeapon, slot);    
        return;
    }

    void* const newWeaponObject =
        newWeapon ? newWeapon->queryInterface(world::IID_IWeaponObject) : 0;
    IObject* const current = getActiveWeapon(slot);
    void* const currentWeaponObject =
        current ? current->queryInterface(world::IID_IWeaponObject) : 0;
    if (newWeaponObject == currentWeaponObject)
        return;                                           

    for (int i = 0; i < static_cast<int>(m_slotWeapons[slot].size()); ++i)
    {
        if (m_slotWeapons[slot][i] != newWeapon)
            continue;

        if (getActiveWeapon(slot))                        
        {
            IObject* const old = getActiveWeapon(slot);   
            void* const oldWeaponObject =
                old ? old->queryInterface(world::IID_IWeaponObject) : 0;
            weaponObjectDisableWeapon(oldWeaponObject);   
        }

        m_activeWeapons[slot] = newWeapon;                

        void* const weaponObject =
            newWeapon ? newWeapon->queryInterface(world::IID_IWeaponObject) : 0;
        weaponObjectEnableWeapon(weaponObject);           

         
        void* const item = newWeapon->queryInterface(world::IID_IItemObject);
        if (item)
        {
            if (weakPlayerTarget(m_occupyingPlayer)
                && weakPlayerTarget(m_occupyingPlayer) == playerManager->getLocalHumanPlayer())
            {
                int payload[2];
                payload[0] = itemObjectGetItemIndex(item);
                payload[1] = i;
                eventManager->postEvent(ECHud, 31, this, 0.0f);
                eventManager->postEvent(ECHud, 32, payload, 0.0f);
            }
        }
        return;
    }
}

 
 
void PlayerControlObject::handleMessage(TemplateMessage message, IPlayer* player, bool remote)  // [CHOSEN, not recovered] parameter names retained, placement for register state
{
    bool forwarded = false;  // [CHOSEN, not recovered] flag name and declaration inferred

    IObject* const firstOccupant = m_occupyingObject  // [CHOSEN, not recovered] named target follows nextCamera
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;  // [CHOSEN, not recovered] control block access follows nextCamera
    if (firstOccupant && m_ownCameras.empty())  // [CHOSEN, not recovered] camera count test follows nextCamera
    {
        IObject* const occupant = m_occupyingObject  // [CHOSEN, not recovered] second local follows nextCamera
            ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;  // [CHOSEN, not recovered] control block access follows nextCamera
        occupant->handleMessage(message, player, remote);  // [CHOSEN, not recovered] local and argument names inferred
        forwarded = true;  // [CHOSEN, not recovered] flag name from existing source
    }

    if (m_isDucking && m_template->m_disableInputWhileDucking  // [CHOSEN, not recovered] member names and combined test inferred
        && message == static_cast<TemplateMessage>(6))  // [CHOSEN, not recovered] numeric cast for unnamed message
        return;  // [CHOSEN, not recovered] early return form inferred

    switch (message)  // [CHOSEN, not recovered] switch inferred from comparison tree
    {
    case static_cast<TemplateMessage>(6):  // [CHOSEN, not recovered] numeric cast for unnamed message
        for (int i = 0; i <= 2; ++i)  // [CHOSEN, not recovered] loop syntax and index name inferred
            if (getActiveWeapon(i))  // [CHOSEN, not recovered] virtual method inferred from slot
                getActiveWeapon(i)->handleMessage(message, player, remote);  // [CHOSEN, not recovered] method and argument names inferred
        return;  // [CHOSEN, not recovered] early return form inferred

    case static_cast<TemplateMessage>(29):  // [CHOSEN, not recovered] numeric cast for unnamed message
        updateTimeToLiveUnused();
        return;  // [CHOSEN, not recovered] tail call expressed as return

    case static_cast<TemplateMessage>(41):  // [CHOSEN, not recovered] numeric cast for unnamed message
    case static_cast<TemplateMessage>(42):  // [CHOSEN, not recovered] shared case labels inferred
        if (!remote)  // [CHOSEN, not recovered] parameter name from existing source
            m_sprintState.handleTMSprint(message == static_cast<TemplateMessage>(41));  // [CHOSEN, not recovered] member name and cast inferred
        forwarded = true;  // [CHOSEN, not recovered] flag name from existing source
        break;  // [CHOSEN, not recovered] switch exit form inferred

    case static_cast<TemplateMessage>(70):  // [CHOSEN, not recovered] numeric cast for unnamed message
        snapWheel(this);
        break;  // [CHOSEN, not recovered] switch exit form inferred
    }

    if (!player || player->getInputId() == getPcoId())  // [CHOSEN, not recovered] test polarity and virtual names inferred
    {
        if (message == static_cast<TemplateMessage>(24))  // [CHOSEN, not recovered] numeric cast for unnamed message
        {
            disableWeapons();
            IObject* const occupying = m_occupyingObject  // [CHOSEN, not recovered] named target follows nextCamera
                ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;  // [CHOSEN, not recovered] control block access follows nextCamera
            if (occupying && gameLogic->isServer())  // [CHOSEN, not recovered] server test and local name inferred
            {
                IObject* const victim = m_occupyingObject  // [CHOSEN, not recovered] local name from existing source
                    ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;  // [CHOSEN, not recovered] control block access follows nextCamera
                exit();  // [CHOSEN, not recovered] virtual method inferred from slot
                game->destroyObject(victim);  // [CHOSEN, not recovered] virtual method and local name inferred
            }
        }

        if (!forwarded)  // [CHOSEN, not recovered] flag name from existing source
            Bundle::handleMessage(message, player, remote);  // [CHOSEN, not recovered] parameter names from existing source
    }
    else if (message == static_cast<TemplateMessage>(24))  // [CHOSEN, not recovered] alternate path and cast inferred
    {
        disableWeapons();
        IObject* const occupying = m_occupyingObject  // [CHOSEN, not recovered] named target follows nextCamera
            ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;  // [CHOSEN, not recovered] control block access follows nextCamera
        if (occupying && gameLogic->isServer())  // [CHOSEN, not recovered] server test and local name inferred
        {
            IObject* const victim = m_occupyingObject  // [CHOSEN, not recovered] local name from existing source
                ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;  // [CHOSEN, not recovered] control block access follows nextCamera
            exit();  // [CHOSEN, not recovered] virtual method inferred from slot
            game->destroyObject(victim);  // [CHOSEN, not recovered] virtual method and local name inferred
        }

        Bundle::handleMessage(message, player, remote);  // [CHOSEN, not recovered] parameter names from existing source
    }
}

void PlayerControlObject::disableWeapons()
/* RECON: different 33:46774 */ {
    for (std::vector<IObject*>::iterator it = m_weapons.begin(); it != m_weapons.end(); ++it)
    {
        struct { IWeaponObject* object; } weapon;  // [CHOSEN, not recovered] invented struct holding the pointer
        weapon.object =
            static_cast<IWeaponObject*>((*it)->queryInterface(world::IID_IWeaponObject));
        if (weapon.object)
        {
            weapon.object->setPlayer(0);
            weapon.object->disableWeapon();
        }
    }
    for (int i = 0; i < 3; ++i)
        m_activeWeapons[i] = 0;
}


 
 
void PlayerControlObject::onFirstGhost()
{
    if (m_firstGhost == true)
    {
        m_firstGhost = false;
        objectManager->postMessage(this, static_cast<TemplateMessage>(70), 0.33333334f);
        objectManager->postMessage(this, static_cast<TemplateMessage>(70), 5.0f);
    }
}


 
 
ICameraObject* PlayerControlObject::getNonCommanderCamera()
/* RECON: different 33:22239 */ {
    IObject* const occupant = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
    if (occupant && m_ownCameras.empty())
    {
        IPlayerControlObject* pco = 0;
        for (IObject* object = occupant; object;
             object = object_detail::LayoutAccess::parent(object))
        {
            IPlayerControlObject* found =
                static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject));
            if (found)
            {
                pco = found;
                break;
            }
        }
        ICameraObject* const camera = pco->getActiveCamera();
        if (camera)
            return camera;
    }
    return m_activeCamera;
}

}  

int SprintState::handleUpdate(bool disable, float sprintFactor, float dt)
/* RECON: different 33:24231 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
    int result=71;
    const bool disabled=(((FLT_EPSILON))>=((m_constant0))) || disable;
    if (m_isSprinting) {
        float dissipation=(m_staminaDissipationFactor);
        if (serverSettings->getNoVehicles()) dissipation=((dissipation)*((0.5f)));
        float stamina=(((m_stamina))-(((((dissipation)*((dt))))/((m_constant0)))));
        if ((((0))>(stamina))) stamina=(0);
        m_stamina=((float)(stamina));
        if (!m_sprintRequested || (((0))>=(stamina))) m_isSprinting=false;
        if (disabled) m_isSprinting=false;
        result = m_isSprinting ? result : 43;
    } else {
        if (m_constant1 > 0.0f) {
            if ((((0))>=((sprintFactor)))) {
                const float stamina=(((((dt))/((m_constant1))))+((m_stamina)));
                m_stamina=((float)((((1))>(stamina)) ? stamina : (1)));
            }
        } else {
            m_stamina=1;
        }
        if (m_sprintRequested && (((m_stamina))>=((m_constant2))) && !disabled) {
            m_isSprinting=true; result=42;
        }
    }
    m_sprintRequested=false;
    return result;
#else
    int result = 71;
    bool disabled = false;
    if (FLT_EPSILON >= m_constant0 || disable)
        disabled = true;

    if (m_isSprinting)
    {
        float dissipation = m_staminaDissipationFactor;
        if (serverSettings->getNoVehicles())
            dissipation *= 0.5f;
        float stamina = m_stamina - dissipation * dt / m_constant0;
        if (0.0f > stamina)
            stamina = 0.0f;
        m_stamina = stamina;
        if (!m_sprintRequested || !(stamina > 0.0f))
            m_isSprinting = false;
        if (disabled)
            m_isSprinting = false;
        if (!m_isSprinting)
            result = 43;
    }
    else
    {
        if (!(m_constant1 > 0.0f))
        {
            m_stamina = 1.0f;
        }
        else if (!(sprintFactor > 0.0f))
        {
            float stamina = m_stamina + dt / m_constant1;
            if (1.0f < stamina)
                stamina = 1.0f;
            m_stamina = stamina;
        }
        if (m_sprintRequested && !(m_stamina < m_constant2) && !disabled)
        {
            m_isSprinting = true;
            result = 42;
        }
    }
    m_sprintRequested = false;
    return result;
#endif
}

namespace world {

 
static int stub_49(int*) /* RECON: stub 33:28681 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_49(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_49(a); } return x+y+z; }  
int PlayerControlObject::calcAmmoStatus()
{
    float running = 1.0f;
#if DEDICATED && !defined(_MSC_VER)
     
    const std::vector<IObject*>& weapons=*static_cast<std::vector<IObject*>*>(getWeapons());
#else
    const std::vector<IObject*>& weapons=m_weapons;
#endif
    bool first = true;
    for (std::vector<IObject*>::const_iterator it = weapons.begin(); it != weapons.end(); ++it)
    {
        IWeaponObject* weapon = static_cast<IWeaponObject*>(
            (*it)->queryInterface(IID_IWeaponObject));
        if (weapon->reloadAmmoPercent(100.0f, true) == 100.0f)
            continue;
        if (weapon->getMagSize() == -1)
            continue;
        const float a = static_cast<float>(weapon->getCurrentNrOfMags());
        const float b = static_cast<float>(weapon->getMaxNrOfMags());
        if (a == -1.0f || b == -1.0f)
            continue;
        if (first)
            running = a / b;
        else
            running = (a / b + running) * 0.5f;
        first = false;
    }
    const float v = running * 15.0f;
    const float clamped = 0.0f > v ? 0.0f : (v > 15.0f ? 15.0f : v);
    const float level = std::floor(static_cast<double>(clamped));
    return static_cast<int>(level);
}

 
 
 
void PlayerControlObject::toggleOnWeaponLock(IObject* object)
{
    for (int slot = 0; slot < 3; ++slot)
    {
        for (std::vector<IObject*>::iterator it = m_slotWeapons[slot].begin();
             it != m_slotWeapons[slot].end(); ++it)
        {
            if (*it == object)
            {
                if (getActiveWeapon(slot) != object)
                    setActiveWeapon(object, slot);
                return;
            }
        }
    }
}

 
 
 
bool PlayerControlObject::isChildSoldierActive() const
/* RECON: different 33:24737 */ {
    bool result = false;
    if (m_ownCameras.empty())
    {
        IPlayer* player = m_occupyingPlayer
            ? reinterpret_cast<WeakPtr<IPlayer>::Ctrl*>(m_occupyingPlayer)->target : 0;
        if (player)
        {
            IObject* occupying = m_occupyingObject
                ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
            if (occupying)
            {
                if (occupying->getTemplate()->getClassID() == CID_SoldierTemplate)
                    result = true;
            }
        }
    }
    return result;
}

 
 
 
void PlayerControlObject::removeChildVehicle(IObject* object)
/* RECON: different 33:28681 */ {
    IObject* const occupant = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
    if (occupant == object)
    {
        if (m_occupyingObject && --(*m_occupyingObject) == 0)
            ::operator delete(m_occupyingObject);
        m_occupyingObject = 0;
    }
}

 
 
namespace {









    int* const pcoExitPositionTestLod = Vars::getInt("pco-exitpos-testlod", 2);  // [CHOSEN, not recovered] variable name differs from the listing
    bool pcoRegulationDebug = false;                                              
    int  pcoRegulationTick = 0;                                                   

    inline float pcoMappedInput(const io::PlayerInput& input, int inputId)
    /* RECON: unverified */ {
         
         
        if (inputId >= 64)
            return 0.0f;
        const unsigned int bit = static_cast<unsigned int>(inputId) & 63u;
        return ((input.mappingFlags >> bit) & 1ULL) ? input.inputs[inputId] : 0.0f;
    }

    inline float pcoClampUnit(float value)
    /* RECON: unverified */ {
        if (value >= 1.0f)
            value = 1.0f;
        if (value < -1.0f)
            value = -1.0f;
        return value;
    }

    inline Vec3 pcoTransformPoint(const Mat4& transform, const Vec3& point)
    /* RECON: unverified */ {
        Vec3 out;
        out.x = transform.m[0] * point.x + transform.m[4] * point.y +
                transform.m[8] * point.z + transform.m[12];
        out.y = transform.m[1] * point.x + transform.m[5] * point.y +
                transform.m[9] * point.z + transform.m[13];
        out.z = transform.m[2] * point.x + transform.m[6] * point.y +
                transform.m[10] * point.z + transform.m[14];
        return out;
    }

    inline Vec3 pcoRotateIntoLocal(const Mat4& transform, const Vec3& vector)
    /* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
        return player_control_motion_arithmetic::local(transform,vector);
#else
        Vec3 out;
        out.x = transform.m[0] * vector.x + transform.m[1] * vector.y +
                transform.m[2] * vector.z;
        out.y = transform.m[4] * vector.x + transform.m[5] * vector.y +
                transform.m[6] * vector.z;
        out.z = transform.m[8] * vector.x + transform.m[9] * vector.y +
                transform.m[10] * vector.z;
        return out;
#endif
    }

     
    inline IPlayerControlObject* pcoFindParentControlObject(IObject* object)
    /* RECON: unverified */ {
        while (object)
        {
            IPlayerControlObject* const pco = static_cast<IPlayerControlObject*>(
                object->queryInterface(IID_IPlayerControlObject));
            if (pco)
                return pco;
            object = object->getParent();
        }
        return 0;
    }

     
     
     
    template <class T>
    inline T* pcoWeakTarget(int* control)
    /* RECON: unverified */ {
        return control ? reinterpret_cast<typename WeakPtr<T>::Ctrl*>(control)->target : 0;
    }
}

#if !DEDICATED
 
GroundContactSound::GroundContactSound(IObject* owner, float volume)
    : m_sound(g_nullSound), m_hasContact(false), m_materialChanged(false),
      m_material(-1), m_otherMaterial(-1), m_input(0.0f), m_volume(volume),
      m_node(owner), m_state(1), m_ticks(0),
      m_controller(&m_input, *Vars::getFloat("pco-gcm-factor", 0.08f))
/* RECON: unverified */ {
    m_sound->addRef();
}
#endif

 
 
 
void GroundContactSound::updateState()
/* RECON: different 33:65821 */ {
    float minimumValue = FLT_EPSILON;
    switch (m_state)
    {
    case 0:
        ++m_ticks;
        if (m_ticks >= *pcoMinimumPlayingTicks)
            m_state = 1;
        break;
    case 1:
    if (m_controller.m_value > minimumValue && m_materialChanged)
    {
        m_materialChanged = false;
        m_state = 0;
        m_ticks = 0;
        SoundObjectTemplate* const soundTemplate = static_cast<SoundObjectTemplate*>(
            static_cast<MaterialManager*>(materialManager)->getSoundTemplate(static_cast<unsigned int>(m_otherMaterial),
                                             static_cast<unsigned int>(m_material), 0));
        if (!soundTemplate || m_sound->getTemplate() != soundTemplate->impl())
        {
            m_sound->stop();
            m_sound->release();
            if (soundTemplate)
            {
                ObjectSoundNodeFixed& node = m_node;
                IObject* const owner = node.m_object;
                ISoundTemplate* const impl = soundTemplate->impl();
                m_sound = g_bfSound->createSound(impl, owner);
                m_sound->setParent(&node);
                m_sound->setVolumeEvaluator(0, &m_controller.m_value);
                m_sound->setPitchEvaluator(0, &m_controller.m_value);
            }
            else
            {
                m_sound = g_nullSound;
                m_sound->addRef();
            }
        }
        m_sound->play(0);
    }
    else if (m_controller.m_value <= minimumValue)
        m_sound->stop();
    else if (!m_sound->isPlaying())
        m_sound->play();  
        break;
    }
}

 
 
 
 
 
bool PlayerControlObject::setListenerEnvironment(bool enabled)
/* RECON: different 33:64086 */ {
    if (!pcoWeakTarget<IPlayer>(m_occupyingPlayer)
        || pcoWeakTarget<IPlayer>(m_occupyingPlayer) != playerManager->getLocalHumanPlayer())
        return false;

    void* ambientSound = 0;
    float obstruction = 0.0f;
    if (enabled && pcoWeakTarget<IPlayer>(m_occupyingPlayer)->hasFirstPersonView())
    {
        obstruction = m_template->getListenerObstruction();
        ambientSound = m_ambientSoundFromTemplate2;
#if DEDICATED && !defined(_MSC_VER)
         
        if ((((FLT_EPSILON))>=(fabsf((obstruction)))))
            g_bfSound->startWind();
#else
        if (std::fabs(obstruction) <= FLT_EPSILON)
            g_bfSound->startWind();
        else
            g_bfSound->stopWind();
#endif
    }
    else
    {
        m_listener3DObstruction = 0.0f;
        g_bfSound->stopWind();
    }

    g_bfSound->engine()->setProperty("listener-3d-obstruction", obstruction);
    g_bfSound->engine()->setTrigger(static_cast<ISound*>(ambientSound));
    return true;
}

 
static int stub_62(int*) /* RECON: stub 33:36887 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_62(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_62(a); } return x+y+z; }  
void PlayerControlObject::updateAmbientSound()
{
    if (!pcoWeakTarget<IPlayer>(m_occupyingPlayer))
        return;
    IPlayer* const occupant = pcoWeakTarget<IPlayer>(m_occupyingPlayer);
    if (occupant != playerManager->getLocalHumanPlayer())
        return;
    if (!m_ambientDamagedSoundFromTemplate)
        return;

    IArmorGLComp* armor =
        reinterpret_cast<IArmorGLComp*>(getRootParent(this)->getArmorComponent());
    void* selected = m_ambientSoundFromTemplate;
    if (armor)
    {
         
#if defined(_WIN32)
        const float limit = m_template->m_damagedAmbientSoundLimit;
        const float hitPoints = armor->getHitPoints();
#else
        const float hitPoints = armor->getHitPoints();
        const float limit = m_template->m_damagedAmbientSoundLimit;
#endif
        if (armor->getMaxHitPoints() * limit > hitPoints)
            selected = m_ambientDamagedSoundFromTemplate;
    }
    if (selected != m_ambientSoundFromTemplate2)
    {
        m_ambientSoundFromTemplate2 = selected;
        setListenerEnvironment(true);
    }
}

 
static int stub_63(int*) /* RECON: stub 33:51924 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_63(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_63(a); } return x+y+z; }  
void PlayerControlObject::setProperKitGeometry()
{
    if (!pcoWeakTarget<IObject>(m_occupyingObject))
        return;
    ISoldier* const soldier = static_cast<ISoldier*>(
        pcoWeakTarget<IObject>(m_occupyingObject)->queryInterface(IID_ISoldier));
    if (!soldier)
        return;

    bool useDefault = false;
    if (soldier->getOccupingPlayer())
    {
        if (soldier->getOccupingPlayer()->getIsGasMaskOn() ||
            soldier->getOccupingPlayer()->getNightVision())
            useDefault = true;
    }
    Kit* const kit = soldier->getKit();
    if (kit)
    {
        if (!useDefault)
        {
            if (kit->m_geomIndex != m_template->m_crewKitIndex)
                kit->setGeomIndex(m_template->m_crewKitIndex);
        }
        else if (kit->m_geomIndex == m_template->m_crewKitIndex)
            kit->setGeomIndex(-1);
    }
}

 
void PlayerControlObject::handleUpdate(float deltaTime, unsigned int flags)
{
     
    if (m_giveUnmannedInput)
    {
        if (gameLogic->isServer() && !isOccupied())
        {
            IPhysicsNode* node = static_cast<IPhysicsNode*>(
                object_detail::LayoutAccess::physicsNode(getRootParent(this)));
            if (node && !node->getIsSleeping())
            {
                io::PlayerInput& input = m_unmannedInput;
                getUnmannedInput(input);
                handlePlayerInput(0, input, deltaTime, 0);
            }
        }
    }

     
    const bool skipUpdate = (flags & 4u) != 0;  // [CHOSEN, not recovered] local name guessed, bool proven
    if (!skipUpdate && m_handleUpdateTimeout > 0.0f)
    {
        IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(this));
        if (node)
        {
            if (node->getIsSleeping())
            {
                m_handleUpdateTimeout = -1.0f;
                updateFlags(0, 0x800u);
                return;
            }
        }
        else
        {
            while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "No physics node!";  // [CHOSEN, not recovered] removed diagnostic, text guessed
#if DEDICATED && !defined(_MSC_VER)
            const bool expired=soldier_input_arithmetic::timeoutExpired(m_handleUpdateTimeout,deltaTime);
            if (expired)
#else
            m_handleUpdateTimeout -= deltaTime;


            if (m_handleUpdateTimeout <= 0.0f)
#endif
            {
                m_handleUpdateTimeout = -1.0f;
                updateFlags(0, 0x800u);
            }
        }
    }



    if (!skipUpdate && getSprintFactor() > 0.0f)
    {
        const int message = m_sprintState.handleUpdate(false, 0.0f, deltaTime);
        if (static_cast<unsigned int>(message - 42) <= 1u)
            Bundle::handleMessage(static_cast<TemplateMessage>(message), 0, false);
    }


    if (!skipUpdate)  // [CHOSEN, not recovered] grouping of the parts chosen
    {
        if (m_ambientSoundFromTemplate || m_ambientDamagedSoundFromTemplate || m_groundContactSound)
        {
            IPhysicsNode* node = static_cast<IPhysicsNode*>(
                object_detail::LayoutAccess::physicsNode(getRootParent(this)));
            if (node)
            {
                const Vec3& v = node->getAbsolutePositionalSpeed();                
#if DEDICATED && !defined(_MSC_VER)
                const float speed = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
                float obstruction = fabsf(speed) - 0.1f;
                obstruction = obstruction > 0.0f ? obstruction : 0.0f;  // [CHOSEN, not recovered] conditional form guessed
                obstruction /= 30.0f;
#else
#if !DEDICATED || defined(_WIN32)
                 
                 
                const float speed = std::sqrt((v.z * v.z + v.y * v.y) + v.x * v.x);
                float obstruction = std::fabs(speed) - 0.1f;
                if (!(obstruction > 0.0f)) obstruction = 0.0f;
                obstruction *= 0.033333335f;
#else
                 
                 
                 
                 
                float speed = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);

                float obstruction = std::fabs(speed) - 0.1f;
                if (!(obstruction > 0.0f)) obstruction = 0.0f;   
                obstruction /= 30.0f;
#endif
#endif
                if (obstruction > 1.0f) obstruction = 1.0f;
                m_listener3DObstruction = obstruction;
            }
        }
        if (pcoWeakTarget<IPlayer>(m_occupyingPlayer)
            && pcoWeakTarget<IPlayer>(m_occupyingPlayer) == playerManager->getLocalHumanPlayer())
        {
            ICameraObject* camera = getActiveCamera();
            if (camera)
            {
                const int environment = static_cast<int>(camera->getViewMode());    
                if (environment != _dword278 && setListenerEnvironment(true))
                    _dword278 = environment;
            }
            if (m_ambientSoundFromTemplate || m_ambientDamagedSoundFromTemplate)
                updateAmbientSound();
             
             
        }
        if (m_groundContactSound)
        {
            int groundMaterial = -1;  // [CHOSEN, not recovered] local name guessed
            const int first = getWheelMaterials(m_driveWheelFirst, &groundMaterial);
            int material = getWheelMaterials(m_driveWheelSecond, 0);
            if (first > 0) material = first;
            {
                GroundContactSound* const sound = m_groundContactSound;  // [CHOSEN, not recovered] probably an inlined setter, locals guessed
                const int otherMaterial = groundMaterial;  // [CHOSEN, not recovered] single read proven, local guessed
                sound->m_hasContact = (material >= 0);
                if (sound->m_hasContact && (sound->m_otherMaterial != otherMaterial || sound->m_material != material))
                {
                    sound->m_material = material;
                    sound->m_otherMaterial = otherMaterial;
                    sound->m_materialChanged = true;
                }
            }
            {
                GroundContactSound* const sound = m_groundContactSound;  // [CHOSEN, not recovered] second read proven, local guessed
                const float input = m_listener3DObstruction;  // [CHOSEN, not recovered] early read proven, local guessed
                if (sound->m_hasContact)
                    sound->m_input = input;  // [CHOSEN, not recovered] store per branch guessed
                else
                    sound->m_input = 0.0f;  // [CHOSEN, not recovered] store per branch guessed
                sound->m_controller.update(1);
                sound->updateState();
            }
        }
    }

     
    if (gameLogic->isServer())
        m_ammoStatus = calcAmmoStatus();

     
    if (isChildSoldierActive())
    {
        IObject* occupying = pcoWeakTarget<IObject>(m_occupyingObject);
        occupying->handleUpdate(deltaTime, flags);                                  
    }

     
    SimpleObject::handleUpdate(deltaTime, flags);

     
    if (m_entered)
    {
        ICameraObject* camera = getActiveCamera();
        IObject* cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));    
        if (cameraObject)
            cameraObject->handleUpdate(deltaTime, flags);
    }

     
    if (static_cast<const PlayerControlObjectTemplate*>(m_template)->m_crewKitIndex != -1)
        setProperKitGeometry();
}

 
 
void PlayerControlObject::regulateInput(io::PlayerInput& playerInput, float deltaTime) const
/* RECON: different 33:29418 */ {
    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(getRootParent(this)));
    if (physicsNode)
    {
        const PlayerControlObjectTemplate* const objectTemplate = m_template;
        const int inputIds[4] = {
            objectTemplate->m_regulatePitchInput,
            objectTemplate->m_regulateYawInput,
            objectTemplate->m_regulateRollInput,
            objectTemplate->m_regulateVerticalPosInput
        };

        if (inputIds[0] != io::PINone || inputIds[1] != io::PINone ||
            inputIds[2] != io::PINone || inputIds[3] != io::PINone)
        {
            float current[4] = {
                pcoMappedInput(playerInput, inputIds[0]),
                pcoMappedInput(playerInput, inputIds[1]),
                pcoMappedInput(playerInput, inputIds[2]),
                pcoMappedInput(playerInput, inputIds[3])
            };
            const float scale[4] = {
                objectTemplate->m_regulatePitch.x,
                objectTemplate->m_regulateYaw.x,
                objectTemplate->m_regulateRoll.x,
                objectTemplate->m_regulateVerticalPos.x
            };
            const float accelerationScale[4] = {
                objectTemplate->m_regulatePitch.y,
                objectTemplate->m_regulateYaw.y,
                objectTemplate->m_regulateRoll.y,
                objectTemplate->m_regulateVerticalPos.y
            };

            const Vec3& rotationalSpeedRef = physicsNode->getRotationalSpeed();
            const Vec3 rotationalSpeed = rotationalSpeedRef;
#if DEDICATED && !defined(_MSC_VER)
            const __typeof__((((1))/((deltaTime)))) inverseDeltaTime = (((1))/((deltaTime)));
            const Vec3 rotationalSpeedPerDelta(
                ((float)((((rotationalSpeed.x))*(inverseDeltaTime)))),
                ((float)((((rotationalSpeed.y))*(inverseDeltaTime)))),
                ((float)((((rotationalSpeed.z))*(inverseDeltaTime)))));
#else
            const float inverseDeltaTime = 1.0f / deltaTime;
            const Vec3 rotationalSpeedPerDelta(
                rotationalSpeed.x * inverseDeltaTime,
                rotationalSpeed.y * inverseDeltaTime,
                rotationalSpeed.z * inverseDeltaTime
            );
#endif

             
            const Mat4 transformation = getRootParent(this)->getAbsoluteTransformation();
            const Vec3 localRotationalSpeed =
                pcoRotateIntoLocal(transformation, rotationalSpeed);
            const float positionalSpeed = physicsNode->getPositionalSpeed().y;
            const Vec3 localRotationalSpeedPerDelta =
#if DEDICATED && !defined(_MSC_VER)
                player_control_motion_arithmetic::local(transformation,rotationalSpeedPerDelta,true);
#else
                pcoRotateIntoLocal(transformation, rotationalSpeedPerDelta);
#endif
            const float positionalAcceleration = physicsNode->getPositionalAcceleration().y;

            const float localSpeed[4] = {
                localRotationalSpeed.x,
                localRotationalSpeed.y,
                localRotationalSpeed.z,
                positionalSpeed
            };
            const float localAcceleration[4] = {
                localRotationalSpeedPerDelta.x,
                localRotationalSpeedPerDelta.y,
                localRotationalSpeedPerDelta.z,
                positionalAcceleration
            };
            float regulated[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

            for (int axis = 0; axis != 4; ++axis)
            {
                if (inputIds[axis] == io::PINone)
                    continue;

                if (axis == 3)
                {
#if DEDICATED && !defined(_MSC_VER)
                    const float maxAngleCos=player_control_motion_arithmetic::angle(objectTemplate->m_maxVertRegAngle);
                    const float noAngleCos=player_control_motion_arithmetic::angle(objectTemplate->m_noVertRegAngle);
#else
                    const float maxAngleCos = cosf(
                        objectTemplate->m_maxVertRegAngle * 6.2831855f / 360.0f);
                    const float noAngleCos = cosf(
                        objectTemplate->m_noVertRegAngle * 6.2831855f / 360.0f);
#endif
                    const float up = transformation.m[5];
                    if (up > noAngleCos)
                    {
                         
                        const float gravity = static_cast<IPhysicsSystem*>(basicPhysicsSystem)
                                                  ->getGravity();
                        const float gravityModifier = physicsNode->getGravityModifier();
#if DEDICATED && !defined(_MSC_VER)
                        regulated[axis]=player_control_motion_arithmetic::regulate(localAcceleration[axis],
                            accelerationScale[axis],localSpeed[axis],scale[axis],
                            (((gravityModifier))*((gravity))));
#else
                        regulated[axis] = pcoClampUnit(
                            ((localAcceleration[axis] - gravityModifier * gravity) *
                                 accelerationScale[axis] +
                             localSpeed[axis]) * scale[axis]);
#endif
                        if (up < maxAngleCos)
                        {
#if DEDICATED && !defined(_MSC_VER)
                            regulated[axis]=player_control_motion_arithmetic::fade(up,noAngleCos,maxAngleCos,regulated[axis]);
#else
                            regulated[axis] = (up - noAngleCos) /
                                (maxAngleCos - noAngleCos) * regulated[axis];
#endif
                        }
                    }
                }
                else
                {
#if DEDICATED && !defined(_MSC_VER)
                     
                    regulated[axis]=((float)(player_control_motion_arithmetic::unit((((((((localAcceleration[axis]))*((accelerationScale[axis]))))+((localSpeed[axis]))))*((scale[axis]))))));
#else
                    regulated[axis] = pcoClampUnit(
                        (localAcceleration[axis] * accelerationScale[axis] +
                         localSpeed[axis]) * scale[axis]);
#endif
                }

                if ((current[axis] > regulated[axis] && current[axis] <= 0.0f) ||
                    (regulated[axis] > current[axis] && current[axis] >= 0.0f))
                {
                    current[axis] = regulated[axis];
                }
                playerInput.setInput(static_cast<io::PlayerInputMap>(inputIds[axis]), current[axis]);
            }

#if DEDICATED && !defined(_MSC_VER)
            pcoRegulationTick=((int)(static_cast<unsigned>(pcoRegulationTick)+1u));
#else
            ++pcoRegulationTick;
#endif
            if (pcoRegulationDebug && pcoRegulationTick == 6)
                pcoRegulationTick = 0;
        }
    }

    if (m_isDucking && m_template->m_disableInputWhileDucking)
        std::memset(playerInput.inputs, 0, sizeof(playerInput.inputs));
}

 
 
 
 
IObject* PlayerControlObject::getOccupingObject() const
{
    return m_occupyingObject ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
}

 
 
void*  PlayerControlObject::getWeapons()                { return &m_weapons; }                                    

bool   PlayerControlObject::getExitPosition(Vec3& out)  { return _getExitPosition(out, static_cast<ExitPositionType>(0)); }    

 
 
 
void PlayerControlObject::enableHandleUpdate(bool enable)
{
    if (enable)
    {
        m_handleUpdateTimeout = -1.0f;
        updateFlags(0x800u, 0);
    }
    else if ((m_flags & 0x400000u) == 0)
        m_handleUpdateTimeout = 3.0f;
}

 
bool PlayerControlObject::isOccupied() const
{
    if (!m_entered && pcoWeakTarget<IObject>(m_occupyingObject))
    {
        IPlayerControlObject* pco =
            findPlayerControlObjectUpwards(pcoWeakTarget<IObject>(m_occupyingObject));
        if (pco && !pco->getOccupingPlayer())
        {
            if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
                Debug(DEBUGTYPE_6, "Game/Objects/Game/PlayerControlObject.cpp", __LINE__, "")
                    << "TBM: No player!";
        }
    }
    return m_entered;
}

 
 
 
void PlayerControlObject::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                            float deltaTime, unsigned int flags)
/* RECON: different 33:18814 */ {
    if (pcoWeakTarget<IObject>(m_occupyingObject))
        pcoWeakTarget<IObject>(m_occupyingObject)->handlePlayerInput(player, input, deltaTime, 0);

    if ((flags & 4u) == 0)
    {
        for (std::vector<IObject*>::iterator it = m_weapons.begin(); it != m_weapons.end(); ++it)
        {
            IObject* const object = *it;  // [CHOSEN, not recovered] single read proven, local guessed
            IWeaponObject* weapon = object  // [CHOSEN, not recovered] conditional form guessed, maybe inline helper
                ? static_cast<IWeaponObject*>(object->queryInterface(IID_IWeaponObject)) : 0;  // [CHOSEN, not recovered] conditional form guessed, maybe inline helper
            if (weapon)
                weapon->updateDeviation(input, false);
        }
    }

    std::list<IObject*>::iterator it;

    io::PlayerInput regulatedInput = input;
    if (isOccupied())
        regulateInput(regulatedInput, deltaTime);
    if (m_activeAnimationSystem && m_template->m_allowDucking)
    {
        const bool crouchPressed = input.isPressed(io::PICrouch);  // [CHOSEN, not recovered] bool value proven, accessor and name guessed
        if (crouchPressed)  // [CHOSEN, not recovered] named local guessed
            setIsDucking(true);
        else
            setIsDucking(false);
    }

    for (it = m_playerInputObjects.begin(); it != m_playerInputObjects.end(); ++it)
    {
        (*it)->handlePlayerInput(player, regulatedInput, deltaTime, flags);
    }
}

 
bool PlayerControlObject::vehicleIsUsed() const
/* RECON: different 33:42704 */ {
    for (std::map<int, IPlayerControlObject*>::const_iterator it = m_pcos.begin(); it != m_pcos.end(); ++it)
        if (it->second->isOccupied())
            return true;
    return false;
}

namespace {
    inline void pcoGetOffset(Vec3& offset, Vec3 from, Vec3 to)  // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        offset.x = to.x - from.x;  // [CHOSEN, not recovered] split into helper guessed
        offset.y = to.y - from.y;  // [CHOSEN, not recovered] split into helper guessed
        offset.z = to.z - from.z;  // [CHOSEN, not recovered] split into helper guessed
    }

    inline float pcoSquaredLength(const Vec3& v)  // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        return v.x * v.x + v.y * v.y + v.z * v.z;  // [CHOSEN, not recovered] split into helper guessed
    }

    inline float pcoSquaredDistance(const Vec3& from, const Vec3& to)  // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        Vec3 offset(0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] zero stores proven, local name guessed
        pcoGetOffset(offset, from, to);  // [CHOSEN, not recovered] call of guessed helper
        return pcoSquaredLength(offset);  // [CHOSEN, not recovered] call of guessed helper
    }

    inline float pcoDistance(const Vec3& from, const Vec3& to)  // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        return sqrtf(pcoSquaredDistance(from, to));  // [CHOSEN, not recovered] split into helper guessed
    }
}

void PlayerControlObject::updateTimeToLiveUnused()  // [CHOSEN, not recovered] placed after vehicleIsUsed, as original addresses suggest
{

    if (vehicleIsUsed())
    {
        objectManager->postMessage(this, static_cast<TemplateMessage>(29), 5.0f);
        return;
    }

    float distance = FLT_MAX;  // [CHOSEN, not recovered] early declaration inferred, initial value guessed
    const ObjectSpawnerTemplate* spawnerTemplate = 0;
    IObject* spawner = gameLogic->getObjectSpawner(m_objectSpawnerId);
    if (spawner)
    {
        if (spawner->getTemplate()->getClassID() == CID_ObjectSpawnerTemplate)
            spawnerTemplate = static_cast<const ObjectSpawnerTemplate*>(spawner->getTemplate());


        const Vec3& home = spawner->getAbsolutePosition();
        const Vec3& here = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        distance = pcoDistance(home, here);  // [CHOSEN, not recovered] call of guessed helper
#else
        const float dx = here.x - home.x, dy = here.y - home.y, dz = here.z - home.z;
        distance = sqrtf(dz * dz + dy * dy + dx * dx);
#endif
    }

    if (spawnerTemplate  // [CHOSEN, not recovered] test placed outside the spawner block
        && const_cast<ObjectSpawnerTemplate*>(spawnerTemplate)->getDistance() > distance)
    {
        objectManager->postMessage(this, static_cast<TemplateMessage>(29), 5.0f);
        m_timeToLiveUnused = m_timeToLiveUnusedReset;
        return;
    }


    const void* armor = m_template->getComponentFromClassID(CID_ArmorGLCompTemplate);
    const float radius = const_cast<ArmorGLCompTemplate*>(
                             static_cast<const ArmorGLCompTemplate*>(armor))->getExplosionRadius();
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__((((radius))*((3)))) radius3 = (((radius))*((3)));
    const float radius3sq=((float)(((radius3)*(radius3))));
#else
    const float radius3sq = (radius * 3.0f) * (radius * 3.0f);
#endif

    bool soldierNear = false;  // [CHOSEN, not recovered] flag proven by test, name guessed
    const std::list<IPlayer*>& players = playerManager->getPlayers();
    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it) // [CHOSEN, not recovered] loop merged, dedicated split removed
    {
        IPlayer* player = *it;
        if (player->getIsAlive()
            && player->getVehicle()->getTemplate()->getClassID() == CID_SoldierTemplate)
        {
            const Vec3& here = getAbsolutePosition();
            const Vec3& them = player->getVehicle()->getAbsolutePosition();
            if (radius3sq > pcoSquaredDistance(here, them))  // [CHOSEN, not recovered] call of guessed helper
            {
                soldierNear = true;  // [CHOSEN, not recovered] flag and break form inferred
                break;  // [CHOSEN, not recovered] flag and break form inferred
            }
        }
    }
    if (soldierNear)  // [CHOSEN, not recovered] flag test form inferred, dedicated split removed
    {
        objectManager->postMessage(this, static_cast<TemplateMessage>(29), 5.0f);
        return;
    }


    objectManager->postMessage(this, static_cast<TemplateMessage>(29), 0.5f);
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__((((m_timeToLiveUnused))-((0.5f)))) remaining = (((m_timeToLiveUnused))-((0.5f)));
    m_timeToLiveUnused=((float)(remaining));
    if (!((remaining)>((0))))
#else
    m_timeToLiveUnused -= 0.5f;
    if (m_timeToLiveUnused <= 0.0f)
#endif
    {
        float damage = 0.5f;
        if (spawnerTemplate)
            damage = const_cast<ObjectSpawnerTemplate*>(spawnerTemplate)->getDamageWhenLost() * 0.5f;

        gameLogic->giveDamage(this, damage, 0, 0, 0, -1, 0, 0,
                              Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), -1, false, true, false);
    }
}

 
 
 
 
 
 
void PlayerControlObject::setTimeToLiveUnused(float timeToLive)
{
    if (m_timeToLiveUnusedReset == -1.0f && !m_parent && gameLogic->isServer())
        objectManager->postMessage(this, static_cast<TemplateMessage>(29), 0.5f);    
    m_timeToLiveUnused = timeToLive;                                            
    m_timeToLiveUnusedReset = timeToLive;                                                     
}

 
void PlayerControlObject::updateTeam()
/* RECON: different 33:59608 */ {
    if (!gameLogic->isServer())
        return;
    IObject* root = getRootParent(this);
    if (!root || root->getTemplate()->getClassID() != CID_PlayerControlObjectTemplate)
        return;
    PlayerControlObject* rootPco = static_cast<PlayerControlObject*>(root);
     
     
    int team = m_defaultTeam;
    int occupants = 0;
    for (std::map<int, IPlayerControlObject*>::iterator it = rootPco->getPcos()->begin(); it != rootPco->getPcos()->end(); ++it)
    {
        if (IPlayer* player = it->second->getOccupingPlayer())                  
        {
            if (team > 0 && team != player->getTeam())                          
                abort();
            team = player->getTeam();
            ++occupants;
        }
    }
    const PlayerControlObjectTemplate* t = static_cast<const PlayerControlObjectTemplate*>(m_template);
    if (!t->m_dontClearTeamOnExit || occupants > 0)                             
    {
        for (std::map<int, IPlayerControlObject*>::iterator it = rootPco->getPcos()->begin(); it != rootPco->getPcos()->end(); ++it)
            it->second->setTeam(team);                                          
    }
}
void PlayerControlObject::preHandlePlayerInput(io::PlayerInput& input, float deltaTime) const
{
    for (std::list<IObject*>::const_iterator it = m_playerInputObjects.begin();
         it != m_playerInputObjects.end(); ++it)
    {
        if ((*it)->getTemplate()->getClassID() == CID_RotationalBundleTemplate)
            static_cast<RotationalBundle*>(*it)->preHandlePlayerInput(input, deltaTime);
    }
}

 
 
bool PlayerControlObject::_getExitPosition(Vec3& out, ExitPositionType type)
/* RECON: different 33:21573 */ {
    const unsigned int typeValue = static_cast<unsigned int>(type);
    const Vec3* local = ((typeValue - 2u) > 1u)
        ? &m_template->m_soldierExitPosition
        : &m_template->m_altSoldierExitPosition;
    out = *local;

    PlayerControlObject* fallback = 0;
    float x = out.x;
    float y = out.y;
    float z = out.z;
#if DEDICATED && !defined(_MSC_VER)
    if ((((0))>=(soldier_contact_arithmetic::squaredXYZ(
            soldier_contact_arithmetic::load(Vec3(x,y,z))))))
#else
    if (x * x + y * y + z * z <= 0.0f)
#endif
    {
        IPlayerControlObject* const parentInterface =
            pcoFindParentControlObject(getRootParent(this));
        PlayerControlObject* const parent = parentInterface
            ? static_cast<PlayerControlObject*>(parentInterface) : 0;
        const PlayerControlObjectTemplate* const parentTemplate =
            parent ? parent->m_template : 0;
        if (parentTemplate)
        {
            fallback = parent;
            local = (typeValue == 2u)
                ? &parentTemplate->m_altSoldierExitPosition
                : &parentTemplate->m_soldierExitPosition;
            out = *local;
            x = out.x;
            y = out.y;
            z = out.z;
        }
        else
        {
            x = out.x;
            y = out.y;
            z = out.z;
        }
    }

    if (typeValue == 1u || typeValue == 3u)
    {
        out.x = -x;
        x = out.x;
    }

#if DEDICATED && !defined(_MSC_VER)
    const bool hasPosition=!(((0))>=(soldier_contact_arithmetic::squaredXYZ(
        soldier_contact_arithmetic::load(Vec3(x,y,z)))));
#else
    const bool hasPosition = 0.0f < (x * x + y * y + z * z);
#endif
    const Mat4& transform = fallback
        ? getRootParent(this)->getAbsoluteTransformation()
        : getAbsoluteTransformation();

#if DEDICATED && !defined(_MSC_VER)
     
    __typeof__(soldier_contact_arithmetic::transformed(transform.m,out)) world = soldier_contact_arithmetic::transformed(transform.m,out);
    world.y=((world.y)+((0.5f)));
    out=soldier_contact_arithmetic::stored(world);
#else
    const float localX = out.x;
    const float localY = out.y;
    const float localZ = out.z;
    out.x = transform.m[0] * localX + transform.m[4] * localY +
            transform.m[8] * localZ + transform.m[12];
    out.y = transform.m[1] * localX + transform.m[5] * localY +
            transform.m[9] * localZ + transform.m[13] + 0.5f;
    out.z = transform.m[2] * localX + transform.m[6] * localY +
            transform.m[10] * localZ + transform.m[14];
#endif
    return hasPosition;
}

 
 
 
 
 
Vec3 PlayerControlObject::getExitPosRayTestStart(const Vec3& exitPosition)
/* RECON: different 33:32268 */ {
    IObject* const root = getRootParent(this);
    if ((object_detail::LayoutAccess::flags(root) & 8u) != 0 && root->hasCollisionLod(2))
    {
        ICollisionMesh* const collisionMesh = static_cast<ICollisionMesh*>(
            object_detail::LayoutAccess::collisionMesh(root));
#if DEDICATED && !defined(_MSC_VER)
         
        const Vec3 exitCopy=exitPosition;
        const __typeof__(soldier_contact_arithmetic::transformed(root->getInvAbsoluteTransformation().m,exitCopy)) localExit = soldier_contact_arithmetic::transformed(root->getInvAbsoluteTransformation().m,exitCopy);
        Ray3 ray;
        ray.origin=Vec3(((float)(((localExit.x)*((-1))))),
            ((float)(((localExit.y)*((-1))))),
            ((float)(((localExit.z)*((-1))))));
        ray.direction=Vec3(((float)(((localExit.x)+(localExit.x)))),
            ((float)(((localExit.y)+(localExit.y)))),
            ((float)(((localExit.z)+(localExit.z)))));
#else
        const Vec3 localExit = pcoTransformPoint(
            root->getInvAbsoluteTransformation(), exitPosition);

        Ray3 ray;
        ray.origin.x = -localExit.x;
        ray.origin.y = -localExit.y;
        ray.origin.z = -localExit.z;
        ray.direction.x = localExit.x + localExit.x;
        ray.direction.y = localExit.y + localExit.y;
        ray.direction.z = localExit.z + localExit.z;
#endif

        Vec3 localHit( 0.0f, 0.0f, 0.0f );
        if (collisionMesh->getBoundingBox(2)->intersectRay(ray, localHit, 0))
#if DEDICATED && !defined(_MSC_VER)
            return soldier_contact_arithmetic::stored(soldier_contact_arithmetic::transformed(
                root->getAbsoluteTransformation().m,localHit));
#else
            return pcoTransformPoint(root->getAbsoluteTransformation(), localHit);
#endif
    }
    return root->getAbsolutePosition();
}

 
 
 
namespace {
    struct PcoTestMatrix  // [CHOSEN, not recovered] type of testMat guessed from stores
    {
        struct Row  // [CHOSEN, not recovered] row type guessed from zero loop
        {
            float x, y, z, w;
            Row() /* RECON: unverified */ { set(0.0f, 0.0f, 0.0f, 0.0f); }  // [CHOSEN, not recovered] zeroing form guessed
            void set(float x_, float y_, float z_, float w_) /* RECON: unverified */ { x = x_; y = y_; z = z_; w = w_; }  // [CHOSEN, not recovered] helper name guessed
        };
        Row rows[4];
        PcoTestMatrix() /* RECON: unverified */ { rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; }  // [CHOSEN, not recovered] identity constructor form guessed
    };

    inline void pcoNormalize(Vec3& direction)  // [CHOSEN, not recovered] helper name and split guessed
    /* RECON: unverified */ {
        const float lengthSquared = direction.x * direction.x + direction.y * direction.y +
                                    direction.z * direction.z;
        if (FLT_EPSILON > fabsf(lengthSquared - 1.0f))
            return;
        if (FLT_EPSILON > fabsf(lengthSquared))
        {
            direction.set(0.0f, 0.0f, 0.0f);
            return;
        }
        const float inverseLength = 1.0f / sqrtf(lengthSquared);
        direction.x *= inverseLength;
        direction.y *= inverseLength;
        direction.z *= inverseLength;
    }

    inline void pcoGetDirection(Vec3& direction, Vec3 from, Vec3 to)  // [CHOSEN, not recovered] helper name and signature guessed
    /* RECON: unverified */ {
        direction.x = to.x - from.x;
        direction.y = to.y - from.y;
        direction.z = to.z - from.z;
        pcoNormalize(direction);  // [CHOSEN, not recovered] call of guessed helper
    }
    inline void pcoScale(Vec3& v, float scale) /* RECON: unverified */ { v.set(v.x * scale, v.y * scale, v.z * scale); }  // [CHOSEN, not recovered] helper name and signature guessed
    inline void pcoAdd(Vec3& v, Vec3 offset) /* RECON: unverified */ { v.set(v.x + offset.x, v.y + offset.y, v.z + offset.z); }  // [CHOSEN, not recovered] helper name and signature guessed
}

bool PlayerControlObject::isAllowedToExit()
/* RECON: different 33:35105 */ {
    const PlayerControlObjectTemplate* const objectTemplate =
        static_cast<const PlayerControlObjectTemplate*>(getTemplate());
    if (objectTemplate->m_dontAllowExit)
        return false;

    if (!objectTemplate->m_hasRestrictedExit)
    {
        reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] member is probably a Vec3
            m_template->m_soldierExitPosition.x,
            m_template->m_soldierExitPosition.y,
            m_template->m_soldierExitPosition.z);
        const Mat4& transformation = getAbsoluteTransformation();
        const float localX = m_altExitPosition[0];
        const float localY = m_altExitPosition[1];
        const float localZ = m_altExitPosition[2];
        reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] member is probably a Vec3
            transformation.m[0] * localX + transformation.m[4] * localY +
                transformation.m[8] * localZ + transformation.m[12],
            transformation.m[1] * localX + transformation.m[5] * localY +
                transformation.m[9] * localZ + transformation.m[13],
            transformation.m[2] * localX + transformation.m[6] * localY +
                transformation.m[10] * localZ + transformation.m[14]);
        return true;
    }

    bool foundValidSoldierPosition = false;
    Vec3 exitPosition( 0.0f, 0.0f, 0.0f );
    Vec3 fallbackPosition( 0.0f, 0.0f, 0.0f );
    bool downwardObjectHit = false;

    if (!pcoWeakTarget<IObject>(m_occupyingObject))
        return false;
    ISoldier* const soldier = static_cast<ISoldier*>(
        pcoWeakTarget<IObject>(m_occupyingObject)->queryInterface(IID_ISoldier));
    if (!soldier)
        return false;

    for (int exitType = 0; exitType != 4; ++exitType)
    {
        if (!_getExitPosition(exitPosition, static_cast<ExitPositionType>(exitType)))
            continue;

        const Vec3& absolutePosition = getAbsolutePosition();
        Vec3 outward(0.0f, 0.0f, 0.0f);
        pcoGetDirection(outward, absolutePosition, exitPosition);  // [CHOSEN, not recovered] call of guessed helper
        const Vec3 rayStart = getExitPosRayTestStart(exitPosition);
        objectManager->setOverrideLineTestLod(*pcoExitPositionTestLod); // [CHOSEN, not recovered] variable name differs from the listing
        if (!checkIfRayHitAnyObject(rayStart, exitPosition, getRootParent(this), true))
        {
            const float clearance = exitPosition.y - 0.5f;
            if (clearance > static_cast<IHeightmapCluster*>(heightmapCluster)
                                ->getHeightInWorldCoords(exitPosition.x, exitPosition.z))
            {
                 
                 
                static PcoTestMatrix testMat;  // [CHOSEN, not recovered] type guessed, name proven
                testMat.rows[3].x = exitPosition.x;
                testMat.rows[3].y = exitPosition.y;
                testMat.rows[3].z = exitPosition.z;
                if (soldier->testIfValidTransformation(
                        SoldierPose_Stand, reinterpret_cast<Mat4&>(testMat), false))  // [CHOSEN, not recovered] cast of guessed type
                {
                    if (m_template->m_vehicleCategory == 2 || m_template->m_vehicleCategory == 3)
                    {
                        reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] member is probably a Vec3
                            exitPosition.x, exitPosition.y, exitPosition.z);
                        _byte20C = true;
                        objectManager->setOverrideLineTestLod(-1);
                        return true;  // [CHOSEN, not recovered] accept block repeated per branch
                    }
                    else
                    {
                        foundValidSoldierPosition = true;
                        fallbackPosition.set(
                            exitPosition.x,
                            exitPosition.y,
                            exitPosition.z);
                        Vec3 downwardRayStart = outward;  // [CHOSEN, not recovered] copy then modify form guessed
                        pcoScale(downwardRayStart, 0.25f);  // [CHOSEN, not recovered] call of guessed helper
                        pcoAdd(downwardRayStart, exitPosition);  // [CHOSEN, not recovered] call of guessed helper
                        Vec3 downwardRayEnd = downwardRayStart;  // [CHOSEN, not recovered] copy then modify form guessed
                        pcoAdd(downwardRayEnd, Vec3(0.0f, -5.0f, 0.0f));  // [CHOSEN, not recovered] call of guessed helper
                        Vec3 terrainHit( 0.0f, 0.0f, 0.0f );
                        Vec3 terrainNormal( 0.0f, 0.0f, 0.0f );
                        float terrainFraction;
                        unsigned char terrainMaterial;
                        if (static_cast<IHeightmapCluster*>(heightmapCluster)
                                ->intersectRayInWorldCoords(
                                    downwardRayStart, downwardRayEnd, terrainHit,
                                    terrainFraction, terrainNormal, terrainMaterial, true))
                        {
                            reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] member is probably a Vec3
                                exitPosition.x, exitPosition.y, exitPosition.z);
                            _byte20C = true;
                            objectManager->setOverrideLineTestLod(-1);
                            return true;  // [CHOSEN, not recovered] accept block repeated per branch
                        }

                        downwardObjectHit = checkIfRayHitAnyObject(
                            downwardRayStart, downwardRayEnd, getRootParent(this), true) != 0;
                        if (downwardObjectHit)
                        {
                            reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] member is probably a Vec3
                                exitPosition.x, exitPosition.y, exitPosition.z);
                            _byte20C = true;
                            objectManager->setOverrideLineTestLod(-1);
                            return true;  // [CHOSEN, not recovered] accept block repeated per branch
                        }
                    }
                }
            }
        }
    }

    objectManager->setOverrideLineTestLod(-1);
    if (!downwardObjectHit && foundValidSoldierPosition)
    {
        reinterpret_cast<Vec3&>(m_altExitPosition).set(  // [CHOSEN, not recovered] member is probably a Vec3
            fallbackPosition.x, fallbackPosition.y, fallbackPosition.z);
        _byte20C = true;
        return true;
    }
    return false;
}

bool   PlayerControlObject::getAltExitPosition(Vec3& out)                                                        
/* RECON: different 33:30910 */ {
    float ay = m_altExitPosition[1];
    float ax = m_altExitPosition[0];
    float az = m_altExitPosition[2];
    out.y = ay; out.x = ax; out.z = az;
    return true;
}
bool   PlayerControlObject::getIsSprinting() const      /* RECON: different 33:10558 */ { return m_sprintState.m_isSprinting; }                   
void   PlayerControlObject::setIsSprinting(bool s)      { SprintState* state = &m_sprintState; state->m_isSprinting = s; }
float  PlayerControlObject::getSprintStamina() const    /* RECON: different 33:37807 */ { return m_sprintState.m_stamina; }                       
void   PlayerControlObject::setSprintStamina(float f)   { m_sprintState.setStamina(f); }                          
void   PlayerControlObject::setSprintStaminaDissipationFactor(float f) { SprintState* state = &m_sprintState; state->m_staminaDissipationFactor = f; }
 
 
 
void PlayerControlObject::addDriverDecalTransformation(const Mat4& transformation)
/* RECON: different 33:46513 */ {
    m_driverDecalTransformations.push_back(transformation);
}

std::vector<Mat4>* PlayerControlObject::getDriverDecalTransformation() const
{
    return const_cast<std::vector<Mat4>*>(&m_driverDecalTransformations);       
}
Vec3*  PlayerControlObject::getExitRotation()           { return const_cast<Vec3*>(&static_cast<const PlayerControlObjectTemplate*>(m_template)->m_soldierExitRotation); }    
int    PlayerControlObject::getArtPos()                 /* RECON: different 33:65257 */ { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_artPos; }    
bool   PlayerControlObject::getNeverDrawAs1p() const    /* RECON: different 33:41800 */ { return static_cast<const PlayerControlObjectTemplate*>(m_template)->getNeverDrawAs1p(); }    
int    PlayerControlObject::getVehicleCameraShake()     /* RECON: different 33:28861 */ { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_vehicleCameraShake; }    
float  PlayerControlObject::getVehicleFov()             /* RECON: different 33:16659 */ { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_vehicleFoV; }    
const std::vector<int>* PlayerControlObject::getPcoPosId() { return &static_cast<const PlayerControlObjectTemplate*>(m_template)->m_pcoPosIds; }  
const std::string& PlayerControlObject::getSoundFilter() const { return static_cast<const PlayerControlObjectTemplate*>(m_template)->getSoundFilter(); }    
void PlayerControlObject::setDefaultTeam(int team)   /* RECON: different 33:42977 */ { m_defaultTeam = team; setTeam(team); }
const Vec3& PlayerControlObject::getNameTagOffset()     { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_nameTagOffset; }    
const Vec3& PlayerControlObject::getRidingWithOffset()  { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_ridingWithOffset; }    
float  PlayerControlObject::getRidingWithDistMod()      { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_ridingWithDistMod; }    
int    PlayerControlObject::getCockpitLod()             { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_cockpitLod; }    
int    PlayerControlObject::getCockpitSubGeom()         { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_cockpitSubGeom; }    
float  PlayerControlObject::getSprintFactor()           /* RECON: unverified */ { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_sprintFactor; }    
float  PlayerControlObject::getShakeFactor() const      { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_shakeFactor; }    
int    PlayerControlObject::getSpecialToggleWeaponInput() const { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_specialToggleWeaponInput; }    
 
bool   PlayerControlObject::getAutoUseAbility() const   { return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_autoUseAbility; }    
 
float PlayerControlObject::getBoundingRadiusModifier() const
{
    return static_cast<const PlayerControlObjectTemplate*>(m_template)->m_boundingRadiusModifierWhenOccupied;
}

 
namespace {
}  

void PlayerControlObject::setActiveAnimationSystem(int) {}

float PlayerControlObject::getTimeToLiveUnused()     { return m_timeToLiveUnused; }
void PlayerControlObject::setObjectSpawnerId(int id) { m_objectSpawnerId = id; }
int  PlayerControlObject::getObjectSpawnerId() const { return m_objectSpawnerId; }
void PlayerControlObject::setTimeSpawned(float t)    { m_timeSpawned = t; }
float PlayerControlObject::getTimeSpawned() const    { return m_timeSpawned; }
void PlayerControlObject::setObjectSpawnerHolding(bool h) { m_objectSpawnerHolding = h; }
bool PlayerControlObject::getObjectSpawnerHolding() const { return m_objectSpawnerHolding; }
bool PlayerControlObject::getIsUnderwater() const    { return false; }
float PlayerControlObject::getNormalizedUnderwaterTime() const { return 1.0f; }
void PlayerControlObject::setDriverDecalObject(IObject* o) { m_driverDecalObject = o; }
IObject* PlayerControlObject::getDriverDecalObject() const { return m_driverDecalObject; }
bool PlayerControlObject::getIsDucking()             { return m_isDucking; }
int  PlayerControlObject::getAmmoStatus()            { return m_ammoStatus; }

 
void PlayerControlObject::setAmmoStatus(int s)       { m_ammoStatus = s; }
void PlayerControlObject::setGiveUnmannedInput(bool g) { m_giveUnmannedInput = g; }
bool PlayerControlObject::enter(IPlayer* player)
/* RECON: different 33:51277 */ {
    typedef object_detail::LayoutAccess L;

    if (!player)
        return false;

    _byte3B9 = true;                                                      

     
    if (m_entered)                                                        
    {
        if (getOccupingPlayer())                                          
        {
            if (!getOccupingPlayer()->getIsAIPlayer())                    
                return false;                                             
            game->exitVehicle(getOccupingPlayer(), true, true);           
        }
    }

     
    m_sprintState.setConstants(m_template->m_sprintDissipationTime,       
                               m_template->m_sprintRecoverTime,           
                               m_template->m_sprintLimit);                
    m_sprintState.reset();
    enableHandleUpdate(true);

     
    const IObjectTemplate* const objectTemplate = L::objectTemplate(this);

    _dword278 = -1;                                                       
    setIsDucking(false);                                                  

     
     
    {
        WeakPtr<IPlayer> handle = player->getWeakPtr();                   
        int* incoming = reinterpret_cast<int*>(handle.m_ctrl);
        handle.m_ctrl = 0;                                                
        if (incoming)
            ++(*incoming);
        if (m_occupyingPlayer && --(*m_occupyingPlayer) == 0)
            ::operator delete(m_occupyingPlayer);
        m_occupyingPlayer = incoming;
        if (incoming && --(*incoming) == 0)
            ::operator delete(incoming);
    }
    m_entered = true;                                                     
    {
         
        IObject* const arriving = player->getVehicle();                   
        WeakPtr<IObject> handle = arriving->getWeakPtr();                 
        int* incoming = reinterpret_cast<int*>(handle.m_ctrl);
        handle.m_ctrl = 0;
        if (incoming)
            ++(*incoming);
        if (m_occupyingObject && --(*m_occupyingObject) == 0)
            ::operator delete(m_occupyingObject);
        m_occupyingObject = incoming;
        if (incoming && --(*incoming) == 0)
            ::operator delete(incoming);
    }
    m_giveUnmannedInput = false;                                         

     
     
    for (short slot = 0; slot <= 2; ++slot)
    {
        if (!m_slotWeapons[slot].empty())                                 
            setActiveWeapon(m_slotWeapons[slot].front(), slot);           
    }

     
    if (m_seatParentObject)                                               
    {
        m_seatParentObject->addChild(getOccupingObject());                
        getOccupingObject()->setRelativeTransformation(                   
            m_template->m_seatParent.seatTransformation);
    }
    else if (getOccupingObject())
    {
        addChild(getOccupingObject());                                    
        getOccupingObject()->updateFlags(1, 0);                           
    }

    if (m_activeAnimationSystem)                                          
        m_activeAnimationSystem->reset();

    if (m_template->m_crewKitIndex != -1)                                 
        setProperKitGeometry();

     
    if (!getOccupingPlayer()->setVehicle(this, getPcoId()))               
    {                                                                     
        Debug(DEBUGTYPE_7, "Game/Objects/Game/PlayerControlObject.cpp", 735, __FILE__)
            << "setVehicle fails, should never happen";
        return false;
    }

     
    setPlayerOnWeapons(player);
    if (getOccupingObject())
        disablePhysicsOnSoldier(getOccupingObject());
    for (unsigned int i = 0; i < m_weapons.size(); ++i)                   
    {
        IWeaponObject* const weapon = static_cast<IWeaponObject*>(
            m_weapons[i]->queryInterface(IID_IWeaponObject));
        if (weapon)
            weapon->setPlayer(player);                                    
    }

     
    if (ai::g_aiInstance && ai::aiInstance()->isInitialized())            
    {
        bool specialContainer = false;
        if (objectTemplate->getClassID() == CID_LadderContainerTemplate ||
            objectTemplate->getClassID() == CID_ParachuteTemplate ||
            objectTemplate->getClassID() == CID_ZiplineContainerTemplate ||
            objectTemplate->getClassID() == CID_GrapplingHookRopeContainerTemplate)
        {
            specialContainer = true;
        }

         
        struct AiEnterNote
        {
            void* seatAiObject;
            void* bodyAiObject;
            int   team;
            int   id;
            bool  specialContainer;
        } note;
        note.seatAiObject = L::aiObject(this);                            
        note.bodyAiObject = getOccupingObject() ? L::aiObject(getOccupingObject()) : 0;
        note.team         = player->getTeam();                            
        note.id           = player->getId();                              
        note.specialContainer = specialContainer;

        if (!specialContainer && !note.seatAiObject)
        {
            Debug(DEBUGTYPE_6, "Game/Objects/Game/PlayerControlObject.cpp", 771, __FILE__)
                << "You have tried to enter a vehicle that is not prepared for use with AI: "
                << m_template->getName();                                 
            return false;
        }
        eventManager->postEvent(ECAI, 1, &note, 0.0f);
    }

     
    enableSpawnPoints(false);
    enableTargetNametags(true);
    enablePlayerDecal(player, true);

     
    IObject* const root = getRootParent(this);
    IPlayerControlObject* rootPco = 0;
    if (root)
        rootPco = static_cast<IPlayerControlObject*>(
                      root->queryInterface(IID_IPlayerControlObject));

    if (getOccupingPlayer() &&
        getOccupingPlayer()->getIsSquadLeader() &&                        
        rootPco && !rootPco->getPcos()->empty())                          
    {
        std::vector<IObject*> spawnPoints;
        findSpawnPoints(getOccupingPlayer()->getDefaultVehicle(),         
                        spawnPoints);
         
        for (short i = 0; i < static_cast<short>(spawnPoints.size()); ++i)
        {
            ISpawnPoint* const point = static_cast<ISpawnPoint*>(
                spawnPoints[i]->queryInterface(IID_ISpawnPoint));
            point->setOverrideEnterOnSpawn(true);                         
        }
    }

     
    updateTeam();
    m_timeToLiveUnused = m_timeToLiveUnusedReset;                         
    if (isChildSoldierActive())                                           
    {
        if (L::parent(getOccupingObject()) != static_cast<IObject*>(this))    
            abort();
    }
    return true;
}
void PlayerControlObject::exit()
{
    if (pcoWeakTarget<IPlayer>(m_occupyingPlayer))
        internalExit(false);
}
void PlayerControlObject::exitPlayer()
{
    internalExit(true);
}
 
void PlayerControlObject::internalExit(bool byPlayer)
/* RECON: different 33:35967 */ {
    typedef object_detail::LayoutAccess L;

    Vec3 exitRotation = *getExitRotation();
    CameraViewMode savedViewMode = static_cast<CameraViewMode>(8);
    if (m_template->m_maintainCameraOnExit)
    {
        ICameraObject* const camera = getActiveCamera();
        if (camera)
        {
            IObject* const cameraObject = static_cast<IObject*>(
                camera->queryInterface(IID_IObject));                     
            float z;
            float x;
            float y;
            getRotationZXY(cameraObject->getRelativeTransformation(), z, x, y);
            exitRotation.x = -y;
            exitRotation.y = -x;
            exitRotation.z = -z;
        }
        else
        {
            exitRotation.x = 0.0f;
            exitRotation.y = 0.0f;
            exitRotation.z = 0.0f;
        }

        savedViewMode = static_cast<CameraViewMode>(8);
        if (camera)
            savedViewMode = camera->getViewMode();
    }

    handleMessage(static_cast<TemplateMessage>(5),
                  pcoWeakTarget<IPlayer>(m_occupyingPlayer), false);
    handleMessage(static_cast<TemplateMessage>(3),
                  pcoWeakTarget<IPlayer>(m_occupyingPlayer), false);
    setListenerEnvironment(false);
    enableHandleUpdate(false);
    if (m_warningHudComponent)
        static_cast<IWarningHudComp*>(m_warningHudComponent)
            ->setWarningState(static_cast<WarningState>(0));

     
    const IObjectTemplate* const objectTemplate = L::objectTemplate(this);
    IObject* const occupyingObject = pcoWeakTarget<IObject>(m_occupyingObject);

    if (ai::g_aiInstance && ai::aiInstance()->isInitialized() &&
        pcoWeakTarget<IPlayer>(m_occupyingPlayer) && L::aiObject(this))
    {
        bool specialContainer = false;
        if (objectTemplate->getClassID() == CID_LadderContainerTemplate ||
            objectTemplate->getClassID() == CID_ParachuteTemplate ||
            objectTemplate->getClassID() == CID_ZiplineContainerTemplate ||
            objectTemplate->getClassID() == CID_GrapplingHookRopeContainerTemplate)
        {
            specialContainer = true;
        }

        struct AiExitNote
        {
            void* bodyAiObject;
            void* seatAiObject;
            int   team;
            int   id;
            bool  specialContainer;
        } note;
        note.bodyAiObject = occupyingObject ? L::aiObject(occupyingObject) : 0;
        note.seatAiObject = L::aiObject(this);
        note.team = pcoWeakTarget<IPlayer>(m_occupyingPlayer)->getTeam();
        note.id = pcoWeakTarget<IPlayer>(m_occupyingPlayer)->getId();
        note.specialContainer = specialContainer;
        eventManager->postEvent(ECAI, 2, &note, 0.0f);
    }

    if (byPlayer)
    {
        if (occupyingObject)
        {
             
            pcoFindParentControlObject(occupyingObject)->exitPlayer();

            if ((L::flags(occupyingObject) & 1u) == 0)
            {
                bool playedExitAnimation = false;
                if (m_activeAnimationSystem)
                    playedExitAnimation =
                        m_activeAnimationSystem->playTrigger(std::string("die"), false);

                if (!playedExitAnimation && m_seatParentObject)
                {
                    m_seatParentObject->removeChild(occupyingObject);
                    removeChildVehicle(occupyingObject);                   
                    reenablePhysicsOnSoldier(occupyingObject);
                    static_cast<Soldier*>(occupyingObject)->m_byte27F[0] = true;
                }
                else
                {
                    WeakPtr<IObject> handle = static_cast<IObject*>(this)->getWeakPtr();
                    int* incoming = reinterpret_cast<int*>(handle.m_ctrl);
                    handle.m_ctrl = 0;
                    if (incoming)
                        ++(*incoming);

                    Soldier* const soldier = static_cast<Soldier*>(occupyingObject);
                    int* const old = reinterpret_cast<int*>(soldier->m_refBlock1D8);
                    if (old && --(*old) == 0)
                        ::operator delete(old);
                    soldier->m_refBlock1D8 = incoming;
                    if (incoming && --(*incoming) == 0)
                        ::operator delete(incoming);
                    soldier->disableInverseKinematic(true);
                }
            }
        }
    }
    else
    {
        if (occupyingObject && pcoWeakTarget<IPlayer>(m_occupyingPlayer))
        {
             
            IPlayerControlObject* const bodyPco =
                pcoFindParentControlObject(occupyingObject);
            const int bodyPcoId = bodyPco->getPcoId();
            pcoWeakTarget<IPlayer>(m_occupyingPlayer)->setVehicle(occupyingObject, bodyPcoId);
        }

        if (m_seatParentObject)
        {
             
            m_seatParentObject->removeChild(occupyingObject);
        }
        else if (occupyingObject)
        {
            removeChild(occupyingObject);
            occupyingObject->updateFlags(0, 1u);
        }

        Mat4 exitTransform;
        std::memset(&exitTransform, 0, sizeof(exitTransform));
        exitTransform = Mat4::getIdentity();
        Mat4 exitRotationMatrix;
        std::memset(&exitRotationMatrix, 0, sizeof(exitRotationMatrix));
        exitRotationMatrix = Mat4::getIdentity();
        setRotationZXY(exitRotationMatrix, 0.0f, 0.0f, -exitRotation.x);
        exitTransform.mult(exitRotationMatrix,
                           getRootParent(this)->getAbsoluteTransformation());

        Vec3& exitPosition = *reinterpret_cast<Vec3*>(&exitTransform.m[12]);
        if (_byte20C)
        {
            exitPosition.x = m_altExitPosition[0];
            exitPosition.y = m_altExitPosition[1];
            exitPosition.z = m_altExitPosition[2];
        }
        else
        {
            getExitPosition(exitPosition);
        }
        _byte20C = false;

        if (occupyingObject)
        {
            occupyingObject->setAbsoluteTransformation(exitTransform);
            if (occupyingObject->queryInterface(IID_ISoldier))
            {
                Soldier* const soldier = static_cast<Soldier*>(occupyingObject);
                bool restoreViewMode = false;
                const bool developerDefault = false;
                if (settings->boolGet(std::string("GSDeveloper"), developerDefault) &&
                    savedViewMode != static_cast<CameraViewMode>(8))
                {
                    restoreViewMode = soldier->getActiveCamera() != 0;
                }

                if (restoreViewMode)
                    soldier->getActiveCamera()->setViewMode(savedViewMode, 0, false);

                IObject* const cameraObject = static_cast<IObject*>(
                    soldier->getActiveCamera()->queryInterface(IID_IObject));    
                Vec3 cameraRotation;
                cameraRotation.x = 0.0f;
                cameraRotation.y = exitRotation.y;
                cameraRotation.z = 0.0f;

                Mat4 cameraTransform;
                std::memset(&cameraTransform, 0, sizeof(cameraTransform));
                cameraTransform = cameraObject->getParent()
                    ? cameraObject->getRelativeTransformation()
                    : cameraObject->getAbsoluteTransformation();
                setRotationZXY(cameraTransform,
                               -cameraRotation.z,
                               -cameraRotation.y,
                               -cameraRotation.x);
                if (cameraObject->getParent())
                    cameraObject->setRelativeTransformation(cameraTransform);
                else
                    cameraObject->setAbsoluteTransformation(cameraTransform);

                if (const_cast<IObjectTemplate*>(cameraObject->getTemplate())
                        ->queryImplementation(CID_RotationalBundleTemplate))
                {
                    static_cast<RotationalBundle*>(cameraObject)
                        ->setCurrentRotation(cameraRotation);
                }
                soldier->setLookUpDownAngle(exitRotation.y);
            }
            reenablePhysicsOnSoldier(occupyingObject);
        }

        IPlayerControlObject* const bodyPco =
            pcoFindParentControlObject(occupyingObject);
        if (bodyPco)
            bodyPco->enter(pcoWeakTarget<IPlayer>(m_occupyingPlayer));

        if (m_occupyingObject && --(*m_occupyingObject) == 0)
            ::operator delete(m_occupyingObject);
        m_occupyingObject = 0;

        std::vector<IObject*> spawnPoints;
        findSpawnPoints(pcoWeakTarget<IPlayer>(m_occupyingPlayer)->getDefaultVehicle(),
                        spawnPoints);  
        for (unsigned int i = 0; i < spawnPoints.size(); ++i)
        {
            ISpawnPoint* const point = static_cast<ISpawnPoint*>(
                spawnPoints[i]->queryInterface(IID_ISpawnPoint));
            point->setOverrideEnterOnSpawn(false);                             
        }
    }

    for (std::vector<IObject*>::iterator it = m_weapons.begin();
         it != m_weapons.end(); ++it)
    {
        IWeaponObject* const weapon = static_cast<IWeaponObject*>(
            (*it)->queryInterface(IID_IWeaponObject));
        if (weapon)
            weapon->setPlayer(0);
    }

    if (!m_ownCameras.empty())
        m_activeCamera = m_ownCameras.begin()->second;
    else
        m_activeCamera = 0;
    disableWeapons();
    enablePlayerDecal(pcoWeakTarget<IPlayer>(m_occupyingPlayer), false);
    m_entered = false;

    if (m_occupyingPlayer && --(*m_occupyingPlayer) == 0)
        ::operator delete(m_occupyingPlayer);
    m_occupyingPlayer = 0;

    enableSpawnPoints(true);
    const PlayerControlObjectTemplate* const rawPcoTemplate =
        static_cast<const PlayerControlObjectTemplate*>(objectTemplate);
    if (rawPcoTemplate->m_disableSpawnPointsOnEnter)
    {
         
        for (unsigned int i = 0; i < m_spawnPoints.size(); ++i)
            getSpawnPoint(m_spawnPoints[i])->setActive(true);                   
    }
    enableTargetNametags(false);

    if (byPlayer)
    {
        if (occupyingObject)
            occupyingObject->setUpdateFrequencyType(static_cast<UpdateFreqencyType>(0));
    }
    else if (rawPcoTemplate->m_destroyOnExit &&
             game->queryInterface(IID_IGameServer))
    {
        Vec3 zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        Vec3 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        gameLogic->giveDamage(this, 1.0e10f, 0, 0, 0, -1, 0, 0,
                              zero, up, -1, false, true, false);
    }

    updateTeam();
}

 
 
void PlayerControlObject::setPlayerOnWeapons(IPlayer* player)
/* RECON: different 33:43630 */ {
    for (unsigned int i = 0; i < m_weapons.size(); ++i)                   
    {
        IWeaponObject* const weapon = static_cast<IWeaponObject*>(
            m_weapons[i]->queryInterface(IID_IWeaponObject));             
        if (weapon)
            weapon->setPlayer(player);                                    
    }
}

 
 
namespace {
    struct PcoDecalMatrix  // [CHOSEN, not recovered] matrix type guessed from zero loop
    {
        Vec4 rows[4];  // [CHOSEN, not recovered] row type guessed from zero loop

        static void setRow(float* row, float x, float y, float z, float w) /* RECON: unverified */ { row[0] = x; row[1] = y; row[2] = z; row[3] = w; }  // [CHOSEN, not recovered] helper name and signature guessed
        PcoDecalMatrix(const Mat4& source)  // [CHOSEN, not recovered] copy constructor form guessed
        /* RECON: unverified */ {
            setRow(&rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]);  // [CHOSEN, not recovered] row by row copy guessed
            setRow(&rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]);  // [CHOSEN, not recovered] row by row copy guessed
            setRow(&rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]);  // [CHOSEN, not recovered] row by row copy guessed
            setRow(&rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]);  // [CHOSEN, not recovered] row by row copy guessed
        }
        Mat4& matrix() /* RECON: unverified */ { return *reinterpret_cast<Mat4*>(this); }  // [CHOSEN, not recovered] cast of guessed type
        void mult(const Mat4& rhs)  // [CHOSEN, not recovered] helper name and signature guessed
        /* RECON: unverified */ {
            PcoDecalMatrix lhs(matrix());  // [CHOSEN, not recovered] name of the temporary guessed
            matrix().mult(lhs.matrix(), rhs);  // [CHOSEN, not recovered] split into helper guessed
        }
    };

    struct PcoDecalObject  // [CHOSEN, not recovered] interface name guessed, slots 7 and 8 proven
    {
        virtual void unknown0() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual void unknown1() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual void unknown2() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual void unknown3() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual void unknown4() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual void unknown5() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual void unknown6() = 0;  // [CHOSEN, not recovered] placeholder for an unseen slot
        virtual unsigned int add(const Mat4& transform, geom::IDecalTemplate* decalTemplate, float scale,  // [CHOSEN, not recovered] name and parameter types guessed
                                 void* collisionMesh, void* collisionFaceInfo) = 0;  // [CHOSEN, not recovered] parameter names and types guessed
        virtual void remove(unsigned int decalId) = 0;  // [CHOSEN, not recovered] name and return type guessed
    };
}

void PlayerControlObject::enablePlayerDecal(IPlayer* player, bool enable)
{
    if (enable && player)
    {
        const IObjectTemplate* decalTemplate =  // [CHOSEN, not recovered] local name guessed
            objectTemplateManager->getTemplate(std::string("decal_defaultPlayerTag"));

        if (player->getPersonalDecalTemplate())
            decalTemplate = player->getPersonalDecalTemplate();
        if (!decalTemplate)
            return;

        IObject* const decalOwner = getDriverDecalObject();  // [CHOSEN, not recovered] local name guessed
        if (!decalOwner)
            return;
        if (!decalOwner->getDecalObject())
            return;
        PcoDecalObject* const decalObject = static_cast<PcoDecalObject*>(decalOwner->getDecalObject());  // [CHOSEN, not recovered] cast to guessed interface


        m_driverDecalIds.resize(m_driverDecalTransformations.size());

        std::vector<Mat4>::const_iterator t;  // [CHOSEN, not recovered] declared before the counter, guessed
        unsigned int idIndex = 0;  // [CHOSEN, not recovered] local name guessed
        for (t = m_driverDecalTransformations.begin(); t != m_driverDecalTransformations.end(); ++t)
        {
            PcoDecalMatrix placed(*t);  // [CHOSEN, not recovered] guessed matrix type
            placed.mult(decalOwner->getAbsoluteTransformation());  // [CHOSEN, not recovered] call of guessed helper

            geom::IDecalTemplate* const decal = static_cast<const DecalTemplate*>(decalTemplate)->m_decal;  // [CHOSEN, not recovered] separate local guessed
            const unsigned int id = decalObject->add(placed.matrix(), decal, 1.0f, 0, 0);  // [CHOSEN, not recovered] local name and cast guessed
            m_driverDecalIds[idIndex++] = id;
        }
    }
    else
    {

        if (!getDriverDecalObject())
            return;
        if (!getDriverDecalObject()->getDecalObject())
            return;
        PcoDecalObject* const decalObject = static_cast<PcoDecalObject*>(getDriverDecalObject()->getDecalObject());  // [CHOSEN, not recovered] cast to guessed interface

        for (unsigned int i = 0; i < m_driverDecalIds.size(); ++i)
            decalObject->remove(m_driverDecalIds[i]); // [CHOSEN, not recovered] call through guessed interface slot

        m_driverDecalIds.resize(0);
    }
}

void PlayerControlObject::enableSpawnPoints(bool enable)
{
    const PlayerControlObjectTemplate* const objectTemplate =
        static_cast<const PlayerControlObjectTemplate*>(object_detail::LayoutAccess::objectTemplate(this));
    if (!objectTemplate->m_disableSpawnPointsOnEnter)                         
        return;
    for (int i = 0; i < (int)m_spawnPoints.size(); ++i)               
        getSpawnPoint(m_spawnPoints[i])->setActive(enable);               
}

 
 
void PlayerControlObject::enableTargetNametags(bool  )      
/* RECON: different 33:36887 */ {
    typedef object_detail::LayoutAccess L;

    const PlayerControlObjectTemplate* const objectTemplate =
        static_cast<const PlayerControlObjectTemplate*>(L::objectTemplate(this));    
    if (objectTemplate->m_targetObjectTypesToWatch.empty())                           
        return;

     
    const std::map<unsigned int, IObject*>* const live =
        static_cast<const std::map<unsigned int, IObject*>*>(gameLogic->getTargetObjectMap());
    std::map<unsigned int, IObject*> targets(*live);

    std::map<unsigned int, IObject*>::iterator it;
    for (it = targets.begin(); it != targets.end(); ++it)
    {
         
    }
}

 
 
void PlayerControlObject::onEnter(IObject*) {}

 
 
 
void PlayerControlObject::onExit() {}

void PlayerControlObject::setIsDucking(bool ducking)
{
    if (m_isDucking == ducking)
        return;                                           

    m_isDucking = ducking;
    eventManager->postEvent(ECHud, 31, this, 0.0f);       

    if (m_isDucking)
    {
        setActiveCamera(1);                               
        if (m_activeAnimationSystem)
            m_activeAnimationSystem->setTriggerPose(1u);
    }
    else
    {
        setActiveCamera(0);
        if (m_activeAnimationSystem)
            m_activeAnimationSystem->setTriggerPose(0u);
    }

    IObject* const occupant = m_occupyingObject
        ? reinterpret_cast<WeakPtr<IObject>::Ctrl*>(m_occupyingObject)->target : 0;
    if (occupant)
        static_cast<Soldier*>(occupant)->disableInverseKinematic(m_isDucking);
}
int PlayerControlObject::getTeam()
/* RECON: different 33:20097 */ {
    if (gameLogic->isServer())                                                  
        return m_team;                                                          
    int team = m_defaultTeam;
    struct PcoRef  // [CHOSEN, not recovered] invented local helper struct
    {
        PcoRef(IObject* object) : m_ptr(0)
        {
            if (object)
                m_ptr = static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject));
        }
        IPlayerControlObject* m_ptr;
    };
    PcoRef rootPco(getRootParent(this));
    if (!rootPco.m_ptr)
        return team;
    typedef std::map<int, IPlayerControlObject*> PcoMap;
    for (PcoMap::const_iterator it = static_cast<const PcoMap*>(rootPco.m_ptr->getPcos())->begin();
         it != static_cast<const PcoMap*>(rootPco.m_ptr->getPcos())->end(); ++it)
    {
        IPlayer* occupant = it->second->getOccupingPlayer();
        if (!occupant)
            continue;
        team = occupant->getTeam();
        break;
    }
    return team;
}

 
 
void PlayerControlObject::setTeam(int team)
{
    if (team != m_team)                                                         
    {
        m_team = team;
        std::vector<IObject*> objects;
        getChilds(this, objects, 0, 0);
        for (std::vector<IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
        {
            IObject* obj = *it;
            if (obj->getTemplate()->getClassID() == CID_RemoteControlledObjectTemplate)    
                static_cast<RemoteControlledObject*>(obj)->setTeam(team);        
        }
    }
    if (m_spawnGroupId != -1)                                                   
    {
        ISpawnGroup* group = static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(m_spawnGroupId);    
        if (group)
            group->setTeam(team);                                               
    }
}

 
 
static inline bool isInputDown(const io::PlayerInput& input, int index)
/* RECON: unverified */ {
    if (index <= 63)
        return ((input.mappingFlags >> index) & 1ULL) != 0 && input.inputs[index] > 0.5f;
    return false;
}

bool PlayerControlObject::checkSpecialToggle(io::PlayerInput input)
/* RECON: different 33:15397 */ {
    bool result = false;

    const int index = m_template->m_specialToggleWeaponInput;             
    if (index == 64)                                                      
        return false;                                                     

    if (isInputDown(input, index))
    {
        result = true;
        if (m_specialTogglePressed)                                       
            return false;                                                 
    }

    m_specialTogglePressed = result;
    return result;
}

 
bool PlayerControlObject::checkSpecialToggleLastUpdate(io::PlayerInputMap map)
/* RECON: different 33:56109 */ {
    return m_specialTogglePressed &&                                      
           static_cast<int>(map) == m_template->m_specialToggleWeaponInput;    
}

 
 
 
void PlayerControlObject::snapWheel(IObject* object)
/* RECON: different 33:51924 */ {
    if (!object)
        return;
    snapWheel(object_detail::LayoutAccess::sibling(object));
    snapWheel(object->getChild());
    if (object_detail::LayoutAccess::objectTemplate(object)->getClassID() != CID_SpringTemplate)
        return;
    if (!object->hasCollisionLod(1))
        return;

    ICollisionMesh* mesh = static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(object));
    const float extent = std::fabs(static_cast<const Vec3*>(mesh->getVertexVector(1))->y);
    const Vec3& position = object->getAbsolutePosition();
    const Vec3 start(position.x, position.y + extent, position.z);
    const Vec3 down(0.0f, extent * -2.0f, 0.0f);
    RootObjectIgnorePredicator pred(0x100u, object);
    IObject* hitObject = 0;
    Vec3 hitPoint, hitNormal;
    int hitPart;
    if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
            start, down, &pred, false, false, true, false, 0) != true)
        return;
    hitPoint.y += extent;
    if (std::fabs(position.y - hitPoint.y) < 1.0f)
        object->setAbsolutePosition(hitPoint);
}

 
 
 
 
 
#if DEDICATED  // [CHOSEN, not recovered] separate player mapping for dedicated builds
}  // [CHOSEN, not recovered] leave world for input specialization
namespace io {  // [CHOSEN, not recovered] specialize within input template namespace
template<>  // [CHOSEN, not recovered] out-of-line specialization for direct call
void Input<PlayerInputMap, 64>::setInputIsMapped(PlayerInputMap index, bool mapped)  // [CHOSEN, not recovered] specialize existing setter with unchanged behavior
/* RECON: different 33:38333 */ {  // [CHOSEN, not recovered] use existing input template logic
    const unsigned int shift = static_cast<unsigned int>(index) & 0x3Fu;  // [CHOSEN, not recovered] shift mask retained from Input header
    if (mapped)  // [CHOSEN, not recovered] retain template mapping condition
        mappingFlags |= (1ULL << shift);  // [CHOSEN, not recovered] retain template bit setting
    else  // [CHOSEN, not recovered] retain template clearing branch
        mappingFlags &= ~(1ULL << shift);  // [CHOSEN, not recovered] retain template bit clearing
}  // [CHOSEN, not recovered] end inferred setter specialization
}  // [CHOSEN, not recovered] close input namespace after specialization
namespace world {  // [CHOSEN, not recovered] restore object implementation namespace
#endif  // [CHOSEN, not recovered] retain other builds unchanged

static inline float randomInteger()  // [CHOSEN, not recovered] existing helper name and signature retained
/* RECON: unverified */ {  // [CHOSEN, not recovered] inferred integer draw helper
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] preserve other builds using getRaw
    int seed = static_cast<int>(Rand.m_seed);  // [CHOSEN, not recovered] signed local for arithmetic shifts
    int low = (seed & 0xffff) * 0x5e30;  // [CHOSEN, not recovered] low product local inferred
    int high = (seed >> 16) * 0x5e30 + (low >> 16);  // [CHOSEN, not recovered] high product local inferred
    seed = (low & 0xffff) - 0x7fffffff + ((high & 0x7fff) << 16) + (high >> 15);  // [CHOSEN, not recovered] signed reduction grouping inferred
    if (seed < 0)  // [CHOSEN, not recovered] conditional move expressed as branch
        seed += 0x7fffffff;  // [CHOSEN, not recovered] signed reduction form inferred

    low = (seed & 0xffff) * 0x661f;  // [CHOSEN, not recovered] reuse low product local
    high = (seed >> 16) * 0x661f + (low >> 16);  // [CHOSEN, not recovered] reuse high product local
    seed = (low & 0xffff) - 0x7fffffff + ((high & 0x7fff) << 16) + (high >> 15);  // [CHOSEN, not recovered] signed reduction grouping inferred
    if (seed < 0)  // [CHOSEN, not recovered] conditional move expressed as branch
        seed += 0x7fffffff;  // [CHOSEN, not recovered] signed reduction form inferred
    Rand.m_seed = seed;  // [CHOSEN, not recovered] direct seed write for inline draw
    return static_cast<float>(((seed >> 7) | 1) + 1);  // [CHOSEN, not recovered] helper return and cast form inferred
#else  // [CHOSEN, not recovered] retain original platform fallback
    return static_cast<float>((static_cast<int>(Rand.getRaw()) >> 7 | 1) + 1);  // [CHOSEN, not recovered] retain original platform fallback
#endif  // [CHOSEN, not recovered] platform split for inline draw
}  // [CHOSEN, not recovered] end inferred integer draw helper

void PlayerControlObject::getUnmannedInput(io::PlayerInput& input)  // [CHOSEN, not recovered] parameter name and placement retained
/* RECON: different 33:48647 */ {
    if (m_unmannedInputTick > static_cast<unsigned int>(WorldPref::getTickCount()))  // [CHOSEN, not recovered] unsigned test expressed as early return
        return;  // [CHOSEN, not recovered] early return form inferred
#if defined(_WIN32)  // [CHOSEN, not recovered] existing Windows path retained
    m_unmannedInputTick = static_cast<unsigned int>(WorldPref::getTickCount())  // [CHOSEN, not recovered] existing Windows tick expression retained
        - static_cast<int>(-30.0f * *g_randomInputTime);  // [CHOSEN, not recovered] existing Windows rate and rounding retained
#elif DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing dedicated split retained
    m_unmannedInputTick = soldier_input_arithmetic::deadline(  // [CHOSEN, not recovered] existing deadline helper assumes thirty hertz
        static_cast<unsigned>(WorldPref::getTickCount()), *g_randomInputTime);  // [CHOSEN, not recovered] unsigned tick cast retained
#else  // [CHOSEN, not recovered] retain platform fallback
    m_unmannedInputTick = static_cast<unsigned int>(WorldPref::getTickCount())  // [CHOSEN, not recovered] existing tick expression retained
        + static_cast<int>(30.0f * *g_randomInputTime);  // [CHOSEN, not recovered] existing rate and rounding retained
#endif  // [CHOSEN, not recovered] existing platform split retained

    const float inverseRange = 0.000000059604645f;  // [CHOSEN, not recovered] retained scale for twenty four bits
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing dedicated split retained
    const int& majorAxis = soldier_input_arithmetic::majorAxis(randomInteger());  // [CHOSEN, not recovered] reference and scaled ceiling helper inferred
#else  // [CHOSEN, not recovered] retain platform fallback
    const int majorAxis = static_cast<int>(std::ceil(randomInteger() * (2.0f * inverseRange)));  // [CHOSEN, not recovered] existing fallback draw and scaling retained
#endif  // [CHOSEN, not recovered] existing platform split retained
    const bool reverse = 0.0f + randomInteger() * inverseRange > 0.5f;  // [CHOSEN, not recovered] draw helper and threshold retained
    const float& direction = !reverse ? 1.0f : -1.0f;  // [CHOSEN, not recovered] local reference and negative value inferred

    for (int i = 0; i <= 2; ++i)  // [CHOSEN, not recovered] loop form and index name inferred
    {
        const io::PlayerInputMap axis = static_cast<io::PlayerInputMap>(i);  // [CHOSEN, not recovered] local enum cast retained
        input.mappingFlags |= 1ULL << i;  // [CHOSEN, not recovered] direct shift for bounded input indices
        float value;  // [CHOSEN, not recovered] shared axis value local inferred
        if (i == majorAxis)  // [CHOSEN, not recovered] equality branch form retained
        {
            BF_ASSERT(g_randomInputMajorMin);  // [CHOSEN, not recovered] removed diagnostic, text guessed
            const float minimum = *g_randomInputMajorMin;  // [CHOSEN, not recovered] local bound name retained
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing dedicated split retained
            value = (randomInteger() * inverseRange * (1.0f - minimum) + minimum) * direction;  // [CHOSEN, not recovered] major draw expressed in multiplication order
#else  // [CHOSEN, not recovered] retain platform fallback
            value = (randomInteger() * (1.0f - minimum) * inverseRange + minimum) * direction;  // [CHOSEN, not recovered] existing fallback draw and arithmetic retained
#endif  // [CHOSEN, not recovered] existing platform split retained
        }
        else  // [CHOSEN, not recovered] minor axis branch form retained
        {
            const float maximum = *g_randomInputMinorMax;  // [CHOSEN, not recovered] local bound name retained
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing dedicated split retained
            const float minimum = -maximum;  // [CHOSEN, not recovered] symmetric bound local inferred
            value = randomInteger() * inverseRange * (maximum - minimum) + minimum;  // [CHOSEN, not recovered] minor draw expressed in multiplication order
#else  // [CHOSEN, not recovered] retain platform fallback
            const float minimum = -maximum;  // [CHOSEN, not recovered] existing fallback local retained
            value = randomInteger() * (maximum - minimum) * inverseRange + minimum;  // [CHOSEN, not recovered] existing fallback draw and arithmetic retained
#endif  // [CHOSEN, not recovered] existing platform split retained
        }
        input.setInput(axis, value);  // [CHOSEN, not recovered] common setter after both branches
    }
    input.setInput(io::PIYaw, direction);  // [CHOSEN, not recovered] enum spelling for input zero
    input.setInputIsMapped(io::PIThrottle, true);  // [CHOSEN, not recovered] specialized mapping call and enum inferred
    input.setInput(io::PIThrottle, 1.0f);  // [CHOSEN, not recovered] enum spelling for input three
}


 
 
ICameraObject* getCommanderCameraForPlayer(const IPlayer* player);

 

 
static inline IPlayerControlObject* pcoFindParentPco(IObject* node)
/* RECON: unverified */ {
    for (; node; node = node->getParent())
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
                  node->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

void PlayerControlObject::setActiveCamera(int cameraId)
/* RECON: different 33:20092 */ {
    IObject* occupant = pcoWeakTarget<IObject>(m_occupyingObject);  

    if (occupant && m_ownCameras.empty())
    {
        IPlayerControlObject* pco = pcoFindParentPco(pcoWeakTarget<IObject>(m_occupyingObject));
        pco->setActiveCamera(cameraId);                           
        return;
    }

    if (!occupant && m_ownCameras.empty())
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/PlayerControlObject.cpp", 1377, "")
            << "TBM: No camera!";
        return;
    }

    std::map<int, ICameraObject*>::iterator it = m_ownCameras.find(cameraId);
    m_activeCamera = (it != m_ownCameras.end()) ? it->second
                                                : m_ownCameras.begin()->second;

    if (getOccupingPlayer())
        m_activeCamera->updateCameraView(true);                   
}

 
 
static inline IPlayerControlObject* findParentPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (IObject* node = object; node; node = node->getParent())
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
            node->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

ICameraObject* PlayerControlObject::getActiveCamera()
/* RECON: different 33:12099 */ {
    ICameraObject* camera = getCommanderCameraForPlayer(getOccupingPlayer());
    if (camera)
        return camera;

    IObject* occupant = pcoWeakTarget<IObject>(m_occupyingObject);  

    if (occupant && m_ownCameras.empty())
    {
        ICameraObject* parentCamera = findParentPlayerControlObject(occupant)->getActiveCamera();
        if (parentCamera)
            return parentCamera;
    }
    return m_activeCamera;
}

 
 
void PlayerControlObject::addVehicleMod(VehicleMod mod)
/* RECON: different 33:28562 */ {
    switch (static_cast<int>(mod))
    {
    case 0: ++m_vehicleMods[0]; break;
    case 1: ++m_vehicleMods[1]; break;
    case 2: ++m_vehicleMods[2]; break;
    case 3: ++m_vehicleMods[3]; break;
    case 4: ++m_vehicleMods[4]; break;
    case 5: ++m_vehicleMods[5]; break;
    case 6: ++m_vehicleMods[6]; break;
    case 7: ++m_vehicleMods[7]; break;
    case 8: break;
    }
}

void PlayerControlObject::removeVehicleMod(VehicleMod mod)
/* RECON: different 33:54609 */ {
    switch (static_cast<int>(mod))
    {
    case 0: --m_vehicleMods[0]; break;
    case 1: --m_vehicleMods[1]; break;
    case 2: --m_vehicleMods[2]; break;
    case 3: --m_vehicleMods[3]; break;
    case 4: --m_vehicleMods[4]; break;
    case 5: --m_vehicleMods[5]; break;
    case 6: --m_vehicleMods[6]; break;
    case 7: --m_vehicleMods[7]; break;
    case 8: break;
    }
}

int PlayerControlObject::getVehicleMod(VehicleMod mod)
/* RECON: different 33:20731 */ {
    switch (static_cast<int>(mod))
    {
    case 0:
        return 0;
    case 1:
        return m_vehicleMods[1];
    case 2:
        return m_vehicleMods[2];
    case 3:
        return m_vehicleMods[3];
    case 4:
        return m_vehicleMods[4];
    case 5:
        return m_vehicleMods[5];
    case 6:
        return m_vehicleMods[6];
    case 7:
        return m_vehicleMods[7];
    case 8:
        return m_vehicleMods[8];
    }
    return 0;
}

}  
}  
}  
/* RECON: missing 33:12834 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate15seatInformationERKSsRKNS0_4Vec3ES7_ */
/* RECON: missing 33:13133 dice::hfe::world::postInitPcoId */
/* RECON: missing 33:13914 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate14setSoundFilterERKSs */
/* RECON: missing 33:19832 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate22setSeatAnimationSystemERKSs */
/* RECON: missing 33:20940 dice::hfe::world::postInitCameras */
/* RECON: missing 33:21088 _ZThn316_NK4dice3hfe5world19PlayerControlObject15getSprintFactorEv */
/* RECON: missing 33:21584 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate22getSeatAnimationSystemEv */
/* RECON: missing 33:22076 std::_List_base::__clear */
/* RECON: missing 33:22522 _ZThn380_NK4dice3hfe5world27PlayerControlObjectTemplate14getSoundFilterEv */
/* RECON: missing 33:28390 std::list::insert */
/* RECON: missing 33:31858 std::_Rb_tree::insert_unique */
/* RECON: missing 33:34651 std::_Rb_tree::_M_insert */
/* RECON: missing 33:36105 _ZThn380_NK4dice3hfe5world27PlayerControlObjectTemplate16getNeverDrawAs1pEv */
/* RECON: missing 33:44562 _ZThn8_N4dice3hfe5world27PlayerControlObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:45338 dice::hfe::world::findPlayerControlObjects */
/* RECON: missing 33:55953 std::_Rb_tree::find */
/* RECON: missing 33:56141 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate15setSeatPositionERKNS0_4Vec3E */
/* RECON: missing 33:58898 dice::hfe::world::findPlayerInputObjects */
/* RECON: missing 33:59689 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate15setSeatRotationERKNS0_4Vec3E */
/* RECON: missing 33:60739 dice::hfe::world::findCameras */
/* RECON: missing 33:61294 dice::hfe::world::IPlayerControlObject::allowEnterOtherVehicle */
/* RECON: missing 33:61374 _ZThn380_NK4dice3hfe5world27PlayerControlObjectTemplate15getSeatRotationEv */
/* RECON: missing 33:64732 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate16setNeverDrawAs1pEb */
/* RECON: missing 33:65122 std::list::erase */
