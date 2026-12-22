/* RECON: partial 33:4499 */ #line 1 "IO/Resource/NullCacheManager.cpp"
 

#include "NullCacheManager.h"
#include "../../Core/Ids.h"                 

namespace dice {
namespace hfe {
namespace io {

 
NullCacheManager::NullCacheManager()
    : m_refCount(1)              
/* RECON: unverified */ {
}

 

 
 
void NullCacheManager::addRef()
{
    ++m_refCount;
}


int NullCacheManager::getRef()
{
    return m_refCount;
}

 
 
int NullCacheManager::release()
/* RECON: different 33:66549 */ {
    const int count = m_refCount - 1;
    const bool dead = (m_refCount == 1);
    m_refCount = count;

    if (dead)
        delete this;             

    return count;
}

 
void* NullCacheManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<NullCacheManager*>(this);
    if (iid == IID_ICacheManager)
        return const_cast<NullCacheManager*>(this);
    return 0;
}

 
 

 
 
IStream* NullCacheManager::create(const std::string&  )
{
    return 0;
}

 
IStream* NullCacheManager::open(const std::string&  )
{
    return 0;
}

 
bool NullCacheManager::isCached(const std::string&  )
{
    return false;
}

 
void NullCacheManager::invalidate(const std::string&  )
{
}

 
void NullCacheManager::invalidateAll()
{
}

 
 
 
void NullCacheManager::setFileSystem(IFileSystem*  )
{
}

 
IBase* NullCacheManager::create(unsigned int iid, IBase* outer)
/* RECON: different 33:11331 */ {
    if (outer != 0)
        return 0;

    NullCacheManager* self = new NullCacheManager();         
    void* itf = self->queryInterface(iid);                   
    if (itf == 0)
        self->release();                                     
    return static_cast<IBase*>(itf);
}

 

}  
}  
}  
