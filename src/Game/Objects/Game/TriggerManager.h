#line 1 "Game/Objects/Game/TriggerManager.h"
 
 
 
#ifndef GAME_OBJECTS_GAME_TRIGGERMANAGER_H
#define GAME_OBJECTS_GAME_TRIGGERMANAGER_H

#include "Trigger.h"
#include "../../IEventListener.h"
#include <list>
#include <set>

namespace dice { namespace hfe { namespace world {
class TriggerManager : public IEventListener
{
public:
    TriggerManager();
    ~TriggerManager();
    void removeAll();
    void setupTriggerLinks();
    void addTrigger(Trigger* trigger);
    void removeTrigger(Trigger* trigger);
    void handleEvent(TriggerType type, IObject* source, int triggerId);
    void handleUpdate(float deltaTime, unsigned int tick);
    virtual void handleEvent(EventCategory, unsigned int, EventNode*, void*);

    static TriggerManager* m_instance;

private:
    std::list<Trigger*> m_triggers;               
    std::set<Trigger*> m_activeTriggers;          
    std::list<Trigger*>::iterator m_nextTrigger;  
};
extern TriggerManager* triggerManager;
} } }
#endif
