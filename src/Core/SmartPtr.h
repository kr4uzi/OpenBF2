/* RECON: partial */ #line 1 "Core/SmartPtr.h"
 
 
 

#ifndef CORE_SMARTPTR_H      
#define CORE_SMARTPTR_H

namespace dice {
namespace hfe {

template <typename T>
class SmartPtr
{
public:
    SmartPtr() : m_ptr(0) /* RECON: unverified */ {}

    SmartPtr(T* p) : m_ptr(p)
    /* RECON: unverified */ {
        if (m_ptr) m_ptr->addRef();
    }

    SmartPtr(const SmartPtr& o) : m_ptr(o.m_ptr)
    /* RECON: unverified */ {
        if (m_ptr) m_ptr->addRef();
    }

    ~SmartPtr()
    /* RECON: unverified */ {
        if (m_ptr) m_ptr->release();
    }

    SmartPtr& operator=(const SmartPtr& o)
    /* RECON: unverified */ {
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
    /* RECON: unverified */ {
        if (m_ptr) m_ptr->release();
        m_ptr = storedInterface;
        if (originalOwner) originalOwner->addRef();
    }

    template <typename Owner>
    void replaceQueriedInterface(T* storedInterface, Owner* originalOwner) // [CHOSEN, not recovered] invented helper function
    /* RECON: unverified */ {
        if (m_ptr)
        {
            m_ptr->release();
            m_ptr = 0;
        }
        m_ptr = storedInterface;
        if (originalOwner) originalOwner->addRef();
    }

    T* get() const        /* RECON: unverified */ { return m_ptr; }
    T* operator->() const /* RECON: unverified */ { return m_ptr; }
    operator T*() const   /* RECON: unverified */ { return m_ptr; }

private:
    T* m_ptr;       
};

}  
}  

#endif  
