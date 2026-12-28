/* RECON: partial */ #line 1 "Game/Python/PyRef.h"
 
 

#ifndef GAME_PYTHON_PYREF_H          
#define GAME_PYTHON_PYREF_H

#include <Python.h>                  

namespace dice {
namespace hfe {
namespace python {

class PyRef
{
public:
     
     
     
    PyRef()                    : m_obj(0)       /* RECON: unverified */ {}
    PyRef(PyObject* o)         : m_obj(o)       /* RECON: unverified */ { Py_XINCREF(m_obj); }
    PyRef(const PyRef& other)  : m_obj(other.m_obj) /* RECON: unverified */ { Py_XINCREF(m_obj); }

    inline ~PyRef();
    PyRef& operator=(const PyRef&);

     
     
    PyObject* get() const      /* RECON: unverified */ { return m_obj; }
    operator PyObject*() const /* RECON: unverified */ { return m_obj; }
    bool operator!() const     /* RECON: unverified */ { return m_obj == 0; }
    bool isValid() const       /* RECON: unverified */ { return m_obj != 0; }

private:
    PyObject* m_obj;                             
};

}  
}  
}  

#endif  
