#line 1 "Core/SmartPtr.h"
 
 
 

#ifndef CORE_SMARTPTR_H      
#define CORE_SMARTPTR_H

namespace dice {
namespace hfe {

template <typename T>
class SmartPtr
{
public:
    SmartPtr() : m_ptr(0) {}

    SmartPtr(T* p) : m_ptr(p)
    {
        if (m_ptr) m_ptr->addRef();
    }

    SmartPtr(const SmartPtr& o) : m_ptr(o.m_ptr)
    {
        if (m_ptr) m_ptr->addRef();
    }

    ~SmartPtr()
    {
        if (m_ptr) m_ptr->release();
    }

    SmartPtr& operator=(const SmartPtr& o)
    {
        if (this != &o)
        {
            if (m_ptr) m_ptr->release();      
            m_ptr = o.m_ptr;
            if (m_ptr) m_ptr->addRef();
        }
        return *this;
    }

     
     
     
     
    template <typename Owner>
    void assignQueriedInterface(T* storedInterface, Owner* originalOwner)
    {
        if (m_ptr) m_ptr->release();
        m_ptr = storedInterface;
        if (originalOwner) originalOwner->addRef();
    }

    T* get() const        { return m_ptr; }
    T* operator->() const { return m_ptr; }
    operator T*() const   { return m_ptr; }

private:
    T* m_ptr;       
};

}  
}  

#endif  
