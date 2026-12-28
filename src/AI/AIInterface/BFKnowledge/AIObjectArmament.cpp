/* RECON: partial 33:4248 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectArmament.cpp"
#include <iostream>
#include "AIObjectArmament.h"

#include <algorithm>

#include "AITemplateArmament.h"
#include "BFGame.h"                                           
#include "BFTimer.h"                                          
#include "IAIObject.h"
#include "IWeapon.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"    
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"         
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Game/Objects/Game/Soldier.h"
#include "../../../Game/Objects/IItemObject.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace ai {

AIObjectArmament::AIObjectArmament(IAIObject* object, AITemplateArmament* aiTemplate)
    : IAIObjectArmament(object), m_template(aiTemplate), m_activeWeapon(0)
{
    m_weapons.resize(8);
    for (unsigned int i = 0; i < m_weapons.size(); ++i)
        m_weapons[i] = 0;
}

AIObjectArmament::~AIObjectArmament()
/* RECON: different 33:39415 33:44422 33:49177 */ {
}

 
 
void AIObjectArmament::init()
{
    if (!static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())     
        traverseObject(m_object->getObject());
    m_template->initFromObject(m_object->getObject());

    if (!m_object->isUnit())                                                         
        return;

    IAIObjectUnit* const unit = m_object->getUnit();                                 
    IAISettings* const settings = static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings);
    int i;
    for (i = 0; i < settings->getNBattleStrengths(); ++i)
        unit->setBattleStrength(i, 0);

    std::vector<IWeapon*>::iterator it;
    for (it = m_weapons.begin(); it != m_weapons.end(); it++)
    {
        if (*it && (*it)->getAmmo() && !(*it)->getWeaponType())
        {
            for (i = 0; i < settings->getNBattleStrengths(); ++i)
            {
                const int current = unit->getBattleStrength(i);
                const int strength = (*it)->getStrength(i);
                unit->setBattleStrength(i, current >= strength ? current : strength);
            }
        }
    }
}

IAIObjectArmament::~IAIObjectArmament()
/* RECON: unverified */ {
}

void AIObjectArmament::update()
{
    init();

    std::set<unsigned int>::iterator it(0);
    it = m_informationHandles.begin();
    while (it != m_informationHandles.end())
    {
        if (static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory)
                ->updateInformationPlugin(*it, getId()))
        {
            ++it;
        }
        else
        {
            std::set<unsigned int>::iterator next = it;
            ++next;
            m_informationHandles.erase(it);
            it = next;
        }
    }
}

 
 
void AIObjectArmament::createInformationPlugIn(unsigned int handle, bool real)
/* RECON: different 33:57345 */ {
    m_informationHandles.insert(handle);
    static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory)
        ->requestInformationPlugin(handle, getId(), real);                          
}

 
 
 
int AIObjectArmament::getActiveWeapon() const
/* RECON: different 33:33192 */ {
    world::IObjectTemplate* const objectTemplate =
        const_cast<world::IObjectTemplate*>(m_object->getObject()->getTemplate());
    if (objectTemplate->queryImplementation(world::CID_PlayerControlObjectTemplate))      
    {
        if (m_weapons[m_activeWeapon])
            return static_cast<int>(m_activeWeapon);
        for (unsigned int i = 0; i < m_weapons.size(); ++i)
        {
            if (m_weapons[i])
                return static_cast<int>(i);
        }
        return -1;
    }
    if (objectTemplate->queryImplementation(world::CID_SoldierTemplate))
    {
        world::IObject* const weapon =
            static_cast<world::Soldier*>(m_object->getObject())->getActiveWeapon(0);
        if (!weapon)
            return -1;
        return static_cast<world::IItemObject*>(weapon->queryInterface(world::IID_IItemObject))
                   ->getItemIndex() - 1;                                              
    }
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AIObjectArmament.cpp", 410, "")
        << "Unknown implementation of playercontrolobject";
    return -1;
}

 
int AIObjectArmament::getId() const
{
    return AIOFArmament;
}

 
IWeapon* AIObjectArmament::getWeapon(unsigned int index) const
{
    if (index < m_weapons.size())
        return m_weapons[index];
    return 0;
}

 
int AIObjectArmament::isAntiAircraft() const
{
    return m_template->m_isAntiAircraft;
}

 
 
void AIObjectArmament::setActiveWeapon(unsigned int index, int side)
{
    if (side == m_object->getSide())                                                 
        m_activeWeapon = index < m_weapons.size() ? index : 0;
}

 
IAIObjectArmament::IAIObjectArmament(IAIObject* object)
/* RECON: different 33:25344 33:31640 */ {
    m_object = object;
}

 
static int stub_12(int*) /* RECON: stub 33:66273 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }  
void AIObjectArmament::setLastFiredWeapon()
{
    m_lastFiredWeapon = getActiveWeapon();
    if (m_lastFiredWeapon != -1 && m_weapons[m_lastFiredWeapon])
    {
#if DEDICATED && !defined(_MSC_VER)
         
        const double time=static_cast<const IBFTimer*>(CommonSingletonServer::m_iBFTimer)->getGameTime();
        m_weapons[m_lastFiredWeapon]->setTimeOfFiring(time);
#else
        m_weapons[m_lastFiredWeapon]->setTimeOfFiring(
            static_cast<const IBFTimer*>(CommonSingletonServer::m_iBFTimer)->getGameTime());
#endif
    }
}

 
 
int AIObjectArmament::getWeaponIdFromActivationId(int activation, int fire) const
/* RECON: different 33:68070 */ {
    const int altFire = fire == io::PIAltFire ? 1 : 0;
    switch (activation)
    {
    case io::PIWeaponSelect1: return altFire;
    case io::PIWeaponSelect2: return altFire + 1;
    case io::PIWeaponSelect3: return altFire + 2;
    case io::PIWeaponSelect4: return altFire + 3;
    case io::PIWeaponSelect5: return altFire + 4;
    case io::PIWeaponSelect6: return altFire + 5;
    case io::PIWeaponSelect7: return altFire + 6;
    case io::PIWeaponSelect8: return altFire + 7;
    case io::PIWeaponSelect9: return altFire + 8;
    case io::PINone:          return fire != io::PIFire ? 1 : 0;
    default:                  return -1;
    }
}

void AIObjectArmament::traverseObject(world::IObject* object)
/* RECON: different 33:66273 */ {
    if (!object->queryInterface(world::IID_IObject))
        return;

    std::vector<IWeapon*> previous(m_weapons);
    m_weapons.resize(0);
    m_weapons.resize(8);

    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        object->queryInterface(world::IID_IPlayerControlObject));
     
    const std::vector<world::IObject*>& allWeapons =
        *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons());
    const std::vector<world::IObject*>& firstSlotWeapons =
        *static_cast<const std::vector<world::IObject*>*>(pco->getWeapons(0));
    if (allWeapons.size())
    {
        for (std::vector<world::IObject*>::const_iterator it = allWeapons.begin();
             it != allWeapons.end(); it++)
        {
            IWeapon* const weapon = static_cast<IWeapon*>((*it)->queryComponent(IID_IWeapon, IID_IWeapon));
            if (weapon)
                m_weapons[getWeaponIdFromActivationId(weapon->getWeaponActivate(), weapon->getWeaponFire())] =
                    weapon;
        }
    }
    else
    {
        for (std::vector<world::IObject*>::const_iterator it = firstSlotWeapons.begin();
             it != firstSlotWeapons.end(); it++)
        {
            IWeapon* const weapon = static_cast<IWeapon*>((*it)->queryComponent(IID_IWeapon, IID_IWeapon));
            if (weapon)
                m_weapons[getWeaponIdFromActivationId(weapon->getWeaponActivate(), weapon->getWeaponFire())] =
                    weapon;
        }
    }

    const std::vector<IWeapon*>& table = getWeapons();
    for (int i = 0; i < static_cast<int>(table.size()); ++i)
    {
        if (table[i])
            table[i]->update();                                                      
    }
}

 
 
 
IWeapon* AIObjectArmament::getLastFiredWeapon() const
{
    IWeapon* lastFired = 0;
    double lastTime = -1.0;
    for (std::vector<IWeapon*>::const_iterator it = m_weapons.begin(); it != m_weapons.end(); ++it)
    {
        IWeapon* const weapon = *it;
        if (weapon && weapon->getTimeOfFiring() > lastTime)
        {
            lastTime = weapon->getTimeOfFiring();
            lastFired = weapon;
        }
    }
    return lastFired;
}

 
bool AIObjectArmament::rearm(IWeapon* weapon, float amount, int side)
{
    if (m_object->getSide() == side)
        return weapon->refillAmmo(amount);                                           
    return false;
}

 
 
bool AIObjectArmament::getProjectilePosition(Vec3& out) const
/* RECON: different 33:37099 */ {
    IWeapon* const weapon = m_weapons[m_activeWeapon];
    if (!weapon)
        return false;
    world::IObject* const projectile = weapon->getProjectile();                      
    if (!projectile)
        return false;
    out = projectile->getAbsolutePosition();                                         
    return true;
}

 
 
bool AIObjectArmament::getProjectileSpeed(Vec3& out) const
/* RECON: different 33:42945 */ {
    IWeapon* const weapon = m_weapons[m_activeWeapon];
    if (!weapon)
        return false;
    world::IObject* const projectile = weapon->getProjectile();
    if (!projectile)
        return false;
    out = static_cast<world::IPhysicsNode*>(world::object_detail::LayoutAccess::physicsNode(projectile))
              ->getPositionalSpeed();                                                
    return true;
}

 
const std::vector<IWeapon*>& AIObjectArmament::getWeapons() const
{
    return m_weapons;
}

}  
}  
}  
