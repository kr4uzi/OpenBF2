/* RECON: partial */ #line 1 "Physics/ResponsePhysicsManager.h"
 
 
 
 
 

#ifndef PHYSICS_RESPONSEPHYSICSMANAGER_H      
#define PHYSICS_RESPONSEPHYSICSMANAGER_H

#include "../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

 
 
class IObject;
class IResponsePhysics;

 
 
 
#ifndef DICE_HFE_WORLD_RESPONSEPHYSICSLIST_DEFINED
#define DICE_HFE_WORLD_RESPONSEPHYSICSLIST_DEFINED
struct ResponsePhysicsList
{
    IResponsePhysics* head;      
    IResponsePhysics* tail;      
};
#endif

 
class IResponsePhysicsManager : public IBase
{
public:
     
     
    virtual ~IResponsePhysicsManager() /* RECON: unverified */ {}

    virtual void addObject(IObject* obj)                    = 0;    
    virtual void removeObject(IObject* obj)                 = 0;    

     
    virtual void update(float deltaTime, IObject* obj)      = 0;    

    virtual void reset()                                    = 0;    
    virtual void resetCachedCollisionObjects()              = 0;    

    virtual void startFrame()                               = 0;    
    virtual void stopFrame()                                = 0;    
    virtual void postFrameUpdate()                          = 0;    
};

 
 
 
class ResponsePhysicsManager : public IResponsePhysicsManager
{
public:
    ResponsePhysicsManager();
    virtual ~ResponsePhysicsManager();                               

    virtual void  addRef();                                          
    virtual int   getRef();                                          
    virtual int   release();                                         
    virtual void* queryInterface(unsigned int iid) const;            

    virtual void addObject(IObject* obj);                            
    virtual void removeObject(IObject* obj);                         
    virtual void update(float deltaTime, IObject* obj);              
    virtual void reset();                                            
    virtual void resetCachedCollisionObjects();                      
    virtual void startFrame();                                       
    virtual void stopFrame();                                        
    virtual void postFrameUpdate();                                  

private:
     
    void setPrevTransformationForResponseList(ResponsePhysicsList& list);
    void updateSingleObject(float deltaTime, IObject* obj);
    void updateAllObjects(float deltaTime);

    void getCollisionObjects(IObject* obj, float a, float b);
    void checkPointObjectVsObjects(float dt, IObject* obj);
    void checkRotationalPointObjectVsObjects(float dt, IObject* obj);
    void checkMeshObjectVsObjects(float dt, IObject* obj);
    void checkSoldierObjectVsObjects(float dt, IObject* obj);

    int                 m_refCount;                              
    ResponsePhysicsList m_responsePhysicsList;                    
    ResponsePhysicsList m_pointResponsePhysicsList;               
    ResponsePhysicsList m_rotationalPointResponsePhysicsList;     
    ResponsePhysicsList m_soldierResponsePhysicsList;             
    ResponsePhysicsList m_childResponsePhysicsList;               
    bool                m_cachedCollisionObjectsDirty;            
    char*               m_startFrameMarker;                       
};

}  
}  
}  

#endif  
