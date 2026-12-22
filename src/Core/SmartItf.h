/* RECON: partial */ #line 1 "Core/SmartItf.h"
 
 
 

#ifndef CORE_SMARTITF_H      
#define CORE_SMARTITF_H

#include "ClassManager.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;       

template <typename T, const unsigned int* IID>
class SmartItf
{
public:
    SmartItf() : m_p(0) /* RECON: unverified */ {}

    bool create(unsigned int classId)
    /* RECON: unverified */ {
        if (m_p)
            m_p->release();                                          

        m_p = static_cast<T*>(classManager->createInstance(classId, *IID, 0));    
        return m_p != 0;
    }

    operator T*() const /* RECON: unverified */ { return m_p; }
    T* operator->() const /* RECON: unverified */ { return m_p; }

private:
    T* m_p;
};

}  
}  

#endif  
