#line 1 "Scene/Object/WorldObjTemplPortal/Sector.h"
 
#ifndef SCENE_OBJECT_WORLDOBJTEMPLPORTAL_SECTOR_H
#define SCENE_OBJECT_WORLDOBJTEMPLPORTAL_SECTOR_H

#include "ISector.h"
#include "PortalManager.h"

namespace dice { namespace hfe { namespace world {

 
class Sector : public ISector
{
public:
    Sector();
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    ~Sector() ;
    void getObjects(std::list<IObject*>& objects) const ;
    void addObject(IObject* object) ;
    void removeObject(IObject* object) ;

    void subscribeEvents(PortalEventType type, IPortalEventCallback* callback);
    void unSubscribeEvents(PortalEventType type, IPortalEventCallback* callback);
    void broadcastEvent(PortalEvent* event) const;

private:
    volatile int m_refCount;                  
    std::set<IObject*> m_objects;    
    std::vector<std::set<IPortalEventCallback*>*> m_callbacks;  
};

} } }
#endif
