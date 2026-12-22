#line 1 "IO/Resource/NullResourceManager.h"
 
 

#ifndef IO_RESOURCE_NULLRESOURCEMANAGER_H        
#define IO_RESOURCE_NULLRESOURCEMANAGER_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

 
class IResource;


#ifndef ENUMDEF_ResourceType
#define ENUMDEF_ResourceType
enum ResourceType
{
    RT_UNKNOWN = 0           
};
#endif


 
 
class IResourceManager : public IBase
{
public:
    virtual void         addPriority(IResource* resource, float priority)        = 0;   
    virtual void         update(float deltaTime)                                 = 0;   
    virtual void         registerResource(IResource* resource, ResourceType type) = 0;  
    virtual void         unregisterResource(IResource* resource)                 = 0;   
    virtual void         unloadAll()                                             = 0;   
    virtual void         setMemoryLimit(unsigned int limit)                      = 0;   
    virtual unsigned int getMemoryLimit()                                        = 0;   
    virtual void         tempPrintPriorityList()                                 = 0;   
    virtual void         setInstantLoading(bool instant)                         = 0;   
    virtual bool         getInstantLoading()                                     = 0;   

     
};

 
class NullResourceManager : public IResourceManager
{
public:
    NullResourceManager();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;            

     
    virtual void         addPriority(IResource* resource, float priority);
    virtual void         update(float deltaTime);
    virtual void         registerResource(IResource* resource, ResourceType type);
    virtual void         unregisterResource(IResource* resource);
    virtual void         unloadAll();
    virtual void         setMemoryLimit(unsigned int limit);
    virtual unsigned int getMemoryLimit();
    virtual void         tempPrintPriorityList();
    virtual void         setInstantLoading(bool instant);
    virtual bool         getInstantLoading();

     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
      volatile int          m_refCount;
      unsigned int m_memoryLimit;
};

}  
}  
}  

#endif  
