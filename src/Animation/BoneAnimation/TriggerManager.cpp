/* RECON: partial 33:3273 */ #line 1 "Animation/BoneAnimation/TriggerManager.cpp"
 

#include "TriggerManager.h"

#include "Trigger.h"

#include "AnimationSystem.h"
#include "../../Core/Debug.h"
#include "../../IO/Stream/IStream.h"
#include <cstring>
#include <sstream>

namespace dice {
namespace anim {


 
 

void setPriosForTrigger(Trigger* trigger, int& counter)
/* RECON: different 33:12027 */ {
    if (!trigger)
        return;

    trigger->setPrio(++counter);

    const std::vector<Trigger*>& children = trigger->getChildren();
    for (std::vector<Trigger*>::const_iterator it = children.begin(); it != children.end(); ++it)
        setPriosForTrigger(*it, counter);
}


 

TriggerManager::TriggerManager(AnimationSystemTemplate* owner)
    : m_activeTrigger(0)
    , m_owner(owner)
/* RECON: unverified */ {
}


 

TriggerManager::~TriggerManager()
/* RECON: different 33:47407 33:56771 */ {
    for (std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::iterator it = m_triggers.begin();
         it != m_triggers.end(); ++it)
    {
        if (it->second)
            delete it->second;                 
    }
    m_triggers.clear();
}


 

Trigger* TriggerManager::createTrigger(const std::string& type, const std::string& name)
/* RECON: different 33:33346 */ {
    if (getTriggerByName(name, false))
        return 0;                                   

    Trigger* trigger = 0;
    if      (type.compare("Trigger") == 0)              trigger = new Trigger();                
    else if (type.compare("PoseTrigger") == 0)          trigger = new PoseTrigger();            
    else if (type.compare("IdleTrigger") == 0)          trigger = new IdleTrigger();            
    else if (type.compare("RandomTrigger") == 0)        trigger = new RandomTrigger();          
    else if (type.compare("MessageTrigger") == 0)       trigger = new MessageTrigger();         
    else if (type.compare("SwitchMessageTrigger") == 0) trigger = new SwitchMessageTrigger();   
    else if (type.compare("MovementTrigger") == 0)      trigger = new MovementTrigger();        
    else if (type.compare("ForwardTrigger") == 0)       trigger = new ForwardTrigger();         
    else if (type.compare("SideTrigger") == 0)          trigger = new SideTrigger();            
    else if (type.compare("UpTrigger") == 0)            trigger = new UpTrigger();              
    else if (type.compare("TurnTrigger") == 0)          trigger = new TurnTrigger();            
    else if (type.compare("LookAroundTrigger") == 0)    trigger = new LookAroundTrigger();      
    else
    {
         
        hfe::Debug(hfe::DEBUGTYPE_6, "Animation/BoneAnimation/TriggerManager.cpp", 125, "")
            << m_owner->getPath() << " " << type << " : type not found";
        return 0;
    }

    m_triggers.insert(std::make_pair(name, trigger));
    m_activeTrigger = trigger;
    trigger->activate();                            
    return trigger;
}

 
 
 
 
Trigger* TriggerManager::getTriggerByName(const std::string& name, bool  )
/* RECON: unverified */ {
    std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::iterator it = m_triggers.find(name);
    return it == m_triggers.end() ? 0 : it->second;
}


 

const std::string& TriggerManager::getName(const Trigger* trigger) const
/* RECON: different 33:43785 */ {
    static const std::string s_notFound("no trigger found");

    if (!trigger)
        return s_notFound;

    for (std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::const_iterator it =
             m_triggers.begin(); it != m_triggers.end(); ++it)
    {
        if (it->second == trigger)
            return it->first;
    }
    return s_notFound;
}


 

void TriggerManager::setActiveTrigger(const std::string& name, Trigger* trigger)
/* RECON: different 33:65613 */ {
    m_activeTrigger = trigger ? trigger : getTriggerByName(name, false);
    if (m_activeTrigger)
        m_activeTrigger->activate();                
}

 
const std::string& TriggerManager::getActiveTrigger() const
{
    return getName(m_activeTrigger);
}


 

Trigger* TriggerManager::getActiveTriggerPtr(Trigger::TriggerType type)
/* RECON: unverified */ {
    if (!m_activeTrigger)
        return 0;
    if (type == Trigger::TRIGGERTYPE_BASE)
        return m_activeTrigger;                     
    return m_activeTrigger->getType() == type ? m_activeTrigger : 0;
}


 

void TriggerManager::deleteTrigger(Trigger* trigger)
/* RECON: different 33:61890 */ {
    if (!trigger)
        return;

    for (std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::iterator it = m_triggers.begin();
         it != m_triggers.end(); ++it)
    {
        it->second->removeChildByPtr(trigger);      
    }

    while (!trigger->m_children.empty())
    {
        Trigger* child = trigger->m_children.front();
        trigger->removeChildByPtr(child);
        deleteTrigger(child);
    }

    m_triggers.erase(getName(trigger));
    delete trigger;                                 
}

 
void TriggerManager::deleteActiveTrigger()
{
    deleteTrigger(m_activeTrigger);
    m_activeTrigger = 0;
}

 
 
void TriggerManager::removeBundleFromAllTriggers(Bundle* bundle)
/* RECON: different 33:27153 */ {
    for (std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::const_iterator it = m_triggers.begin();
         it != m_triggers.end(); ++it)
    {
        it->second->removeBundleByPtr(bundle);      
    }
}


 

void TriggerManager::setPriosForTriggers()
/* RECON: different 33:13203 */ {
    int counter = 0;

    for (std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::iterator it = m_triggers.begin();
         it != m_triggers.end(); ++it)
    {
        if (it->second->isRoot())
            setPriosForTrigger(it->second, counter);
    }
}

 
 
void saveTrigger(Trigger* trigger, hfe::io::IStream* stream)
/* RECON: different 33:26192 */ {
    if (!trigger) return;
    for (__typeof__(trigger->m_children.begin()) it = trigger->m_children.begin(); it != trigger->m_children.end(); ++it)
        saveTrigger(*it, stream);
    if (!trigger->getAlreadySaved())
    {
        trigger->makeScript(stream);
        stream->write("\n", 1);
    }
}

 
void TriggerManager::makeScript(hfe::io::IStream* stream)
/* RECON: different 33:20123 */ {
    const char* header = "\nrem *** Triggers ***\n";
    stream->write(header, static_cast<unsigned int>(std::strlen(header)));
    for (__typeof__(m_triggers.begin()) it = m_triggers.begin(); it != m_triggers.end(); ++it)
        it->second->setAlreadySaved(false);
    for (__typeof__(m_triggers.begin()) it = m_triggers.begin(); it != m_triggers.end(); ++it)
        if (!it->second->m_isChild) saveTrigger(it->second, stream);
}

 
 
std::string TriggerManager::listTriggerTypes()
/* RECON: different 33:66404 */ {
    const char* types[] = { "Trigger", "PoseTrigger", "IdleTrigger", "RandomTrigger",
        "MessageTrigger", "SwitchMessageTrigger", "MovementTrigger", "ForwardTrigger",
        "SideTrigger", "UpTrigger", "TurnTrigger", "LookAroundTrigger", 0 };
    std::stringstream output;
    for (int i = 0; types[i]; ++i) output << types[i] << "\n";
    return output.str();
}

 
void TriggerManager::listTriggers(Trigger* trigger, std::stringstream& output, int indent) const
/* RECON: different 33:29911 */ {
    if (!trigger) return;
    for (int i = 0; i < indent; ++i) output << " ";
    output << getName(trigger) << "\n";
    const std::vector<Trigger*>& children = trigger->m_children;
    for (unsigned int i = 0; i < children.size(); ++i)
        listTriggers(children[i], output, indent + 4);
}

 
std::string TriggerManager::listTriggers() const
/* RECON: different 33:46060 */ {
    std::stringstream output;
    std::map<std::string, Trigger*, hfe::NoCaseStringCompare>::const_iterator it;
    for (it = m_triggers.begin(); it != m_triggers.end(); ++it)
    {
        Trigger* trigger = it->second;
        if (!trigger->m_isChild)
            listTriggers(trigger, output, 0);
    }
    return output.str();
}

 
void TriggerManager::getTriggers(std::vector<std::string> names) const
/* RECON: different 33:19693 */ {
    for (__typeof__(m_triggers.begin()) it = m_triggers.begin(); it != m_triggers.end(); ++it)
        names.push_back(it->first);
}

}  
}  
/* RECON: missing 33:58782 _ZNKSt8_Rb_treeISsSt4pairIKSsPN4dice4anim7TriggerEESt10_Select1stIS6_ENS2_3hfe19NoCaseStringCompareESaIS6_EE4findERS1_ */
