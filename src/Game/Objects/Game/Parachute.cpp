/* RECON: partial 33:1418 */ #line 1 "Game/Objects/Game/Parachute.cpp"
 

#include "Parachute.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Physics/SoldierContactArithmetic.h"
#include "ExitArithmetic.h"

#include <cmath>

#include "../../../Core/Ids.h"                      
#include "../../../Core/WeakPtr.h"                  
#include "../../../Scene/Object/ObjectManager.h"    
#include "../../../Game/IGame.h"                    
#include "../../../Game/Utility/Vars.h"             
#include "../../../Animation/BoneAnimation/AnimationSystem.h"  
#include "../../../Physics/HeightmapCluster.h"      
#include "../../../Physics/IPhysicsNode.h"          
#include "../../../Physics/Material.h"              
#include "../../../Physics/MaterialManager.h"       
#include "../../../Physics/PhysicsUtil.h"           
#include "../../../Scene/Object/PlayerManager.h"    
#include "../ObjectLayoutAccess.h"                  
#include "../Base/FreeCamera.h"                     
#include "../IPlayer.h"                             
#include "../TemplateLeaves.h"                      
#include "Soldier.h"                                

namespace dice {
namespace hfe {
namespace world {

extern IBase* materialManager;                        
extern IBase* heightmapCluster;                       

 
 
void reenablePhysicsOnSoldier(IObject* object);

namespace {

 
 
 
 
 
int* const g_parachuteDebug = Vars::getInt("parachute-debug", 0);
const float kOpenAnimationHeight = 8.0f;               
const float kExitDisableDelay = 0.05f;                 
const float kCollisionDisableDelay = 0.05f;            
const float kCollisionUpThreshold = 0.3f;              

 
 
void dropWeakBlock(void* block)
/* RECON: unverified */ {
    if (!block)
        return;
    int* refCount = static_cast<int*>(block);
    if ((*refCount)-- == 1)
        ::operator delete(block);
}

template <typename T>
T* weakTarget(int* block)
/* RECON: unverified */ {
    return block ? reinterpret_cast<typename WeakPtr<T>::Ctrl*>(block)->target : 0;
}

 
 
 
void assignWeakBlock(int*& destination, const WeakPtr<IObject>& source)
/* RECON: unverified */ {
    WeakPtr<IObject>::Ctrl* incoming = source.m_ctrl;
    if (incoming)
        ++incoming->refCount;
    dropWeakBlock(destination);
    destination = reinterpret_cast<int*>(incoming);
}

}  

 
 
 
 
Parachute::Parachute(const ParachuteTemplate* objectTemplate)
    : PlayerControlObject(objectTemplate)
{
    m_refCount = 1;
    m_freeCameraWeak = 0;
    reset();
}

 
 
 
Parachute::~Parachute()
/* RECON: different 33:17057 33:22245 */ {
    dropWeakBlock(m_freeCameraWeak);
}

 
void Parachute::addRef()  { ++m_refCount; }
int  Parachute::getRef()  { return m_refCount; }

int Parachute::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;                                   
    return r;
}

 
 
void* Parachute::queryInterface(unsigned int iid) const
/* RECON: different 33:56352 */ {
    if (iid == IID_IBase || iid == world::IID_IObject)
        return const_cast<Parachute*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<Parachute*>(this));
    if (iid == world::IID_IPlayerControlObject)
        return static_cast<IPlayerControlObject*>(const_cast<Parachute*>(this));
    if (iid == world::IID_IAnimatedBundle)
        return static_cast<IAnimatedBundle*>(const_cast<Parachute*>(this));
    return 0;
}

 
 
 
void Parachute::init()
/* RECON: different 33:37685 */ {
    objectManager->postMessage(this, static_cast<TemplateMessage>(32), 0.33333334f);    
    PlayerControlObject::init();
    if (*g_parachuteDebug == 1)
        turnPhysicsOff(this, true);
}

 
void Parachute::disableCachedObject()
{
    reset();
    PlayerControlObject::disableCachedObject();
}

 
void Parachute::enableCachedObject()
/* RECON: unverified 33:60949 */ {
    objectManager->postMessage(this, static_cast<TemplateMessage>(32), 0.33333334f);    
    PlayerControlObject::enableCachedObject();
}

 
void Parachute::destroy(bool force)
{
    PlayerControlObject::destroy(force);
}

 
 
 
void Parachute::handleUpdate(float dt, unsigned int flags)
{
    if (m_disableTimer > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        const float timer=(((m_disableTimer))-((dt)));
        m_disableTimer=((float)(timer));
        if ((((0))>=(timer)))
#else
        m_disableTimer -= dt;
        if (m_disableTimer <= 0.0f)
#endif
        {
            disable();
            m_disableTimer = -1.0f;
        }
    }
    PlayerControlObject::handleUpdate(dt, flags);
}

 
 
bool Parachute::allowEnterOtherVehicle()
{
    return true;
}

 
 
 
void Parachute::setTriggerMessage(int message)
{
    m_prevTriggerMessage = m_triggerMessage;
    m_triggerMessage = message;
}

 
 
void Parachute::reset()
/* RECON: different 33:26913 */ {
    m_disableTimer = -1.0f;
    m_triggerMessage = 0;
    m_prevTriggerMessage = 0;
    dropWeakBlock(m_freeCameraWeak);
    m_freeCameraWeak = 0;
}

 
 
 
 
 
void Parachute::disable()
/* RECON: different 33:48978 */ {
    if (!game->queryInterface(IID_IGameServer))
        return;

    IPlayer* occupant = m_occupyingPlayer
        ? reinterpret_cast<WeakPtr<IPlayer>::Ctrl*>(m_occupyingPlayer)->target : 0;    
    if (occupant)
        game->exitVehicle(occupant, true, true);                                       

    updateFlags(0, 0x102);                                                             
    objectManager->postMessage(this, static_cast<TemplateMessage>(33), 0.1f);          
}

 
 
 
 
bool Parachute::handleCollision(IObject* other, const Vec3& position, const Vec3& normal,
                                const Vec3& speed, int collisionType, int materialId,
                                CollisionFaceInfo* ownFace, CollisionFaceInfo* otherFace)
/* RECON: different 33:21383 */ {
    typedef object_detail::LayoutAccess L;

    if (game->queryInterface(IID_IGameServer) &&
        m_disableTimer < 0.0f &&
        *g_parachuteDebug != 1 &&
         
         
#if DEDICATED && !defined(_MSC_VER)
        (!other || (((((((((0))*((normal.x))))+((normal.y))))+((((0))*((normal.z))))))>((kCollisionUpThreshold)))))
#else
        (!other || (normal.z * 0.0f + normal.x * 0.0f + normal.y) > kCollisionUpThreshold))
#endif
    {
        bool hasFlag8 = false;
        bool hasRootPhysics = false;
        bool rootIsMoving = false;

        if (other)
        {
            hasFlag8 = (other->getFlags() & 8u) != 0;

             
             
            if (L::physicsNode(getRootParent(other)))
            {
                hasRootPhysics = true;
                IPhysicsNode* const rootNode = static_cast<IPhysicsNode*>(
                    L::physicsNode(getRootParent(other)));
                if (rootNode)
                {
                    const Vec3& rootSpeed = rootNode->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
                    rootIsMoving=((drag_arithmetic::root(
                        soldier_contact_arithmetic::squaredXYZ(soldier_contact_arithmetic::load(rootSpeed))))>((1)));
#else
                    rootIsMoving = std::sqrt(rootSpeed.x * rootSpeed.x +
                                             rootSpeed.y * rootSpeed.y +
                                             rootSpeed.z * rootSpeed.z) > 1.0f;
#endif
                }
            }
        }

        if (!hasFlag8 || (hasRootPhysics && !rootIsMoving))
        {
            Material* const material =
                static_cast<MaterialManager*>(materialManager)->getMaterialPtr(
                    static_cast<unsigned int>(materialId));
            if (material && material->getHasWaterPhysics() == true)
                m_disableTimer = kCollisionDisableDelay;
            else
                m_disableTimer = kExitDisableDelay;
        }
    }

    return PlayerControlObject::handleCollision(other, position, normal, speed,
                                                 collisionType, materialId, ownFace, otherFace);
}

 
 
void Parachute::handleMessage(TemplateMessage message, IPlayer* player, bool remote)
/* RECON: different 33:22040 */ {
    if (message == static_cast<TemplateMessage>(32))
    {
        updateAnimationState();
        objectManager->postMessage(this, static_cast<TemplateMessage>(32), 0.33333334f);
        PlayerControlObject::handleMessage(message, player, remote);
    }
    else if (message == static_cast<TemplateMessage>(33))
    {
        detachSoldier();
        game->destroyObject(this);
    }
    else
    {
        PlayerControlObject::handleMessage(message, player, remote);
    }
}

 
 
bool Parachute::enter(IPlayer* player)
/* RECON: different 33:25194 */ {
    if (!PlayerControlObject::enter(player))
        return false;

    setTeam(player->getTeam());

    float zDegrees;
    float xDegrees;
    float yDegrees;
    getRotationZXY(getAbsoluteTransformation(), zDegrees, xDegrees, yDegrees);

    Mat4 transform = Mat4::getIdentity();
    const Vec3& absolutePosition = getAbsolutePosition();
    transform.m[12] = absolutePosition.x;
    transform.m[13] = absolutePosition.y;
    transform.m[14] = absolutePosition.z;

    Mat4 yaw = Mat4::getIdentity();
    setRotateYDeg(yaw, -yDegrees);
    const Mat4 beforeYaw = transform;
    transform.rotMult(beforeYaw, yaw);
    setAbsoluteTransformation(transform);
    return true;
}

 
 
void Parachute::exit()
/* RECON: different 33:25096 */ {
    typedef object_detail::LayoutAccess L;

    IObject* const occupyingObject = weakTarget<IObject>(m_occupyingObject);
    if (occupyingObject)
    {
        const Vec3& p = occupyingObject->getAbsolutePosition();
        m_altExitPosition[0] = p.x;
        m_altExitPosition[1] = p.y;
        m_altExitPosition[2] = p.z;
        _byte20C = true;
    }

    Vec3 positionalSpeed = Vec3::getZero();
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(this));
    if (node)
        positionalSpeed = node->getPositionalSpeed();

    PlayerControlObject::exit();

    if (occupyingObject)
    {
        IPhysicsNode* const occupantNode =
            static_cast<IPhysicsNode*>(L::physicsNode(occupyingObject));
        if (occupantNode)
            occupantNode->setPositionalSpeed(positionalSpeed);
    }

    if (game->queryInterface(IID_IGameServer))
        objectManager->postMessage(this, static_cast<TemplateMessage>(33), 0.1f);
}

 
 
void Parachute::exitPlayer()
/* RECON: different 33:42674 */ {
    if (weakTarget<IPlayer>(m_occupyingPlayer) &&
        weakTarget<IPlayer>(m_occupyingPlayer) == playerManager->getLocalHumanPlayer())
    {
        IObject* const freeCamera = weakTarget<IPlayer>(m_occupyingPlayer)->getFreeCamera();
        assignWeakBlock(m_freeCameraWeak, freeCamera->getWeakPtr());
    }

    PlayerControlObject::exitPlayer();
    if (m_disableTimer < 0.0f)
        m_disableTimer = kExitDisableDelay;
    setTriggerMessage(4);
    updateAnimationState();
}

 
 
 
void Parachute::updateAnimationState()
/* RECON: different 33:30937 */ {
    if (game->queryInterface(IID_IGameServer))
    {
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 p = getAbsolutePosition();
        const float height=static_cast<IHeightmapCluster*>(heightmapCluster)
            ->getHeightInWorldCoords(p.x,p.z);
        setTriggerMessage(exit_arithmetic::parachuteTrigger(p.y,height,m_disableTimer,kOpenAnimationHeight));
#else
        const Vec3& p = getAbsolutePosition();
        const float clearance = p.y - static_cast<IHeightmapCluster*>(heightmapCluster)
                                            ->getHeightInWorldCoords(p.x, p.z);
        if (m_disableTimer > 0.0f)
            setTriggerMessage(4);
        else if (clearance >= kOpenAnimationHeight)
            setTriggerMessage(1);
        else
            setTriggerMessage(2);
#endif
    }

#if DEDICATED && !defined(_MSC_VER)
     
    static_cast<anim::IAnimationSystem*>(m_activeAnimationSystem)->clearTriggerMessage(1);
    static_cast<anim::IAnimationSystem*>(m_activeAnimationSystem)->clearTriggerMessage(2);
    static_cast<anim::IAnimationSystem*>(m_activeAnimationSystem)->clearTriggerMessage(4);
    static_cast<anim::IAnimationSystem*>(m_activeAnimationSystem)->setTriggerMessage(static_cast<unsigned int>(m_triggerMessage));
#else
    anim::IAnimationSystem* const animationSystem =
        static_cast<anim::IAnimationSystem*>(m_activeAnimationSystem);
    animationSystem->clearTriggerMessage(1);
    animationSystem->clearTriggerMessage(2);
    animationSystem->clearTriggerMessage(4);
    animationSystem->setTriggerMessage(static_cast<unsigned int>(m_triggerMessage));
#endif

    for (IObject* child = getChild(); child; child = object_detail::LayoutAccess::sibling(child))
    {
        if (child->queryInterface(IID_IAnimatedBundle))
        {
            IAnimatedBundle* const animated = static_cast<IAnimatedBundle*>(
                child->queryInterface(IID_IAnimatedBundle));
            animated->clearTriggerMessage(1);
            animated->clearTriggerMessage(2);
            animated->clearTriggerMessage(4);
            animated->setTriggerMessage(m_triggerMessage);
        }
    }
}

 
 
void Parachute::detachSoldier()
/* RECON: different 33:42920 */ {
    typedef object_detail::LayoutAccess L;

    int* const occupyingBlock = m_occupyingObject;
    if (!weakTarget<IObject>(occupyingBlock))
        return;
    IObject* const soldierObject = weakTarget<IObject>(occupyingBlock);

    if (m_seatParentObject)
        m_seatParentObject->removeChild(soldierObject);

    reenablePhysicsOnSoldier(soldierObject);
    Soldier* const soldier = static_cast<Soldier*>(soldierObject);
    soldier->m_byte27F[0] = true;
    soldier->enableRagDoll();

    Vec3 positionalSpeed = Vec3::getZero();
    IPhysicsNode* const chuteNode = static_cast<IPhysicsNode*>(L::physicsNode(this));
    if (chuteNode)
        positionalSpeed = chuteNode->getPositionalSpeed();

     
     
     
    IObject* const currentSoldierObject = weakTarget<IObject>(m_occupyingObject);
    IPhysicsNode* const soldierNode =
        static_cast<IPhysicsNode*>(L::physicsNode(currentSoldierObject));
    if (soldierNode)
        soldierNode->setPositionalSpeed(positionalSpeed);

     
    if (weakTarget<IObject>(m_freeCameraWeak))
        static_cast<FreeCamera*>(weakTarget<IObject>(m_freeCameraWeak))->setTraceObject(soldierObject);
}

}  
}  
}  
/* RECON: missing 33:11465 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate7releaseEv */
/* RECON: missing 33:15097 _ZThn48_N4dice3hfe5world27PlayerControlObjectTemplate6getRefEv */
/* RECON: missing 33:16676 _ZThn356_N4dice3hfe5world27PlayerControlObjectTemplate6getRefEv */
/* RECON: missing 33:16726 _ZThn8_N4dice3hfe5world17ParachuteTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:17516 _ZThn356_NK4dice3hfe5world27PlayerControlObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:18118 _ZThn8_NK4dice3hfe5world27PlayerControlObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:25744 dice::hfe::world::IPlayerControlObject::applyCameraAnimation */
/* RECON: missing 33:27452 dice::hfe::world::ParachuteTemplate::createObject */
/* RECON: missing 33:34997 _ZThn356_N4dice3hfe5world27PlayerControlObjectTemplate6addRefEv */
/* RECON: missing 33:36382 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate6getRefEv */
/* RECON: missing 33:36427 dice::hfe::world::ParachuteTemplate::~ParachuteTemplate */
/* RECON: missing 33:36745 dice::hfe::world::PlayerControlObjectTemplate::queryInterface */
/* RECON: missing 33:37229 dice::hfe::world::PlayerControlObjectTemplate::getRef */
/* RECON: missing 33:37632 _ZThn380_N4dice3hfe5world27PlayerControlObjectTemplate6addRefEv */
/* RECON: missing 33:39973 _ZThn380_NK4dice3hfe5world27PlayerControlObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:48547 dice::hfe::world::PlayerControlObjectTemplate::addRef */
/* RECON: missing 33:48684 _ZThn356_N4dice3hfe5world27PlayerControlObjectTemplate7releaseEv */
/* RECON: missing 33:48926 _ZThn8_N4dice3hfe5world27PlayerControlObjectTemplate7releaseEv */
/* RECON: missing 33:49102 _ZThn48_N4dice3hfe5world27PlayerControlObjectTemplate6addRefEv */
/* RECON: missing 33:49784 _ZThn48_NK4dice3hfe5world27PlayerControlObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:52733 _ZThn48_N4dice3hfe5world27PlayerControlObjectTemplate7releaseEv */
/* RECON: missing 33:53583 dice::hfe::world::ParachuteTemplate::queryImplementation */
/* RECON: missing 33:56948 dice::hfe::world::ParachuteTemplate::~ParachuteTemplate */
/* RECON: missing 33:60892 _ZThn8_N4dice3hfe5world27PlayerControlObjectTemplate6getRefEv */
/* RECON: missing 33:61628 dice::hfe::world::PlayerControlObjectTemplate::release */
/* RECON: missing 33:62268 _ZThn8_N4dice3hfe5world27PlayerControlObjectTemplate6addRefEv */
/* RECON: missing 33:67364 dice::hfe::world::ParachuteTemplate::getClassID */
