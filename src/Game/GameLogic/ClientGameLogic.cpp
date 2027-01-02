/* RECON: partial 33:755 */ #line 1 "Game/GameLogic/ClientGameLogic.cpp"
 
 
 
#include <iostream>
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

const std::string defaultSquadNames[] =
{
    "Unassigned", "Alpha", "Bravo", "Charlie", "Delta",
    "Echo", "Foxtrot", "Gamma", "Hotel", "India", "Juliet",
    "Kilo", "Lima", "Mike", "November", "Oscar", "Papa",
    "Quebec", "Romeo", "Sierra", "Tango", "Uniform", "Victor",
    "Whiskey", "Xray", "Yankee", "Zulu"
};

namespace world { extern IBase* materialManager; }          

namespace world {
const Vec3 zeroVec(0.0f, 0.0f, 0.0f);
}

namespace {

inline bool isInputMapped(const io::PlayerInput& input, io::PlayerInputMap index) // [CHOSEN, not recovered] invented helper, probably an Input member
/* RECON: unverified */ { // [CHOSEN, not recovered] invented helper body
    if ((input.mappingFlags >> index) & 1) // [CHOSEN, not recovered] return form guessed from listing
        return true; // [CHOSEN, not recovered] return form guessed from listing
    return false; // [CHOSEN, not recovered] return form guessed from listing
} // [CHOSEN, not recovered] invented helper body

inline bool isInputPressed(const io::PlayerInput& input, io::PlayerInputMap index) // [CHOSEN, not recovered] invented helper, probably an Input member
/* RECON: unverified */ { // [CHOSEN, not recovered] invented helper body
    if (isInputMapped(input, index)) // [CHOSEN, not recovered] calls the invented helper
        return input.inputs[index] > 0.5f; // [CHOSEN, not recovered] return form and threshold guessed
    return false; // [CHOSEN, not recovered] return form guessed from listing
} // [CHOSEN, not recovered] invented helper body



world::IArmorGLComp* findArmor(world::IObject* start)
/* RECON: unverified */ {
    for (world::IObject* o = start; o; o = o->getParent())
        if (world::IObjectComponent* c = o->getArmorComponent())
            return static_cast<world::IArmorGLComp*>(c);
    return 0;
}

 
 
void normaliseIfNeeded(Vec3& v)
/* RECON: unverified */ {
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
/* RECON: unverified */ {
    return static_cast<world::MaterialManager*>(world::materialManager);
}

 
 
void sendPlayerRequest(world::IPlayer* player, unsigned int eventId, void* payload, unsigned int payloadBits)
/* RECON: unverified */ {
    PostRemoteEvent* event = new PostRemoteEvent(static_cast<EventCategory>(6), eventId, false,
                                                 payload, payloadBits, 0.0f);        
    game->sendGameEvent(player->getId(), event);                                      
}

bool s_inReset = false;                                     

template <class T>
inline T& fieldAt(void* object, int offset)
/* RECON: unverified */ {
    return *reinterpret_cast<T*>(static_cast<char*>(object) + offset);
}

}  

 
 
 
ClientGameLogic::ClientGameLogic()
    : m_refCount(1)
    , m_vector1F0(0.0f, 0.0f, 0.0f)
    , m_vector1FC(0.0f, 0.0f, 0.0f)
    , m_pendingExitTick(0)
    , m_exitKeyDownTick(0)
    , m_lastExitClearedTick(0)
/* RECON: different 33:60813 33:62893 */ {
    fieldAt<bool>(this, 0x3a) = false;
    ClientGameLogic::reset();                               
}

 
 
ClientGameLogic::~ClientGameLogic()
{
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
bool ClientGameLogic::init()
{
    GameLogic::init();
    return true;
}
void ClientGameLogic::reset()
/* RECON: different 33:17221 */ {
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

 
 
void ClientGameLogic::suicide()
/* RECON: different 33:66196 */ {
    if (world::IPlayer* local = world::playerManager->getLocalHumanPlayer())    
        sendPlayerRequest(local, 12, 0, 0);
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

 

 
void ClientGameLogic::runNextLevel() {}

 
void ClientGameLogic::setNextLevel(int) {}

static int stub_22(int*) /* RECON: stub */ { int a[40]; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }  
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

 
 
 
bool ClientGameLogic::selectSpawnGroup(world::IPlayer* player, int spawnGroup)
/* RECON: different 33:66834 */ {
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
/* RECON: different 33:15842 */ {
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
/* RECON: different 33:29599 */ {
    if (!player)
        return false;
    int packed = (unlockLevel << 4) | (kit & 0xF);          
    sendPlayerRequest(player, 8, &packed, 4);
    return true;
}

 
void ClientGameLogic::playEffect(Vec3, const world::IObjectTemplate*, Vec3) /* RECON: different 33:37647 */ {}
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
/* RECON: different 33:14824 */ {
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
/* RECON: different 33:65956 */ {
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
/* RECON: different 33:59511 */ {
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
/* RECON: different 33:20069 */ {
    static const std::vector<world::IObject*> dummy;
    return dummy;
}
world::IObject* ClientGameLogic::spawnObject(const std::string&, Vec3, Vec3, int) { return 0; }
world::IObject* ClientGameLogic::spawnObject(const world::IObjectTemplate*, Vec3, Vec3, int) { return 0; }

 
void ClientGameLogic::checkPlayerTriggers(world::IPlayer* player, world::IObject* vehicle,
                                          io::PlayerInput input, bool flag)
/* RECON: different 33:23815 */ {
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
    {
        if (!wasSprinting)
            vehicle->handleMessage(static_cast<world::TemplateMessage>(42), player, flag);
        else
            vehicle->handleMessage(static_cast<world::TemplateMessage>(41), player, flag);
    }

    unsigned int fireMask = isInputPressed(input, io::PIFire) ? 1u : 0u; // [CHOSEN, not recovered] calls the invented helper
    if (isInputPressed(input, io::PIAltFire)) // [CHOSEN, not recovered] calls the invented helper
        fireMask |= 2u;
    if (isInputPressed(input, io::PIFlareFire)) // [CHOSEN, not recovered] calls the invented helper
        fireMask |= 4u;
    if (vehicle && fireMask)
        sendFireMessages(fireMask, player, vehicle, flag);

    selectWeapon(player, vehicle, input, flag);                           

    if (!flag)
    {
        if (isInputPressed(input, io::PIReload) && vehicle) // [CHOSEN, not recovered] calls the invented helper
            vehicle->handleMessage(static_cast<world::TemplateMessage>(10), player, flag);
    }

    if (isInputPressed(input, io::PIUse)) // [CHOSEN, not recovered] calls the invented helper
    {
        if (!m_exitKeyDownTick)
            m_exitKeyDownTick = WorldPref::getTickCount();
        if (player->getVehicle() != player->getDefaultVehicle())          
        {
            world::IPlayerControlObject* pco = static_cast<world::IPlayerControlObject*>(static_cast<IBase*>( // [CHOSEN, not recovered] cast through IBase for branch order
                player->getVehicle()->queryInterface(world::IID_IPlayerControlObject)));
            if (!pco || pco->isAllowedToExit())
            {
                if (m_exitKeyDownTick > m_lastExitClearedTick + 15.0f) // [CHOSEN, not recovered] float or double constant not visible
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

bool ClientGameLogic::giveDamage(world::IObject*, float, world::IPlayer*,
                                 std::list<WeakPtr<world::IPlayer> >*,
                                 world::IObject*, int, world::IObject*,
                                 world::IObject*, Vec3, Vec3, int, bool, bool, bool)
/* RECON: unverified */ {
    return false;
}

void ClientGameLogic::createObject(std::string)
{
}

 
void ClientGameLogic::handleEvent(EventCategory category, unsigned int id, EventNode* node, void* data)
{
    switch (category)
    {
    case static_cast<EventCategory>(1):
        switch (id)
        {
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 8:
            break;
        default:
            GameLogic::handleEvent(category, id, node, data);
            break;
        }
        break;
    case static_cast<EventCategory>(0):
        switch (id)
        {
        case 1:
            fieldAt<int>(this, 0x34) = *fieldAt<int*>(node, 0x20);
            break;
        case 14:
        {
            world::IObject* object = io::networkManager->getObject(*static_cast<unsigned short*>(data));
            if (object)
            {
                if (world::IObjectComponent* armor = object->getArmorComponent())
                    static_cast<world::IArmorGLComp*>(armor)->setSoldierIsRevived();
            }
            break;
        }
        case 6:
            reset();
            break;
        default:
            GameLogic::handleEvent(category, id, node, data);
            break;
        }
        break;
    default:
        GameLogic::handleEvent(category, id, node, data);
        break;
    }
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

TicketHistory& ClientGameLogic::getTicketHistory()
{
    return m_ticketHistory;
}

 
 

void ClientGameLogic::setTicketHistory(const TicketHistory& history)
/* RECON: different 33:28727 */ {
    m_ticketHistory.tickets = history.tickets;              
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

}  
}  
/* RECON: missing 33:11800 dice::hfe::GameLogic::getNextStateChangeAtTick */
/* RECON: missing 33:13854 dice::hfe::GameLogic::setSupplyDropNumSecsToLive */
/* RECON: missing 33:14660 dice::hfe::GameLogic::setDefaultLevel */
/* RECON: missing 33:16944 dice::hfe::GameLogic::setDebugMissiles */
/* RECON: missing 33:17829 dice::hfe::GameLogic::getGameStatus */
/* RECON: missing 33:18741 dice::hfe::GameLogic::getUAVActiveTime */
/* RECON: missing 33:21162 dice::hfe::GameLogic::getSupplyDropHeight */
/* RECON: missing 33:22707 dice::hfe::GameLogic::setHitIndicationThreshold */
/* RECON: missing 33:22779 dice::hfe::GameLogic::getBeforeSpawnCameraDirection */
/* RECON: missing 33:25694 dice::hfe::GameLogic::GetInvalidVehicleDropObjectList */
/* RECON: missing 33:25700 dice::hfe::GameLogic::setNextStateChangeAtTick */
/* RECON: missing 33:25750 dice::hfe::GameLogic::getDebugMissiles */
/* RECON: missing 33:27039 dice::hfe::GameLogic::setBeginRoundState */
/* RECON: missing 33:28006 dice::hfe::GameLogic::setNoVehiclesMode */
/* RECON: missing 33:28498 dice::hfe::GameLogic::getSatelliteScanActiveTime */
/* RECON: missing 33:29833 dice::hfe::GameLogic::getFeslEnvironment */
/* RECON: missing 33:31118 dice::hfe::GameLogic::getBeginRoundState */
/* RECON: missing 33:31253 dice::hfe::GameLogic::getUAVRadius */
/* RECON: missing 33:31456 dice::hfe::GameLogic::getSupplyDropNumSecsToLive */
/* RECON: missing 33:32796 dice::hfe::GameLogic::getDebugReplenish */
/* RECON: missing 33:33617 dice::hfe::GameLogic::setExtraUAVVehicleFlightHeight */
/* RECON: missing 33:33974 dice::hfe::GameLogic::getDropVehicleDeviationMinRadius */
/* RECON: missing 33:37081 dice::hfe::GameLogic::getExtraUAVVehicleFlightHeight */
/* RECON: missing 33:37231 dice::hfe::GameLogic::getTimeUntilRestartMap */
/* RECON: missing 33:37341 dice::hfe::GameLogic::setVehicleDropHeight */
/* RECON: missing 33:37451 dice::hfe::GameLogic::getSatelliteScanVisibleTime */
/* RECON: missing 33:37900 dice::hfe::GameLogic::triggerSpecialGameEvent */
/* RECON: missing 33:39232 dice::hfe::GameLogic::setDropVehicleDeviationRadius */
/* RECON: missing 33:39808 dice::hfe::GameLogic::getDefaultLevel */
/* RECON: missing 33:40100 dice::hfe::GameLogic::getHitIndicationThreshold */
/* RECON: missing 33:40179 dice::hfe::GameLogic::getVehicleDropHeight */
/* RECON: missing 33:42373 dice::hfe::GameLogic::getSatelliteScanReloadTime */
/* RECON: missing 33:43224 dice::hfe::GameLogic::isLevelLoaded */
/* RECON: missing 33:45058 dice::hfe::GameLogic::getGroundDecalObject */
/* RECON: missing 33:45703 dice::hfe::GameLogic::isLevelLoadedXP */
/* RECON: missing 33:48740 dice::hfe::GameLogic::stopPlayingVoMessages */
/* RECON: missing 33:50440 dice::hfe::GameLogic::getEndPreStoredNetID */
/* RECON: missing 33:50526 dice::hfe::GameLogic::setSupplyDropHeight */
/* RECON: missing 33:61411 dice::hfe::GameLogic::getDropVehicleDeviationRadius */
/* RECON: missing 33:62477 dice::hfe::GameLogic::setFeslEnvironment */
/* RECON: missing 33:64401 dice::hfe::GameLogic::setDebugReplenish */
/* RECON: missing 33:64898 dice::hfe::GameLogic::isVoipClientRunning */
/* RECON: missing 33:65732 dice::hfe::GameLogic::getBeforeSpawnCameraPosition */
/* RECON: missing 33:66038 dice::hfe::GameLogic::getStartPreStoredNetID */
/* RECON: missing 33:67356 dice::hfe::GameLogic::getUAVReloadTime */
/* RECON: missing 33:67471 dice::hfe::GameLogic::getNoVehiclesMode */
