#line 1 "Game/DistributedLightRenderer/DistributedLightRenderer.h"
 
 
 
 
 
 
 
 
 
#ifndef GAME_DISTRIBUTEDLIGHTRENDERER_DISTRIBUTEDLIGHTRENDERER_H
#define GAME_DISTRIBUTEDLIGHTRENDERER_DISTRIBUTEDLIGHTRENDERER_H

#include "../../Core/IBase.h"
#include <deque>
#include <map>
#include <set>

#if !DEDICATED
namespace dice {
namespace hfe {
namespace world { class IObject; }

 
struct DLRWorkItem
{
    world::IObject* object;         
    int             terrainPatch;   
    unsigned int    id;             
};

 
struct DLRWorkItemBlock
{
    unsigned char unused[0x240];    
    unsigned int  id;               
    bool          isTerrain;        
    unsigned char pad[3];
};

 
class IDistributedLightRenderer : public IBase
{
public:
    virtual void traceAllObjects() = 0;                              
    virtual void traceTerrain() = 0;                                 
    virtual void addRenderResource(int resource) = 0;                
    virtual void removeRenderResource(int resource) = 0;             
    virtual void workItemFinished(int resource) = 0;                 
    virtual void performTraceObject(void* data, unsigned int size) = 0;  
    virtual void update() = 0;                                       
};

class DistributedLightRenderer : public IDistributedLightRenderer
{
public:
    static IBase* create(unsigned int iid, IBase* outer);            

    DistributedLightRenderer();                                      
    virtual ~DistributedLightRenderer();                             

    void  addRef() ;                                         
    int   getRef() ;                                         
    int   release() ;                                        
    void* queryInterface(unsigned int iid) const ;           

    void traceAllObjects() ;                                 
    void traceTerrain() ;                                    
    void addRenderResource(int resource) ;                   
    void removeRenderResource(int resource) ;                
    void workItemFinished(int resource) ;                    
    void performTraceObject(void* data, unsigned int size) ; 
    void update() ;                                          

private:
    friend struct DistributedLightRendererFixture;
    void addObjectToJobQueue(world::IObject* object, int terrainPatch);  
    void assignWorkItem(int resource, DLRWorkItem* item);                

    int                           m_refCount;        
    unsigned int                  m_nextJobId;       
    std::deque<DLRWorkItem*>      m_jobs;            
    std::map<int, DLRWorkItem*>   m_resources;       
    std::set<int>                 m_idleResources;   
};

}  
}  
#endif
#endif
