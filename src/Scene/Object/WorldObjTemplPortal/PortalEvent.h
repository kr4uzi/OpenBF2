#line 1 "Scene/Object/WorldObjTemplPortal/PortalEvent.h"
 
#ifndef SCENE_OBJECT_WORLDOBJTEMPLPORTAL_PORTALEVENT_H
#define SCENE_OBJECT_WORLDOBJTEMPLPORTAL_PORTALEVENT_H

#include "PortalManager.h"

namespace dice { namespace hfe { namespace world {

class PortalEvent
{
public:
     
    PortalEvent(PortalEventType type, IObject* passingObject, IObject* portalObject,
                unsigned int portalId);
    virtual ~PortalEvent();

    PortalEventType getType() const;
    IObject* getPassingObject() const;
    IObject* getPortalObject() const;
    unsigned int getPortalId() const;

private:
     
    PortalEventType m_type;      
    IObject* m_passingObject;    
    IObject* m_portalObject;     
    unsigned int m_portalId;    
};

} } }
#endif
