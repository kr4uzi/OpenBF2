/* RECON: partial 33:1179 */ #line 1 "Game/Python/py_Triggers.cpp"
#include <iostream>
#include "py/PyArg.h"

namespace dice { namespace hfe { namespace python {

 
int py_argot(PyObject* args, int index, ObjectToken*& out)
/* RECON: unverified 33:33244 */ {
    if (PyErr_Occurred())
        return 1;
    if (!args)
    {
        PyErr_SetString(PyExc_RuntimeError, "no arguments");
        return 1;
    }
    PyObject* const item = PyTuple_GetItem(args, index);
    if (!item)
        return 1;
    return parse_arg(item, out);
}

} } }
