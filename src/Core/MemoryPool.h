#line 1 "Core/MemoryPool.h"
 
 
 
 
 

#ifndef CORE_MEMORYPOOL_H      
#define CORE_MEMORYPOOL_H

#include "IBase.h"

namespace dice {
namespace hfe {

 
 
class IAllocator : public IBase
{
public:
    virtual void* alloc(unsigned int size)                                      = 0;   
    virtual void  free(void* p)                                                 = 0;   
    virtual void* alloc(unsigned int size, const char* file, unsigned int line) = 0;   
    virtual void  free(void* p, const char* file, unsigned int line)            = 0;   
};

 
 
class IMemoryPool : public IAllocator
{
public:
     
     
    virtual void init(int elementSize, int poolSize, bool flag) = 0;               
};

 
 
 
 
 
class MemoryPool : public IMemoryPool
{
public:
    MemoryPool();
    MemoryPool(int elementSize, int poolSize, bool flag, bool flag11);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;             

     
    virtual void* alloc(unsigned int size);
    virtual void  free(void* p);
    virtual void* alloc(unsigned int size, const char* file, unsigned int line);
    virtual void  free(void* p, const char* file, unsigned int line);

     
    virtual void  init(int elementSize, int poolSize, bool flag);

     
    virtual ~MemoryPool();

     
    bool tryFree(void* p);

     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
      volatile int         m_refCount;
      int         m_elementSize;
      int         m_poolSize;
      bool        m_flag10;       
      bool        m_flag11;       
      MemoryPool* m_next;
      MemoryPool* m_prev;         
      char*       m_buffer;
      void*       m_freeList;
      int         m_used;
      int         m_maxCount;
      int         m_unknown2C;    
};

 
IMemoryPool* createMemoryPool(int elementSize, int poolSize, bool flag, unsigned int classId);

}  
}  

#endif  
