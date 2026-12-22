/* RECON: partial 33:3112 */ #line 1 "Scene/Object/WorldObjTemplPortal/PortalPassing.cpp"
 
#include "PortalPassing.h"
#include "PortalEvent.h"
#include "../../../Core/Ids.h"
#include <new>

namespace dice { namespace hfe { namespace world {

 
PortalPassing::PortalPassing(const Vec3& coordinate, IObject* sector)
    : m_refCount(1), m_coordinate(coordinate), m_sector(sector)
/* RECON: different 33:30828 33:47453 */ {
    for (int type = 0; type < NUM_PORTAL_EVENT_TYPES; ++type)
#if defined(_WIN32)
         
        m_callbacks.push_back(new (std::nothrow) std::set<IPortalEventCallback*>());
#else
         
        m_callbacks.push_back(new std::set<IPortalEventCallback*>());
#endif
}

 
PortalPassing::~PortalPassing()
/* RECON: different 33:10804 33:19887 33:66792 */ {
    for (std::vector<std::set<IPortalEventCallback*>*>::iterator it = m_callbacks.begin();
         it != m_callbacks.end(); ++it)
        delete *it;
}

 
void PortalPassing::addRef() { ++m_refCount; }

 
int PortalPassing::getRef() { return m_refCount; }

 
int PortalPassing::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
void* PortalPassing::queryInterface(unsigned int iid) const
/* RECON: different 33:44807 */ {
    if (iid == IID_IBase || iid == IID_IPortalPassing)
        return const_cast<PortalPassing*>(this);
    return 0;
}

 
IObject* PortalPassing::getSector() const { return m_sector; }

 
void PortalPassing::setSector(IObject* sector) { m_sector = sector; }

 
const Vec3& PortalPassing::getPortalPassingCoordinate() const { return m_coordinate; }

 
void PortalPassing::subscribeEvents(PortalEventType type, IPortalEventCallback* callback)
{
    m_callbacks[type]->insert(callback);
}

 
void PortalPassing::unSubscribeEvents(PortalEventType type, IPortalEventCallback* callback)
{
    m_callbacks[type]->erase(callback);
}

 
void PortalPassing::broadcastEvent(PortalEvent* event) const
{
    std::set<IPortalEventCallback*>* callbacks = m_callbacks[event->getType()];
    for (std::set<IPortalEventCallback*>::iterator it = callbacks->begin();
         it != callbacks->end(); ++it)
        (*it)->handleEvent(event);
}

} } }
