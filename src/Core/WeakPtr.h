/* RECON: partial */ #line 1 "Core/WeakPtr.h"
 
 

#ifndef CORE_WEAKPTR_H      
#define CORE_WEAKPTR_H

#include <new>

namespace dice {
namespace hfe {

template <typename T>
class WeakPtr
{
public:
    struct Ctrl
    {
        int refCount;
        T*  target;
    };

    WeakPtr() : m_ctrl(0) /* RECON: unverified */ {}

    explicit WeakPtr(Ctrl* ctrl) : m_ctrl(ctrl)
    /* RECON: unverified */ {
        ++m_ctrl->refCount;
    }

    WeakPtr(const WeakPtr& other) : m_ctrl(other.m_ctrl)
    /* RECON: unverified */ {
        if (m_ctrl)
            ++m_ctrl->refCount;
    }

    ~WeakPtr()
    /* RECON: unverified */ {
        releaseControl(m_ctrl);
    }

     
    WeakPtr& operator=(const WeakPtr& other)
    /* RECON: unverified */ {
         
         
        if (other.m_ctrl)
            ++other.m_ctrl->refCount;
        releaseControl(m_ctrl);
        m_ctrl = other.m_ctrl;
        return *this;
    }

     
     
    T* get() const
    /* RECON: unverified */ {
        return m_ctrl ? m_ctrl->target : 0;
    }

     
     
    bool operator<(const WeakPtr& other) const
    /* RECON: unverified */ {
        return m_ctrl < other.m_ctrl;
    }

     
     
    Ctrl* m_ctrl;

private:
    static void releaseControl(Ctrl* control)
    /* RECON: unverified */ {
        if (control && control->refCount-- == 1)
            ::operator delete(control);
    }
};

}  
}  

#endif  
