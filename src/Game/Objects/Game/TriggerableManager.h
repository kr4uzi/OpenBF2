#line 1 "Game/Objects/Game/TriggerableManager.h"
 
#ifndef GAME_OBJECTS_GAME_TRIGGERABLEMANAGER_H
#define GAME_OBJECTS_GAME_TRIGGERABLEMANAGER_H

#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace dice { namespace hfe { namespace world {
class IObject;
class Triggerable;
class TriggerableTemplate;
class TriggerableTarget;
class TriggerableTargetTemplate;

 
 
class TriggerableManager
{
public:
    TriggerableManager();
    virtual ~TriggerableManager();
    void handleUpdate(float deltaTime, unsigned int tick);
    bool hasActivePartner(Triggerable* trigger);
    void activateTrigger(Triggerable* trigger);
    bool alreadyActive(Triggerable* trigger);
    void addTriggerable(Triggerable* trigger);
    void addTriggerableTemplate(TriggerableTemplate* objectTemplate);
    void removeTriggerable(Triggerable* trigger);
    bool getTriggerablesWithTriggerId(int triggerId, std::vector<IObject*>& objects);
    Triggerable* getTriggerableFromId(int id);
    void addTriggerableTarget(TriggerableTarget* target);
    void addTriggerableTargetTemplate(TriggerableTargetTemplate* objectTemplate);
    void removeTriggerableTarget(TriggerableTarget* target);
    TriggerableTarget* getTriggerableTargetByName(std::string name);
    void reset();
    void refresh();

    static TriggerableManager* m_instance;

private:
    std::list<Triggerable*> m_triggerables;                         
    std::list<TriggerableTemplate*> m_templates;                    
    std::list<TriggerableTarget*> m_targets;                        
    std::list<TriggerableTargetTemplate*> m_targetTemplates;        
    std::map<int, Triggerable*> m_byId;                             
    std::list<Triggerable*>::iterator m_nextTriggerable;            
    std::set<Triggerable*> m_active;                               
    std::list<TriggerableTarget*>::iterator m_nextTarget;           
    std::set<TriggerableTarget*> m_activeTargets;                   
};
extern TriggerableManager* triggerableManager;
} } }
#endif
