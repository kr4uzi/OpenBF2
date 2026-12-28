/* RECON: partial 33:3909 */ #line 1 "Core/MemoryPool.cpp"
 

#include "MemoryPool.h"
#include "Malloc.h"
#include "ClassManager.h"                  
#include "Ids.h"                           
#include <new>                             

namespace dice {
namespace hfe {

 
extern ClassManager* classManager;

 
MemoryPool::MemoryPool()
    : m_refCount(1)
    , m_flag11(false)        
    , m_next(0)
    , m_prev(0)
    , m_buffer(0)
    , m_freeList(0)
    , m_unknown2C(1)
{
     
}

 
 
 
MemoryPool::MemoryPool(int elementSize, int poolSize, bool flag, bool flag11)
    : m_refCount(1)
    , m_flag11(flag11)
{
    init(elementSize, poolSize, flag);    
}

 
 
 
MemoryPool::~MemoryPool()
{
    if (m_next)
        m_next->release();

    if (m_buffer == 0)
        return;

    delete [] m_buffer;
}

 
 
void MemoryPool::init(int elementSize, int poolSize, bool flag)
/* RECON: different 33:53600 */ {
     
     
     
    const int alignment = static_cast<int>(sizeof(void*));
    int aligned = elementSize & ~(alignment - 1);
    if (elementSize & (alignment - 1))
        aligned += alignment;

    m_elementSize = aligned;
    m_poolSize    = poolSize;
    m_used        = 0;
    m_flag10      = flag;
    m_maxCount    = poolSize / aligned;      
}

 

 
 
 
 
void* MemoryPool::alloc(unsigned int size)
/* RECON: different 33:40482 */ {
    if (m_used < m_maxCount)                                     
    {
        if (m_buffer == 0)
        {
            m_buffer = new char[m_maxCount * m_elementSize];     

             
            for (int i = 0; i < m_maxCount - 1; ++i)
                *reinterpret_cast<char**>(m_buffer + i * m_elementSize)
                    = m_buffer + (i + 1) * m_elementSize;

             
            *reinterpret_cast<char**>(m_buffer + (m_maxCount - 1) * m_elementSize) = 0;

            m_freeList = m_buffer;
        }

        void* p = m_freeList;
        ++m_used;
        m_freeList = *reinterpret_cast<void**>(p);
        return p;
    }

    if (m_next == 0)
    {
         
        m_next = new (Malloc::malloc(sizeof(MemoryPool))) MemoryPool;

        m_next->init(m_elementSize, m_poolSize, m_flag10);       
        m_next->m_prev = this;
    }

    return m_next->alloc(size);                                  
}

 
void* MemoryPool::alloc(unsigned int size, const char* file, unsigned int line)
{
    (void)file;
    (void)line;
    return alloc(size);                      
}

 
void MemoryPool::free(void* p)
{
    if (!tryFree(p))
        Malloc::free(p);
}

 
void MemoryPool::free(void* p, const char* file, unsigned int line)
{
    (void)file;
    (void)line;
    free(p);                     
}

 
 
 
bool MemoryPool::tryFree(void* p)
{
    char* q = static_cast<char*>(p);

    if (q >= m_buffer && q < m_buffer + m_poolSize)
    {
        *reinterpret_cast<void**>(q) = m_freeList;
        m_freeList = q;
        --m_used;
        return true;
    }

    if (m_next == 0)
        return false;

    return m_next->tryFree(p);                           
}

 

 
void MemoryPool::addRef()
{
    ++m_refCount;
}

 
int MemoryPool::getRef()
{
    return m_refCount;
}

 
int MemoryPool::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;  

    if (refCount == 0)
        delete this;                 

    return refCount;                 
}

 
void* MemoryPool::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<MemoryPool*>(this);

    if (iid == IID_IMemoryPool)                                  
        return const_cast<MemoryPool*>(this);

    return 0;
}

 

 
 
IBase* MemoryPool::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    MemoryPool* self = new MemoryPool();                 
    void* itf = self->queryInterface(iid);               
    if (itf == 0)
        self->release();                                 
    return static_cast<IBase*>(itf);
}

 
static int stub_14(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; stub_14(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_14(a); } return x+y+z; }  
IMemoryPool* createMemoryPool(int elementSize, int poolSize, bool flag, unsigned int classId)
{
    IBase* base;

    if (classId != 0)
        base = classManager->createInstance(classId, IID_IMemoryPool, 0);    
    else
        base = classManager->createInstance(IID_IMemoryPool, 0);             

    IMemoryPool* pool = static_cast<IMemoryPool*>(base);

    if (pool)
        pool->init(elementSize, poolSize, flag);                             

    return pool;
}

}  
}  
