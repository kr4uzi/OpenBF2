#line 1 "IO/Resource/NullCacheManager.h"
 
 

#ifndef IO_RESOURCE_NULLCACHEMANAGER_H           
#define IO_RESOURCE_NULLCACHEMANAGER_H

#include <string>

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

 
 
class IFileSystem;

 
 
class IStream;

 
 
class ICacheManager : public IBase
{
public:
    virtual IStream* create(const std::string& name)      = 0;    
    virtual IStream* open(const std::string& name)        = 0;    
    virtual bool     isCached(const std::string& name)    = 0;    
    virtual void     invalidate(const std::string& name)  = 0;    
    virtual void     invalidateAll()                      = 0;    
    virtual void     setFileSystem(IFileSystem* fs)       = 0;    

     
};

 
class NullCacheManager : public ICacheManager
{
public:
     
    NullCacheManager();                                      

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;    

     
    virtual IStream* create(const std::string& name);        
    virtual IStream* open(const std::string& name);
    virtual bool     isCached(const std::string& name);
    virtual void     invalidate(const std::string& name);
    virtual void     invalidateAll();
    virtual void     setFileSystem(IFileSystem* fs);

     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
      volatile int m_refCount;
};

}  
}  
}  

#endif  
