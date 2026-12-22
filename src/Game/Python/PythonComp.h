#line 1 "Game/Python/PythonComp.h"
 
 
 
 
 

#ifndef GAME_PYTHON_PYTHONCOMP_H      
#define GAME_PYTHON_PYTHONCOMP_H

#include <Python.h>                           
#include "../Objects/IObjectComponent.h"

namespace dice {
namespace hfe {
namespace python {

 
 
class IPythonComp : public world::IObjectComponent
{
public:
    virtual PyObject* getPythonObject() const = 0;    
};

class PythonComp : public IPythonComp
{
public:
    explicit PythonComp(PyObject* object);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                          
    virtual void* queryInterface(unsigned int iid) const;

     
     
     
     
    virtual void destroy();                           

     
     
     
     
    virtual void     setObject(world::IObject*);      
    virtual world::IObject* getObject() const;        

     
    virtual PyObject* getPythonObject() const;

private:
    volatile int       m_refCount;                             
    PyObject* m_object;                               
};

}  
}  
}  

#endif  
