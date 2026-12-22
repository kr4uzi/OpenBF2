/* RECON: partial 33:4500 */ #line 1 "IO/Resource/NullResourceManager.cpp"
 

#include "NullResourceManager.h"
#include "../../Core/Ids.h"                 

namespace dice {
namespace hfe {
namespace io {

 

 
NullResourceManager::NullResourceManager()
    : m_refCount(1)
    , m_memoryLimit(50000)
{
}

 
void NullResourceManager::addRef()
{
    ++m_refCount;
}

 
int NullResourceManager::getRef()
{
    return m_refCount;
}

 
int NullResourceManager::release()
/* RECON: different 33:54177 */ {
    const int count = m_refCount - 1;
    const bool dead = (m_refCount == 1);
    m_refCount = count;

    if (dead)
        delete this;             

    return count;
}

 
void* NullResourceManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<NullResourceManager*>(this);
    if (iid == IID_IResourceManager)
        return const_cast<NullResourceManager*>(this);
    return 0;
}

 
void NullResourceManager::addPriority(IResource*  , float  )
{
}

 
void NullResourceManager::update(float  )
{
}

 
void NullResourceManager::registerResource(IResource*  , ResourceType  )
{
}

 
void NullResourceManager::unregisterResource(IResource*  )
{
}

 
void NullResourceManager::unloadAll()
{
}

 
void NullResourceManager::setMemoryLimit(unsigned int limit)
{
    m_memoryLimit = limit;
}

 
unsigned int NullResourceManager::getMemoryLimit()
{
    return m_memoryLimit;
}

 
void NullResourceManager::tempPrintPriorityList()
{
}

 
 
 
void NullResourceManager::setInstantLoading(bool  )
{
}

 
bool NullResourceManager::getInstantLoading()
{
    return false;
}

 

 
IBase* NullResourceManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    NullResourceManager* self = new NullResourceManager();       
    void* itf = self->queryInterface(iid);                       
    if (itf == 0)
        self->release();                                         
    return static_cast<IBase*>(itf);
}

}  
}  
}  
