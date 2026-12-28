/* RECON: partial 33:1644 */ #line 1 "Game/Objects/Game/SupplyObject.cpp"
 
#include <iostream>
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
{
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
{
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
{
    reset();
    Bundle::enableCachedObject();
    objectManager->postMessage(this, static_cast<TemplateMessage>(29), 1.0f);
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(this);
#endif
}

 
void SupplyObject::destroy(bool force)
{
#if !DEDICATED
     
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->removeItem(2, this);
#endif
    objectManager->removeAllMessagesTo(this);
    SimpleObject::destroy(force);
}

 
 
static int stub_6(int*) /* RECON: stub 33:49797 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
void SupplyObject::initNetworkableComp()
{
    if (!getTemplate() || getTemplate()->getNetworkableInfo().empty())
        return;

    if (!setNetworkableComp(this, CID_SimpleObjectNetworkable))
    {
        const std::string message =
            formatString("Failed to create SimpleObjectNetworkable for SupplyObject");
        Debug(DEBUGTYPE_6, "Game/Objects/Game/SupplyObject.cpp", 72) << message;
    }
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

 
 
static inline IObjectComponent* findSupplyArmor(IObject* object)
/* RECON: unverified */ {
    while (object)
    {
        IObjectComponent* armor = object->getArmorComponent();
        if (armor)
            return armor;
        object = object->getParent();
    }
    return 0;
}

void SupplyObject::update(float dt)
/* RECON: different 33:38308 */ {
    IObjectComponent* armor = findSupplyArmor(this);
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
            bool exhausted = true;
            if (hasHealAbility())
                exhausted = hasEmptyHealStorage();

            if (hasAmmoAbility())
                exhausted &= hasEmptyAmmoStorage();

            if (exhausted)
            {
                game->destroyObject(getRootParent(this));      
                return;
            }
        }
    }

     
    if (m_template->workOnSoldiers == 1)
        workOnSoldiers();
    if (m_template->workOnVehicles == 1)
        workOnVehicles();

    if (m_template->restoreSpeed > 0.0f)                       
    {
        const float slice = dt / 20.0f;
        m_healStorage += m_template->restoreSpeed * slice * m_template->healStorageSize;
        m_ammoStorage += slice * m_template->restoreSpeed * m_template->ammoStorageSize;
         
    }
}

 
 
static inline IPlayerControlObject* findSupplyPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    while (object)
    {
        IPlayerControlObject* playerControlObject =
            static_cast<IPlayerControlObject*>(
                object->queryInterface(IID_IPlayerControlObject));
        if (playerControlObject)
            return playerControlObject;
        object = object->getParent();
    }
    return 0;
}

void SupplyObject::reloadAmmo(IObject* object)
/* RECON: different 33:22513 */ {
    IPlayerControlObject* playerControlObject =
        findSupplyPlayerControlObject(object);
    if (!playerControlObject)
        return;

    std::map<int, IPlayerControlObject*>* const pcos = playerControlObject->getPcos();
    std::map<int, IPlayerControlObject*>::iterator pco;
    for (pco = pcos->begin(); pco != pcos->end(); ++pco)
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
            std::vector<IObject*>::iterator weaponIt;
            for (weaponIt = weapons->begin();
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

 
 
 
static int stub_10(int*) /* RECON: stub 33:42407 */ { int a[40]; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
void SupplyObject::workOnSoldiers()
{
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

 
 
 
bool SupplyObject::getWorkOnVehicles() { return m_template->workOnVehicles; }

 
 
bool SupplyObject::getWorkOnSoldiers() { return m_template->workOnSoldiers; }

 
 
void SupplyObject::workOnVehicles()
/* RECON: different 33:39041 */ {
    std::map<unsigned int, IObject*>* const objects = gameLogic->getPcoMap();

    std::map<unsigned int, IObject*>::iterator it;
    for (it = objects->begin(); it != objects->end(); ++it)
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
    const Vec3& supplyPosition = getAbsolutePosition();
    const Vec3& targetPosition = object->getAbsolutePosition();
    Vec3 difference;
    const Vec3 supply(supplyPosition.x, supplyPosition.y, supplyPosition.z);
    const Vec3 target(targetPosition.x, targetPosition.y, targetPosition.z);
    difference.x = target.x - supply.x;
    difference.y = target.y - supply.y;
    difference.z = target.z - supply.z;
    const float distance = std::sqrt(difference.z * difference.z
                                   + (difference.y * difference.y
                                   + difference.x * difference.x));

    const SupplyObjectTemplate* const objectTemplate = m_template;
    const float objectRadius = object->getPhysicBoundingRadius();
    if (distance > objectRadius + objectTemplate->radius)
        return;

    reloadAmmo(object);
    heal(object);
}

 
static int stub_16(int*) /* RECON: stub 33:46467 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_16(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_16(a); } return x+y+z; }  
void SupplyObject::handleMessage(TemplateMessage message, IPlayer*, bool)
{
    if (message == static_cast<TemplateMessage>(29))
    {
        update(0.2f);
        objectManager->postMessage(this, static_cast<TemplateMessage>(29), 0.2f);
    }
}

 
 
 
 
bool SupplyObject::hasHealAbility()    { return m_template->healSpeed > 0.0f; }

 
bool SupplyObject::hasAmmoAbility()    { return m_template->refillAmmoSpeed > 0.0f; }
int SupplyObject::updateTeamFromClosestCP()
/* RECON: different 33:23272 */ {
    int team = 0;
    float closestDistance = 9999.0f;
    std::map<unsigned int, IObject*>* const points = gameLogic->getControlPointMap();

    std::map<unsigned int, IObject*>::iterator it;
    for (it = points->begin(); it != points->end(); ++it)
    {
        IControlPoint* const controlPoint = static_cast<IControlPoint*>(
            it->second->queryInterface(IID_IControlPoint));

        const Vec3& supplyPosition = getAbsolutePosition();
        const Vec3& controlPointPosition = it->second->getAbsolutePosition();
        Vec3 delta;
        const Vec3 supply = supplyPosition;
        const Vec3 point = controlPointPosition;
        delta.x = point.x - supply.x;
        delta.y = point.y - supply.y;
        delta.z = point.z - supply.z;
        const float distance = std::sqrt(delta.x * delta.x
                                       + delta.y * delta.y
                                       + delta.z * delta.z);

        if (closestDistance > distance)
        {
            closestDistance = distance;
            team = controlPoint->getTeam();
        }
    }
    return team;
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
