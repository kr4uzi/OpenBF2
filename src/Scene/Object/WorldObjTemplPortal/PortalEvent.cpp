/* RECON: partial 33:3098 */ #line 1 "Scene/Object/WorldObjTemplPortal/PortalEvent.cpp"
 
#include "PortalEvent.h"

namespace dice { namespace hfe { namespace world {

 
PortalEvent::PortalEvent(PortalEventType type, IObject* passingObject, IObject* portalObject,
                         unsigned int portalId)
    : m_type(type), m_passingObject(passingObject), m_portalObject(portalObject), m_portalId(portalId)
{
}

 
PortalEvent::~PortalEvent()
{
}

 
PortalEventType PortalEvent::getType() const
{
    return m_type;
}

 
unsigned int PortalEvent::getPortalId() const
{
    return m_portalId;
}

 
IObject* PortalEvent::getPassingObject() const { return m_passingObject; }
IObject* PortalEvent::getPortalObject() const { return m_portalObject; }

} } }
