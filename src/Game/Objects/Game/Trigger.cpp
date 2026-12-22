/* RECON: partial 33:1661 */ #line 1 "Game/Objects/Game/Trigger.cpp"
 

#include "Trigger.h"
#include "TriggerArithmetic.h"
#include "../../../Platform/X87Compat.h"
#include "../ObjectTickArithmetic.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>
#include "TriggerManager.h"
#include "TriggerableManager.h"
#include "AmbientEffectAreaManager.h"
#include "AmbientEffectArea.h"
#include "../ObjectLayoutAccess.h"
#include "../IPlayer.h"
#include "../Weapons/GenericFireArm.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Core/Debug.h"

#include "../../../Core/Ids.h"
#include "../../../Core/System.h"                  
#include "../../IGameLogic.h"                      
#include "../IObject.h"
#include "../../../Math/Vec3.h"
#if !DEDICATED
#include "../../Main/Game.h"
#endif

#include <cmath>
#include <list>

namespace dice {
namespace hfe {

extern IGameLogic* gameLogic;                      

namespace world {

 

 
 
 
TriggerTemplate::TriggerTemplate()
{
    m_refCount = 1;                                   
    m_events = 0;                                     
    m_radius = 0.0f;                                  
    m_triggerId = -1;                                 
    m_chance = 0.0f;                                  
    m_averageTimeBetweenTests = 0.0f;                 
    m_minimumTimeBetweenTriggering = 1.0f;            
    m_triggerForEachActivatingPlayer = false;         
}

 
 
TriggerTemplate::~TriggerTemplate() {}

unsigned int TriggerTemplate::getClassID() const { return CID_TriggerTemplate; }

 
void* TriggerTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_TriggerTemplate)
        return this;
    return BundleTemplate::queryImplementation(classId);
}

 
IObject* TriggerTemplate::createObject() const
{
    return new Trigger(this);
}

 
void TriggerTemplate::setChance(float chance)
/* RECON: different 33:43124 */ {
    if (chance < 0.0f)
        m_chance = 0.0f;
    else if (chance > 1.0f)
        m_chance = 1.0f;
    else
        m_chance = chance;
}

 
 
 
 
void TriggerTemplate::addRef()  { ++m_refCount; }
int  TriggerTemplate::getRef()  { return m_refCount; }
int  TriggerTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}
void* TriggerTemplate::queryInterface(unsigned int iid) const /* RECON: different 33:15711 */ { return BundleTemplate::queryInterface(iid); }

 

 
 
 
Trigger::Trigger(const TriggerTemplate* objectTemplate)
    : Bundle(objectTemplate)
/* RECON: different 33:19767 33:64485 */ {
    m_refCount = 1;                                   
    m_template = objectTemplate;                      
    m_lastTestTick = 0;                               
    m_lastTriggerTick = 0;                            
     
     
    _bool158 = false;                                 
    m_lastRandom = 0x759DC150;                        
}

 
 
Trigger::~Trigger()
/* RECON: different 33:10572 33:46210 33:66351 */ {
    if (triggerManager)
        triggerManager->removeTrigger(this);
     
     
     
}

 
void Trigger::addRef()  { ++m_refCount; }
int  Trigger::getRef()  { return m_refCount; }
int  Trigger::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
void* Trigger::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return const_cast<Trigger*>(this);
    if (iid == IID_IObject) return const_cast<Trigger*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<Trigger*>(this));    
    return 0;
}

 
 
void Trigger::init()
/* RECON: different 33:65091 */ {
    Bundle::init();
    if (triggerManager)
        triggerManager->addTrigger(this);
}

 
 
void Trigger::destroy(bool force)                                    { SimpleObject::destroy(force); }
void Trigger::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
                                                                     { Bundle::handleMessage(message, player, flag); }

 
int   Trigger::getTypes() const  { return m_template->getEvents(); }
float Trigger::getRadius() const { return m_template->getRadius(); }

 
 
bool Trigger::isInArea(const Vec3& point) const
/* RECON: unverified */ {
    const Vec3& position = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__(trigger_arithmetic::distance(position,point)) distance = trigger_arithmetic::distance(position,point);
    return (((m_template->getRadius()))>(distance));
#else
    const float dx = position.x - point.x;
    const float dy = position.y - point.y;
    const float dz = position.z - point.z;
    return m_template->getRadius() > std::sqrt(dz * dz + dy * dy + dx * dx);
#endif
}

 
 
 
bool Trigger::isValid()
/* RECON: different 33:55715 */ {
    if (m_effectors.empty())
        return false;
    return gameLogic->isServer() || !_bool158;
}

 
 
namespace {
inline unsigned int lehmerStep(unsigned int x, unsigned int factor)
/* RECON: unverified */ {
     
    const unsigned int lo = (x & 0xFFFFu) * factor;              
     
     
    const int hi = (static_cast<int>(x) >> 16) * static_cast<int>(factor);
    const int carry = static_cast<int>(lo >> 16) + hi;            
    unsigned int r = (lo & 0xFFFFu)
                   + ((static_cast<unsigned int>(carry) & 0x7FFFu) << 16)
                   + static_cast<unsigned int>(carry >> 15);
    const int reduced = static_cast<int>(r - 0x7FFFFFFFu);       
    return reduced < 0 ? r : static_cast<unsigned int>(reduced);
}
}  

bool Trigger::tryRandomTrigger(float chance)
/* RECON: different 33:30136 */ {
#if DEDICATED && !defined(_MSC_VER)
    if (chance >= 1.0f)  
#else
    if (!(chance < 1.0f))
#endif
        return true;
    unsigned int x = (static_cast<unsigned int>(WorldPref::getTickCount()) & 0x3FFu) + 3793797u;
    x = lehmerStep(x, 24112u);
    x = lehmerStep(x, 26143u);
    m_lastRandom = static_cast<int>(x);               
    const int value = ((static_cast<int>(x) >> 7) | 1) + 1;
    const float f = static_cast<float>(value) * 5.9604645e-08f + 0.0f;    
    return chance > f;
}

 
 
void Trigger::findEffectors()
/* RECON: different 33:44143 */ {
    _bool158 = false;
    if (!triggerableManager)
        Debug(static_cast<DebugType>(6), "Game/Objects/Game/Trigger.cpp", 61, "")
            << "Could not get triggerableManager" << "\n";
    if (!ambientEffectAreaManager)
        Debug(static_cast<DebugType>(6), "Game/Objects/Game/Trigger.cpp", 64, "")
            << "Could not get ambientEffectAreaManager" << "\n";
    if (triggerableManager)
    {
        triggerableManager->getTriggerablesWithTriggerId(m_template->m_triggerId, m_effectors);
        if (ambientEffectAreaManager)
            ambientEffectAreaManager->getAreasWithTriggerId(m_template->m_triggerId, m_effectors);
        for (__typeof__(m_effectors.begin()) it = m_effectors.begin(); it != m_effectors.end(); ++it)
        {
            IObject* object = *it;
            if (object_detail::LayoutAccess::objectTemplate(object)->getClassID() == CID_AmbientEffectAreaTemplate
                && !static_cast<AmbientEffectArea*>(object)->isNetworked())
            {
                _bool158 = false;
                break;
            }
        }
    }
}

 
void getAllPlayers(IObject* object, std::list<IPlayer*>& players)
/* RECON: different 33:65100 */ {
    IPlayerControlObject* control = static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject));
    if (control)
    {
        IPlayer* player = control->getOccupingPlayer();
        if (player && player->getIsAlive())
            players.push_back(player);
    }
    for (IObject* child = object->getChild(); child; child = object_detail::LayoutAccess::sibling(child))
        getAllPlayers(child, players);
}

 
class PCOWithPlayerPredicator : public ObjectPredicator
{
public:
    virtual bool predicate(IObject* object)
    /* RECON: different 33:41927 */ {
        std::list<IPlayer*> players;
        getAllPlayers(object, players);
        const bool hasPlayers = players.size() > 0;
        return hasPlayers;
    }
    virtual unsigned int getFlags() const { return 0; }
    virtual bool performCulling(IObject*) { return true; }
};

 
bool Trigger::checkTriggerArea()
/* RECON: different 33:56614 */ {
    PCOWithPlayerPredicator predicator;
    const Vec3& position = getAbsolutePosition();
    objectManager->getObjectsFromGrid(position, m_template->m_radius, m_objectsInArea, &predicator);
    return m_objectsInArea.size() != 0;
}

 
 
void Trigger::updateOnEvent(TriggerType type, IBase* source)
/* RECON: different 33:11795 */ {
#if DEDICATED && !defined(_MSC_VER)
    const float ticks=((float)((static_cast<unsigned int>(WorldPref::getTickCount())
        - static_cast<unsigned int>(m_lastTriggerTick))));
    const float tickTime=((float)((WorldPref::getTickTime())));  
    const float elapsed=((float)((((ticks))*((tickTime)))));
#else
    const float ticks = static_cast<float>(static_cast<unsigned int>(WorldPref::getTickCount())
        - static_cast<unsigned int>(m_lastTriggerTick));
    const float elapsed = static_cast<float>(ticks * WorldPref::getTickTime());
#endif
    if (m_template->m_minimumTimeBetweenTriggering > elapsed)
        return;
    IBase* cause = 0;
    Vec3 position(0.0f, 0.0f, 0.0f);
    if (type == TriggerType_Weapon)
    {
         
         
        cause = static_cast<GenericFireArm*>(static_cast<IObject*>(source))->getPlayer();
    }
    else if (type == TriggerType_ControlPoint)
    {
        position = static_cast<IObject*>(source)->getAbsolutePosition();
        cause = source;
    }
    else if (type == TriggerType_Object)
        position = static_cast<IObject*>(source)->getAbsolutePosition();
    if (tryRandomTrigger(m_template->m_chance))
        executeTrigger(cause, position, -1);
}

 
 
void Trigger::updateOnTime()
/* RECON: different 33:47616 */ {
    if (!m_lastTestTick)
        m_lastTestTick = WorldPref::getTickCount();
#if DEDICATED && !defined(_MSC_VER)
    const unsigned int ticks = static_cast<unsigned int>(WorldPref::getTickCount())
        - static_cast<unsigned int>(m_lastTriggerTick);
     
    const float count = ((float)((ticks)));
    const float elapsed = trigger_arithmetic::elapsed(count,WorldPref::getTickTime());
#else
    const float ticks = static_cast<float>(static_cast<unsigned int>(WorldPref::getTickCount())
        - static_cast<unsigned int>(m_lastTriggerTick));
    const float elapsed = static_cast<float>(ticks * WorldPref::getTickTime());
#endif
    if (m_template->m_minimumTimeBetweenTriggering > elapsed)
        return;
    std::vector<IObject*> unused;  
    for (__typeof__(m_objectsInArea.begin()) it = m_objectsInArea.begin(); it != m_objectsInArea.end(); ++it)
    {
        IObject* object = *it;
        const int events = m_template->m_events;
        if (events & 4)
        {
            IPhysicsNode* node = static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object));
            if (!node)
                continue;
            const Vec3& speed = node->getAbsolutePositionalSpeed();
#if defined(_WIN32)
             
            const float length = std::sqrt(speed.y * speed.y + speed.z * speed.z + speed.x * speed.x);
#elif DEDICATED && !defined(_MSC_VER)
            const __typeof__(trigger_arithmetic::speed(speed)) length = trigger_arithmetic::speed(speed);
#else
             
            const float length = std::sqrt(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
#endif
            if (!(length > 0.1f))  
                continue;
        }
        else if (!events)
            continue;
        IPlayerControlObject* control = static_cast<IPlayerControlObject*>(object->queryInterface(IID_IPlayerControlObject));
        if (control)
        {
            const Vec3& position = object->getAbsolutePosition();
            IPlayer* player = control->getOccupingPlayer();
            handleTrigger(player, position);
            if (!m_template->m_triggerForEachActivatingPlayer)
                break;
        }
    }
    m_lastTestTick = WorldPref::getTickCount();
}

 
 
void Trigger::handleTrigger(IPlayer* player, const Vec3& position)
/* RECON: different 33:29483 */ {
    const int ticks = static_cast<int>(static_cast<unsigned int>(WorldPref::getTickCount())
        - static_cast<unsigned int>(m_lastTestTick));
    if (ticks <= 0)
        return;
#if DEDICATED && !defined(_MSC_VER)
     
    const float count = static_cast<float>(ticks);
    const double tickTime = WorldPref::getTickTime();
    const float chance = trigger_arithmetic::chance(count,tickTime,
        m_template->m_chance,m_template->m_averageTimeBetweenTests);
#else
    const float elapsed = static_cast<float>(static_cast<float>(ticks) * WorldPref::getTickTime());
    float average = m_template->m_averageTimeBetweenTests;
    if (average < 1.0f)
        average = 1.0f;
    const float fraction = m_template->m_chance / average;
    const float exponent = elapsed < 0.0f ? 0.0f : elapsed > 100.0f ? 100.0f : elapsed;
#if defined(_WIN32)
     
    const float chance = static_cast<float>(1.0 - std::pow(1.0 - fraction, static_cast<double>(exponent)));
#else
    const float chance = 1.0f -
#if DEDICATED && !defined(_MSC_VER)
bf2x87::libPowfStored
#else
std::pow
#endif
(1.0f - fraction, exponent);
#endif
#endif
    if (tryRandomTrigger(chance))
        executeTrigger(player, position, -1);
}

 
 
void Trigger::executeTrigger(IBase* source, const Vec3& position, int effectorIndex)
{
    if (effectorIndex == -1)
    {
        for (std::size_t i = 0; i < m_effectors.size(); ++i)
        {
            const IObjectTemplate* objectTemplate = object_detail::LayoutAccess::objectTemplate(m_effectors[i]);
            const bool ambient = const_cast<IObjectTemplate*>(objectTemplate)->queryImplementation(
                CID_AmbientEffectAreaTemplate) != 0;
#if !DEDICATED
             
            if (!isDedicated() && !ambient)
                m_effectors[i]->handleMessage(
                    static_cast<TemplateMessage>(0), static_cast<IPlayer*>(source), false);
            else
#endif
            if (ambient)
                static_cast<AmbientEffectArea*>(m_effectors[i])->handleAmbientMessage(
                    static_cast<TemplateMessage>(0), static_cast<IPlayer*>(source), position);
        }
    }
    const float elapsed = static_cast<float>(WorldPref::getTickCount()) * WorldPref::getTickTime();
    (void)elapsed;
    m_lastTriggerTick = WorldPref::getTickCount();
}

 
bool TriggerTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:15400 */ {
    if (!BundleTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    out << "ObjectTemplate.triggerId " << m_triggerId << std::endl;
    if (m_radius != 0.0f) out << "ObjectTemplate.radius " << m_radius << std::endl;
    out << "ObjectTemplate.events " << static_cast<unsigned int>(m_events) << std::endl;
    if (m_averageTimeBetweenTests > 0.0f) out << "ObjectTemplate.averageTimeBetweenTests " << m_averageTimeBetweenTests << std::endl;
    if (m_triggerForEachActivatingPlayer) out << "ObjectTemplate.triggerForEachActivatingPlayer 1" << std::endl;
    if (m_chance != 0.0f) out << "ObjectTemplate.chance " << m_chance << std::endl;
    out << "ObjectTemplate.minimumTimeBetweenTriggering " << m_minimumTimeBetweenTriggering << std::endl;
    std::string text = out.str();
    return stream->write(text.c_str(), text.size()) == text.size();
}

}  
}  
}  
