/* RECON: partial */ #line 1 "Physics/PhysicsNodeManager.h"
 
 
 
 

#ifndef PHYSICS_PHYSICSNODEMANAGER_H      
#define PHYSICS_PHYSICSNODEMANAGER_H

#include <list>
#include <string>

#include "../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

 
class IPhysicsNode;

 
 
 
 
class IPhysicsNodeManager : public IBase
{
public:
     
    IPhysicsNodeManager() /* RECON: unverified */ {}
     
     
    virtual ~IPhysicsNodeManager() /* RECON: unverified */ {}

    virtual std::list<IPhysicsNode*>& getPhysicsNodeList()          = 0;    
    virtual void addPhysicsNode(IPhysicsNode* node)                 = 0;    
    virtual void removePhysicsNode(IPhysicsNode* node)              = 0;    

     
     
     
     
     
    virtual void update(float deltaTime, int unused, IPhysicsNode* node) = 0;    

    virtual void postFrameUpdate()                                  = 0;    

     
     
     
     
     
    virtual std::string listProperties()                            = 0;    

    virtual int getUpdateCount()                                    = 0;    
};

 
 
 
class PhysicsNodeManager : public IPhysicsNodeManager
{
public:
    PhysicsNodeManager();
    virtual ~PhysicsNodeManager();                                       

    virtual void  addRef();                                              
    virtual int   getRef();                                              
    virtual int   release();                                             
    virtual void* queryInterface(unsigned int iid) const;                

    virtual std::list<IPhysicsNode*>& getPhysicsNodeList();              
    virtual void addPhysicsNode(IPhysicsNode* node);                     
    virtual void removePhysicsNode(IPhysicsNode* node);                  
    virtual void update(float deltaTime, int unused, IPhysicsNode* node);  
    virtual void postFrameUpdate();                                      
    virtual std::string listProperties();                                
    virtual int  getUpdateCount();                                       

private:
    volatile int                      m_refCount;                                 
    std::list<IPhysicsNode*> m_physicsNodeList;                          
    int                      m_updateCount;                              
};

}  
}  
}  

#endif  
