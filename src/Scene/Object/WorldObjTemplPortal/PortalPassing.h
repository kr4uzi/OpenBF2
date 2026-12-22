#line 1 "Scene/Object/WorldObjTemplPortal/PortalPassing.h"
 
#ifndef SCENE_OBJECT_WORLDOBJTEMPLPORTAL_PORTALPASSING_H
#define SCENE_OBJECT_WORLDOBJTEMPLPORTAL_PORTALPASSING_H

#include "IPortalPassing.h"
#include "PortalManager.h"

namespace dice { namespace hfe { namespace world {

 
class PortalPassing : public IPortalPassing
{
public:
    PortalPassing(const Vec3& coordinate, IObject* sector);
    void addRef() ;
    int getRef() ;
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    IObject* getSector() const ;
    void setSector(IObject* sector) ;
    const Vec3& getPortalPassingCoordinate() const ;
    virtual ~PortalPassing();

    void subscribeEvents(PortalEventType type, IPortalEventCallback* callback);
    void unSubscribeEvents(PortalEventType type, IPortalEventCallback* callback);
    void broadcastEvent(PortalEvent* event) const;

private:
    volatile int m_refCount;                   
    Vec3 m_coordinate;                
    IObject* m_sector;                
    std::vector<std::set<IPortalEventCallback*>*> m_callbacks;  
};

} } }
#endif
