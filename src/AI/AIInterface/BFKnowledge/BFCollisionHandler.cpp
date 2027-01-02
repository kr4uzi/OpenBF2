/* RECON: partial 33:4170 */ #line 1 "AI/AIInterface/BFKnowledge/BFCollisionHandler.cpp"
 
#include <iostream>
#include "BFCollisionHandler.h"

#include "../../../Game/Objects/IObject.h"        

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../SingletonServer.h"    
#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"    
#include "../../AIDLL/AI/Main/AICollisionHandler.h"      
#include "IAIObject.h"
#include "IAIObjectPlugIn.h"                             
#include "WeaponTemplateManager.h"
#include "WeaponTemplate.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/IPlayer.h"
#include "../../../Game/Objects/Base/SimpleObjectTemplate.h"    
#include "../../../Game/Objects/ObjectLayoutAccess.h"           
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Core/Ids.h"                                  
#include "../../../Game/Objects/IObjectTemplateComponent.h"     
#include "../../../Game/Objects/Projectiles/GenericProjectile.h"    
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../AIDLL/AI/AIKnowledge/AIMineManager.h"                  
#include <string>

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

 
BFCollisionHandler::BFCollisionHandler()
/* RECON: different 33:27329 33:31325 */ {
     
    IAISettings* const settings =
        checkPointer(static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings));

     
    m_count = settings->getMaxNBots();

    if (m_count == -1)
    {
        m_projectiles = 0;
    }
    else
    {
        m_projectiles = checkPointer(new BotProjectile*[m_count]);

        for (int i = 0; i < m_count; ++i)
            m_projectiles[i] = checkPointer(new BotProjectile());
    }
}

IBFCollisionHandler::IBFCollisionHandler()
/* RECON: different 33:44083 33:50678 */ {
    if (!CommonSingletonServer::m_iBFCollisionHandler)
    {
         
        classManager->registerSimpleSingleton(std::string("IBFCollisionHandler"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

 
IBFCollisionHandler::~IBFCollisionHandler()
{
    if (CommonSingletonServer::m_iBFCollisionHandler == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IBFCollisionHandler"));
        BFSingletonServer::updateStaticMethods();
    }
}

 
 
BFCollisionHandler::BotProjectile::BotProjectile()
/* RECON: unverified */ {
    m_active = false;
    m_passed = false;
    m_prePoint.x = m_prePoint.y = m_prePoint.z = 0.0f;
    m_postPoint.x = m_postPoint.y = m_postPoint.z = 0.0f;
    m_startPoint.x = m_startPoint.y = m_startPoint.z = 0.0f;
    m_targetPoint.x = m_targetPoint.y = m_targetPoint.z = 0.0f;
}

 
 
 
 
 
#if !(DEDICATED && !defined(_MSC_VER))
static bool botProjectileShortOfTarget(const Vec3& start, const Vec3& position, float passDistanceSq)
/* RECON: unverified */ {
    const double dx = static_cast<double>(start.x) - position.x;
    const double dz = static_cast<double>(start.z) - position.z;
    return dx * dx + dz * dz < passDistanceSq;
}
#endif

 
 
 
 
BFCollisionHandler::~BFCollisionHandler()
{
    for (int i = 0; i < m_count; ++i)
        delete m_projectiles[i];
    delete m_projectiles;
}

 
 
 
 
void BFCollisionHandler::removeAllProjectiles()
/* RECON: different 33:61222 */ {
    for (int i = 0; i < m_count; ++i)
    {
        delete m_projectiles[i];
        m_projectiles[i] = checkPointer(new BotProjectile());
    }
}

namespace {

 
 
 
 
void reportPlacedMine(world::IObject* object, unsigned int objectId)
/* RECON: unverified */ {
    world::IProjectileDetonationComp* detonation = static_cast<world::IProjectileDetonationComp*>(
        object->queryComponent(world::IID_IProjectileDetonationComp,
                               world::IID_IProjectileDetonationComp));                     
    if (!detonation || !detonation->getShowMineIndicationIcon())                            
        return;
    detonation = static_cast<world::IProjectileDetonationComp*>(
        object->queryComponent(world::IID_IProjectileDetonationComp,
                               world::IID_IProjectileDetonationComp));                     
    IAIMineManager* const mines = static_cast<IAIMineManager*>(CommonSingletonServer::m_iAIMineManager);
    if (detonation->getRadiusTriggerType() == 2)                                            
    {
        mines->minePlaced(static_cast<IAIMineManager::MineType>(1), objectId,
                          object->getAbsoluteTransformation(), 9.0f);                       
        return;
    }
     
    world::IObjectTemplate* const objectTemplate =
        const_cast<world::IObjectTemplate*>(object->getTemplate());                        
    if (objectTemplate->queryComponent(world::IID_IProjectileDetonationCompTemplate)->getClassID()
        != world::CID_DefaultDetonationCompTemplate)
        return;
    mines->minePlaced(static_cast<IAIMineManager::MineType>(0), objectId,
                      object->getAbsoluteTransformation(), 7.5f);
}

 
 
inline world::GenericProjectile* asGenericProjectile(world::IProjectileObject* projectile)
/* RECON: unverified */ {
    return static_cast<world::GenericProjectile*>(projectile);
}

inline void copyVec3(Vec3& dst, const Vec3& src)
/* RECON: unverified */ {
    const float x = src.x;
    const float y = src.y;
    const float z = src.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}

inline IAIObject* aiObjectOf(world::IObject* object)
/* RECON: unverified */ {
    return static_cast<IAIObject*>(world::object_detail::LayoutAccess::aiObject(object));    
}

}  

 
 
 
 
 
 
 
 
void BFCollisionHandler::handleCollision(world::IObject* projectile, world::IObject* hitObject, const Vec3& at)
/* RECON: different 33:59247 */ {
    if (!hitObject)
    {
        world::IProjectileObject* const proj = projectile
            ? static_cast<world::IProjectileObject*>(projectile->queryInterface(world::IID_IProjectileObject))
            : 0;
        if (!proj)
            return;
        world::IPlayer* const player = asGenericProjectile(proj)->getPlayer();                  
        if (!player)
            return;
        world::IObject* const vehicle = player->getVehicle();                                   
        if (!vehicle || !aiObjectOf(vehicle))
            return;
        handleIndirectProjectileHit(0, 0, static_cast<world::IProjectileObject*>(0), projectile, -1);    
        return;
    }
    if (!projectile)
        return;

    world::IProjectileObject* const proj =
        static_cast<world::IProjectileObject*>(projectile->queryInterface(world::IID_IProjectileObject));
    world::IPlayer* const player = proj ? asGenericProjectile(proj)->getPlayer() : 0;
    world::IObject* const vehicle = player ? player->getVehicle() : 0;
    IAIObject* const shooter = vehicle ? aiObjectOf(vehicle) : 0;
    if (shooter)
    {
        int victimPlayerId = -1;
        IAIObject* const victim = aiObjectOf(world::getRootParent(hitObject));
        if (victim)
        {
            world::IPlayerControlObject* pco = 0;
            for (world::IObject* o = hitObject; o; o = o->getParent())
            {
                pco = static_cast<world::IPlayerControlObject*>(
                    o->queryInterface(world::IID_IPlayerControlObject));
                if (pco)
                    break;
            }
            world::IPlayer* const victimPlayer = pco ? pco->getOccupingPlayer() : 0;            
            if (victimPlayer)
            {
                victimPlayerId = victimPlayer->getId();                                         
                const Vec3& position = projectile->getAbsolutePosition();                       
                IAICollisionHandler* const ai =
                    checkPointer(static_cast<IAICollisionHandler*>(CommonSingletonServer::m_iAICollisionHandler));
                if (ai->victimUpdate(victimPlayerId, projectile->getObjectId(), position, victim, shooter))
                    static_cast<IAICollisionHandler*>(CommonSingletonServer::m_iAICollisionHandler)
                        ->shooterUpdate(asGenericProjectile(proj)->getPlayer()->getId(),
                                        projectile->getObjectId(), hitObject, victim, at);
            }
        }
        handleIndirectProjectileHit(player, shooter, proj, projectile, victimPlayerId);          
    }
    reportPlacedMine(projectile, projectile->getObjectId());
}

 
 
 
 
 
int BFCollisionHandler::handleProjectileTimeout(world::IProjectileObject* projectile, world::IObject* owner)
/* RECON: different 33:20109 */ {
    world::IPlayer* const player = projectile->getPlayer();
    if (player)
    {
        const int playerId = player->getId();
        const unsigned int objectId = owner->getObjectId();
        bool sticky = false;
        const world::IObjectTemplate* const objectTemplate = owner->getTemplate();
        if (objectTemplate && objectTemplate->getComponentFromClassID(world::CID_StickyCollisionCompTemplate))    
            sticky = true;
        const Vec3& position = owner->getAbsolutePosition();
        checkPointer(static_cast<IAICollisionHandler*>(CommonSingletonServer::m_iAICollisionHandler))
            ->handleProjectileTimeout(static_cast<int>(objectId), playerId, position, sticky);   
    }
    world::IProjectileDetonationComp* const detonation = static_cast<world::IProjectileDetonationComp*>(
        owner->queryComponent(world::IID_IProjectileDetonationComp, world::IID_IProjectileDetonationComp));
    if (detonation && detonation->getShowMineIndicationIcon())
        static_cast<IAIMineManager*>(CommonSingletonServer::m_iAIMineManager)->mineRemoved(owner->getObjectId());
}

 
 
 
 
 
 
void BFCollisionHandler::handleProjectileFire(world::IProjectileObject* projectile, world::IObject* object)
{
    if (!projectile)
        return;
    world::IPlayer* const player = projectile->getPlayer();
    if (!player)
        return;
    const Vec3 from = projectile->getStartPos();
    handleProjectileFire(from, projectile, object, player);
}

 
 
int BFCollisionHandler::handleProjectileFire(const Vec3& from, world::IProjectileObject*  ,
                                             world::IObject* object, world::IPlayer* player)
{
    world::IObject* const vehicle = player->getVehicle();                                       
    IAIObject* const shooter = vehicle ? aiObjectOf(vehicle) : 0;
    if (shooter)
    {
        world::IObject* const shooterObject = shooter->getObject();
        const int team = player->getTeam();
        const int playerId = player->getId();
        IAIObject* const root = aiObjectOf(world::getRootParent(shooterObject));
        const unsigned int objectId = object->getObjectId();
        const Mat4& transformation = object->getAbsoluteTransformation();
        static_cast<IAICollisionHandler*>(checkPointer(CommonSingletonServer::m_iAICollisionHandler))
            ->handleProjectileFire(from, object, transformation, static_cast<int>(objectId), root,
                                   playerId, team);
        if (IAIObjectArmament* const armament = shooter->getArmament())
            armament->setLastFiredWeapon();
    }
}

#if 0
void BFCollisionHandler::handleProjectileFire(world::IProjectileObject* projectile, world::IObject* object)
/* RECON: unverified */ {
    if (!projectile)
        return;
    world::IPlayer* const player = asGenericProjectile(projectile)->getPlayer();                
    if (!player)
        return;
    const Vec3 from = asGenericProjectile(projectile)->getStartPos();                           
    handleProjectileFire(from, projectile, object, player);                                     
}

 
 
 
 
 
 
 
 
 
#endif

int BFCollisionHandler::handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object,
                                                    world::IProjectileObject*  ,
                                                    world::IObject* weapon, int a)
{
    const Vec3& position = weapon->getAbsolutePosition();                                       
    return handleIndirectProjectileHit(player, object, static_cast<int>(weapon->getObjectId()),
                                       position, a);                                            
}


 
 
 
int BFCollisionHandler::handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, const Vec3& at, int a)
/* RECON: different 33:54571 */ {
    const int team = player->getTeam();                                                         
    return static_cast<IAICollisionHandler*>(checkPointer(CommonSingletonServer::m_iAICollisionHandler))
        ->handleIndirectProjectileHit(team, object, at, a);                                     
}

 
static int stub_18(int*) /* RECON: stub 33:54571 */ { int a[40]; a[0] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; }  
int BFCollisionHandler::handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, int a, const Vec3& at, int b)
{
    const int team = player->getTeam();                                                         
    return static_cast<IAICollisionHandler*>(checkPointer(CommonSingletonServer::m_iAICollisionHandler))
        ->handleIndirectProjectileHit(team, object, a, at, b);                                  
}

 
void BFCollisionHandler::handleProjectileDamage(world::IObject* target, float  , int type,
                                                unsigned int id, Vec3  )
/* RECON: different 33:29585 */ {
    if (id == static_cast<unsigned int>(-1))
        return;
    world::IObjectTemplate* const objectTemplate = world::objectTemplateManager->getTemplate(id);    
    if (!objectTemplate)
        return;
    world::SimpleObjectTemplate* const simple = static_cast<world::SimpleObjectTemplate*>(
        objectTemplate->queryImplementation(world::CID_SimpleObjectTemplate));                   
    if (!simple)
        return;
    WeaponTemplate* weapon;
    {
        const std::string aiTemplate(simple->m_aiTemplate);                                      
        weapon = WeaponTemplateManager::m_instance->getTemplate(aiTemplate);
    }
    if (!weapon)
        return;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(type);                  
    if (!player)
        return;
    world::IObject* const vehicle = player->getVehicle();                                        
    if (!vehicle)
        return;
    IAIObject* const shooter = static_cast<IAIObject*>(
        world::object_detail::LayoutAccess::aiObject(vehicle));                                  
    if (!shooter)
        return;
    IAIObjectArmament* const armament = shooter->getArmament();                                  
    if (!armament)
        return;
    IAIObject* const victim = static_cast<IAIObject*>(
        world::object_detail::LayoutAccess::aiObject(target));                                   
    if (!victim)
        return;
    IAIObjectPhysical* const physical = victim->getPhysical();                                   
    if (!physical)
        return;
    const int weaponIndex = armament->getWeaponIdFromActivationId(weapon->m_weaponActivate,     
                                                                  weapon->m_weaponFire);
    if (weaponIndex == -1)
        return;
    const int strength = weapon->m_strengths[physical->getStrType()];                           
    checkPointer(static_cast<IAICollisionHandler*>(CommonSingletonServer::m_iAICollisionHandler))
        ->handleProjectileDamage(shooter, victim, strength, weaponIndex);                        
}

 
 
void BFCollisionHandler::handleExplosionDamage(world::IObject* target, float amount, int type, // [CHOSEN, not recovered] parameter names and placement follow header
                                               unsigned int id, Vec3 at) // [CHOSEN, not recovered] parameter names follow the declaration
/* RECON: different 33:41500 */ {
    world::SimpleObjectTemplate* simple; // [CHOSEN, not recovered] local name follows projectile handler
    if (id != static_cast<unsigned int>(-1)) // [CHOSEN, not recovered] guard both template lookups
    { // [CHOSEN, not recovered] scope for valid template ID
        world::IObjectTemplate* const objectTemplate = world::objectTemplateManager->getTemplate(id); // [CHOSEN, not recovered] local name and const qualification
        if (objectTemplate) // [CHOSEN, not recovered] positive guard for implementation lookup
        { // [CHOSEN, not recovered] scope for implementation lookup
            simple = static_cast<world::SimpleObjectTemplate*>( // [CHOSEN, not recovered] assignment and cast form
                objectTemplate->queryImplementation(world::CID_SimpleObjectTemplate)); // [CHOSEN, not recovered] call through named template local
            if (simple) // [CHOSEN, not recovered] positive test before common return
                goto templateFound; // [CHOSEN, not recovered] model forward branch over return
        } // [CHOSEN, not recovered] scope for implementation lookup
    } // [CHOSEN, not recovered] scope for valid template ID
    return; // [CHOSEN, not recovered] single return for template failures

templateFound: // [CHOSEN, not recovered] label for successful template lookup
    WeaponTemplate* const weapon = WeaponTemplateManager::m_instance->getTemplate( // [CHOSEN, not recovered] local name and const qualification
        std::string(simple->m_aiTemplate)); // [CHOSEN, not recovered] pass copied string as temporary
    if (!weapon) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler

    world::IPlayer* const player = world::playerManager->getPlayerFromId(type); // [CHOSEN, not recovered] local name and const qualification
    if (!player) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    world::IObject* const vehicle = player->getVehicle(); // [CHOSEN, not recovered] local name and const qualification
    if (!vehicle) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    IAIObject* const shooter = static_cast<IAIObject*>( // [CHOSEN, not recovered] local name and cast form
        world::object_detail::LayoutAccess::aiObject(vehicle)); // [CHOSEN, not recovered] accessor follows projectile handler
    if (!shooter) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    IAIObjectArmament* const armament = shooter->getArmament(); // [CHOSEN, not recovered] local name and const qualification
    if (!armament) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    IAIObject* const victim = static_cast<IAIObject*>( // [CHOSEN, not recovered] local name and cast form
        world::object_detail::LayoutAccess::aiObject(target)); // [CHOSEN, not recovered] accessor follows projectile handler
    if (!victim) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    IAIObjectPhysical* const physical = victim->getPhysical(); // [CHOSEN, not recovered] local name and const qualification
    if (!physical) // [CHOSEN, not recovered] null test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    const int fire = weapon->m_weaponFire; // [CHOSEN, not recovered] name the first loaded input
    const int activation = weapon->m_weaponActivate; // [CHOSEN, not recovered] name the second loaded input
    const int weaponIndex = armament->getWeaponIdFromActivationId(activation, fire); // [CHOSEN, not recovered] local name and separate arguments
    if (weaponIndex == -1) // [CHOSEN, not recovered] equality test spelling follows sibling
        return; // [CHOSEN, not recovered] early return follows projectile handler
    const int strength = weapon->m_strengths[physical->getStrType()]; // [CHOSEN, not recovered] local name and subscript expression
    checkPointer(static_cast<IAICollisionHandler*>(CommonSingletonServer::m_iAICollisionHandler)) // [CHOSEN, not recovered] cast placement follows projectile handler
        ->handleProjectileDamage(shooter, victim, strength, weaponIndex); // [CHOSEN, not recovered] chained call follows projectile handler
}

 
 
 
 
int BFCollisionHandler::handleProjectileMiss(int playerId, world::IObject* object, int objectId, const Vec3& at)
/* RECON: different 33:39381 */ {
    if (world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId))        
    {
        world::IObject* const vehicle = player->getVehicle();                                   
        IAIObject* const shooter = vehicle ? aiObjectOf(vehicle) : 0;
        if (shooter)
            checkPointer(static_cast<IAICollisionHandler*>(CommonSingletonServer::m_iAICollisionHandler))
                ->handleProjectileMiss(shooter, playerId, objectId, at);                        
    }
    reportPlacedMine(object, static_cast<unsigned int>(objectId));
    return 0;
}

 
 
void BFCollisionHandler::reset()
{
    for (int id = 0; id < m_count; ++id)
        removeBotProjectile(id);
}

 
 
 
 
 
void BFCollisionHandler::updateBotProjectiles()
{
    Vec2 position2d;
    for (int id = 0; id < m_count; ++id)
    {
        BotProjectile* const record = m_projectiles[id];
        if (record->m_active && !record->m_passed)
        {
            const Vec3& position = record->m_object->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
            const float distance = distXZSqr(record->m_startPoint, position);
            record->m_maxHeight = record->m_maxHeight < position.y ? position.y : record->m_maxHeight;
            const bool shortOfTarget = record->m_passDistanceSq > distance;
#else
            const bool shortOfTarget =
                botProjectileShortOfTarget(record->m_startPoint, position, record->m_passDistanceSq);
            record->m_maxHeight = record->m_maxHeight < position.y ? position.y : record->m_maxHeight;
#endif
            if (shortOfTarget)
                copyVec3(record->m_prePoint, position);
            else
            {
                record->m_passed = true;
                copyVec3(record->m_postPoint, position);
            }
        }
    }
}

 
 
 
 
void BFCollisionHandler::addBotProjectile(int id, world::IObject* object, const Vec3& at)
{
    BotProjectile* const record = m_projectiles[id];
    record->m_active = true;
    record->m_passed = false;
    record->m_object = object;
    copyVec3(record->m_targetPoint, at);
    copyVec3(record->m_startPoint, object->getAbsolutePosition());
    copyVec3(record->m_prePoint, object->getAbsolutePosition());
    record->m_passDistanceSq = distXZSqr(record->m_startPoint, record->m_targetPoint);
    record->m_maxHeight = record->m_prePoint.y;
}

 
 
void BFCollisionHandler::removeBotProjectile(int id)
{
    m_projectiles[id]->m_active = false;
    m_projectiles[id]->m_passed = false;
}

 
bool BFCollisionHandler::botProjectilePassedPoint(int id) const
{
    return m_projectiles[id]->m_passed;
}

 
 
void BFCollisionHandler::botProjectilePrePostPoints(int id, Vec3& pre, Vec3& post)
{
    const float preX = m_projectiles[id]->m_prePoint.x;
    const float preY = m_projectiles[id]->m_prePoint.y;
    const float preZ = m_projectiles[id]->m_prePoint.z;
    pre.x = preX;
    pre.y = preY;
    pre.z = preZ;

    const float postX = m_projectiles[id]->m_postPoint.x;
    const float postY = m_projectiles[id]->m_postPoint.y;
    const float postZ = m_projectiles[id]->m_postPoint.z;
    post.x = postX;
    post.y = postY;
    post.z = postZ;
} 

 
const Vec3& BFCollisionHandler::botProjectilePrePoint(int id)
{
    return m_projectiles[id]->m_prePoint;
}

 
const Vec3& BFCollisionHandler::botProjectilePostPoint(int id)
{
    return m_projectiles[id]->m_postPoint;
}

 
const Vec3& BFCollisionHandler::botProjectileTargetPoint(int id)
{
    return m_projectiles[id]->m_targetPoint;
}

 
float BFCollisionHandler::botProjectileMaxHeight(int id)
{
    return m_projectiles[id]->m_maxHeight;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:4175 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
