/* RECON: partial 33:1630 */ #line 1 "Game/Objects/Game/supplydepot.cpp"
 
#include <iostream>
#include "SupplyDepot.h"
#include "AreaDistanceArithmetic.h"
#include "../ObjectTickArithmetic.h"
#include "../ActiveObjectArithmetic.h"
#include "../../../Core/Ids.h"
#include "../../../Core/System.h"
#include "../../../IO/Stream/IStream.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../GameLogicComp/IArmorGLComp.h"
#include "../IPlayer.h"
#include "../IWeaponObject.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include <cmath>
#include <cstdlib>
#include <sstream>
#include "../../../Platform/MsvcRand.h"   

namespace dice { namespace hfe { namespace world {
namespace {
IPlayerControlObject* depotPco(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject));
        if (pco) return pco;
    }
    return 0;
}
IArmorGLComp* depotArmor(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IArmorGLComp* armor = static_cast<IArmorGLComp*>(object->getArmorComponent());
        if (armor) return armor;
    }
    return 0;
}
}

SupplyDepot::SupplyDepot(const SupplyDepotTemplate* objectTemplate)
    : SimpleObject(objectTemplate), m_depotTemplate(objectTemplate), m_team(objectTemplate->m_team)
{
    m_ammo = m_depotTemplate->m_initialAmmo;
    m_ammoToGive.resize(m_ammo.size());
    m_ammoTime.resize(m_ammo.size());
    for (std::size_t i = 0; i < m_ammo.size(); ++i) m_ammoTime[i] = 0.0f;
    m_health = m_depotTemplate->m_initialHealth;
    m_repair = m_depotTemplate->m_initialRepair;
    for (std::size_t i = 0; i < m_repair.size(); ++i)
    {
        IObjectTemplate* vehicle = objectTemplateManager->getTemplate(m_depotTemplate->m_vehicleNames[i]);
        if (vehicle)
            m_vehicleIds.push_back(vehicle->getId());
        else
            m_vehicleIds.push_back(static_cast<unsigned int>(-1));
    }
    m_hasHeal = objectTemplate->m_healRate != 0.0f;
    m_hasRepair = m_repair.size() != 0;
    if (game->queryInterface(IID_IGameServer))
    {
        m_lastUpdate = static_cast<float>(bf2crt::rand() % 30) / 30.0f;
        Object::updateFlags(0x800, 2);
    }
}
SupplyDepot::~SupplyDepot() {}
void SupplyDepot::destroy(bool force)
{
    objectManager->removeAllMessagesTo(this);
    gameLogic->removeSupplyDepot(this);
    SimpleObject::destroy(force);
}
void SupplyDepot::init()
{
    SimpleObject::init();
    m_createdOnLoad = true;
    gameLogic->addSupplyDepot(this);
}
void SupplyDepot::healSoldier(IObject*) {}
void SupplyDepot::handleMessage(TemplateMessage, IPlayer*, bool) {}
SupplyDepotTemplate::SupplyDepotTemplate()
    : m_radius(2.0f), m_team(0), m_workOnVehicles(false), m_workOnSoldiers(true),
      m_healRate(0.5f), m_initialHealth(-1.0f),
       
       
       
      m_healthRegeneration(0.25f), m_updateInterval(0.5f)
{
    m_inverseHealRate = 2.0f;
}
void SupplyDepotTemplate::addAmmoType(int type, int amount, float rate, float regeneration)
{
    m_ammoTypes.push_back(type);
    m_initialAmmo.push_back(static_cast<float>(amount));
    m_maxAmmo.push_back(static_cast<float>(amount));
    m_ammoRate.push_back(rate);
    m_inverseAmmoRate.push_back(1.0f / rate);
    m_ammoRegeneration.push_back(regeneration);
}
void SupplyDepotTemplate::addVehicleType(std::string name, int amount, float rate, float regeneration)
{
    m_vehicleNames.push_back(name);
    m_initialRepair.push_back(static_cast<float>(amount));
    m_maxRepair.push_back(static_cast<float>(amount));
    m_repairRate.push_back(rate);
    m_inverseRepairRate.push_back(1.0f / rate);
    m_repairRegeneration.push_back(regeneration);
}
void SupplyDepotTemplate::setHealth(int amount, float rate, float regeneration)
{
    m_healRate = rate;
    m_inverseHealRate = 1.0f / rate;
    m_initialHealth = static_cast<float>(amount);
    m_maxHealth = static_cast<float>(amount);
    m_healthRegeneration = regeneration;
}

bool SupplyDepotTemplate::hasAmmoType(int type)
{
    for (std::size_t i = 0; i < m_ammoTypes.size(); ++i)
        if (m_ammoTypes[i] == type) return true;
    return false;
}
bool SupplyDepotTemplate::makeScript(io::IStream* stream)
{
    if (!SimpleObjectTemplate::makeScript(stream)) return false;
    std::ostringstream script;
    if (m_radius != 2.0f) script << "ObjectTemplate.radius " << m_radius << std::endl;
    if (m_team) script << "ObjectTemplate.team " << m_team << std::endl;
    if (!m_workOnSoldiers) script << "ObjectTemplate.workOnSoldiers " << m_workOnSoldiers << std::endl;
    if (m_workOnVehicles) script << "ObjectTemplate.workOnVehicles " << m_workOnVehicles << std::endl;
    for (std::size_t i = 0; i < m_ammoTypes.size(); ++i)
        script << "ObjectTemplate.addAmmoType " << m_ammoTypes[i] << " " << m_initialAmmo[i]
               << " " << m_ammoRate[i] << " " << m_ammoRegeneration[i] << std::endl;
    for (std::size_t i = 0; i < m_vehicleNames.size(); ++i)
        script << "ObjectTemplate.addVehicleType " << m_vehicleNames[i] << " " << m_initialRepair[i]
               << " " << m_repairRate[i] << " " << m_repairRegeneration[i] << std::endl;
    script << "ObjectTemplate.setHealth " << m_initialHealth << " " << m_healRate
           << " " << m_healthRegeneration << std::endl;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}
SupplyDepotTemplate::~SupplyDepotTemplate() /* RECON: different 33:27614 33:33863 */ {}
unsigned int SupplyDepotTemplate::getClassID() const { return CID_SupplyDepotTemplate; }
 
IObject* SupplyDepotTemplate::createObject() const { return new SupplyDepot(this); }
void* SupplyDepotTemplate::queryImplementation(unsigned int cid)
{
    if (cid == CID_SupplyDepotTemplate) return this;
    if (cid == CID_SimpleObjectTemplate) return this;
    if (cid == CID_ObjectTemplate) return this;
    return 0;
}
void SupplyDepot::handleUpdate(float, unsigned int)
{
#if defined(_MSC_VER)
     
     
    const double now = WorldPref::getWorldTime();
#elif DEDICATED
    const float now=((float)((WorldPref::getWorldTime())));
#else
    const float now = static_cast<float>(WorldPref::getWorldTime());
#endif
#if DEDICATED && !defined(_MSC_VER)
    if ((((((now))-((m_lastUpdate))))>((m_depotTemplate->m_updateInterval))))
#else
    if (now - m_lastUpdate > m_depotTemplate->m_updateInterval)
#endif
    {
#if defined(_MSC_VER)
        const double updateTime = WorldPref::getWorldTime();
#elif DEDICATED
        const float updateTime=((float)((WorldPref::getWorldTime())));
#else
        const float updateTime = static_cast<float>(WorldPref::getWorldTime());
#endif
#if DEDICATED && !defined(_MSC_VER)
        update(((float)((((updateTime))-((m_lastUpdate))))));
#else
        update(static_cast<float>(updateTime - m_lastUpdate));
#endif
#if DEDICATED && !defined(_MSC_VER)
        m_lastUpdate=((float)((WorldPref::getWorldTime())));
#else
        m_lastUpdate = static_cast<float>(WorldPref::getWorldTime());
#endif
    }
}
void SupplyDepot::update(float dt)
/* RECON: different 33:52185 */ {
    IArmorGLComp* armor = depotArmor(this);
    if (armor && armor->isDestroyed()) return;
    m_hasAmmo = false;
    for (std::size_t i = 0; i < m_ammoTime.size(); ++i)
    {
        if (m_ammo[i] != -1.0f)
        {
#if DEDICATED && !defined(_MSC_VER)
            m_ammo[i]=active_object_arithmetic::regenerate(m_ammo[i],dt,m_depotTemplate->m_ammoRegeneration[i],m_depotTemplate->m_maxAmmo[i]);
#else
            m_ammo[i] += dt * m_depotTemplate->m_ammoRegeneration[i];
            if (m_ammo[i] > m_depotTemplate->m_maxAmmo[i]) m_ammo[i] = m_depotTemplate->m_maxAmmo[i];
#endif
        }
        if (m_ammo[i] != 0.0f)
        {
#if DEDICATED && !defined(_MSC_VER)
            m_ammoTime[i]=((float)((((m_ammoTime[i]))-((dt)))));
#else
            m_ammoTime[i] -= dt;
#endif
            if (m_ammoTime[i] < 0.0f)
            {
#if DEDICATED && !defined(_MSC_VER)
                m_ammoToGive[i]=active_object_arithmetic::depotAmount(m_ammoTime[i],m_depotTemplate->m_ammoRate[i]);
#else
                m_ammoToGive[i] = static_cast<int>(-m_ammoTime[i] * m_depotTemplate->m_ammoRate[i]);
#endif
                if (m_ammoToGive[i] > 0)
                {
#if DEDICATED && !defined(_MSC_VER)
                    m_ammoTime[i]=active_object_arithmetic::depotTime(m_ammoTime[i],m_ammoToGive[i],m_depotTemplate->m_inverseAmmoRate[i]);
#else
                    m_ammoTime[i] += static_cast<float>(m_ammoToGive[i]) * m_depotTemplate->m_inverseAmmoRate[i];
#endif
                    m_hasAmmo = true;
                }
            }
        }
    }
    if (m_depotTemplate->m_workOnSoldiers == true)
    {
        if (m_hasHeal)
        {
            if (m_health != -1.0f)
            {
#if DEDICATED && !defined(_MSC_VER)
                m_health=active_object_arithmetic::regenerateHealth(m_health,dt,m_depotTemplate->m_healthRegeneration,m_depotTemplate->m_maxHealth);
#else
                m_health += dt * m_depotTemplate->m_healthRegeneration;
                if (m_health > m_depotTemplate->m_maxHealth) m_health = m_depotTemplate->m_maxHealth;
#endif
            }
#if DEDICATED && !defined(_MSC_VER)
            m_healthToGive=active_object_arithmetic::tickProduct(dt,m_depotTemplate->m_healRate);
#else
            m_healthToGive = dt * m_depotTemplate->m_healRate;
#endif
        }
        workOnSoldiers();
    }
    if (m_depotTemplate->m_workOnVehicles == true)
    {
        if (m_hasRepair)
            for (std::size_t i = 0; i < m_repair.size(); ++i)
                if (m_repair[i] != -1.0f)
                {
#if DEDICATED && !defined(_MSC_VER)
                    m_repair[i]=active_object_arithmetic::regenerate(m_repair[i],dt,m_depotTemplate->m_repairRegeneration[i],m_depotTemplate->m_maxRepair[i]);
#else
                    m_repair[i] += dt * m_depotTemplate->m_repairRegeneration[i];
                    if (m_repair[i] > m_depotTemplate->m_maxRepair[i]) m_repair[i] = m_depotTemplate->m_maxRepair[i];
#endif
                }
        workOnVehicles();
    }
}
void SupplyDepot::reloadAmmo(IObject* object)
/* RECON: different 33:43082 */ {
    IPlayerControlObject* pco = depotPco(object);
    if (!pco) return;
    std::map<int, IPlayerControlObject*>* pcos = pco->getPcos();
    for (__typeof__(pcos->begin()) seat = pcos->begin(); seat != pcos->end(); ++seat)
    {
        if (!seat->second) continue;
        const std::vector<IObject*>& weapons = *static_cast<const std::vector<IObject*>*>(seat->second->getWeapons(0));
        for (__typeof__((weapons).begin()) ir17_334=(weapons).begin(), er17_334=(weapons).end(); ir17_334!=er17_334; ++ir17_334) if (bool fr17_334=false) {} else for (IObject* weaponObject=*ir17_334; !fr17_334; fr17_334=true)
        {
            IWeaponObject* weapon = weaponObject ? static_cast<IWeaponObject*>(weaponObject->queryInterface(IID_IWeaponObject)) : 0;
            if (!weapon) continue;
            for (std::size_t i = 0; i < m_ammo.size(); ++i)
            {
                 
                if (m_ammoToGive[i] && weapon->getAmmoType() != m_depotTemplate->m_ammoTypes[i]) continue;
                if (m_ammo[i] == -1.0f)
                    weapon->reloadAmmo(m_ammoToGive[i], false);
#if DEDICATED && !defined(_MSC_VER)
                else if (active_object_arithmetic::limitedAmmo(m_ammo[i],m_ammoToGive[i]))
                {
                    const unsigned unused=weapon->reloadAmmo(((unsigned int)((m_ammo[i]))),false);
                    m_ammo[i]=active_object_arithmetic::ammoLeft(m_ammo[i],m_ammoToGive[i],unused,true);
                }
                else
                {
                    const unsigned unused=weapon->reloadAmmo(m_ammoToGive[i],false);
                    m_ammo[i]=active_object_arithmetic::ammoLeft(m_ammo[i],m_ammoToGive[i],unused,false);
                }
#else
                else if (m_ammo[i] <= static_cast<float>(m_ammoToGive[i]))
                {
                    const unsigned int unused = weapon->reloadAmmo(static_cast<unsigned int>(m_ammo[i]), false);
                    m_ammo[i] -= m_ammo[i] - static_cast<float>(unused);
                }
                else
                {
                    const unsigned int unused = weapon->reloadAmmo(m_ammoToGive[i], false);
                    m_ammo[i] -= static_cast<float>(m_ammoToGive[i]) - static_cast<float>(unused);
                }
#endif
            }
        }
    }
}
void SupplyDepot::repairVehicle(IObject* object)
/* RECON: different 33:31470 */ {
    const IObjectTemplate* objectTemplate = object->getTemplate();
    if (!objectTemplate) return;
    if (objectTemplate->getClassID() == CID_PlayerControlObjectTemplate)
    {
        if (!object->queryInterface(IID_IPlayerControlObject)) return;
        if (static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject))->getTimeToLiveUnused() == 0.0f) return;
    }
    for (std::size_t i = 0; i < m_repair.size(); ++i)
    {
        if (object->getTemplate()->getId() != m_vehicleIds[i]) continue;
        IArmorGLComp* armor = depotArmor(object);
        if (!armor) return;
        if (m_repair[i] == -1.0f)
            armor->heal(m_depotTemplate->m_repairRate[i]);
        else
        {
             
             
#if DEDICATED && !defined(_MSC_VER)
            const bool limited=active_object_arithmetic::limitedRepair(m_repair[i],m_depotTemplate->m_repairRate[i]);
#else
            const bool limited = m_repair[i] <= m_depotTemplate->m_repairRate[i];
#endif
#if defined(_MSC_VER)
            const float amount = limited ? m_repair[i] : m_depotTemplate->m_repairRate[i];
#endif
            const float maximum = armor->getMaxHitPoints();
            const float current = armor->getHitPoints();
#if !defined(_MSC_VER)
             
             
            const float amount = limited ? m_repair[i] : m_depotTemplate->m_repairRate[i];
#endif
#if DEDICATED && !defined(_MSC_VER)
            const int leftover=active_object_arithmetic::repairLeftover(amount,maximum,current);
#else
            const int leftover = static_cast<int>(amount - (maximum - current));
#endif
            const float rereadAmount = limited ? m_repair[i] : m_depotTemplate->m_repairRate[i];
#if DEDICATED && !defined(_MSC_VER)
            const int used=active_object_arithmetic::repairUsed(rereadAmount,leftover);
#else
            const int used = static_cast<int>(leftover < 0 ? rereadAmount : rereadAmount - static_cast<float>(leftover));
#endif
            armor->heal(rereadAmount);
#if DEDICATED && !defined(_MSC_VER)
            m_repair[i]=active_object_arithmetic::repairStock(m_repair[i],used);
#else
            m_repair[i] -= static_cast<float>(used);
#endif
        }
        return;
    }
}
void SupplyDepot::workOnSoldiers()
/* RECON: different 33:50269 */ {
    bool canHeal = true, canReload = true;
    if (getParent())
    {
        IPlayerControlObject* pco = depotPco(getRootParent(this));
        canHeal = pco->getVehicleMod(static_cast<VehicleMod>(1)) != 0;
        canReload = pco->getVehicleMod(static_cast<VehicleMod>(2)) != 0;
    }
    const std::list<IPlayer*>& players = playerManager->getPlayers();
    for (__typeof__((players).begin()) ir14_4742=(players).begin(), er14_4742=(players).end(); ir14_4742!=er14_4742; ++ir14_4742) if (bool fr14_4742=false) {} else for (IPlayer* player=*ir14_4742; !fr14_4742; fr14_4742=true)
    {
        if (!player->getIsAlive()) continue;
        IObject* soldier = player->getDefaultVehicle();
        if (!soldier) continue;
#if DEDICATED && !defined(_MSC_VER)
        if (soldier->getParent())
        {
            const IObject* soldierRoot=getRootParent(soldier);  
            const IObject* depotRoot=getRootParent(this);  
            if (soldierRoot!=depotRoot) continue;
        }
#else
        if (soldier->getParent() && getRootParent(soldier) != getRootParent(this)) continue;
#endif
        if (player->getTeam() != m_team && m_team != 0) continue;
#if defined(_MSC_VER)
         
        const Vec3& target = soldier->getAbsolutePosition();
        const Vec3& position = getAbsolutePosition();
#else
        const Vec3& position = getAbsolutePosition();
        const Vec3& target = soldier->getAbsolutePosition();
#endif
#if DEDICATED && !defined(_MSC_VER)
        const float range=area_distance_arithmetic::distance(position,target);
        if (!((range)>((m_depotTemplate->m_radius))))
#else
        const float dx = target.x-position.x, dy = target.y-position.y, dz = target.z-position.z;
         
        if (!(std::sqrt(dx*dx+dy*dy+dz*dz) > m_depotTemplate->m_radius))
#endif
        {
            if (m_hasAmmo && canReload) reloadAmmo(soldier);
            if (m_hasHeal && canHeal) healSoldier(soldier);
        }
    }
}
void SupplyDepot::workOnVehicles()
/* RECON: different 33:48957 */ {
    bool canRepair = true, canReload = true;
    if (getParent())
    {
        IPlayerControlObject* pco = depotPco(getRootParent(this));
        canRepair = pco->getVehicleMod(static_cast<VehicleMod>(3)) != 0;
        canReload = pco->getVehicleMod(static_cast<VehicleMod>(2)) != 0;
    }
    const __typeof__(*gameLogic->getPcoMap()) &pcos = *gameLogic->getPcoMap();
    for (__typeof__((pcos).begin()) ir13_6547=(pcos).begin(), er13_6547=(pcos).end(); ir13_6547!=er13_6547; ++ir13_6547) if (bool fr13_6547=false) {} else for (const __typeof__(*ir13_6547)& entry=*ir13_6547; !fr13_6547; fr13_6547=true)
    {
        IObject* object = entry.second;
        if (object->getParent()) continue;
        const int team = depotPco(object)->getTeam();
        if (team != m_team && m_team != 0) continue;
        if (!object->getTemplate() || object->getTemplate()->getClassID() == CID_SoldierTemplate) continue;
#if defined(_MSC_VER)
         
        const Vec3& target = object->getAbsolutePosition();
        const Vec3& position = getAbsolutePosition();
#else
        const Vec3& position = getAbsolutePosition();
        const Vec3& target = object->getAbsolutePosition();
#endif
#if DEDICATED && !defined(_MSC_VER)
        const float range=area_distance_arithmetic::distance(position,target);
        if (!((range)>((m_depotTemplate->m_radius))))
#else
        const float dx = target.x-position.x, dy = target.y-position.y, dz = target.z-position.z;
        if (!(std::sqrt(dx*dx+dy*dy+dz*dz) > m_depotTemplate->m_radius))
#endif
        {
            if (m_hasAmmo && canReload) reloadAmmo(object);
            if (m_hasRepair && canRepair) repairVehicle(object);
        }
    }
}
static int stub_24(int*) /* RECON: stub 33:48250 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_24(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_24(a); } return x+y+z; } void SupplyDepot::reset()
{
    m_ammo = m_depotTemplate->m_initialAmmo;
    for (std::size_t i = 0; i < m_ammo.size(); ++i) m_ammoTime[i] = 0.0f;
    m_health = m_depotTemplate->m_initialHealth;
    m_repair = m_depotTemplate->m_initialRepair;
    m_hasHeal = m_depotTemplate->m_healRate != 0.0f;
    m_hasRepair = m_repair.size() != 0;
#if defined(_MSC_VER)
     
    m_lastUpdate = static_cast<float>(bf2crt::rand() % 30) * 0.033333335f;
#else
    m_lastUpdate = static_cast<float>(bf2crt::rand() % 30) / 30.0f;
#endif
}
bool SupplyDepot::getWorkOnVehicles() { return m_depotTemplate->m_workOnVehicles; }
bool SupplyDepot::getWorkOnSoldiers() { return m_depotTemplate->m_workOnSoldiers; }
bool SupplyDepot::hasVehicleType(unsigned int id)
{
    for (std::size_t i = 0; i < m_vehicleIds.size(); ++i) if (m_vehicleIds[i] == id) return true;
    return false;
}
bool SupplyDepot::isHealing() { return m_depotTemplate->m_healRate > 0.0f; }
bool SupplyDepot::isRepairing() { return m_depotTemplate->m_repairRate.size() != 0; }
bool SupplyDepot::isReloading() { return m_depotTemplate->m_ammoRate.size() != 0; }

 
bool SupplyDepot::showRepairIconInMenu(IPlayer* player)
/* RECON: different 33:67257 */ {
    if (!m_depotTemplate->m_workOnVehicles) return false;
    IObject* soldier = player->getDefaultVehicle();
    if (soldier == player->getVehicle()) return false;
    if (player->getTeam() != m_team && m_team != 0) return false;
    const Vec3& position = getAbsolutePosition();
    const Vec3& target = player->getVehicle()->getAbsolutePosition();
    const float dx = target.x - position.x, dy = target.y - position.y, dz = target.z - position.z;
    if (std::sqrt(dx*dx + dy*dy + dz*dz) > m_depotTemplate->m_radius) return false;
    return !m_depotTemplate->m_repairRate.empty();
}

 
bool SupplyDepot::showHealIconInMenu(IPlayer* player)
/* RECON: different 33:54761 */ {
    if (!m_depotTemplate->m_workOnSoldiers) return false;
    IObject* soldier = player->getDefaultVehicle();
    if (soldier != player->getVehicle())
    {
        const IObject* soldierRoot = getRootParent(player->getDefaultVehicle());
        if (soldierRoot != getRootParent(this)) return false;
    }
    if (player->getTeam() != m_team && m_team != 0) return false;
    const Vec3& position = getAbsolutePosition();
    const Vec3& target = player->getDefaultVehicle()->getAbsolutePosition();
    const float dx = target.x - position.x, dy = target.y - position.y, dz = target.z - position.z;
    if (std::sqrt(dx*dx + dy*dy + dz*dz) > m_depotTemplate->m_radius) return false;
    return m_depotTemplate->m_healRate > 0.0f;
}

 
 
 
bool SupplyDepot::showAmmoIconInMenu(IPlayer* player)
/* RECON: different 33:48250 */ {
    if (player->getTeam() != m_team && m_team != 0) return false;
    IObject* soldier = player->getDefaultVehicle();
    if (soldier == player->getVehicle())
    {
        if (!m_depotTemplate->m_workOnSoldiers) return false;
        const Vec3& position = getAbsolutePosition();
        const Vec3& target = player->getVehicle()->getAbsolutePosition();
        const float dx = target.x - position.x, dy = target.y - position.y, dz = target.z - position.z;
        if (std::sqrt(dx*dx + dy*dy + dz*dz) > m_depotTemplate->m_radius) return false;
        IPlayerControlObject* pco = depotPco(player->getVehicle());
        if (!pco) return false;
        const __typeof__(*static_cast<const std::vector<IObject*>*>(pco->getWeapons(0))) &weapons = *static_cast<const std::vector<IObject*>*>(pco->getWeapons(0));
        for (__typeof__(weapons.begin()) it = weapons.begin(); it != weapons.end(); ++it)
        {
            IObject* object = *it;
            IWeaponObject* weapon = object ? static_cast<IWeaponObject*>(object->queryInterface(IID_IWeaponObject)) : 0;
            for (std::size_t i = 0; i < m_ammo.size(); ++i)
                if (weapon->getAmmoType() == m_depotTemplate->m_ammoTypes[i]) return true;
        }
        return false;
    }

    if (m_depotTemplate->m_workOnVehicles == true)
    {
        const Vec3& position = getAbsolutePosition();
        const Vec3& target = getRootParent(player->getVehicle())->getAbsolutePosition();
        const float dx = target.x - position.x, dy = target.y - position.y, dz = target.z - position.z;
        if (std::sqrt(dx*dx + dy*dy + dz*dz) > m_depotTemplate->m_radius) return false;
        IObject* vehicle = player->getVehicle();
        if (vehicle)
        {
            IPlayerControlObject* pco = depotPco(player->getVehicle());
            if (pco)
            {
                if (!vehicle->getParent())
                {
                    const __typeof__(*pco->getPcos()) &seats = *pco->getPcos();
                    for (__typeof__(seats.begin()) seat = seats.begin(); seat != seats.end(); ++seat)
                    {
                        const __typeof__(*static_cast<const std::vector<IObject*>*>(seat->second->getWeapons())) &weapons = *static_cast<const std::vector<IObject*>*>(seat->second->getWeapons());
                        for (__typeof__(weapons.begin()) it = weapons.begin(); it != weapons.end(); ++it)
                        {
                            IObject* object = *it;
                            IWeaponObject* weapon = object ? static_cast<IWeaponObject*>(object->queryInterface(IID_IWeaponObject)) : 0;
                            for (std::size_t i = 0; i < m_ammo.size(); ++i)
                                if (weapon->getAmmoType() == m_depotTemplate->m_ammoTypes[i]) return true;
                        }
                    }
                }
                else
                {
                    const __typeof__(*static_cast<const std::vector<IObject*>*>(pco->getWeapons())) &weapons = *static_cast<const std::vector<IObject*>*>(pco->getWeapons());
                    for (__typeof__(weapons.begin()) it = weapons.begin(); it != weapons.end(); ++it)
                    {
                        IObject* object = *it;
                        IWeaponObject* weapon = object ? static_cast<IWeaponObject*>(object->queryInterface(IID_IWeaponObject)) : 0;
                        for (std::size_t i = 0; i < m_ammo.size(); ++i)
                            if (weapon->getAmmoType() == m_depotTemplate->m_ammoTypes[i]) return true;
                    }
                }
            }
        }
    }

    if (m_depotTemplate->m_workOnSoldiers == true)
    {
        const IObject* soldierRoot = getRootParent(player->getDefaultVehicle());
        if (soldierRoot != getRootParent(this)) return false;
        const Vec3& position = getAbsolutePosition();
        const Vec3& target = player->getDefaultVehicle()->getAbsolutePosition();
        const float dx = target.x - position.x, dy = target.y - position.y, dz = target.z - position.z;
        if (std::sqrt(dx*dx + dy*dy + dz*dz) > m_depotTemplate->m_radius) return false;
        IPlayerControlObject* pco = depotPco(player->getDefaultVehicle());
        if (pco)
        {
            const __typeof__(*static_cast<const std::vector<IObject*>*>(pco->getWeapons())) &weapons = *static_cast<const std::vector<IObject*>*>(pco->getWeapons());
            for (__typeof__(weapons.begin()) it = weapons.begin(); it != weapons.end(); ++it)
            {
                IObject* object = *it;
                IWeaponObject* weapon = object ? static_cast<IWeaponObject*>(object->queryInterface(IID_IWeaponObject)) : 0;
                for (std::size_t i = 0; i < m_ammo.size(); ++i)
                    if (weapon->getAmmoType() == m_depotTemplate->m_ammoTypes[i]) return true;
            }
        }
    }
    return false;
}

void SupplyDepot::debugInfo()
{
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;
    for (std::size_t i = 0; i < m_ammoTime.size(); ++i) {}
    for (std::size_t i = 0; i < m_repair.size(); ++i) {}
}

} } }
static int stub_end(int*) /* RECON: stub 33:1636 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:16782 _ZThn8_N4dice3hfe5world20SimpleObjectTemplate6getRefEv */
/* RECON: missing 33:23447 dice::hfe::world::SimpleObjectTemplate::release */
/* RECON: missing 33:23588 _ZThn8_N4dice3hfe5world20SimpleObjectTemplate7releaseEv */
/* RECON: missing 33:28789 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate6getRefEv */
/* RECON: missing 33:31204 _ZThn8_N4dice3hfe5world20SimpleObjectTemplate6addRefEv */
/* RECON: missing 33:32686 _ZThn48_NK4dice3hfe5world20SimpleObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:48367 dice::hfe::world::SimpleObjectTemplate::queryInterface */
/* RECON: missing 33:49222 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate7releaseEv */
/* RECON: missing 33:56519 _ZThn48_N4dice3hfe5world20SimpleObjectTemplate6addRefEv */
/* RECON: missing 33:57100 _ZThn8_NK4dice3hfe5world20SimpleObjectTemplate14queryInterfaceEj */
/* RECON: missing 33:57800 dice::hfe::world::SimpleObjectTemplate::addRef */
/* RECON: missing 33:65418 dice::hfe::world::SimpleObjectTemplate::getRef */
