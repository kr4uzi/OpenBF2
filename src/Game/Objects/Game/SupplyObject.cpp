/* RECON: partial 33:1644 */ #line 1 "Game/Objects/Game/SupplyObject.cpp"
 

#include "SupplyObject.h"
#include "AreaDistanceArithmetic.h"
#include "../../../Math/EventValueArithmetic.h"

#include <cfloat>
#include <cmath>
#include <map>
#include <vector>

#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"
#include "../../../Core/StringUtil.h"             
#include "../../IGameLogic.h"                     
#if !DEDICATED
#include "../../SingletonServer.h"
#endif
#include "SupplyDropManager.h"                    
#include "../../../Scene/Object/ObjectManager.h"  
                                                  
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Scene/Object/ObjectUtil.h"     
#include "../../../Scene/Object/PlayerManager.h"  
#include "../IControlPoint.h"
#include "../IPlayer.h"                           
#include "../IWeaponObject.h"
#include "../../IGame.h"                          
#include "../GameLogicComp/IArmorGLComp.h"        

#if !DEDICATED
#include "../../SingletonServer.h"
#endif

namespace dice {
namespace hfe {
namespace world {

 
 

 
SupplyObject::SupplyObject(const SupplyObjectTemplate* objectTemplate)
    : Bundle(objectTemplate)
/* RECON: unverified 33:29789 33:58212 */ {
    m_template = objectTemplate;                  
    m_team = objectTemplate->team;                
    m_suppliesLanded = false;                     

    if (gameLogic->isServer())
    {
        m_healStorage   = m_template->healStorageSize;     
        m_ammoStorage   = m_template->ammoStorageSize;     
        m_sharedStorage = m_template->sharedStorageSize;   
        Object::updateFlags(0x800, 0);
    }
}

 
 
SupplyObject::~SupplyObject() {}

 
 
 
 
 
 
void SupplyObject::init()
/* RECON: unverified 33:49797 */ {
    Bundle::init();
    objectManager->postMessage(this, static_cast<TemplateMessage>(29), 1.0f);
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(this);
#endif
}

 
void SupplyObject::disableCachedObject()
{
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->removeItem(2, this);
#endif
    SimpleObject::disableCachedObject();
}

 
 
void SupplyObject::enableCachedObject()
/* RECON: unverified 33:11943 */ {
    reset();
    Bundle::enableCachedObject();
    objectManager->postMessage(this, static_cast<TemplateMessage>(29), 1.0f);
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(this);
#endif
}

 
void SupplyObject::destroy(bool force)
/* RECON: unverified 33:27720 */ {
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->removeItem(2, this);
#endif
    objectManager->removeAllMessagesTo(this);
    SimpleObject::destroy(force);
}

 
 
 
void SupplyObject::reset()
{
    m_suppliesLanded = false;
    m_team          = m_template->team;
    m_healStorage   = m_template->healStorageSize;
    m_ammoStorage   = m_template->ammoStorageSize;
    m_sharedStorage = m_template->sharedStorageSize;
    updateFlags(0x800, 0);                        
}

 
 
void SupplyObject::initNetworkableComp()
/* RECON: different 33:10647 */ {
    if (m_template && !m_template->getNetworkableInfo().empty()
        && !setNetworkableComp(this, CID_SimpleObjectNetworkable))
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/SupplyObject.cpp", 72, __FUNCTION__)
            << formatString("Failed to create SimpleObjectNetworkable for SupplyObject");
    }
}

 
 
void SupplyObject::update(float dt)
/* RECON: different 33:38308 */ {
     
    IObjectComponent* armor = 0;
    for (IObject* object = this; object; object = object->m_parent)
    {
        armor = object->m_armorComponent;                      
        if (armor)
            break;
    }
    if (armor)
    {
#if !DEDICATED
         
        if (static_cast<IArmorGLComp*>(armor)->isDestroyed())
        {
            INametagManager* const nametags = SingletonServer::m_iNametagManager;
            if (nametags)
                nametags->removeItem(2, getRootParent(this));
        }
#else
        static_cast<IArmorGLComp*>(armor)->isDestroyed();
#endif
    }

     
    if (!gameLogic->isServer())
        return;

     
    if (m_template->teamFromClosestCP)                         
        m_team = updateTeamFromClosestCP();

     
     
     
    if (m_template->destroyWhenEmptyStorage)                   
    {
        if (hasHealAbility() || hasAmmoAbility())
        {
            bool healExhausted = true;
            if (hasHealAbility())
                healExhausted = hasEmptyHealStorage();

            const bool ammoExhausted = hasAmmoAbility() ? hasEmptyAmmoStorage() : true;

            if (ammoExhausted && healExhausted)
            {
                game->destroyObject(getRootParent(this));      
                return;
            }
        }
    }

     
    if (m_template->workOnSoldiers)                            
        workOnSoldiers();
    if (m_template->workOnVehicles)                            
        workOnVehicles();

    if (m_template->restoreSpeed > 0.0f)                       
    {
        const float slice = dt / 20.0f;
        m_healStorage += m_template->restoreSpeed * slice * m_template->healStorageSize;
        m_ammoStorage += slice * m_template->restoreSpeed * m_template->ammoStorageSize;
         
    }
}

 
 
void SupplyObject::workOnSoldiers()
/* RECON: unverified 33:40400 */ {
    const std::list<IPlayer*>& players = playerManager->getPlayers();    

    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        IPlayer* player = *it;

        if (!player->getIsAlive())                                       
            continue;

        IObject* soldier = player->getDefaultVehicle();                  
        if (!soldier)
            continue;

         
        if (soldier->getParent() && getRootParent(soldier) != getRootParent(this))
            continue;

        const int team = player->getTeam();                              
        if (team == m_team || m_team == 0)
            healAndReload(soldier);
    }
}

 
 
 
 
void SupplyObject::reloadAmmo(IObject* object)
/* RECON: different 33:22513 */ {
    IPlayerControlObject* playerControlObject = 0;
    for (IObject* current = object; current; current = current->getParent())
    {
        playerControlObject = static_cast<IPlayerControlObject*>(
            current->queryInterface(IID_IPlayerControlObject));
        if (playerControlObject)
            break;
    }
    if (!playerControlObject)
        return;

    std::map<int, IPlayerControlObject*>* const pcos = playerControlObject->getPcos();
    for (std::map<int, IPlayerControlObject*>::iterator pco = pcos->begin();
         pco != pcos->end(); ++pco)
    {
        IPlayerControlObject* const seat = pco->second;
        if (!seat)
            continue;

        IObject* const seatObject =
            static_cast<IObject*>(seat->queryInterface(IID_IObject));
        if (seatObject->getParent() && seat->isChildSoldierActive())
            continue;

        for (int bank = 0; bank <= 1; ++bank)
        {
            std::vector<IObject*>* const weapons =
                static_cast<std::vector<IObject*>*>(seat->getWeapons(bank));
            for (std::vector<IObject*>::iterator weaponIt = weapons->begin();
                 weaponIt != weapons->end(); ++weaponIt)
            {
                IObject* const weaponObject = *weaponIt;
                if (!weaponObject)
                    continue;

                IWeaponObject* const weapon = static_cast<IWeaponObject*>(
                    weaponObject->queryInterface(IID_IWeaponObject));
                if (!weapon || hasEmptyAmmoStorage())
                    continue;

                const float amount = m_template->refillAmmoSpeed / 5.0f;
                const float unused = weapon->reloadAmmoPercent(amount, false);
                SubtractAmmo(amount - unused);
            }
        }
    }
}

 
 
 
void SupplyObject::heal(IObject* object)
/* RECON: different 33:42407 */ {
#if DEDICATED && !defined(_MSC_VER)
    IGameLogic* const logic=gameLogic;  
#endif
    IArmorGLComp* const armor = static_cast<IArmorGLComp*>(object->getArmorComponent());
    if (!armor)
        return;

    armor->getHitPoints();                                       

    if (m_template->damageSpeed > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const Vec3& supplyPosition=getAbsolutePosition();  
        const Vec3& targetPosition=object->getAbsolutePosition();  
        const Vec3 direction=area_distance_arithmetic::direction(supplyPosition,targetPosition);
#else
        const Vec3& targetPosition = object->getAbsolutePosition();
        const Vec3& supplyPosition = getAbsolutePosition();

        Vec3 direction;
        direction.x = targetPosition.x - supplyPosition.x;
        direction.y = targetPosition.y - supplyPosition.y;
        direction.z = targetPosition.z - supplyPosition.z;

        const float lengthSquared = direction.x * direction.x
                                  + direction.y * direction.y
                                  + direction.z * direction.z;
        if (std::fabs(lengthSquared - 1.0f) >= FLT_EPSILON)
        {
            if (std::fabs(lengthSquared) >= FLT_EPSILON)
            {
                const float inverseLength = 1.0f / std::sqrt(lengthSquared);
                direction.x *= inverseLength;
                direction.y *= inverseLength;
                direction.z *= inverseLength;
            }
            else
            {
                direction.x = 0.0f;
                direction.y = 0.0f;
                direction.z = 0.0f;
            }
        }
#endif

        const Vec3 source = getAbsolutePosition();               
#if DEDICATED && !defined(_MSC_VER)
        const float damage=((float)((((m_template->damageSpeed))/((5)))));
        logic->giveDamage(object,damage,0,0,0,0,0,0,source,direction,12,false,true,false);
#else
        gameLogic->giveDamage(object, m_template->damageSpeed / 5.0f,
                              0, 0, 0, 0, 0, 0,
                              source, direction, 12, false, true, false);
#endif
    }

    if (hasHealAbility() && !hasEmptyHealStorage())
    {
#if DEDICATED && !defined(_MSC_VER)
        const float amount=((float)((((m_template->healSpeed))/((5)))));
        if (logic->heal(object,amount,0,73,24,0,false,false))
            SubtractHeal(((float)((((m_template->healSpeed))/((5))))));
#else
        const float amount = m_template->healSpeed / 5.0f;
        if (gameLogic->heal(object, amount, 0, 73, 24, 0, false, false))
            SubtractHeal(m_template->healSpeed / 5.0f);           
#endif
    }
}

 
 
 
void SupplyObject::workOnVehicles()
/* RECON: different 33:39041 */ {
    std::map<unsigned int, IObject*>* const objects = gameLogic->getPcoMap();

    for (std::map<unsigned int, IObject*>::iterator it = objects->begin();
         it != objects->end(); ++it)
    {
        IObject* const object = it->second;
        if (object->getParent())
            continue;

        IPlayerControlObject* playerControlObject = 0;
        for (IObject* current = object; current; current = current->getParent())
        {
            playerControlObject = static_cast<IPlayerControlObject*>(
                current->queryInterface(IID_IPlayerControlObject));
            if (playerControlObject)
                break;
        }

        const int team = playerControlObject->getTeam();          
        if ((team == m_team || m_team == 0)
            && object->getTemplate()->getClassID() != CID_SoldierTemplate
            && m_template->testVehicleType(object))
        {
            healAndReload(object);
        }
    }
}

 
 
void SupplyObject::healAndReload(IObject* object)
/* RECON: different 33:46467 */ {
    const Vec3& targetPosition = object->getAbsolutePosition();
    const Vec3& supplyPosition = getAbsolutePosition();
    const float dx = targetPosition.x - supplyPosition.x;
    const float dy = targetPosition.y - supplyPosition.y;
    const float dz = targetPosition.z - supplyPosition.z;
    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

    const SupplyObjectTemplate* const objectTemplate = m_template;
    const float objectRadius = object->getPhysicBoundingRadius();
    if (distance <= objectRadius + objectTemplate->radius)
    {
        reloadAmmo(object);
        heal(object);
    }
}

 
 
int SupplyObject::updateTeamFromClosestCP()
/* RECON: different 33:23272 */ {
    int team = 0;
    float closestDistance = 9999.0f;
    std::map<unsigned int, IObject*>* const points = gameLogic->getControlPointMap();

    for (std::map<unsigned int, IObject*>::iterator it = points->begin();
         it != points->end(); ++it)
    {
        IObject* const object = it->second;
        IControlPoint* const controlPoint = static_cast<IControlPoint*>(
            object->queryInterface(IID_IControlPoint));

#if DEDICATED && !defined(_MSC_VER)
         
        const Vec3& supplyPosition = getAbsolutePosition();
        const Vec3& controlPointPosition = object->getAbsolutePosition();
         
         
        const __typeof__(area_distance_arithmetic::distance(supplyPosition,controlPointPosition)) distance = area_distance_arithmetic::distance(supplyPosition,controlPointPosition);
        if ((((closestDistance))>(distance)))
        {
            closestDistance = ((float)(distance));
            team = controlPoint->getTeam();
        }
#else
        const Vec3& controlPointPosition = object->getAbsolutePosition();
        const Vec3& supplyPosition = getAbsolutePosition();
        const float dx = controlPointPosition.x - supplyPosition.x;
        const float dy = controlPointPosition.y - supplyPosition.y;
        const float dz = controlPointPosition.z - supplyPosition.z;
        const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

        if (closestDistance > distance)
        {
            closestDistance = distance;
            team = controlPoint->getTeam();
        }
#endif
    }
    return team;
}

void SupplyObject::handleMessage(TemplateMessage message, IPlayer*, bool)
/* RECON: different 33:64803 */ {
    if (message == static_cast<TemplateMessage>(29))
    {
        update(0.2f);
        objectManager->postMessage(this, static_cast<TemplateMessage>(29), 0.2f);
    }
}

 
 
bool SupplyObject::handleCollision(IObject* object, const Vec3& a, const Vec3& b, const Vec3& c,
                                   int d, int e, CollisionFaceInfo*, CollisionFaceInfo*)
/* RECON: different 33:56368 */ {
    if (gameLogic->isServer() && m_template->getHasMobilePhysics())
    {
        m_suppliesLanded = true;
        supplyDropManager->handleSuppliesLanding(this, object);
    }
    return Bundle::handleCollision(object, a, b, c, d, e, 0, 0);
}

 
 
 
 
void SupplyObject::setSuppliesLanded(bool landed)
/* RECON: different 33:50435 */ {
    if (gameLogic->isServer())
        return;

    if (landed && !m_suppliesLanded)
    {
        m_suppliesLanded = true;
        supplyDropManager->handleSuppliesLanding(this, 0);
    }
    else
    {
        m_suppliesLanded = landed;
    }
}

 
bool SupplyObject::getWorkOnVehicles() { return m_template->workOnVehicles; }
bool SupplyObject::getWorkOnSoldiers() { return m_template->workOnSoldiers; }
bool SupplyObject::hasHealAbility()    { return m_template->healSpeed > 0.0f; }
bool SupplyObject::hasAmmoAbility()    { return m_template->refillAmmoSpeed > 0.0f; }

 
 
 
 
bool SupplyObject::hasEmptyHealStorage()
/* RECON: different 33:20212 */ {
#if DEDICATED && !defined(_MSC_VER)
    return event_arithmetic::emptySupply(m_template->healStorageSize,
        m_template->healSpeed, m_healStorage, m_sharedStorage);
#else
    if (m_template->healStorageSize != -1.0f)
    {
        const float threshold = m_template->healSpeed / 5.0f;
        if (m_healStorage <= threshold)
            return m_sharedStorage <= threshold;
    }
    return false;
#endif
}

bool SupplyObject::hasEmptyAmmoStorage()
/* RECON: different 33:59945 */ {
#if DEDICATED && !defined(_MSC_VER)
    return event_arithmetic::emptySupply(m_template->ammoStorageSize,
        m_template->refillAmmoSpeed, m_ammoStorage, m_sharedStorage);
#else
    if (m_template->ammoStorageSize != -1.0f)
    {
        const float threshold = m_template->refillAmmoSpeed / 5.0f;
        if (m_ammoStorage <= threshold)
            return m_sharedStorage <= threshold;
    }
    return false;
#endif
}

 
 
void SupplyObject::SubtractHeal(float amount)
{
    if (m_ammoStorage > amount)                   
        m_ammoStorage -= amount;
    else
        m_sharedStorage -= amount;
}

void SupplyObject::SubtractAmmo(float amount)
{
    if (m_healStorage > amount)                   
        m_healStorage -= amount;
    else
        m_sharedStorage -= amount;
}

 
 
 
 
std::string SupplyObject::getArmorInfo()
{
    return formatString("%.1f/%.1f/%.1f team:%d",
                        m_healStorage, m_ammoStorage, m_sharedStorage, m_team);
}

}  
}  
}  
/* RECON: missing 33:15674 dice::hfe::world::SupplyObjectTemplate::~SupplyObjectTemplate */
/* RECON: missing 33:28796 _ZThn8_N4dice3hfe5world20SupplyObjectTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:35861 dice::hfe::world::SupplyObjectTemplate::~SupplyObjectTemplate */
/* RECON: missing 33:39668 dice::hfe::world::SupplyObjectTemplate::getClassID */
/* RECON: missing 33:46185 dice::hfe::world::SupplyObjectTemplate::createObject */
/* RECON: missing 33:66121 dice::hfe::world::SupplyObjectTemplate::queryImplementation */
