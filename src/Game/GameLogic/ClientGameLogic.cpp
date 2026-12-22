#line 1 "Game/GameLogic/ClientGameLogic.cpp"
 
 
 

#include "ClientGameLogic.h"
#include "../Main/Game.h"                                   

#include <cfloat>
#include <cmath>
#include <vector>

#include "GameLogicCollision.h"                             
#include "GameLogicExplosion.h"                             
#include "../IGame.h"                                       
#include "../Common/GameEvent.h"                            
#include "../GameEvents/ToggleFreeCameraEvent.h"
#include "../Objects/IObject.h"                             
#include "../Objects/IPlayer.h"
#include "../Objects/IItemContainerObject.h"
#include "../Objects/GameLogicComp/IArmorGLComp.h"          
#include "../Objects/Projectiles/GenericProjectile.h"       
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    
#include "../../Scene/Object/PlayerManager.h"               
#include "../../Scene/Object/ObjectManager.h"               
#include "../../IO/Network/NetworkManager.h"                
#include "../../IO/Input/PlayerInput.h"
#include "../../Physics/MaterialManager.h"                  
#include "../../Core/System.h"                              
#include "../../Core/Ids.h"

namespace dice {
namespace hfe {

namespace world { extern IBase* materialManager; }          

namespace {

inline unsigned long long inputMask(const io::PlayerInput& input)
{
    return input.mappingFlags;                              
}

inline bool inputPressed(const io::PlayerInput& input, io::PlayerInputMap index)
{
    if (!(inputMask(input) & (1ULL << index)))
        return false;
    return input.inputs[index] > 0.5f;
}

 
 
world::IArmorGLComp* findArmor(world::IObject* start)
{
    for (world::IObject* o = start; o; o = o->getParent())
        if (world::IObjectComponent* c = o->getArmorComponent())
            return static_cast<world::IArmorGLComp*>(c);
    return 0;
}

 
 
void normaliseIfNeeded(Vec3& v)
{
    const float lenSq = v.z * v.z + v.y * v.y + v.x * v.x;
    if (fabsf(lenSq - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(lenSq) >= FLT_EPSILON)
        {
            const float inv = 1.0f / sqrtf(lenSq);
            v.x *= inv; v.y *= inv; v.z *= inv;
        }
        else
        {
            v.x = 0.0f; v.y = 0.0f; v.z = 0.0f;
        }
    }
}

inline world::MaterialManager* materials()
{
    return static_cast<world::MaterialManager*>(world::materialManager);
}

 
 
void sendPlayerRequest(world::IPlayer* player, unsigned int eventId, void* payload, unsigned int payloadBits)
{
    PostRemoteEvent* event = new PostRemoteEvent(static_cast<EventCategory>(6), eventId, false,
                                                 payload, payloadBits, 0.0f);        
    game->sendGameEvent(player->getId(), event);                                      
}

bool s_inReset = false;                                     

}  

 
 
 
ClientGameLogic::ClientGameLogic()
    : m_refCount(1)
    , m_dword1F0(0)
    , m_dword1F4(0)
    , m_dword1F8(0)
    , m_dword1FC(0)
    , m_dword200(0)
    , m_dword204(0)
    , m_pendingExitTick(0)
    , m_exitKeyDownTick(0)
    , m_lastExitClearedTick(0)
{
    m_isServer = false;                                     
    ClientGameLogic::reset();                               
}

 
 
ClientGameLogic::~ClientGameLogic()
{
}

 
void ClientGameLogic::addRef()  { ++m_refCount; }
int  ClientGameLogic::getRef()  { return m_refCount; }
int  ClientGameLogic::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0 && this)                                     
        delete this;                                        
    return r;
}
void* ClientGameLogic::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ClientGameLogic*>(this);
    if (iid == IID_IGameLogic)
        return static_cast<IGameLogic*>(const_cast<ClientGameLogic*>(this));
    return 0;
}

 
 
 
IBase* ClientGameLogic::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;
    ClientGameLogic* logic = new ClientGameLogic;           
    IBase* result = static_cast<IBase*>(logic->queryInterface(iid));    
    if (!result)
        logic->release();                                   
    return result;
}

 

 
bool ClientGameLogic::init()
{
    GameLogic::init();
    return true;
}

 
bool ClientGameLogic::close()
{
    return false;
}

 
 
void ClientGameLogic::update(float deltaTime)
{
    if (getGameStatus() == 1)
        WorldPref::incTickCount(1);
    GameLogic::update(deltaTime);
}

 
 
void ClientGameLogic::reset()
{
    if (s_inReset)
        return;
    s_inReset = true;
    m_gameStatus = 3;                                       
    GameLogic::reset();
    s_inReset = false;
}

 
void ClientGameLogic::restartDemoPlayback()
{
    destroyAllControlPoints();
    reset();                                                
    world::objectManager->destroyObjects();                 
    io::networkManager->regressNetworkableIds();
}


void ClientGameLogic::runNextLevel() {}
void ClientGameLogic::setNextLevel(int) {}

 

 
void ClientGameLogic::suicide()
{
    if (world::IPlayer* local = world::playerManager->getLocalHumanPlayer())    
        sendPlayerRequest(local, 12, 0, 0);
}

 
bool ClientGameLogic::killPlayer(world::IPlayer* player, bool a, bool b)
{
    if (player)
        player->setSpawnAtTick(0);                          
    return GameLogic::killPlayer(player, a, b);
}

 
bool ClientGameLogic::reSpawnPlayer(world::IPlayer*)
{
    return false;
}

 
 
 
bool ClientGameLogic::selectSpawnGroup(world::IPlayer* player, int spawnGroup)
{
    if (!player)
        return false;
#if !DEDICATED
     
    if (isLightmapRenderingNode())
        return true;
#endif
    sendPlayerRequest(player, 6, &spawnGroup, 4);
    return true;
}

 
bool ClientGameLogic::selectTeam(world::IPlayer* player, int team)
{
    if (!player)
        return false;
#if !DEDICATED
    if (isLightmapRenderingNode())
        return true;
#endif
    sendPlayerRequest(player, 7, &team, 4);
    return true;
}

bool ClientGameLogic::selectKitAndUnlockLevel(world::IPlayer* player, int kit, int unlockLevel)
{
    if (!player)
        return false;
    int packed = (unlockLevel << 4) | (kit & 0xF);          
    sendPlayerRequest(player, 8, &packed, 4);
    return true;
}

 
void  ClientGameLogic::setTicketState(unsigned int, int) {}
int   ClientGameLogic::getTicketState(unsigned int) { return 0; }
void  ClientGameLogic::setDefaultNumberOfTickets(unsigned int, unsigned int) {}
unsigned int ClientGameLogic::getDefaultNumberOfTickets(unsigned int) { return 0; }
void  ClientGameLogic::setDefaultNumberOfTicketsEx(unsigned int, unsigned int, unsigned int) {}
unsigned int ClientGameLogic::getDefaultNumberOfTicketsEx(unsigned int, unsigned int) { return 0; }
void  ClientGameLogic::setDefaultTimeToNextAIWave(float) {}
float ClientGameLogic::getDefaultTimeToNextAIWave() { return 0.0f; }
void  ClientGameLogic::setTicketLossAtEndPerMin(float) {}
float ClientGameLogic::getTicketLossAtEndPerMin() { return 0.0f; }
void  ClientGameLogic::setTicketLossPerMin(unsigned int, float) {}
float ClientGameLogic::getTicketLossPerMin(unsigned int) { return 0.0f; }

 
TicketHistory& ClientGameLogic::getTicketHistory()
{
    return m_ticketHistory;
}

void ClientGameLogic::setTicketHistory(const TicketHistory& history)
{
    m_ticketHistory.tickets = history.tickets;              
}

 

 
void ClientGameLogic::playEffect(Vec3, const world::IObjectTemplate*, Vec3) {}

bool ClientGameLogic::giveDamage(world::IObject*, float, world::IPlayer*,
                                 std::list<WeakPtr<world::IPlayer> >*,
                                 world::IObject*, int, world::IObject*,
                                 world::IObject*, Vec3, Vec3, int, bool, bool, bool)
{
    return false;
}

bool ClientGameLogic::giveDamage(world::IObject*, float, world::IPlayer*,
                                 std::list<WeakPtr<world::IPlayer> >*,
                                 int, world::IObject*, world::IObject*,
                                 Vec3, Vec3, int, bool, bool)
{
    return false;
}

 
void ClientGameLogic::handleExplosion(Vec3 position, float a, int b, float c, world::IPlayer* player,
                                      world::IArmorGLComp* armor, int d, world::IObject* e,
                                      world::IObject* f, float g, world::IObject* h,
                                      world::IObject* i, float j, bool k, bool l)
{
    world::GameLogicExplosion::clientHandleExplosion(position, a, b, c, player, armor, d, e, f, g, h, i, j, k, l);
}

 
 
 
void ClientGameLogic::handlePickup(world::IObject* item, world::IPlayer* player, world::IObject* container, bool)
{
    world::IItemContainerObject* c = 0;
    if (container)
        c = static_cast<world::IItemContainerObject*>(container->queryInterface(world::IID_IItemContainerObject));
    c->handlePickupOnItem(player, item);                    
}

void ClientGameLogic::handleDrop(world::IObject* item, world::IPlayer* player, world::IObject* container, bool)
{
    world::IItemContainerObject* c = 0;
    if (container)
        c = static_cast<world::IItemContainerObject*>(container->queryInterface(world::IID_IItemContainerObject));
    c->handleDropOnItem(player, item);                      
}

 
 

bool ClientGameLogic::handleCollisionForProjectile(world::IObject* projectile, world::IObject* hitObject,
                                                   const Vec3& velocity, const Vec3& normal,
                                                   const Vec3& collisionOffset, int materialA, int materialB,
                                                   world::CollisionFaceInfo*  ,
                                                   world::CollisionFaceInfo* faceB)
{
    Vec3 unitVelocity = velocity;
    normaliseIfNeeded(unitVelocity);
    const float speed = sqrtf(velocity.z * velocity.z + velocity.y * velocity.y + velocity.x * velocity.x);
    bool playImpact = (velocity.z * normal.z + velocity.y * normal.y + velocity.x * normal.x) < -0.5
                   || speed > 10.0;

    world::IObject* const root = world::getRootParent(projectile);
    world::IProjectileObject* proj = 0;
    if (root)
        proj = static_cast<world::IProjectileObject*>(root->queryInterface(world::IID_IProjectileObject));
    world::GenericProjectile* const gp = static_cast<world::GenericProjectile*>(proj);

    const unsigned int tick = WorldPref::getTickCount();
    if (tick - gp->getPlayedImpactEffectAtTick() <= 10u)                        
        playImpact = false;

    Vec3 contact;
    {
        const Vec3& rootPos = root->getAbsolutePosition();                       
        contact.x = collisionOffset.x + rootPos.x;
        contact.y = collisionOffset.y + rootPos.y;
        contact.z = collisionOffset.z + rootPos.z;
    }

    float ricochetFraction = 0.0f;
    int collisionType = gp->getDefaultCollisionType(materialB);                 
    if (!collisionType)
    {
        collisionType = world::GameLogicCollision::calculateCollisionType(normal, unitVelocity, materialA,
                                                                          materialB, ricochetFraction) ? 1 : 0;
    }
    if (collisionType)
    {
        if (collisionType == 1)
            gp->ricochet(collisionOffset, velocity, normal, ricochetFraction);   
    }
    else
    {
        gp->penetrate(hitObject, collisionOffset, materialA, materialB, 1.0f - ricochetFraction);    
    }
    if (playImpact)
    {
        gp->setPlayedImpactEffectAtTick(tick);                                  
        world::GameLogicCollision::doProjectileImpact(materialA, materialB,
                                                     static_cast<world::MaterialCollisionType>(collisionType),
                                                     contact, normal, unitVelocity,
                                                     proj, projectile, hitObject, 0, false, faceB);    
                                                      
    }
    return true;
}

 
bool ClientGameLogic::handleCollisionForReplenisher(bool, world::IObject* projectile, world::IObject* hitObject,
                                                    const Vec3& velocity, const Vec3& normal,
                                                    const Vec3& collisionOffset, int materialA, int materialB)
{
    Vec3 direction = velocity;
    normaliseIfNeeded(direction);

    world::IObject* const root = world::getRootParent(projectile);
    world::IProjectileObject* proj = 0;
    if (root)
        proj = static_cast<world::IProjectileObject*>(root->queryInterface(world::IID_IProjectileObject));
    world::GenericProjectile* const gp = static_cast<world::GenericProjectile*>(proj);

    Vec3 contact;
    {
        const Vec3& rootPos = root->getAbsolutePosition();
        contact.x = collisionOffset.x + rootPos.x;
        contact.y = collisionOffset.y + rootPos.y;
        contact.z = collisionOffset.z + rootPos.z;
    }
    const Vec3 zero( 0.0f, 0.0f, 0.0f );

    if (!hitObject)
    {
        doImpact(materialA, materialB, static_cast<world::MaterialCollisionType>(1), contact, normal, direction,
                 projectile, 0, 0, 0, zero, false);                             
        gp->ricochet(collisionOffset, velocity, normal, 0.0f);                  
        return true;
    }

    bool replenished = false;
    if (findArmor(hitObject))
    {
        if (root == world::getRootParent(hitObject))
            return false;                                                        
        const float amount = gp->getHealEffect(contact);                        
                                                                                
                                                                                
        if (amount > 0.0099999998f)
        {
            world::IArmorGLComp* const armor = findArmor(hitObject);            
            if (armor && armor->getHitPoints() > 0.001)                         
            {
                if (materials()->getDamageMod(materialA, materialB) * amount > 0.0f)    
                    replenished = true;
            }
        }
    }
    doImpact(materialA, materialB, static_cast<world::MaterialCollisionType>(replenished ? 0 : 1),
             contact, normal, direction, projectile, hitObject, 0, 0, zero, false);
    if (replenished)
    {
        gp->penetrate(hitObject, collisionOffset, materialA, materialB, 1.0f);   
        return true;
    }
    gp->ricochet(collisionOffset, velocity, normal, 0.0f);
    return true;
}

 
 
 
bool ClientGameLogic::handleCollisionForResurrecter(world::IObject* projectile, world::IObject* hitObject,
                                                    float, float, const Vec3& velocity, const Vec3& normal,
                                                    const Vec3& collisionOffset, int materialA, int materialB)
{
    Vec3 direction = velocity;
    normaliseIfNeeded(direction);

    world::IObject* const root = world::getRootParent(projectile);
    world::IProjectileObject* proj = 0;
    if (root)
        proj = static_cast<world::IProjectileObject*>(root->queryInterface(world::IID_IProjectileObject));
    world::GenericProjectile* const gp = static_cast<world::GenericProjectile*>(proj);

    Vec3 contact;
    {
        const Vec3& rootPos = root->getAbsolutePosition();
        contact.x = collisionOffset.x + rootPos.x;
        contact.y = collisionOffset.y + rootPos.y;
        contact.z = collisionOffset.z + rootPos.z;
    }
    const Vec3 zero( 0.0f, 0.0f, 0.0f );

    if (!hitObject)
    {
        doImpact(materialA, materialB, static_cast<world::MaterialCollisionType>(1), contact, normal, direction,
                 0, projectile, 0, 0, zero, false);                             
        gp->ricochet(collisionOffset, velocity, normal, 0.0f);
        return false;
    }

    bool revived = false;
    if (findArmor(hitObject))
    {
        if (root == world::getRootParent(hitObject))
            return false;
        Vec3 at = contact;
        const float amount = gp->getDamage(at);                                 
        if (amount > 0.0099999998f)
        {
            world::IArmorGLComp* const armor = findArmor(hitObject);
            if (armor && armor->getStatus() != 2)                               
            {
                if (materials()->getDamageMod(materialA, materialB) * amount > 0.0f)
                    revived = true;
            }
        }
    }
    doImpact(materialA, materialB, static_cast<world::MaterialCollisionType>(revived ? 0 : 1),
             contact, normal, direction, projectile, hitObject, 0, 0, zero, false);
    if (revived)
    {
        gp->penetrate(hitObject, collisionOffset, materialA, materialB, 1.0f);
        return false;
    }
    gp->ricochet(collisionOffset, velocity, normal, 0.0f);
    return false;
}

void ClientGameLogic::handleCollision(world::IObject*, world::IObject*, const Vec3&, const Vec3&, const Vec3&,
                                      int, int, world::CollisionFaceInfo*, world::CollisionFaceInfo*)
{
}

 
 
const std::vector<world::IObject*>& ClientGameLogic::spawnMultipleObjects(const world::IObjectTemplate*, int)
{
    static std::vector<world::IObject*> dummy;
    return dummy;
}


world::IObject* ClientGameLogic::spawnObject(const std::string&, Vec3, Vec3, int) { return 0; }
world::IObject* ClientGameLogic::spawnObject(const world::IObjectTemplate*, Vec3, Vec3, int) { return 0; }

 
 
void ClientGameLogic::checkPlayerTriggers(world::IPlayer* player, world::IObject* vehicle,
                                          io::PlayerInput input, bool flag)
{
    if (!player->getIsAlive() &&                                          
        player->getVehicle() != player->getFreeCamera())                  
        return;
    if (player->getOverheadCameraEnabled())                               
        return;

    const bool wasSprinting = player->getSprintState();                   
    const bool wantsSprint  = GameLogic::getIsSprintRequested(input, vehicle);    
    player->setSprintStateLastTick(player->getSprintState());             
    player->setSprintState(wantsSprint);                                  
    if (vehicle && player->getSprintState())                              
        vehicle->handleMessage(static_cast<world::TemplateMessage>(wasSprinting ? 41 : 42), player, flag);    

    unsigned int fireMask = 0;
    if (inputPressed(input, io::PIFire))      fireMask |= 1u;             
    if (inputPressed(input, io::PIAltFire))   fireMask |= 2u;             
    if (inputPressed(input, io::PIFlareFire)) fireMask |= 4u;             
    if (vehicle && fireMask)
        sendFireMessages(fireMask, player, vehicle, flag);

    selectWeapon(player, vehicle, input, flag);                           

    if (!flag)
    {
        if (inputPressed(input, io::PIReload) && vehicle)                 
            vehicle->handleMessage(static_cast<world::TemplateMessage>(10), player, flag);
    }

    if (inputPressed(input, io::PIUse))                                   
    {
        if (!m_exitKeyDownTick)
            m_exitKeyDownTick = WorldPref::getTickCount();
        if (player->getVehicle() != player->getDefaultVehicle())          
        {
            world::IObject* const current = player->getVehicle();
            world::IPlayerControlObject* const pco =
                static_cast<world::IPlayerControlObject*>(current->queryInterface(world::IID_IPlayerControlObject));
            if (!pco || pco->isAllowedToExit())                           
            {
                if (static_cast<double>(m_exitKeyDownTick) > m_lastExitClearedTick + 15.0)    
                    m_pendingExitTick = WorldPref::getTickCount();
            }
            else
            {
                game->failedExitVehicle(player->getId());                 
            }
        }
    }
    else if (m_exitKeyDownTick)
    {
        m_exitKeyDownTick = 0;
    }
}

 
bool ClientGameLogic::getHasPendingExit()
{
    return m_pendingExitTick + 60 > WorldPref::getTickCount();
}

void ClientGameLogic::clearPendingExit()
{
    m_pendingExitTick = 0;
    m_lastExitClearedTick = WorldPref::getTickCount();
}

void ClientGameLogic::createObject(std::string)
{
}

 
 
void ClientGameLogic::toggleLocalFreeCamera()
{
    world::IPlayer* const local = world::playerManager->getLocalHumanPlayer();    
    if (!local)
        return;
    local->toggleFreeCameraEnabled();                                     
    GameEvent* event = new ToggleFreeCameraEvent();                       
    game->sendGameEvent(local->getId(), event);                           
    world::IObject* const vehicle = local->getVehicle();                  
    const Mat4& transform = vehicle->getAbsoluteTransformation();         
    local->getFreeCamera()->setAbsoluteTransformation(transform);         
}

 
 
void ClientGameLogic::handleEvent(EventCategory category, unsigned int id, EventNode* node, void* data)
{
    if (category == static_cast<EventCategory>(0))
    {
        if (id == 6)
        {
            reset();                                                      
            return;
        }
        if (id <= 6)
        {
            if (id == 1)
            {
                m_gameStatus = *static_cast<int*>(data);                  
                return;
            }
            GameLogic::handleEvent(category, id, node, data);
            return;
        }
        if (id != 14)
        {
            GameLogic::handleEvent(category, id, node, data);
            return;
        }
        world::IObject* object = io::networkManager->getObject(*static_cast<unsigned short*>(data));
        if (object)
        {
            if (world::IObjectComponent* armor = object->getArmorComponent())           
                static_cast<world::IArmorGLComp*>(armor)->setSoldierIsRevived();        
        }
        return;
    }
    if (category == static_cast<EventCategory>(1))
    {
        if (id == 6 || id == 8 || (id >= 1 && id <= 4))
            return;                                                       
        GameLogic::handleEvent(category, id, node, data);
        return;
    }
    GameLogic::handleEvent(category, id, node, data);
}

}  
}  
