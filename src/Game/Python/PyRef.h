#line 1 "Game/Python/PyRef.h"
 
 

#ifndef GAME_PYTHON_PYREF_H          
#define GAME_PYTHON_PYREF_H

#include <Python.h>                  

namespace dice {
namespace hfe {
namespace python {

class PyRef
{
public:
     
     
     
    PyRef()                    : m_obj(0)       {}
    PyRef(PyObject* o)         : m_obj(o)       { Py_XINCREF(m_obj); }
    PyRef(const PyRef& other)  : m_obj(other.m_obj) { Py_XINCREF(m_obj); }

    ~PyRef();
    PyRef& operator=(const PyRef&);

     
     
    PyObject* get() const      { return m_obj; }
    operator PyObject*() const { return m_obj; }
    bool operator!() const     { return m_obj == 0; }

private:
    PyObject* m_obj;                             
};

}  
}  
}  

#endif  
