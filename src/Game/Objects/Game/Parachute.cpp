/* RECON: partial 33:1418 */ #line 1 "Game/Objects/Game/Parachute.cpp"
 

#include "Parachute.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Physics/SoldierContactArithmetic.h"
#include "ExitArithmetic.h"

#include <cmath>
#include <iostream>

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

static Vec3 zeroVec(0.0f, 0.0f, 0.0f);

static Vec3 debugMeshMaterialColors[10] = {
    Vec3(0.66f, 0.66f, 0.185f),
    Vec3(0.185f, 0.66f, 0.185f),
    Vec3(0.185f, 0.185f, 0.66f),
    Vec3(0.185f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.185f),
    Vec3(0.66f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.66f),
    Vec3(0.185f, 0.185f, 0.185f),
    Vec3(1.0f, 1.0f, 1.0f),
    Vec3(0.0f, 0.0f, 0.0f)
};

const float& g_startLandingHeight = 8.0f;
const float& g_collapseTime = 0.05f;
const float& g_collapseTimeWater = 0.05f;
const float& g_minAngleToCollapse = 0.3f;
int* g_debugParachuteMode = Vars::getInt("parachute-debug", 0);

 
 
void reenablePhysicsOnSoldier(IObject* object);

namespace {

 
 
 
 
 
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

inline IPlayer* occupantOf(int* block)
/* RECON: unverified */ {
    return block ? reinterpret_cast<WeakPtr<IPlayer>::Ctrl*>(block)->target : 0;
}

inline float dotProduct(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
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
    if (*g_debugParachuteMode == 1)
        turnPhysicsOff(this, true);
}

 
void Parachute::disableCachedObject()
{
    reset();
    PlayerControlObject::disableCachedObject();
}

 
void Parachute::enableCachedObject()
{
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
{
    if (!game->queryInterface(IID_IGameServer))
        return;

    if (occupantOf(m_occupyingPlayer))
        game->exitVehicle(occupantOf(m_occupyingPlayer), true, true);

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
        *g_debugParachuteMode != 1 &&
        other &&
        dotProduct(Vec3(0.0f, 1.0f, 0.0f), normal) > g_minAngleToCollapse)
    {
        bool hasRootPhysics = false;
        bool rootIsMoving = false;
        bool hasFlag8 = false;

        if (other && (other->getFlags() & 8u))
        {
            hasFlag8 = true;

            if (L::physicsNode(getRootParent(other)))
            {
                hasRootPhysics = true;
                float length = 0.0f;
                IPhysicsNode* const rootNode = static_cast<IPhysicsNode*>(
                    L::physicsNode(getRootParent(other)));
                if (rootNode)
                {
                    const Vec3& rootSpeed = rootNode->getPositionalSpeed();
                    length = std::sqrt(rootSpeed.x * rootSpeed.x +
                                       rootSpeed.y * rootSpeed.y +
                                       rootSpeed.z * rootSpeed.z);
                }
                rootIsMoving = length > 1.0f;
            }
        }

        if (!hasFlag8 || (hasRootPhysics && !rootIsMoving))
        {
            Material* const material =
                static_cast<MaterialManager*>(materialManager)->getMaterialPtr(
                    static_cast<unsigned int>(materialId));
            if (material && material->getHasWaterPhysics() == true)
                m_disableTimer = g_collapseTimeWater;
            else
                m_disableTimer = g_collapseTime;
        }
    }

    return PlayerControlObject::handleCollision(other, position, normal, speed,
                                                 collisionType, materialId, ownFace, otherFace);
}

 
 
void Parachute::handleMessage(TemplateMessage message, IPlayer* player, bool remote)
{
    if (message == static_cast<TemplateMessage>(32))
    {
        updateAnimationState();
        objectManager->postMessage(this, static_cast<TemplateMessage>(32), 0.33333334f);
    }
    else if (message == static_cast<TemplateMessage>(33))
    {
        detachSoldier();
        game->destroyObject(this);
        return;
    }

    PlayerControlObject::handleMessage(message, player, remote);
}

 
 
static inline void setRow(float* row, float x, float y, float z, float w) // [CHOSEN, not recovered] Mat4 lacks a row setter
/* RECON: unverified */ { // [CHOSEN, not recovered] local row setter body
    row[0] = x; // [CHOSEN, not recovered] write row through float pointer
    row[1] = y; // [CHOSEN, not recovered] write row through float pointer
    row[2] = z; // [CHOSEN, not recovered] write row through float pointer
    row[3] = w; // [CHOSEN, not recovered] write row through float pointer
} // [CHOSEN, not recovered] end local row setter

static inline void clearRows(Mat4& matrix) // [CHOSEN, not recovered] Mat4 lacks row initialization
/* RECON: unverified */ { // [CHOSEN, not recovered] local row initialization body
    float* row = matrix.m; // [CHOSEN, not recovered] advance through matrix by row
    for (int i = 4; i--; row += 4) // [CHOSEN, not recovered] countdown loop over four rows
        setRow(row, 0.0f, 0.0f, 0.0f, 0.0f); // [CHOSEN, not recovered] emulate default row construction
} // [CHOSEN, not recovered] end local row initialization

static inline void copyMatrix(Mat4& matrix, const Mat4& source) // [CHOSEN, not recovered] Mat4 lacks row copy constructor
/* RECON: unverified */ { // [CHOSEN, not recovered] local matrix copy body
    clearRows(matrix); // [CHOSEN, not recovered] initialize rows before copying
    const float* m = source.m; // [CHOSEN, not recovered] read matrix through float pointer
    setRow(matrix.m, m[0], m[1], m[2], m[3]); // [CHOSEN, not recovered] copy four values together
    setRow(matrix.m + 4, m[4], m[5], m[6], m[7]); // [CHOSEN, not recovered] copy four values together
    setRow(matrix.m + 8, m[8], m[9], m[10], m[11]); // [CHOSEN, not recovered] copy four values together
    setRow(matrix.m + 12, m[12], m[13], m[14], m[15]); // [CHOSEN, not recovered] copy four values together
} // [CHOSEN, not recovered] end local matrix copy

bool Parachute::enter(IPlayer* player)
{
    if (!PlayerControlObject::enter(player))
        return false;

    setTeam(player->getTeam());

    float zDegrees; // [CHOSEN, not recovered] local name follows rotation declaration
    float xDegrees; // [CHOSEN, not recovered] local name follows rotation declaration
    float yDegrees; // [CHOSEN, not recovered] local name follows rotation declaration
    getRotationZXY(getAbsoluteTransformation(), zDegrees, xDegrees, yDegrees);
    const Vec3 rotation(-yDegrees, -xDegrees, -zDegrees); // [CHOSEN, not recovered] group three negations in Vec3

    Mat4 transform; // [CHOSEN, not recovered] separate matrix and row initialization
    copyMatrix(transform, Mat4::getIdentity()); // [CHOSEN, not recovered] emulate row copying constructor
    const Vec3& absolutePosition = getAbsolutePosition(); // [CHOSEN, not recovered] name position reference for translation
    reinterpret_cast<Vec3*>(transform.m + 12)->set(&absolutePosition.x); // [CHOSEN, not recovered] mirror Mat4 translation accessor

    const float yawDegrees = rotation.x; // [CHOSEN, not recovered] save yaw before initializing matrix
    Mat4 yaw; // [CHOSEN, not recovered] separate matrix and row initialization
    clearRows(yaw); // [CHOSEN, not recovered] emulate default matrix construction
    yaw.m[0] = yaw.m[5] = yaw.m[10] = yaw.m[15] = 1.0f; // [CHOSEN, not recovered] chained assignment for descending diagonal stores
    setRotateYDeg(yaw, yawDegrees); // [CHOSEN, not recovered] pass saved yaw angle
    Mat4 beforeYaw; // [CHOSEN, not recovered] name matrix copy before rotation
    copyMatrix(beforeYaw, transform); // [CHOSEN, not recovered] emulate row copying constructor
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
        const Vec3& position = getAbsolutePosition();
        const Vec3 p(position.x, position.y, position.z);
        const float clearance = p.y - static_cast<IHeightmapCluster*>(heightmapCluster)
                                            ->getHeightInWorldCoords(p.x, p.z);
        if (m_disableTimer > 0.0f)
            setTriggerMessage(4);
        else if (clearance < g_startLandingHeight)
            setTriggerMessage(2);
        else
            setTriggerMessage(1);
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
