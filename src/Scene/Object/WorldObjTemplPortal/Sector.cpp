/* RECON: partial 33:3118 */ #line 1 "Scene/Object/WorldObjTemplPortal/Sector.cpp"
 
#include "Sector.h"
#include "PortalEvent.h"
#include "../../../Core/Ids.h"
#include <new>

namespace dice { namespace hfe { namespace world {

 
Sector::Sector() : m_refCount(1)
{
    for (int type = 0; type < NUM_PORTAL_EVENT_TYPES; ++type)
#if defined(_WIN32)
         
        m_callbacks.push_back(new (std::nothrow) std::set<IPortalEventCallback*>());
#else
         
        m_callbacks.push_back(new std::set<IPortalEventCallback*>());
#endif
}

 
Sector::~Sector()
/* RECON: different 33:22143 33:51156 33:56708 */ {
    for (std::vector<std::set<IPortalEventCallback*>*>::iterator it = m_callbacks.begin();
         it != m_callbacks.end(); ++it)
        delete *it;
}

 
void Sector::addRef() { ++m_refCount; }

 
int Sector::getRef() { return m_refCount; }

 
int Sector::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
void* Sector::queryInterface(unsigned int iid) const
/* RECON: different 33:36324 */ {
    if (iid == IID_IBase || iid == IID_ISector)
        return const_cast<Sector*>(this);
    return 0;
}

 
void Sector::getObjects(std::list<IObject*>& objects) const
{
    for (std::set<IObject*>::const_iterator it = m_objects.begin(); it != m_objects.end(); ++it)
        objects.push_back(*it);
}

 
void Sector::addObject(IObject* object) { m_objects.insert(object); }

 
void Sector::removeObject(IObject* object) { m_objects.erase(object); }

 
void Sector::subscribeEvents(PortalEventType type, IPortalEventCallback* callback)
{
    m_callbacks[type]->insert(callback);
}

 
void Sector::unSubscribeEvents(PortalEventType type, IPortalEventCallback* callback)
{
    m_callbacks[type]->erase(callback);
}

 
void Sector::broadcastEvent(PortalEvent* event) const
{
    std::set<IPortalEventCallback*>* callbacks = m_callbacks[event->getType()];
    for (std::set<IPortalEventCallback*>::iterator it = callbacks->begin();
         it != callbacks->end(); ++it)
        (*it)->handleEvent(event);
}

} } }
