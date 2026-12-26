/* RECON: partial 33:3889 */ #line 1 "Core/EventManager.cpp"
 
 
 
 
 
#include <iostream>
#include "EventManager.h"
#include <cstdio>        
#include <cstdlib>       
#if defined(_WIN32)
#  include <windows.h>   
#endif

#include "Debug.h"       
#include "IBase.h"       
#include "Ids.h"         
#if !DEDICATED
#include "ContentError.h"
#include "../Game/Main/Game.h"
#endif


namespace dice {
namespace hfe {

 

 
 
EventManager::EventManager()
    : m_refCount(1),
      m_updateCount(0),
      m_dispatchDepth(0),
      m_pendingEvents(0),
      m_time(0.0),
      m_nextEventId(1)
{
    for (int i = 0; i <= 11; ++i)        
        m_handlers[i] = 0;
}

 


 
 
 
EventManager::~EventManager()
/* RECON: different 33:51084 33:53169 33:62418 */ {
    removePendingEvents();

    bool leaked = false;
    for (int i = 0; i <= 11; ++i)
    {
        int count = 0;
        for (Handler* h = m_handlers[i]; h != 0; h = h->m_next)
            ++count;
        if (count > 0)                   
            leaked = true;
    }

     
     
    if (leaked && std::getenv("BF2_EVENT_LEAK_PROBE"))
    {
        for (int i = 0; i <= 11; ++i)
            for (Handler* h = m_handlers[i]; h != 0; h = h->m_next)
            {
                void* const listener = static_cast<void*>(h->m_listener);
                void* vtable = 0;
#if defined(_WIN32)
                if (listener && !IsBadReadPtr(listener, sizeof(void*)))
                    vtable = *static_cast<void**>(listener);
#endif
                std::fprintf(stderr, "[event-leak] category %d listener %p priority %d vtable %p\n",
                             i, listener, h->m_priority, vtable);
            }
        std::fflush(stderr);
    }

    if (leaked)
        Debug(DEBUGTYPE_6, "Core/EventManager.cpp", 51)
            << "EventManager leaked, event listeners not unregistered by their systems. "
               "Must fix this or game/level restarts fails";
}

 


 
 
int EventManager::addRef()
{
    return ++m_refCount;
}


int EventManager::getRef()
{
    return m_refCount;
}


 
 
int EventManager::release()
{
    int newCount = --m_refCount;
    if (newCount == 0 && this != 0)
        delete this;
    return newCount;
}


 
 
 
void* EventManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<EventManager*>(this);
    if (iid == IID_IEventManager)
        return const_cast<EventManager*>(this);
    return 0;
}

 


 
 
 
 
 
 
unsigned int EventManager::postEvent(EventCategory category, EventNode* node, float delay)
/* RECON: different 33:46017 */ {
    if (node == 0)
        return 0;

    if (m_handlers[category] == 0)       
    {
        node->release();
        return 0;
    }

#if !DEDICATED
     
     
     
     
    int type;
    if (!isDedicated() && node->getType() != -1 && category != 4 &&
        m_eventNames[category].find(type = node->getType()) == m_eventNames[category].end())
        reportContentError("Core/EventManager.cpp", 162, "Attempted use of unregistred event",
            std::to_string(category) + ":" + std::to_string(type));
#endif
    node->m_category = category;

    if (delay > 0.0f)
        return insertEvent(node, delay);

    dispatchEvent(node);
    node->release();
    return 0;
}

 
 
 
unsigned int EventManager::postEvent(EventCategory category, unsigned int id, void* data, float delay)
/* RECON: different 33:40070 */ {
#if !DEDICATED
     
     
     
     
    if (!isDedicated() && id != static_cast<unsigned int>(-1) &&
        category != 4 && category != 2 &&
        m_eventNames[category].find(id) == m_eventNames[category].end())
        reportContentError("Core/EventManager.cpp", 112, "Attempted use of unregistred event",
            std::to_string(category) + ":" + std::to_string(static_cast<int>(id)));
#endif
    if (delay > 0.0f)
    {
        NotificationEventNode* node = new NotificationEventNode(id, data);
        return this->postEvent(category, node, delay);           
    }

    if (m_dispatchDepth != 0)
    {
        NotificationEventNode* node = new NotificationEventNode(id, data);
        this->postEvent(category, node, 0.0f);                   
        return 0;
    }

    m_notificationNode.m_id       = id;               
    m_notificationNode.m_data     = data;             
    m_notificationNode.m_category = category;         
    dispatchEvent(&m_notificationNode);
    return 0;
}


 
 
 
unsigned int EventManager::postEventNextUpdate(EventCategory category, EventNode* node)
/* RECON: different 33:47568 */ {
    if (node == 0)
        return 0;

    if (m_handlers[category] == 0)
    {
        node->release();
        return 0;
    }

#if !DEDICATED
     
     
     
    int type;
    if (!isDedicated() && node->getType() != -1 && category != 4 &&
        m_eventNames[category].find(type = node->getType()) == m_eventNames[category].end())
        reportContentError("Core/EventManager.cpp", 202, "Attempted use of unregistred event",
            std::to_string(category) + ":" + std::to_string(type));
#endif
    node->m_category = category;
    return insertEvent(node, 0.0f);
}

 
 
static int stub_9(int*) /* RECON: stub 33:51084 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_9(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_9(a); } return x+y+z; }  
void EventManager::removePendingEvents()
{
    while (m_pendingEvents != 0)
        popEvent();
}

 


 
 
 
 
bool EventManager::registerEvent(EventCategory category, unsigned int id, const std::string& name)
/* RECON: different 33:38281 */ {
    std::map<unsigned int, std::string>& names = m_eventNames[category];

    std::map<unsigned int, std::string>::iterator it = names.find(id);
    if (it == names.end())
    {
        names.insert(std::pair<unsigned int, std::string>(id, name));
        return true;
    }

     
     
    Debug(DEBUGTYPE_6, "Core/EventManager.cpp", 73)
        << "Event " << id << " in cat " << category << " already registed as " << it->second;
    return false;
}


 
 
bool EventManager::unregisterEvent(EventCategory category, unsigned int id)
/* RECON: different 33:47643 */ {
    std::map<unsigned int, std::string>& names = m_eventNames[category];

    if (names.find(id) == names.end())
    {
        Debug(DEBUGTYPE_6, "Core/EventManager.cpp", 90)
            << "Trying to unregister unregistred event";
        return false;
    }

    names.erase(id);
    return true;
}

 
 
 
unsigned int EventManager::postEventNextUpdate(EventCategory category, unsigned int id, void* data)
{
    NotificationEventNode* node = new NotificationEventNode(id, data);
    return this->postEventNextUpdate(category, node);            
}


 
 
void EventManager::dispatchEvent(EventNode* node)
{
    ++m_dispatchDepth;

    unsigned int id;
    void*        userData;
    if (node->getType() == -1)
    {
         
         
        NotificationEventNode* n = static_cast<NotificationEventNode*>(node);
        id       = n->m_id;
        userData = n->m_data;
    }
    else
    {
        id       = static_cast<unsigned int>(node->getType());
        userData = node;
    }

     
     
    Handler* h = m_handlers[node->m_category];
    node->m_time = m_time;

    while (h != 0)
    {
        h->m_listener->handleEvent(node->m_category, id, node, userData);
        h = h->m_next;
    }

    --m_dispatchDepth;
}


 
 
 
bool EventManager::processEvents(float deltaTime)
/* RECON: different 33:31623 */ {
    EventNode* node = m_pendingEvents;

    m_time += deltaTime;
    ++m_updateCount;

    if (node != 0 && m_time >= node->m_time)
    {
        do
        {
            if (node->m_updateStamp == m_updateCount)
                break;                   

            dispatchEvent(node);
            popEvent();

            node = m_pendingEvents;
            if (node == 0)
                break;
        }
        while (node->m_time <= m_time);
    }

    return true;
}

 
 
 
 
void EventManager::popEvent()
/* RECON: different 33:38984 */ {
    EventNode* node = m_pendingEvents;
    if (node == 0)
        return;

    m_pendingEvents = node->m_next;
    node->release();
}

 
 
 
bool EventManager::removeEvent(unsigned int eventId)
/* RECON: different 33:19568 */ {
    if (eventId == 0)
        return false;

    EventNode* cur = m_pendingEvents;
    if (cur == 0)
        return false;

    EventNode* prev = 0;
    if (eventId != cur->m_eventId)
    {
        do
        {
            prev = cur;
            cur  = cur->m_next;
            if (cur == 0)
                return false;
        }
        while (eventId != cur->m_eventId);
    }

    if (prev != 0)
        prev->m_next = cur->m_next;
    else
        m_pendingEvents = 0;             

    cur->release();
    return true;
}


 
 
 
 
unsigned int EventManager::insertEvent(EventNode* node, float delay)
/* RECON: different 33:42836 */ {
    double due = m_time + delay;

    node->m_updateStamp = m_updateCount;
    node->m_time        = due;
    node->m_eventId     = m_nextEventId++;

    EventNode* cur = m_pendingEvents;
    if (cur == 0)
    {
        node->m_next    = 0;
        m_pendingEvents = node;
        return node->m_eventId;
    }

    if (due < cur->m_time)
    {
        m_pendingEvents = node;          
    }
    else
    {
        EventNode* prev;
        do
        {
            prev = cur;
            cur  = cur->m_next;
        }
        while (cur != 0 && due >= cur->m_time);
        prev->m_next = node;
    }
    node->m_next = cur;                  
    return node->m_eventId;
}


 
 
 
bool EventManager::registerEventHandler(EventCategory category, IEventListener* listener, int priority)
/* RECON: different 33:27499 */ {
    if (listener == 0 || category > 12)      
        return false;

    Handler* node = new Handler;             
    node->m_next     = 0;
    node->m_listener = listener;
    node->m_priority = priority;

    Handler* cur = m_handlers[category];
    if (cur == 0)
    {
        m_handlers[category] = node;
        return true;
    }

    Handler* prev = 0;
    while (cur->m_priority < priority)
    {
        prev = cur;
        cur  = cur->m_next;
        if (cur == 0)
        {
            prev->m_next = node;             
            return true;
        }
    }

    node->m_next = cur;
    if (prev != 0)
        prev->m_next = node;
    else
        m_handlers[category] = node;
    return true;
}

 


 
 
 
bool EventManager::unregisterEventHandler(EventCategory category, IEventListener* listener)
/* RECON: different 33:63909 */ {
    if (listener == 0 || category > 12)
        return false;

    Handler* head = m_handlers[category];
    if (head == 0)
        return false;

    Handler* cur  = head;
    Handler* prev = head;
    if (cur->m_listener != listener)
    {
        do
        {
            prev = cur;
            cur  = cur->m_next;
            if (cur == 0)
                return false;
        }
        while (cur->m_listener != listener);
    }

    if (cur == head)
        m_handlers[category] = cur->m_next;
    else
        prev->m_next = cur->m_next;

    delete cur;                              
    return true;
}


 
 
 
void EventManager::unregisterAllHandlers()
{
    for (int i = 0; i <= 11; ++i)
    {
        while (m_handlers[i] != 0)
        {
            Handler* node = m_handlers[i];
            m_handlers[i] = node->m_next;
            delete node;
        }
    }
}

 


 
IBase* EventManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    EventManager* self = new EventManager();         
    void* itf = self->queryInterface(iid);
    if (itf == 0)
        self->release();
    return static_cast<IBase*>(itf);
}

}  
}  
