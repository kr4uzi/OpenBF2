/* RECON: partial 33:1678 */ #line 1 "Game/Objects/Game/TriggerManager.cpp"
#include <iostream>
#include "TriggerManager.h"
#include "../ObjectLayoutAccess.h"
#include "../../../Core/EventManager.h"

namespace dice { namespace hfe { namespace world {

 
 
TriggerManager* TriggerManager::m_instance = 0;

TriggerManager::TriggerManager()
{
    if (!m_instance)
        m_instance = this;
    m_nextTrigger = m_triggers.begin();
}

 
 
 
TriggerManager::~TriggerManager()
{
    if (m_instance == this)
        m_instance = 0;
    eventManager->unregisterEventHandler(ECCore, this);
}

 
void TriggerManager::removeAll()
{
    m_triggers.clear();
    m_activeTriggers.clear();
    m_nextTrigger = m_triggers.begin();
}

 
 
void TriggerManager::setupTriggerLinks()
{
    std::list<std::list<Trigger*>::iterator> invalid;
    for (std::list<Trigger*>::iterator it = m_triggers.begin(); it != m_triggers.end(); it++)
    {
        Trigger* trigger = *it;
        trigger->findEffectors();
        if (!trigger->isValid())
            invalid.push_back(it);
    }
    for (std::list<std::list<Trigger*>::iterator>::iterator it = invalid.begin(); it != invalid.end(); it++)
        m_triggers.erase(*it);
    m_nextTrigger = m_triggers.begin();
} 

 
void TriggerManager::addTrigger(Trigger* trigger)
{
    m_triggers.push_back(trigger);
}

 
 
void TriggerManager::removeTrigger(Trigger* trigger)
{
    std::list<std::list<Trigger*>::iterator> removed;
    std::list<std::set<Trigger*>::iterator> inactive;
    for (std::list<Trigger*>::iterator it = m_triggers.begin(); it != m_triggers.end(); it++)
    {
        if (*it == trigger)
        {
            for (std::set<Trigger*>::iterator active = m_activeTriggers.begin(); active != m_activeTriggers.end(); active++)
                if (*active == trigger)
                    inactive.push_back(active);
            removed.push_back(it);
        }
    }
    for (std::list<std::list<Trigger*>::iterator>::iterator it = removed.begin(); it != removed.end(); it++)
        m_triggers.erase(*it);
    for (std::list<std::set<Trigger*>::iterator>::iterator it = inactive.begin(); it != inactive.end(); it++)
        m_activeTriggers.erase(*it);
    m_nextTrigger = m_triggers.begin();
} 

 
 
void TriggerManager::handleEvent(TriggerType type, IObject* source, int triggerId)
{
    if (!source)
        return;
    if (type == TriggerType_Weapon)
    {
        for (std::set<Trigger*>::iterator it = m_activeTriggers.begin(); it != m_activeTriggers.end(); ++it)
        {
            Trigger* trigger = *it;
            if ((triggerId == -1 || static_cast<const TriggerTemplate*>(
                    object_detail::LayoutAccess::objectTemplate(trigger))->m_triggerId == triggerId)
                && (trigger->getTypes() & type)
                && trigger->isInArea(source->getAbsolutePosition()))
                trigger->updateOnEvent(type, source);
        }
    }
    else if (type == TriggerType_ControlPoint)
    {
        for (std::list<Trigger*>::iterator it = m_triggers.begin(); it != m_triggers.end(); it++)
        {
            Trigger* trigger = *it;
            if ((triggerId == -1 || static_cast<const TriggerTemplate*>(
                    object_detail::LayoutAccess::objectTemplate(trigger))->m_triggerId == triggerId)
                && (trigger->getTypes() & type))
                trigger->updateOnEvent(type, source);
        }
    }
    else if (type == TriggerType_Object)
    {
        for (std::list<Trigger*>::iterator it = m_triggers.begin(); it != m_triggers.end(); it++)
        {
            Trigger* trigger = *it;
            if ((triggerId == -1 || static_cast<const TriggerTemplate*>(
                    object_detail::LayoutAccess::objectTemplate(trigger))->m_triggerId == triggerId)
                && (trigger->getTypes() & type)
                && trigger->isInArea(source->getAbsolutePosition()))
                trigger->updateOnEvent(type, source);
        }
    }
}

 
 
void TriggerManager::handleUpdate(float, unsigned int)
{
    int tested = 0;
    std::list<Trigger*>::iterator it(0);
    if (m_nextTrigger == m_triggers.end())
        m_nextTrigger = m_triggers.begin();
    std::list<Trigger*> activated;
    std::list<Trigger*> unused;
    int maxTests = 3;
    {
    while (m_nextTrigger != m_triggers.end())
    {
        Trigger* trigger = *m_nextTrigger;
        if (m_activeTriggers.find(trigger) == m_activeTriggers.end() && trigger->checkTriggerArea())
        {
            activated.push_back(trigger);
            if ((trigger->getTypes() & 1) || (trigger->getTypes() & 4))
                trigger->updateOnTime();
        }
        tested++;
        m_nextTrigger++;
        if (tested >= maxTests)
            break;
    }
    }
    std::list<Trigger*> deactivated;
    for (std::set<Trigger*>::iterator it = m_activeTriggers.begin(); it != m_activeTriggers.end(); it++)
    {
        Trigger* trigger = *it;
        if (!trigger->checkTriggerArea())
            deactivated.push_back(trigger);
        else if ((trigger->getTypes() & 1) || (trigger->getTypes() & 4))
            trigger->updateOnTime();
    }
    for (std::list<Trigger*>::iterator a = activated.begin(); a != activated.end(); a++)
        m_activeTriggers.insert(*a);
    for (std::list<Trigger*>::iterator it = deactivated.begin(); it != deactivated.end(); it++)
        m_activeTriggers.erase(*it);
} 

 
 
void TriggerManager::handleEvent(EventCategory, unsigned int, EventNode*, void*) {}

} } }
