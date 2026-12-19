/* RECON: partial 33:3889 */ #include <iostream>
#include "EventManager.h"
namespace dice {
namespace hfe {
unsigned int EventManager::insertEvent(EventNode* node, float delay)
/* RECON: different 33:42836 */ /* recon:slot_33_42836 */ {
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
} /* end:slot_33_42836 */
}
}
namespace dice {
namespace hfe {
void EventManager::popEvent()
/* RECON: different 33:38984 */ /* recon:slot_33_38984 */ {
    EventNode* node = m_pendingEvents;
    if (node == 0)
        return;

    m_pendingEvents = node->m_next;
    node->release();
} /* end:slot_33_38984 */
}
}
namespace dice {
namespace hfe {
bool EventManager::processEvents(float deltaTime)
/* RECON: different 33:31623 */ /* recon:slot_33_31623 */ {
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
        while (m_time >= node->m_time);
    }

    return true;
} /* end:slot_33_31623 */
}
}

namespace dice {
namespace hfe {
bool EventManager::removeEvent(unsigned int eventId)
/* RECON: different 33:19568 */ /* recon:slot_33_19568 */ {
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
} /* end:slot_33_19568 */
}
}
namespace dice {
namespace hfe {
void EventManager::dispatchEvent(EventNode* node)
/* RECON: different 33:50193 */ /* recon:slot_33_50193 */ {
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

    node->m_time = m_time;

    Handler* h = m_handlers[node->m_category];
    while (h != 0)
    {
        h->m_listener->handleEvent(node->m_category, id, node, userData);
        h = h->m_next;
    }

    --m_dispatchDepth;
} /* end:slot_33_50193 */
}
}
namespace dice {
namespace hfe {
bool EventManager::registerEventHandler(EventCategory category, IEventListener* listener, int priority)
/* RECON: different 33:27499 */ /* recon:slot_33_27499 */ {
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
} /* end:slot_33_27499 */
}
}
namespace dice {
namespace hfe {
bool EventManager::unregisterEventHandler(EventCategory category, IEventListener* listener)
/* RECON: different 33:63909 */ /* recon:slot_33_63909 */ {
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
} /* end:slot_33_63909 */
}
}
namespace dice {
namespace hfe {
void EventManager::unregisterAllHandlers()
/* recon:slot_33_41897 */ {
    for (int i = 0; i <= 11; ++i)
    {
        while (m_handlers[i] != 0)
        {
            Handler* node = m_handlers[i];
            m_handlers[i] = node->m_next;
            delete node;
        }
    }
} /* end:slot_33_41897 */
}
}
