#line 1 "Core/WeakPtr.h"
 
 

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

    WeakPtr() : m_ctrl(0) {}

    WeakPtr(const WeakPtr& other) : m_ctrl(other.m_ctrl)
    {
        if (m_ctrl)
            ++m_ctrl->refCount;
    }

    ~WeakPtr()
    {
        releaseControl(m_ctrl);
    }

     
    WeakPtr& operator=(const WeakPtr& other)
    {
         
         
        Ctrl* incoming = other.m_ctrl;
        if (incoming)
            ++incoming->refCount;
        releaseControl(m_ctrl);
        m_ctrl = incoming;
        return *this;
    }

     
     
    T* get() const
    {
        return m_ctrl ? m_ctrl->target : 0;
    }

     
     
    bool operator<(const WeakPtr& other) const
    {
        return m_ctrl < other.m_ctrl;
    }

     
     
    Ctrl* m_ctrl;

private:
    static void releaseControl(Ctrl* control)
    {
        if (control && control->refCount-- == 1)
            ::operator delete(control);
    }
};

}  
}  

#endif  
