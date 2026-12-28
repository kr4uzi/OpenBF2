/* RECON: partial 33:1670 */ #line 1 "Game/Objects/Game/Triggerable.cpp"
 
#include <iostream>
#include "Triggerable.h"
#include "AreaDistanceArithmetic.h"
#include "TriggerableManager.h"
#include "../TemplateLeaves.h"
#include "../IPlayer.h"
#include "../../../Core/Ids.h"
#include "../../../Core/System.h"
#include "../../../IO/Input/PlayerInput.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Sound/NullSound.h"
#include <cmath>

namespace dice { namespace hfe { namespace world {
static int triggerId = 0;
namespace {
#if !DEDICATED || defined(_MSC_VER)
float distance(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    const float x = b.x - a.x, y = b.y - a.y, z = b.z - a.z;
    return std::sqrt(x*x + y*y + z*z);
}
#endif
inline float occupiedDistance(const Vec3& from, const Vec3& to)
/* RECON: unverified */ {
    Vec3 delta;
    const Vec3 start(from.x, from.y, from.z);
    const Vec3 end(to.x, to.y, to.z);
    delta.x = end.x - start.x;
    delta.y = end.y - start.y;
    delta.z = end.z - start.z;
    return sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
}
bool usePressed(const io::PlayerInput& input)
/* RECON: unverified */ {
    return (input.mappingFlags & (1ULL << 10)) != 0 && input.inputs[10] > 0.5f;
}
}

Triggerable::Triggerable(const TriggerableTemplate* objectTemplate)
    : Bundle(objectTemplate), m_refCount(1), m_template(objectTemplate),
      m_startupSound(0), m_finishedSound(0), m_bool16C(false)
/* RECON: different 33:18834 33:63714 */ {
    m_id = triggerId++;
    m_float14C = 5.0f;
    updateFlags(0x4000, 0);
    m_startupSound = static_cast<ISound*>(objectTemplate->createSoundFromTemplate("Startup", this));
    if (m_startupSound) m_startupSound->setParent(this);
    m_finishedSound = static_cast<ISound*>(objectTemplate->createSoundFromTemplate("Finished", this));
    if (m_finishedSound) m_finishedSound->setParent(this);
    Object::setName(objectTemplate->getName());
    m_layer = 1;
}
Triggerable::~Triggerable()
{
    TriggerableManager* manager = TriggerableManager::m_instance;
    if (manager) manager->removeTriggerable(this);
    if (m_startupSound) m_startupSound->release();
    if (m_finishedSound) m_finishedSound->release();
}
void Triggerable::addRef() { ++m_refCount; }
int Triggerable::getRef() { return m_refCount; }
int Triggerable::release()
{
    int result = m_refCount; --result; m_refCount = result;
    if (!result) delete this;
    return result;
}
void* Triggerable::queryInterface(unsigned int iid) const
/* RECON: different 33:64467 */ {
    void* result = static_cast<IObject*>(const_cast<Triggerable*>(this));
    if (iid != IID_IBase && iid != IID_IObject)
    {
        result = iid == io::IID_IConsoleSaveable
            ? static_cast<io::IConsoleSaveable*>(const_cast<Triggerable*>(this)) : 0;
    }
    return result;
}
void Triggerable::init()
{
    Bundle::init();
    m_createdOnLoad = true;
    TriggerableManager* manager = TriggerableManager::m_instance;
    if (!manager) return;
    manager->addTriggerable(this);
}
void Triggerable::destroy(bool value) { SimpleObject::destroy(value); }
void Triggerable::handleMessage(TemplateMessage message, IPlayer* player, bool recursive)
{
    Bundle::handleMessage(message, player, recursive);
}
const Mat4& Triggerable::getTransform() { return getAbsoluteTransformation(); }
const Vec3* Triggerable::getVelocity() { return 0; }
float Triggerable::getRadius() const { return m_template->m_radius; }

bool Triggerable::checkTriggerableArea()
/* RECON: different 33:46759 */ {
    const std::list<IPlayer*>& players = playerManager->getPlayers();
    for (__typeof__(players.begin()) it = players.begin(); it != players.end(); ++it)
    {
        IPlayer* player = *it;
        if (!player->getIsAlive()) continue;
        IObject* vehicle = player->getDefaultVehicle();
        if (!vehicle) continue;
#if DEDICATED && !defined(_MSC_VER)
        if (vehicle->getParent())
        {
            const IObject* vehicleRoot=getRootParent(vehicle);  
            const IObject* triggerRoot=getRootParent(this);  
            if (vehicleRoot!=triggerRoot) continue;
        }
#else
        if (vehicle->getParent() && getRootParent(vehicle) != getRootParent(this)) continue;
#endif
#if defined(_MSC_VER)
        const Vec3& vehiclePosition = vehicle->getAbsolutePosition();
        const Vec3& position = getAbsolutePosition();
#else
        const Vec3& position = getAbsolutePosition();
        const Vec3& vehiclePosition = vehicle->getAbsolutePosition();
#endif
#if DEDICATED && !defined(_MSC_VER)
         
        if (!((area_distance_arithmetic::distance(position,vehiclePosition))<=((m_template->m_radius)))) continue;
#else
        if (distance(position, vehiclePosition) > m_template->m_radius) continue;
#endif
        if (getTypes() == 1)
        {
            const io::PlayerInput input = player->getPlayerInput();
            if (!usePressed(input))
            {
                if (!player->getIsAIPlayer()) continue;
                if (!usePressed(*static_cast<const io::PlayerInput*>(player->getAIPlayerInput()))) continue;
            }
        }
        else if (getTypes() != 3) continue;
        playActivateSound();
        return true;
    }
    return false;
}
bool Triggerable::isOccupied()
/* RECON: different 33:28119 */ {
    const std::list<IPlayer*>& players = playerManager->getPlayers();
    for (__typeof__(players.begin()) it = players.begin(); it != players.end(); ++it)
    {
        IPlayer* player = *it;
        if (!player->getIsAlive()) continue;
        IObject* vehicle = player->getDefaultVehicle();
        if (!vehicle) continue;
#if DEDICATED && !defined(_MSC_VER)
        if (vehicle->getParent())
        {
            const IObject* vehicleRoot=getRootParent(vehicle);  
            const IObject* triggerRoot=getRootParent(this);  
            if (vehicleRoot!=triggerRoot) continue;
        }
#else
        if (vehicle->getParent() && getRootParent(vehicle) != getRootParent(this)) continue;
#endif
#if defined(_MSC_VER)
        const Vec3& vehiclePosition = vehicle->getAbsolutePosition();
        const Vec3& position = getAbsolutePosition();
#else
        const Vec3& position = getAbsolutePosition();
        const Vec3& vehiclePosition = vehicle->getAbsolutePosition();
#endif
#if DEDICATED && !defined(_MSC_VER)
         
        if (occupiedDistance(position, vehiclePosition) <= m_template->m_radius) return true;
#else
        if (distance(position, vehiclePosition) <= m_template->m_radius) return true;
#endif
    }
    return false;
}
bool Triggerable::isInArea(const Vec3& position)
/* RECON: different 33:16987 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    const Vec3& center = getAbsolutePosition();
    const Vec3 delta(center.x - position.x, center.y - position.y, center.z - position.z);
    return sqrtf(delta.z * delta.z + (delta.y * delta.y + delta.x * delta.x)) < m_template->m_radius;
#else
    return distance(getAbsolutePosition(), position) < m_template->m_radius;
#endif
}
void Triggerable::updateOnTime(float deltaTime)
/* RECON: different 33:51757 */ {
    if (!m_unresolved150[0]) m_unresolved150[0] = WorldPref::getTickCount();
    float elapsedTime = static_cast<float>(WorldPref::getTickCount() - m_unresolved150[1]);
    elapsedTime *= static_cast<float>(WorldPref::getTickTime());
    if (elapsedTime < m_template->m_float198) return;
    std::vector<IObject*> objects;
    std::vector<IObject*>::iterator it = m_objectsInArea.begin();
    if (it != m_objectsInArea.end())
    {
        do
        {
            handleTrigger(deltaTime);
            it++;
        } while (it != m_objectsInArea.end());
    }
    m_unresolved150[0] = WorldPref::getTickCount();
}
bool Triggerable::handleTrigger(float deltaTime)
{
    bool finished = true;
    TriggerableManager* manager = TriggerableManager::m_instance;
    for (__typeof__(m_template->m_targetNames.begin()) it = m_template->m_targetNames.begin(); it != m_template->m_targetNames.end(); ++it)
    {
        TriggerableTarget* target = manager->getTriggerableTargetByName(std::string(it->c_str()));
        if (target)
        {
            target->handleUpdate(target, this, deltaTime);
            if (target->m_state != 5) finished = false;
        }
    }
    if (finished == true) playDeActivateSound();
    return finished;
}
void Triggerable::resetTriggerTargets()
{
    TriggerableManager* manager = TriggerableManager::m_instance;
    for (__typeof__(m_template->m_targetNames.begin()) it = m_template->m_targetNames.begin(); it != m_template->m_targetNames.end(); ++it)
    {
        TriggerableTarget* target = manager->getTriggerableTargetByName(std::string(it->c_str()));
        if (target) target->m_state = 6;
    }
}
void Triggerable::refresh()
{
    TriggerableManager* manager = TriggerableManager::m_instance;
    for (__typeof__(m_template->m_targetNames.begin()) it = m_template->m_targetNames.begin(); it != m_template->m_targetNames.end(); ++it)
    {
        TriggerableTarget* target = manager->getTriggerableTargetByName(std::string(it->c_str()));
        if (target) target->refresh();
    }
}
bool Triggerable::allTargetsStopped()
{
    bool stopped = true;
    TriggerableManager* manager = TriggerableManager::m_instance;
    for (__typeof__(m_template->m_targetNames.begin()) it = m_template->m_targetNames.begin(); it != m_template->m_targetNames.end(); ++it)
    {
        TriggerableTarget* target = manager->getTriggerableTargetByName(std::string(it->c_str()));
        if (target && static_cast<unsigned int>(target->m_state - 5) > 1u && target->m_state != 1)
            stopped = false;
    }
    return stopped;
}
void Triggerable::playActivateSound() { if (m_startupSound) m_startupSound->play(); }
void Triggerable::playDeActivateSound() { if (m_finishedSound) m_finishedSound->play(); }
int Triggerable::getTargetMovementType()
{
     
    TriggerableManager* manager = TriggerableManager::m_instance;
    TriggerableTarget* target = manager->getTriggerableTargetByName(
        std::string(m_template->m_targetNames.begin()->c_str()));
    return target ? target->m_template->m_movementType : -1;
}
} } }
/* RECON: missing 33:10418 std::list::insert */
/* RECON: missing 33:12757 std::list::insert */
/* RECON: missing 33:13274 _ZThn8_N4dice3hfe5world25TriggerableTargetTemplate6getRefEv */
/* RECON: missing 33:15167 _ZThn48_N4dice3hfe5world25TriggerableTargetTemplate6getRefEv */
/* RECON: missing 33:18227 std::_List_base::__clear */
/* RECON: missing 33:18296 _ZThn8_N4dice3hfe5world19TriggerableTemplate6addRefEv */
/* RECON: missing 33:18496 _ZThn356_N4dice3hfe5world25TriggerableTargetTemplate6getRefEv */
/* RECON: missing 33:19055 _ZThn48_N4dice3hfe5world19TriggerableTemplate7releaseEv */
/* RECON: missing 33:19154 dice::hfe::world::TriggerableTemplate::getClassID */
/* RECON: missing 33:19623 _ZThn8_N4dice3hfe5world25TriggerableTargetTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:20244 std::_Rb_tree::erase */
/* RECON: missing 33:20375 _ZThn356_N4dice3hfe5world25TriggerableTargetTemplate6addRefEv */
/* RECON: missing 33:20555 _ZThn128_N4dice3hfe5world17TriggerableTarget6addRefEv */
/* RECON: missing 33:21453 _ZThn356_N4dice3hfe5world19TriggerableTemplate6getRefEv */
/* RECON: missing 33:22004 _ZThn128_NK4dice3hfe5world17TriggerableTarget14queryInterfaceEj */
/* RECON: missing 33:25705 dice::hfe::world::TriggerableTargetTemplate::release */
/* RECON: missing 33:27536 std::_Rb_tree::_M_insert */
/* RECON: missing 33:28203 _ZThn8_N4dice3hfe5world19TriggerableTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:29718 _ZThn48_NK4dice3hfe5world19TriggerableTemplate14queryInterfaceEj */
/* RECON: missing 33:31941 _ZThn48_N4dice3hfe5world19TriggerableTemplate6addRefEv */
/* RECON: missing 33:32019 std::list::insert */
/* RECON: missing 33:33189 std::_Rb_tree::upper_bound */
/* RECON: missing 33:33535 dice::hfe::world::TriggerableTarget::release */
/* RECON: missing 33:37095 dice::hfe::world::TriggerableTemplate::createObject */
/* RECON: missing 33:37254 _ZThn356_N4dice3hfe5world19TriggerableTemplate7releaseEv */
/* RECON: missing 33:37459 _ZThn316_N4dice3hfe5world17TriggerableTarget11getVelocityEv */
/* RECON: missing 33:37637 std::list::erase */
/* RECON: missing 33:37853 _ZThn48_NK4dice3hfe5world25TriggerableTargetTemplate14queryInterfaceEj */
/* RECON: missing 33:39020 std::_Rb_tree::insert_unique */
/* RECON: missing 33:40508 std::_Rb_tree::lower_bound */
/* RECON: missing 33:42774 _ZThn8_NK4dice3hfe5world19TriggerableTemplate14queryInterfaceEj */
/* RECON: missing 33:42798 dice::hfe::world::TriggerableTemplate::addRef */
/* RECON: missing 33:43177 std::_Rb_tree::_M_erase */
/* RECON: missing 33:43482 _ZThn356_NK4dice3hfe5world25TriggerableTargetTemplate14queryInterfaceEj */
/* RECON: missing 33:43487 dice::hfe::world::TriggerableTargetTemplate::createObject */
/* RECON: missing 33:44276 _ZThn8_N4dice3hfe5world25TriggerableTargetTemplate7releaseEv */
/* RECON: missing 33:44815 _ZThn48_N4dice3hfe5world19TriggerableTemplate6getRefEv */
/* RECON: missing 33:45871 std::list::erase */
/* RECON: missing 33:46867 std::_Rb_tree::insert_unique */
/* RECON: missing 33:47570 dice::hfe::world::TriggerableTargetTemplate::getRef */
/* RECON: missing 33:47996 std::list::insert */
/* RECON: missing 33:48677 std::_Rb_tree::lower_bound */
/* RECON: missing 33:48949 std::_Rb_tree::find */
/* RECON: missing 33:49240 dice::hfe::world::TriggerableTemplate::queryInterface */
/* RECON: missing 33:49664 dice::hfe::world::TriggerableTarget::queryInterface */
/* RECON: missing 33:50402 _ZThn8_N4dice3hfe5world25TriggerableTargetTemplate6addRefEv */
/* RECON: missing 33:51008 std::_Rb_tree::_M_insert */
/* RECON: missing 33:51228 std::_List_base::__clear */
/* RECON: missing 33:51411 std::_Rb_tree::erase */
/* RECON: missing 33:52165 dice::hfe::world::TriggerableTemplate::getRef */
/* RECON: missing 33:52561 dice::hfe::world::TriggerableTemplate::release */
/* RECON: missing 33:53915 _ZThn316_N4dice3hfe5world17TriggerableTarget12getTransformEv */
/* RECON: missing 33:53989 std::_Rb_tree::insert_unique */
/* RECON: missing 33:54401 std::_Rb_tree::find */
/* RECON: missing 33:54535 _ZThn8_N4dice3hfe5world19TriggerableTemplate7releaseEv */
/* RECON: missing 33:56041 std::_List_base::__clear */
/* RECON: missing 33:56364 _ZThn356_N4dice3hfe5world25TriggerableTargetTemplate7releaseEv */
/* RECON: missing 33:56640 std::_List_base::__clear */
/* RECON: missing 33:57560 _ZThn8_NK4dice3hfe5world25TriggerableTargetTemplate14queryInterfaceEj */
/* RECON: missing 33:57872 _ZThn128_N4dice3hfe5world17TriggerableTarget7releaseEv */
/* RECON: missing 33:58482 _ZThn48_N4dice3hfe5world25TriggerableTargetTemplate7releaseEv */
/* RECON: missing 33:59717 std::_Rb_tree::_M_erase */
/* RECON: missing 33:59742 std::_List_base::__clear */
/* RECON: missing 33:59984 _ZThn8_N4dice3hfe5world19TriggerableTemplate6getRefEv */
/* RECON: missing 33:60218 _ZThn48_N4dice3hfe5world25TriggerableTargetTemplate6addRefEv */
/* RECON: missing 33:60348 dice::hfe::world::TriggerableTarget::getRef */
/* RECON: missing 33:61495 dice::hfe::world::TriggerableTargetTemplate::addRef */
/* RECON: missing 33:63449 _ZThn356_N4dice3hfe5world19TriggerableTemplate6addRefEv */
/* RECON: missing 33:63705 std::_Rb_tree::_M_erase */
/* RECON: missing 33:64484 dice::hfe::world::TriggerableTargetTemplate::queryInterface */
/* RECON: missing 33:65463 dice::hfe::world::TriggerableTarget::addRef */
/* RECON: missing 33:65985 _ZThn128_N4dice3hfe5world17TriggerableTarget6getRefEv */
/* RECON: missing 33:66062 dice::hfe::world::TriggerableTargetTemplate::getClassID */
/* RECON: missing 33:66721 _ZThn356_NK4dice3hfe5world19TriggerableTemplate14queryInterfaceEj */
/* RECON: missing 33:66731 std::_List_base::__clear */
