/* RECON: partial */ #line 1 "Game/Python/py/PyArg.h"
 
 

#ifndef GAME_PYTHON_PY_PYARG_H                        
#define GAME_PYTHON_PY_PYARG_H

#include <string>

#include "../../../Math/Vec3.h"

#include "../PyRef.h"                           

namespace dice {
namespace hfe {


namespace python {

struct ObjectToken;    
                       

 
int parse_arg(PyObject* o, int& out);
int parse_arg(PyObject* o, double& out);
int parse_arg(PyObject* o, std::string& out);
int parse_arg(PyObject* o, PyObject*& out);
int parse_arg(PyObject* o, Vec3& out);
int parse_arg(PyObject* o, ObjectToken*& out);
int py_argot(PyObject* args, int index, ObjectToken*& out);
void* tokenControlBlock(ObjectToken* token);    

 
template <class T>
int py_arg(PyObject* args, int index, T& out)
/* RECON: different 33:30976 33:60072 33:61897 and 1 more */ {
    if (PyErr_Occurred())
        return 1;                     

    if (!args)
    {
        PyErr_SetString(PyExc_RuntimeError, "no arguments");
        return 1;
    }

    PyObject* item = PyTuple_GetItem(args, index);
    if (!item)
        return 1;                     

    return parse_arg(item, out);
}

}  
}  
}  

#endif  
