/* RECON: partial */ #line 1 "Scene/Object/WorldObjTemplPortal/PortalManager.h"
 
 
 

#ifndef SCENE_OBJECT_WORLDOBJTEMPLPORTAL_PORTALMANAGER_H      
#define SCENE_OBJECT_WORLDOBJTEMPLPORTAL_PORTALMANAGER_H

#include <list>
#include <map>
#include <set>
#include <vector>

#include "../../../Core/IBase.h"
#include "../../../Math/Vec3.h"             
#include "IPortalPassing.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class PortalEvent;

 
 
class IPortalEventCallback
{
public:
    virtual void handleEvent(PortalEvent* event) = 0;                            
};
class PortalPassing;
class Sector;

 
 
 

#ifndef ENUMDEF_PortalEventType
#define ENUMDEF_PortalEventType
enum PortalEventType
{
    PORTAL_EVENT_ENTER_SECTOR = 0,       
    PORTAL_EVENT_LEAVE_SECTOR = 1,       

    NUM_PORTAL_EVENT_TYPES    = 2        
                                         
};
#endif


 
 
class IPortalManager : public IBase
{
public:
     
    virtual ~IPortalManager() /* RECON: unverified */ {}

     
     
     
     
     
    virtual void registerPortalPassingObject(IObject* object,
                                             const Vec3& portalPassingCoordinate)   = 0;   
    virtual void unRegisterPortalPassingObject(IObject* object)                     = 0;   

     
    virtual void registerSectorObject(IObject* object)                              = 0;   
    virtual void unRegisterSectorObject(IObject* object)                            = 0;   

     
    virtual void subscribeGlobalEvents(PortalEventType type,
                                       IPortalEventCallback* callback)              = 0;   
    virtual void unSubscribeGlobalEvents(PortalEventType type,
                                         IPortalEventCallback* callback)            = 0;   

     
    virtual bool subscribePortalPassingObjectEvents(PortalEventType type,
                                                    IObject* object,
                                                    IPortalEventCallback* callback) = 0;   
    virtual bool unSubscribePortalPassingObjectEvents(PortalEventType type,
                                                      IObject* object,
                                                      IPortalEventCallback* callback) = 0; 
    virtual bool subscribeSectorEvents(PortalEventType type,
                                       IObject* object,
                                       IPortalEventCallback* callback)              = 0;   
    virtual bool unSubscribeSectorEvents(PortalEventType type,
                                         IObject* object,
                                         IPortalEventCallback* callback)            = 0;   

    virtual void update(float deltaTime)                                            = 0;   
    virtual void renderStats()                                                      = 0;   
};

 
class PortalManager : public IPortalManager
{
public:
     
     
     
     

     
     
    struct PassingObjectData
    {
          Vec3           lastPosition;  
          PortalPassing* portalPassing;
    };

     
     
    struct PortalCollision
    {
          int      portalId;               
          Vec3     intersectionNormal;
          Vec3     intersectionPosition;
          IObject* portalObject;           
          Sector*  sector;                 
                                                     
          float    distance;               
    };

    PortalManager();

     
    virtual void  addRef();                                              
    virtual int   getRef();                                              
    virtual int   release();                                             
    virtual void* queryInterface(unsigned int iid) const;                

    virtual ~PortalManager();                                            


    virtual void registerPortalPassingObject(IObject* object,
                                             const Vec3& portalPassingCoordinate);   
    virtual void unRegisterPortalPassingObject(IObject* object);                     
    virtual void registerSectorObject(IObject* object);                              
    virtual void unRegisterSectorObject(IObject* object);                            
    virtual void subscribeGlobalEvents(PortalEventType type,
                                       IPortalEventCallback* callback);              
    virtual void unSubscribeGlobalEvents(PortalEventType type,
                                         IPortalEventCallback* callback);            
    virtual bool subscribePortalPassingObjectEvents(PortalEventType type,
                                                    IObject* object,
                                                    IPortalEventCallback* callback); 
    virtual bool unSubscribePortalPassingObjectEvents(PortalEventType type,
                                                      IObject* object,
                                                      IPortalEventCallback* callback); 
    virtual bool subscribeSectorEvents(PortalEventType type,
                                       IObject* object,
                                       IPortalEventCallback* callback);              
    virtual bool unSubscribeSectorEvents(PortalEventType type,
                                         IObject* object,
                                         IPortalEventCallback* callback);            
    virtual void update(float deltaTime);                                
    virtual void renderStats();                                          

     

     
     
     
    void broadcastEvent(PortalEvent* event) const;

     
     
     
     
     
     
    PortalCollision* checkAddPortalCollision(std::list<PortalCollision*>& collisions,
                                            IObject* object,
                                            const Vec3& from,
                                            const Vec3& to,
                                            bool twoSided) const;

     
    void setShowStats(bool on);
    bool getShowStats() const;                                           
    void setDebugLevel(int level);
    int  getDebugLevel() const;

private:
     
     
      int m_refCount;                      
                                                     
                                                     

     
     
     
     
      std::map<IObject*, PassingObjectData*> m_passingObjects;

     
     
      std::set<IObject*> m_sectorObjects;

     
     
      std::vector<std::set<IPortalEventCallback*>*> m_globalCallbacks;

      bool m_showStats;                    
       
      int  m_debugLevel;                   
};

 
 
 
extern IBase* portalManager;

}  
}  
}  

#endif  
