/* RECON: partial 33:1186 */ #line 1 "Game/Python/PythonHost.cpp"
 
 
 
#include <iostream>
#include "PyRef.h"
#include "py/PyArg.h"                      
#include "PythonComp.h"
#include "PythonHost.h"
#include "../../Core/Debug.h"
#include "../../Core/EventManager.h"         
#include "../../Core/SettingsRepostitory.h"  
#include "../../Core/Ids.h"
#include "../../Core/System.h"           
#include "../../IO/Console/Console.h"    
#include "../../Core/WeakPtr.h"
#include "../../Math/Vec3.h"
#include "../../Math/Mat4.h"
#include "../IGameLogic.h"               
#include "../IGame.h"                    
#include "../IGameServer.h"
#include "../MapList.h"
#include "../GameServer/ServerSettings.h"
#include "../GameLogic/ServerGameLogic.h"  
#include "../Persistence/PlayerUnlocks.h"
#include "../Persistence/PlayerStats.h"
#include "../Persistence/PlayerAwards.h"
#include "../EndOfRoundInfo.h"              
#include "../GameServer/GameServer.h"       
#if !DEDICATED
#include "../../Core/ClassManager.h"
#include "../../Menu/ISwiffHost.h"
#endif
#include "../GameLogic/ScoreSystem/ScoreManager.h"
#include "../Persistence/IStatsManager.h"  
#include "../Persistence/IPlayerStats.h"   
#include "../../IO/File/FileManager.h"   
#include "../Objects/IObject.h"           
#include "../Objects/IObjectTemplate.h"
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../Objects/ControlPointTemplate.h"    
#include "../Objects/ObjectLayoutAccess.h"       
#include <list>
#include "../../Core/StringUtil.h"       
#include <cstdio>                        
#include <cstdlib>                       
#include "../../Scene/Object/PlayerManager.h"    
#include "../../Scene/Object/PlayerScoreData.h"  
#include <cstring>                       
#include "../../Scene/Object/ObjectManager.h"       
#include "../../Scene/Object/ObjectPredicator.h"    
#include "../Objects/IPlayer.h"           
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"  
#include "../Objects/ISoldier.h"           
#include "../Objects/Game/Kit.h"           
#include "../GameLogic/SquadManager/ISquadManager.h"  

#include <algorithm>
#include <iterator>
#include <sstream>
#include <list>
#include <map>
#include <set>
#include <vector>

namespace dice {
namespace hfe {

#if !DEDICATED
extern ClassManager* classManager;
#endif
extern IBase* squadManager;                   
namespace world {
extern IBase* scoreManager;                   
}

 
const int BeginRoundState_Running = 3;

namespace world {
class IObject;


}  

namespace python {

 
PyObject* wrapObject(world::IObject*);

 
 
bool g_enableScoreEvents = false;


 
 
 
class RadiusTrigger
{
public:
    int                                  m_id;                
    bool                                 m_onlyPCO;           
    const world::IObjectTemplate*        m_objectTemplate;    
    WeakPtr<world::IObject>              m_source;            
    float                                m_radius;            
     
    PyRef                                m_callback;          
    PyRef                                m_userData;          
    std::set<WeakPtr<world::IObject> >   m_inside;            
    int                                  m_cullBehind;        
    int                                  m_alwaysTrigger;     
};

 
 
class TemplatePredicator : public world::ObjectPredicator
{
public:
    TemplatePredicator() /* RECON: unverified */ {}  // [CHOSEN, not recovered] member left unset, behaviour unconfirmed

    virtual bool         predicate(world::IObject* object);
    virtual unsigned int getFlags() const;
    virtual bool         performCulling(world::IObject* object);

    const world::IObjectTemplate* m_objectTemplate;                   
};

class PCOPredicator : public world::ObjectPredicator
{
public:
    virtual bool         predicate(world::IObject* object);
    virtual unsigned int getFlags() const;
    virtual bool         performCulling(world::IObject* object);
};

 
 
class PythonHostData
{
public:
    PythonHostData();
    ~PythonHostData();

    PyRef& adminUpdate()   /* RECON: unverified */ { return reinterpret_cast<PyRef&>(m_adminScriptUpdate); }  // [CHOSEN, not recovered] name guessed, cast stands for PyRef member
    PyRef& adminShutdown() /* RECON: unverified */ { return reinterpret_cast<PyRef&>(m_dword44); }  // [CHOSEN, not recovered] name guessed, cast stands for PyRef member

    bool                                 m_initialized;
     
     
    bool                                 m_byte01;            
    PyObject*                            m_bf2Module;         
                                                              
    PyObject*                            m_hostModule;        
                                                              
    PyObject*                            m_playerConvFunc;    
    PyObject*                            m_objectClass;       
     
     
     
    std::list<PyRef>                     m_list14;            
    std::set<PyRef>                      m_timers;            
    std::list<PyRef>                     m_timersToRemove;    
     
     
    std::vector<std::vector<std::pair<PyRef, bool> > >
                                         m_vector28;          
     
    std::ostream*                        m_captureStream;     
    std::list<RadiusTrigger>             m_triggers;          
    std::list<RadiusTrigger>::iterator   m_triggerCursor;     
    PyObject*                            m_adminScriptUpdate; 
     
    PyObject*                            m_dword44;           
     
     
     
    PyObject*                            m_gameModeDeinit;    
    bool                                 m_byte4C;            
};

 
 
 
 
inline PyObject* pyHostPlayerClass()
/* RECON: unverified */ {
    return pyHostData()->m_playerConvFunc;                       
}

 
 
PyObject* pyHostObjectClass()
/* RECON: unverified */ {
    return pyHostData()->m_objectClass;
}

 
PyRef::~PyRef()
{
    Py_XDECREF(m_obj);
}

 
 
PyRef& PyRef::operator=(const PyRef& rhs)
{
    Py_XDECREF(m_obj);           
    m_obj = rhs.m_obj;
    Py_XINCREF(m_obj);
    return *this;
}

 
 
PyObject* to_py(world::IObject* obj)
{
    return wrapObject(obj);
}

 
PyObject* to_py(const Vec3& v)
{
    PyObject* t = PyTuple_New(3);
    const float* p = &v.x;
    for (int i = 0; i < 3; ++i)
        PyTuple_SetItem(t, i, PyFloat_FromDouble(*p++));    
    return t;
}

 
PyObject* to_py(const std::vector<int>& v)
/* RECON: unverified */ {
    PyObject* t = PyTuple_New((int)v.size());
    int i = 0;
    for (std::vector<int>::const_iterator it = v.begin(); it != v.end(); ++it)
        PyTuple_SetItem(t, i++, PyInt_FromLong(*it));
    return t;
}

 
 
PyObject* to_py(world::IPlayer* player)
/* RECON: different 33:46337 */ {
     
     
     
    if (!player)
    {
        Py_INCREF(Py_None);
        return Py_None;
    }

    PyObject* playerClass = pyHostPlayerClass();             
    if (!playerClass)
    {
        Py_INCREF(Py_None);
        return Py_None;
    }

    PyObject* args = PyTuple_New(1);
    if (args)
    {
        PyTuple_SetItem(args, 0, PyInt_FromLong(player->getId()));    
        PyObject* result = PyObject_CallObject(playerClass, args);
        if (result)
        {
            Py_DECREF(args);
            return result;                                    
        }
    }

    Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 970)
        << "failed to convert IPlayer* to a python Player object: "
        << pythonHost()->getExceptionText();

    Py_INCREF(Py_None);
    return Py_None;
}

 
PyObject* to_py(std::map<world::IPlayer*, int> const& m)
/* RECON: unverified */ {
    PyObject* t = PyTuple_New((int)m.size());
    int i = 0;
    for (std::map<world::IPlayer*, int>::const_iterator it = m.begin(); it != m.end(); ++it)
    {
        PyObject* pair = PyTuple_New(2);
        PyTuple_SetItem(pair, 0, to_py(it->first));               
        PyTuple_SetItem(pair, 1, PyInt_FromLong(it->second));
        PyTuple_SetItem(t, i++, pair);                            
    }
    return t;
}

 
 
PyObject* to_py(const std::vector<std::vector<int> >& v)
/* RECON: unverified */ {
    PyObject* t = PyTuple_New((int)v.size());
    int i = 0;
    for (std::vector<std::vector<int> >::const_iterator it = v.begin(); it != v.end(); ++it)
    {
        std::vector<int> copy(*it);                               
        PyTuple_SetItem(t, i++, to_py(copy));
    }
    return t;
}

 
 
PyRef buildArgs(const int& a0)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();                          

    PyObject* t = PyTuple_New(1);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));   

     
     
     
    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
PyRef buildArgs(const int& a0, const int& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, PyInt_FromLong(a1));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
PyRef buildArgs(world::IPlayer* const& a0)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();                          

    PyObject* t = PyTuple_New(1);
    PyTuple_SetItem(t, 0, to_py(a0));            

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
PyRef buildArgs(world::IPlayer* const& a0, const int& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, to_py(a0));
    PyTuple_SetItem(t, 1, PyInt_FromLong(a1));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
 
PyRef buildArgs(world::IPlayer* const& a0, world::IPlayer* const& a1, world::IObject* const& a2,
                world::IObject* const& a3, world::IObject* const& a4)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(5);
    PyTuple_SetItem(t, 0, to_py(a0));
    PyTuple_SetItem(t, 1, to_py(a1));
    PyTuple_SetItem(t, 2, to_py(a2));
    PyTuple_SetItem(t, 3, to_py(a3));
    PyTuple_SetItem(t, 4, to_py(a4));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
PyRef buildArgs(const int& a0, const char* const& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, PyString_FromString(a1));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
PyRef buildArgs(const int& a0, const std::string& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, PyString_FromString(a1.c_str()));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
 
 
PyRef buildArgs(world::IPlayer* const& a0, const int& a1, const int& a2)
/* RECON: unverified */ {
     
     
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, to_py(a0));
    PyTuple_SetItem(t, 1, PyInt_FromLong(a1));
    PyTuple_SetItem(t, 2, PyInt_FromLong(a2));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, world::IPlayer* const& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, to_py(a1));
    PyTuple_SetItem(t, 2, to_py(a2));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
 
PyRef buildArgs(Team* const& a0, world::IPlayer* const& a1, world::IPlayer* const& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0 != 0));
    PyTuple_SetItem(t, 1, to_py(a1));
    PyTuple_SetItem(t, 2, to_py(a2));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
 
PyRef buildArgs(const int& a0, const std::string& a1, const std::string& a2, const int& a3)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(4);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, PyString_FromString(a1.c_str()));
    PyTuple_SetItem(t, 2, PyString_FromString(a2.c_str()));
    PyTuple_SetItem(t, 3, PyInt_FromLong(a3));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
PyRef buildArgs(world::IObject* const& a0, const int& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, to_py(a0));            
    PyTuple_SetItem(t, 1, PyInt_FromLong(a1));   

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, const std::vector<int>& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, to_py(a1));
    PyTuple_SetItem(t, 2, to_py(a2));

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, const std::vector<std::vector<int> >& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();
    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, to_py(a1));
    PyTuple_SetItem(t, 2, to_py(a2));
    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
PyRef buildArgs(const std::string& a0, const std::string& a1, const int& a2,
                const int& a3, world::IPlayer* const& a4)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();
    PyObject* t = PyTuple_New(5);
    PyTuple_SetItem(t, 0, PyString_FromString(a0.c_str()));
    PyTuple_SetItem(t, 1, PyString_FromString(a1.c_str()));
    PyTuple_SetItem(t, 2, PyInt_FromLong(a2));
    PyTuple_SetItem(t, 3, PyInt_FromLong(a3));
    PyTuple_SetItem(t, 4, to_py(a4));
    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, const std::string& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();
    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, PyInt_FromLong(a0));
    PyTuple_SetItem(t, 1, to_py(a1));
    PyTuple_SetItem(t, 2, PyString_FromString(a2.c_str()));
    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, to_py(a0));            
    PyTuple_SetItem(t, 1, to_py(a1));            

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1, const bool& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, to_py(a0));                      
    PyTuple_SetItem(t, 1, to_py(a1));                      
    PyTuple_SetItem(t, 2, PyInt_FromLong(a2 ? 1 : 0));     

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
 
 
PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1, world::IObject* const& a2)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(3);
    PyTuple_SetItem(t, 0, to_py(a0));            
    PyTuple_SetItem(t, 1, to_py(a1));            
    PyTuple_SetItem(t, 2, to_py(a2));            

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 
PyRef buildArgs(world::IPlayer* const& a0, const bool& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, to_py(a0));            
    PyTuple_SetItem(t, 1, PyInt_FromLong(a1 ? 1 : 0));    

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

PyRef buildArgs(world::IObject* const& a0, world::IPlayer* const& a1)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(2);
    PyTuple_SetItem(t, 0, to_py(a0));            
    PyTuple_SetItem(t, 1, to_py(a1));            

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
PyRef buildArgs(world::IPlayer* const& a0, world::IPlayer* const& a1, world::IObject* const& a2,
                std::map<world::IPlayer*, int> const& a3, world::IObject* const& a4)
/* RECON: unverified */ {
    if (!pythonHost()->isInitialized())
        return PyRef();

    PyObject* t = PyTuple_New(5);
    PyTuple_SetItem(t, 0, to_py(a0));            
    PyTuple_SetItem(t, 1, to_py(a1));            
    PyTuple_SetItem(t, 2, to_py(a2));            
    PyTuple_SetItem(t, 3, to_py(a3));            
    PyTuple_SetItem(t, 4, to_py(a4));            

    PyRef result(t);
    Py_DECREF(t);
    return result;
}

 
 

 
PythonComp::PythonComp(PyObject* object)
    : m_refCount(1)                      
    , m_object(object)                   
{
}

void PythonComp::addRef()
{
    ++m_refCount;
}

int PythonComp::getRef()
{
    return m_refCount;
}

 
int PythonComp::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0)
        delete this;

    return remaining;
}

 
void* PythonComp::queryInterface(unsigned int iid) const
/* RECON: different 33:27318 */ {
     
     
    if (iid == IID_IBase || iid == world::IID_IObjectComponent)
        return const_cast<PythonComp*>(this);

    return (iid == IID_IPythonComp) ? const_cast<PythonComp*>(this) : 0;
}

 
 
 
 
void PythonComp::destroy()
{
    Py_XDECREF(m_object);
}

 
void PythonComp::setObject(world::IObject*)
{
}

 
world::IObject* PythonComp::getObject() const
{
    return 0;
}

PyObject* PythonComp::getPythonObject() const
{
    return m_object;
}

 
 
}
}
}

namespace {
dice::hfe::python::PythonHostData* hostData = 0;
}

#define g_pyHostData hostData

namespace dice {
namespace hfe {
namespace python {

 
 
dice::hfe::python::PythonHost dice::hfe::python::PythonHost::instance;

PythonHostData* pyHostData()
/* RECON: different 33:54518 */ {
    return g_pyHostData;
}

}  

 
python::PythonHost* pythonHost()
{
    return &python::PythonHost::instance;
}

namespace python {

 
 
 
PythonHost::PythonHost()
    : m_data(new PythonHostData())                            
/* RECON: different 33:30394 33:32947 */ {
     
     
     
    g_pyHostData = m_data;
}

 
 
 
PythonHost::~PythonHost()
/* RECON: different 33:18411 33:41831 */ {
    delete m_data;
}

 
PythonHostData::PythonHostData()
    : m_initialized(false)                                    
    , m_byte01(false)                                         
    , m_bf2Module(0)                                            
    , m_hostModule(0)                                            
    , m_playerConvFunc(0)                                        
    , m_objectClass(0)                                        
    , m_list14()                                              
    , m_timers()                                              
    , m_timersToRemove()                                      
    , m_vector28()                                            
    , m_captureStream(0)                                      
    , m_triggers()                                            
     
     
     
    , m_triggerCursor()                                       
    , m_adminScriptUpdate(0)                                  
    , m_dword44(0)                                            
    , m_gameModeDeinit(0)                                       
    , m_byte4C(false)                                         
/* RECON: unverified */ {
}

 
 
 
PythonHostData::~PythonHostData()
/* RECON: unverified */ {
    Py_XDECREF(m_gameModeDeinit);                             
    Py_XDECREF(m_dword44);                                    
    Py_XDECREF(m_adminScriptUpdate);                          
    Py_XDECREF(m_objectClass);                                
    Py_XDECREF(m_playerConvFunc);                                
    Py_XDECREF(m_hostModule);                                    
    Py_XDECREF(m_bf2Module);                                    

     
     
     
}

 
 
 
 
class PyAutoRef
{
public:
    explicit PyAutoRef(PyObject* o) : m_obj(o) /* RECON: unverified */ {}
    PyAutoRef(PyObject* o, bool addRef) : m_obj(o)
    /* RECON: unverified */ {
        if (addRef)
            Py_XINCREF(m_obj);
    }
    ~PyAutoRef()          /* RECON: unverified */ { Py_XDECREF(m_obj); }
    PyObject* get() const /* RECON: unverified */ { return m_obj; }
    bool operator!() const /* RECON: unverified */ { return m_obj == 0; }  // [CHOSEN, not recovered] operator inferred from branch layout

private:
    PyObject* m_obj;
};

inline void clearRef(PyObject*& object)
/* RECON: unverified */ {
    Py_XDECREF(object);
    object = 0;
}

class PyObjectHolder
{
public:
    explicit PyObjectHolder(PyObject* object) : m_object(object) /* RECON: unverified */ {}
    ~PyObjectHolder() /* RECON: unverified */ { Py_XDECREF(m_object); }

    PyObject* get() const /* RECON: unverified */ { return m_object; }
    bool operator!() const /* RECON: unverified */ { return m_object == 0; }  // [CHOSEN, not recovered] operator not proven by listing

private:
    PyObject* m_object;
};

void PythonHost::handleEvent(ScriptEvent eventId, PyObject* args)
/* RECON: different 33:58904 */ {
    if (!m_data->m_initialized)
        return;
    if (m_data->m_byte01)
        return;
    std::vector<std::pair<PyRef, bool> >& handlers = m_data->m_vector28[static_cast<int>(eventId)];
    for (std::vector<std::pair<PyRef, bool> >::iterator it = handlers.begin(); it != handlers.end(); ++it)
    {
        PyObject* const callback = it->first.get();
        if (it->second
            || (gameLogic && gameLogic->getGameStatus() == GameStatus_Playing
                && static_cast<int>(gameLogic->getBeginRoundState()) == BeginRoundState_Running))
        {
            PyObject* result = PyObject_CallObject(callback, args);
            if (result)
                Py_DECREF(result);
            else
                PyErr_Clear();
        }
    }
}

 
static int stub_49(int*) /* RECON: stub 33:58904 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_49(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_49(a); } return x+y+z; }  
bool PythonHost::consoleSendCommand(std::string command, std::string arg1, std::string arg2,
                                    std::string arg3, std::string arg4, std::string arg5,
                                    std::string arg6, std::string arg7, std::string arg8)
{
    const std::string* arguments[] = { &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7, &arg8 };
    PyObjectHolder args(PyTuple_New(2));
    PyTuple_SetItem(args.get(), 0, PyString_FromString(command.c_str()));

    int count = 0;
    for (int i = 7; i >= 0; --i)
    {
        if (!arguments[i]->empty())
        {
            count = i + 1;
            break;
        }
    }
    PyObject* values = PyTuple_New(count);
    for (int i = 0; i < count; ++i)
        PyTuple_SetItem(values, i, PyString_FromString(arguments[i]->c_str()));
    PyTuple_SetItem(args.get(), 1, values);
    handleEvent(static_cast<ScriptEvent>(33), args.get());
    return true;
}

 
 
 
void PythonHost::removePlayer(world::IPlayer* player)
/* RECON: different 33:33315 */ {
    PyObject* args = PyTuple_New(1);
    if (!args)
        return;

    if (g_pyHostData->m_playerConvFunc)
    {
        PyTuple_SetItem(args, 0, PyInt_FromLong(player->getId()));
        if (!PyObject_CallObject(g_pyHostData->m_playerConvFunc, args))
        {
            Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 951)
                << "failed to update removed player: " << pythonHost()->getExceptionText();
        }
    }

    Py_XDECREF(args);
}

bool PythonHost::reinitialize()
{
    BF_ASSERT(m_data);
    gameLogic->reset();
    if (!shutdown())
    {
        Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 414, "")
            << "failed to shut down python host; undefined behaviour";
        return false;
    }
    if (!initialize(m_data->m_byte01))
        return false;
    const std::string gameMode = mapList->getEntry(mapList->getCurrentMap())->gameMode;
    if (!initializeGameMode(gameMode))
        return false;
    const std::string adminScript = serverSettings->m_adminScript;
    if (!initializeAdminMod(adminScript))
        return false;
    return true;
}

 
 
 
 
void PythonHost::handleEvent(EventCategory category, unsigned int id, EventNode*, void* userData)
/* RECON: different 33:42729 */ {
     
    if (!g_pyHostData->m_initialized)
        return;
    if (g_pyHostData->m_byte01)
        return;
    if (category != 0)
        return;
    if (id != 1)
        return;

    const int code = *static_cast<const int*>(userData);

    if (m_data->m_byte4C)
    {
        if (code != 4)
        {
            m_data->m_byte4C = false;
            return;
        }
    }
    else
    {
        if (code == 4)
        {
            m_data->m_byte4C = true;
            return;
        }
    }

     
     
     
     
    for (std::list<PyRef>::iterator it = m_data->m_list14.begin();
         it != m_data->m_list14.end(); ++it)
    {
        PyObject* result;
        {
             
             
            PyRef args = buildArgs(code);
            result = PyObject_CallObject(it->get(), args);
        }    

         
         
         
        if (!result)
        {
             
             
             
            if (std::getenv("BF2_TRACE_GHOST"))
            {
                std::fprintf(stderr, "[PY] game-status callback raised:\n%s\n",
                             getExceptionText().c_str());
                std::fflush(stderr);
            }
            PyErr_Clear();
        }

        Py_XDECREF(result);
    }
}

 
 
PyObject* log_write(PyObject*, PyObject*);
PyObject* rcon_invoke(PyObject*, PyObject*);
PyObject* rcon_feedback(PyObject*, PyObject*);
PyObject* pmgr_getNumberOfPlayers(PyObject*, PyObject*);
PyObject* pmgr_getPlayers(PyObject*, PyObject*);
PyObject* pmgr_getCommander(PyObject*, PyObject*);
PyObject* pmgr_isIndexValid(PyObject*, PyObject*);
PyObject* pmgr_p_get(PyObject*, PyObject*);
PyObject* pmgr_p_set(PyObject*, PyObject*);
PyObject* pmgr_getScore(PyObject*, PyObject*);
PyObject* pmgr_setScore(PyObject*, PyObject*);
PyObject* pmgr_enableScoreEvents(PyObject*, PyObject*);
PyObject* timer_getWallTime(PyObject*, PyObject*);
PyObject* timer_getTimers(PyObject*, PyObject*);
PyObject* timer_created(PyObject*, PyObject*);
PyObject* timer_destroy(PyObject*, PyObject*);
PyObject* registerHandler(PyObject*, PyObject*);
PyObject* registerGameStatusHandler(PyObject*, PyObject*);
PyObject* unregisterGameStatusHandler(PyObject*, PyObject*);
PyObject* omgr_getObjectsOfType(PyObject*, PyObject*);
PyObject* omgr_getObjectsOfTemplate(PyObject*, PyObject*);
PyObject* sgl_getModDirectory(PyObject*, PyObject*);
PyObject* sgl_getMapName(PyObject*, PyObject*);
PyObject* sgl_getWorldSize(PyObject*, PyObject*);
PyObject* sgl_setParam(PyObject*, PyObject*);
PyObject* sgl_getParam(PyObject*, PyObject*);
PyObject* sgl_endGame(PyObject*, PyObject*);                         
PyObject* sgl_getControlPointsInGroup(PyObject*, PyObject*);
PyObject* sgl_getIsAIGame(PyObject*, PyObject*);
PyObject* sgl_sendGameLogicEvent(PyObject*, PyObject*);
PyObject* sgl_sendPythonEvent(PyObject*, PyObject*);
PyObject* sgl_sendMedalEvent(PyObject*, PyObject*);
PyObject* sgl_sendRankEvent(PyObject*, PyObject*);
PyObject* sgl_sendHudEvent(PyObject*, PyObject*);
PyObject* sgl_sendTextMessage(PyObject*, PyObject*);
PyObject* gl_sendEndOfRoundData(PyObject*, PyObject*);
PyObject* ss_getParam(PyObject*, PyObject*);
PyObject* sgl_getSettingsBool(PyObject*, PyObject*);
PyObject* sh_setEnableCommander(PyObject*, PyObject*);
PyObject* pers_plrAwardMedal(PyObject*, PyObject*);
PyObject* pers_plrSetUnlocks(PyObject*, PyObject*);
PyObject* pers_plrRequestUnlocks(PyObject*, PyObject*);
PyObject* pers_plrRequestStats(PyObject*, PyObject*);
PyObject* pers_plrRequestAwards(PyObject*, PyObject*);
PyObject* pers_getStatsKeyVal(PyObject*, PyObject*);
PyObject* pers_gamespyStatsSendSnapshotUpdate(PyObject*, PyObject*);
PyObject* pers_gamespyStatsSendSnapshotFinal(PyObject*, PyObject*);
PyObject* pers_gamespyStatsEndGame(PyObject*, PyObject*);
PyObject* pers_gamespyStatsNewGame(PyObject*, PyObject*);
PyObject* trig_create(PyObject*, PyObject*);
PyObject* trig_getObjects(PyObject*, PyObject*);
PyObject* trig_destroy(PyObject*, PyObject*);
PyObject* trig_destroyAll(PyObject*, PyObject*);

 
 
 
namespace {
 
int g_triggerId = 0;
}  

PyObject* trig_create(PyObject*, PyObject* args)
/* RECON: different 33:23288 */ {
    RadiusTrigger trigger;
    trigger.m_id             = ++g_triggerId;
    trigger.m_onlyPCO        = false;
    trigger.m_objectTemplate = 0;
    trigger.m_radius         = 0.0f;
    trigger.m_cullBehind     = 0;
    trigger.m_alwaysTrigger  = 0;

    ObjectToken* token         = 0;
    PyObject*    callback      = 0;
    std::string  templateName;
    double       radius        = 0.0;
    int          hemisphere    = 0;
    PyObject*    userData      = 0;
    int          alwaysTrigger = 0;

    const int failed = py_argot(args, 0, token)
                     + py_arg<PyObject*>(args, 1, callback)
                     + py_arg<std::string>(args, 2, templateName)
                     + py_arg<double>(args, 3, radius)
                     + py_arg<int>(args, 4, hemisphere)
                     + py_arg<PyObject*>(args, 5, userData);
    if (failed || (PyTuple_Size(args) > 6 && py_arg<int>(args, 6, alwaysTrigger)))
        return 0;

    if (userData == Py_None)                      
        userData = 0;

    WeakPtr<world::IObject>::Ctrl* const control =
        static_cast<WeakPtr<world::IObject>::Ctrl*>(tokenControlBlock(token));
     
    world::IObject* const source = control ? control->target : 0;
    if (!source)
    {
        PyErr_SetString(PyExc_RuntimeError, "trigger source object no longer exists");
        return 0;
    }

    if (!PyCallable_Check(callback))
    {
        PyErr_SetString(PyExc_RuntimeError, "expected a callable");
        return 0;
    }

    trigger.m_objectTemplate =
        world::objectTemplateManager->getTemplate(templateName);           
    if (!trigger.m_objectTemplate)
    {
        if (templateName.compare("<<PCO>>") != 0)
        {
            PyErr_Format(PyExc_RuntimeError, "unknown object template '%s'", templateName.c_str());
            return 0;
        }
        trigger.m_onlyPCO = true;                 
    }

     
    trigger.m_source.m_ctrl =
        reinterpret_cast<WeakPtr<world::IObject>::Ctrl*>(control);
    if (trigger.m_source.m_ctrl)
        ++trigger.m_source.m_ctrl->refCount;

    trigger.m_radius        = static_cast<float>(radius);
    trigger.m_callback      = callback;           
    trigger.m_userData      = userData;           
    trigger.m_cullBehind    = hemisphere;
    trigger.m_alwaysTrigger = alwaysTrigger;

    PythonHostData* const d = pyHostData();
    d->m_triggers.insert(d->m_triggers.end(), trigger);
    d->m_triggerCursor = d->m_triggers.begin();   

    return PyInt_FromLong(trigger.m_id);
}

 
 
 
PyObject* trig_getObjects(PyObject*, PyObject* args)
/* RECON: different 33:24504 */ {
    int triggerId = 0;
    if (py_arg<int>(args, 0, triggerId))
        return 0;

    PythonHostData* const data = pyHostData();
    std::list<RadiusTrigger>::iterator trigger = data->m_triggers.begin();
    while (trigger != data->m_triggers.end() && trigger->m_id != triggerId)
        ++trigger;
    if (trigger == data->m_triggers.end())
    {
        PyErr_SetString(PyExc_RuntimeError, "no such trigger");
        return 0;
    }

    PyObject* const result = PyTuple_New(static_cast<int>(trigger->m_inside.size()));
    if (!result)
        return 0;

    int index = 0;
    for (std::set<WeakPtr<world::IObject> >::const_iterator it = trigger->m_inside.begin();
         it != trigger->m_inside.end(); ++it)
    {
        world::IObject* object = it->m_ctrl ? it->m_ctrl->target : 0;
        PyTuple_SetItem(result, index++, wrapObject(object));
    }
    return result;
}

PyObject* trig_destroy(PyObject*, PyObject* args)
/* RECON: different 33:46352 */ {
    int triggerId = 0;
    if (py_arg<int>(args, 0, triggerId))
        return 0;

    PythonHostData* const data = pyHostData();
    std::list<RadiusTrigger>::iterator trigger = data->m_triggers.begin();
    while (trigger != data->m_triggers.end() && trigger->m_id != triggerId)
        ++trigger;
    if (trigger == data->m_triggers.end())
    {
        PyErr_SetString(PyExc_RuntimeError, "no such trigger");
        return 0;
    }

    data->m_triggers.erase(trigger);
    data->m_triggerCursor = data->m_triggers.begin();
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* trig_destroyAll(PyObject*, PyObject*)
/* RECON: different 33:58062 */ {
    PythonHostData* const data = pyHostData();
    data->m_triggers.clear();
    data->m_triggerCursor = data->m_triggers.begin();
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
PyObject* registerGameStatusHandler(PyObject*, PyObject* args)
/* RECON: different 33:12426 */ {
     
    if (!pyHostData()->m_byte01)
    {
        PyObject* callback = 0;
        if (py_arg<PyObject*>(args, 0, callback))     
            return 0;                                 

        if (!PyCallable_Check(callback))
        {
            PyErr_SetString(PyExc_RuntimeError, "not callable");    
            return 0;
        }

         
        pyHostData()->m_list14.push_back(PyRef(callback));
    }

    Py_INCREF(Py_None);                               
    return Py_None;
}

 
 
PyObject* unregisterGameStatusHandler(PyObject*, PyObject* args)
/* RECON: different 33:23291 */ {
    if (!pyHostData()->m_byte01)
    {
        PyObject* callback = 0;
        if (py_arg<PyObject*>(args, 0, callback))
            return 0;
        if (!PyCallable_Check(callback))
        {
            PyErr_SetString(PyExc_RuntimeError, "not callable");
            return 0;
        }

        std::list<PyRef>& handlers = pyHostData()->m_list14;
        std::list<PyRef>::iterator it = handlers.begin();
        while (it != handlers.end())
        {
            if (it->get() == callback)
                it = handlers.erase(it);
            else
                ++it;
        }
    }

    Py_INCREF(Py_None);
    return Py_None;
}

 
PyObject* pmgr_getNumberOfPlayers(PyObject*, PyObject*)
{
    return PyInt_FromLong(world::playerManager->getNumberOfPlayers());
}

PyObject* pmgr_getCommander(PyObject*, PyObject* args)
{
    int team;
    if (py_arg<int>(args, 0, team))
        return 0;
    return PyInt_FromLong(static_cast<ISquadManager*>(squadManager)->getCommander(team));
}

 
 
 
PyObject* pmgr_p_get(PyObject*, PyObject* args)
/* RECON: different 33:65595 */ {
    std::string key;
    int playerId = 0;
    if (py_arg<std::string>(args, 0, key) + py_arg<int>(args, 1, playerId))
        return 0;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }

    if (key == "remote")      return PyInt_FromLong(player->getIsRemote() != 0);
    if (key == "ai")          return PyInt_FromLong(player->getIsAIPlayer() != 0);
    if (key == "alive")       return PyInt_FromLong(player->getIsAlive() != 0);
    if (key == "mandown")     return PyInt_FromLong(player->getIsManDown() != 0);
    if (key == "connected")   return PyInt_FromLong(player->getIsConnected() != 0);
    if (key == "fholder")     return PyInt_FromLong(player->getFlagHolder() != 0);
    if (key == "team")        return PyInt_FromLong(player->getTeam());
    if (key == "suicide")     return PyInt_FromLong(player->getSuicide() != 0);
    if (key == "ping")        return PyInt_FromLong(player->getPing());
    if (key == "tts")         return PyFloat_FromDouble(player->getTimeToSpawn());
    if (key == "sqid")        return PyInt_FromLong(player->getSquadId());
    if (key == "isql")        return PyInt_FromLong(player->getIsSquadLeader() != 0);
    if (key == "commander")   return PyInt_FromLong(player->getIsCommander() != 0);
    if (key == "name")        return PyString_FromString(player->getName().c_str());
    if (key == "sgr")         return PyInt_FromLong(player->getSpawnGroup());
    if (key == "profileid")   return PyInt_FromLong(player->getProfileId());

    world::IObject* object = 0;
    if (key == "kit")
    {
        world::IObject* const soldierObject = player->getDefaultVehicle();
        if (soldierObject && soldierObject->getTemplate()->getClassID() == world::CID_SoldierTemplate)
        {
            world::ISoldier* const soldier = static_cast<world::ISoldier*>(
                soldierObject->queryInterface(world::IID_ISoldier));
            object = static_cast<world::IObject*>(soldier->getKit());
        }
    }
    else if (key == "vehicle")
    {
        object = player->getVehicle();
        if (object)
        {
            world::IPlayerControlObject* const pco =
                static_cast<world::IPlayerControlObject*>(
                    object->queryInterface(world::IID_IPlayerControlObject));
            if (pco->isChildSoldierActive())
                object = player->getDefaultVehicle();
        }
    }
    else if (key == "defaultvehicle")
    {
        object = player->getDefaultVehicle();
    }
    else if (key == "weapon")
    {
        int index = 0;
        if (py_arg<int>(args, 2, index))
            return 0;
        world::IObject* const vehicle = player->getVehicle();
        if (vehicle)
        {
            world::IPlayerControlObject* const pco =
                static_cast<world::IPlayerControlObject*>(
                    vehicle->queryInterface(world::IID_IPlayerControlObject));
            object = pco->getActiveWeapon(index);
        }
    }
    else if (key == "addr")
    {
        return PyString_FromString(player->getPeerAddress().c_str());
    }
    else if (key == "isInsideCP")
    {
        return PyInt_FromLong(player->getIsInsideCP() != 0);
    }
    else
    {
        const std::string error = std::string("bad attribute: ") + key;
        PyErr_SetString(PyExc_RuntimeError, error.c_str());
        return 0;
    }

    if (object)
        return wrapObject(object);
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
PyObject* pmgr_p_set(PyObject*, PyObject* args)
/* RECON: different 33:39222 */ {
    std::string key;
    int playerId = 0;
    if (py_arg<std::string>(args, 0, key) + py_arg<int>(args, 1, playerId))
        return 0;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }

    if (key == "fholder")
    {
        int value = 0;
        if (py_arg<int>(args, 2, value)) return 0;
        player->setFlagHolder(value != 0);
    }
    else if (key == "team")
    {
        int value = 0;
        if (py_arg<int>(args, 2, value)) return 0;
        player->setTeam((value != 1) + 1, false);
    }
    else if (key == "suicide")
    {
        int value = 0;
        if (py_arg<int>(args, 2, value)) return 0;
        player->setSuicide(value != 0);
    }
    else if (key == "tts")
    {
        double seconds = 0.0;
        if (py_arg<double>(args, 2, seconds)) return 0;
        const int ticks = static_cast<int>(30.0 * seconds);
        player->setSpawnAtTick(static_cast<unsigned int>(WorldPref::getTickCount() + ticks));
    }
    else if (key == "name")
    {
        std::string value;
        if (py_arg<std::string>(args, 2, value)) return 0;
        player->setName(value);
    }
    else if (key == "sgr")
    {
        int value = 0;
        if (py_arg<int>(args, 2, value)) return 0;
        player->setSpawnGroup(value);
    }
    else if (key == "isInsideCP")
    {
        int value = 0;
        if (py_arg<int>(args, 2, value)) return 0;
        player->setIsInsideCP(value != 0);
    }
    else
    {
        const std::string error = std::string("attribute not implemented: ") + key;
        PyErr_SetString(PyExc_RuntimeError, error.c_str());
        return 0;
    }

    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
 
PyObject* buildBulletStatsTuple(const std::map<unsigned int, unsigned short>& stats)
/* RECON: different 33:66256 */ {
    PyObject* const result = PyTuple_New(static_cast<int>(stats.size()));
    if (!result)
    {
        Py_INCREF(Py_None);
        return Py_None;
    }

    int index = 0;
    for (std::map<unsigned int, unsigned short>::const_iterator it = stats.begin();
         it != stats.end(); ++it)
    {
        PyObject* const entry = PyTuple_New(2);
        std::string templateName;
        world::IObjectTemplate* const objectTemplate =
            world::objectTemplateManager->getTemplate(it->first);
        if (objectTemplate)
            templateName = objectTemplate->getName();

        PyTuple_SetItem(entry, 0, PyString_FromString(templateName.c_str()));
        PyTuple_SetItem(entry, 1, PyInt_FromLong(it->second));
        PyTuple_SetItem(result, index++, entry);
    }
    return result;
}

 
 
PyObject* pmgr_getScore(PyObject*, PyObject* args)
/* RECON: different 33:47536 */ {
    int playerId = 0;
    std::string key;
    if (py_arg<int>(args, 0, playerId) + py_arg<std::string>(args, 1, key))
        return 0;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }
    world::PlayerScoreData* const score = player->getScoreData();

    if (key == "deaths")       return PyInt_FromLong(score->m_field10);
    if (key == "kills")        return PyInt_FromLong(score->m_field14);
    if (key == "TKs")          return PyInt_FromLong(score->m_field18);
    if (key == "score")        return PyInt_FromLong(score->m_score);
    if (key == "skillScore")   return PyInt_FromLong(score->m_field08);
    if (key == "rplScore")     return PyInt_FromLong(score->m_field04);
    if (key == "cmdScore")     return PyInt_FromLong(score->m_field0C);
    if (key == "fracScore")    return PyFloat_FromDouble(score->m_fractionalScore);
    if (key == "rank")         return PyInt_FromLong(score->m_rank);
    if (key == "firstPlace")   return PyInt_FromLong(score->m_field54);
    if (key == "secondPlace")  return PyInt_FromLong(score->m_field58);
    if (key == "thirdPlace")   return PyInt_FromLong(score->m_field5C);

    if (key == "bulletsFired")
        return buildBulletStatsTuple(score->m_bulletsFired);
    if (key == "bulletsGivingDamage")
        return buildBulletStatsTuple(score->m_bulletsGivingDamage);
    if (key == "bulletsFiredAndClear")
    {
        PyObject* const result = buildBulletStatsTuple(score->m_bulletsFired);
        score->m_bulletsFired.clear();
        return result;
    }
    if (key == "bulletsGivingDamageAndClear")
    {
        PyObject* const result = buildBulletStatsTuple(score->m_bulletsGivingDamage);
        score->m_bulletsGivingDamage.clear();
        return result;
    }

    const std::string error = std::string("no such score value: ") + key;
    PyErr_SetString(PyExc_RuntimeError, error.c_str());
    return 0;
}

 
 
 
PyObject* pmgr_setScore(PyObject*, PyObject* args)
/* RECON: different 33:34094 */ {
    int playerId = 0;
    std::string key;
    if (py_arg<int>(args, 0, playerId) + py_arg<std::string>(args, 1, key))
        return 0;

    PyObject* const valueObject = PyTuple_GetItem(args, 2);
    unsigned int integerValue = 0;
    double doubleValue = 0.0;
    bool isDouble = false;
    if (PyInt_Check(valueObject))
    {
        if (py_arg<int>(args, 2, reinterpret_cast<int&>(integerValue)))
            return 0;
    }
    else
    {
        isDouble = true;
        if (py_arg<double>(args, 2, doubleValue))
            return 0;
    }

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }
    world::PlayerScoreData* const score = player->getScoreData();

    if (key == "deaths")
        score->m_field10 = static_cast<int>(integerValue);
    else if (key == "kills")
        score->m_field14 = static_cast<int>(integerValue);
    else if (key == "TKs")
        score->m_field18 = static_cast<int>(integerValue);
    else if (key == "score")
    {
        const int oldScore = score->m_score;
        if (isDouble)
        {
            const float narrowed = static_cast<float>(doubleValue);
            const int whole = static_cast<int>(narrowed);
            score->addFractionalScore(narrowed - static_cast<float>(whole));
            score->receiveFractionalScore();
            score->m_score += whole - oldScore;
        }
        else
        {
            score->m_score = static_cast<int>(integerValue);
        }

        if (g_enableScoreEvents)
        {
            const int delta = score->m_score - oldScore;
            PyRef eventArgs = buildArgs(player, delta);
            pythonHost()->handleEvent(static_cast<ScriptEvent>(28), eventArgs.get());
        }
    }
    else if (key == "skillScore")
        score->m_field08 = static_cast<int>(integerValue);
    else if (key == "rplScore")
        score->m_field04 = static_cast<int>(integerValue);
    else if (key == "cmdScore")
        score->m_field0C = static_cast<int>(integerValue);
    else if (key == "rank")
        score->setRank(integerValue, player);
    else
    {
        const std::string error = std::string("no such score value: ") + key;
        PyErr_SetString(PyExc_RuntimeError, error.c_str());
        return 0;
    }

    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* pmgr_enableScoreEvents(PyObject*, PyObject* args)
/* RECON: different 33:13058 */ {
    int enabled = 0;
    if (py_arg<int>(args, 0, enabled))
        return 0;
    g_enableScoreEvents = enabled > 0;
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
 
PyObject* pers_plrAwardMedal(PyObject*, PyObject* args)
/* RECON: different 33:34068 */ {
    int playerId = 0;
    int medal = 0;
    int level = 0;
    int when = 0;
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<int>(args, 1, medal)
                     + py_arg<int>(args, 2, level)
                     + py_arg<int>(args, 3, when);
    if (failed)
        return 0;

    (void)medal;
    (void)level;
    (void)when;
    if (!world::playerManager->getPlayerFromId(playerId))
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }

    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
 
PyObject* pers_plrSetUnlocks(PyObject*, PyObject* args)
/* RECON: different 33:64193 */ {
    int playerId = 0;
    PyObject* sourceLists[2] = { 0, 0 };
    const int failed = py_arg<int>(args, 0, playerId)
                     + py_arg<PyObject*>(args, 1, sourceLists[0])
                     + py_arg<PyObject*>(args, 1, sourceLists[1]);       
    if (failed)
        return 0;

    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }

    std::map<int, int> unlocks[2];
    for (int team = 0; team != 2; ++team)
    {
        for (int index = 0; index < PyList_Size(sourceLists[team]); ++index)
        {
            PyObject* const item = PyList_GetItem(sourceLists[team], index);
            if (PyInt_Check(item))
            {
                PyInt_AsLong(item);           
                PyErr_Occurred();             
            }
            else
            {
                PyErr_SetString(PyExc_RuntimeError, "expected an integer");
            }
            unlocks[team][index] = 0;
        }
    }

    static_cast<ServerGameLogic*>(gameLogic)->setUnlocks(player, unlocks);
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
PyObject* gl_sendEndOfRoundData(PyObject*, PyObject* args)
/* RECON: different 33:13910 */ {
    std::string data;
    if (py_arg<std::string>(args, 0, data))
        return 0;

    EndOfRoundInfo endOfRound;
    endOfRound.setData(data);
    endOfRound.setDelay(serverSettings->m_endOfRoundDelay);

    TicketHistory::Ticket ticket;
    ticket.string0 = game->getCurrentMapName();
    ticket.string4 = "$gamemode_fixme";

    world::ScoreManager* const scores = reinterpret_cast<world::ScoreManager*>(world::scoreManager);
    ticket.dwordC = scores->getVictoryType();
    ticket.dword10 = scores->getWinner();
    ticket.dword8 = game->getCurrentMapMaxPlayers();
    for (unsigned int team = 1; team <= 2; ++team)
    {
        ticket.pair[team - 1].text = gameLogic->getTeamName(static_cast<int>(team));
        ticket.pair[team - 1].value = scores->getTeamScore(team)->m_tickets;
    }

    gameLogic->getTicketHistory().tickets.push_back(ticket);

    const unsigned int size = endOfRound.getNetBufferSize();
    const void* const buffer = endOfRound.getNetBuffer();
    static_cast<GameServer*>(game)->sendDataBlockToAll(8, buffer, size, true);

#if !DEDICATED
     
    if (!isDedicated())
    {
        ui::ISwiffHost* const host = static_cast<ui::ISwiffHost*>(
            classManager->getSingleton(std::string("SwiffHost")));
        host->setEndOfRoundInfo(data, static_cast<float>(serverSettings->m_endOfRoundDelay));
    }
#endif

    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
PyObject* pers_getStatsKeyVal(PyObject*, PyObject* args)
/* RECON: different 33:25241 */ {
    std::string key;
    if (py_arg<std::string>(args, 0, key))
        return 0;

    IGameServer* gameServer = 0;
    if (game)
        gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    IBase* const persistence = gameServer->getCurrentPersistenceObject();
    IPlayerStats* const stats = static_cast<IPlayerStats*>(
        persistence->queryInterface(IID_IPlayerStats));
    if (!stats)
    {
        PyErr_SetString(PyExc_RuntimeError,
                        "there is no current persistence object downloaded");
        return 0;
    }

    const std::string value = stats->getKeyValue(0, key);
    return PyString_FromString(value.c_str());
}

 
 
 
 
static IStatsManager* hostStatsManager()
/* RECON: unverified */ {
    IGameServer* gameServer = 0;
    if (game)
        gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    return static_cast<IStatsManager*>(gameServer->getStatsManager());
}

PyObject* pers_gamespyStatsSendSnapshotUpdate(PyObject*, PyObject* args)
/* RECON: different 33:30014 */ {
    std::string snapshot;
    py_arg<std::string>(args, 0, snapshot);           
    hostStatsManager()->sendSnapshot(snapshot);
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* pers_gamespyStatsSendSnapshotFinal(PyObject*, PyObject* args)
/* RECON: different 33:37178 */ {
    IStatsManager* const manager = hostStatsManager();
    std::string snapshot;
    py_arg<std::string>(args, 0, snapshot);           
    manager->sendFinal(snapshot);
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* pers_gamespyStatsEndGame(PyObject*, PyObject*)
/* RECON: different 33:23759 */ {
    hostStatsManager()->endGame();
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* pers_gamespyStatsNewGame(PyObject*, PyObject*)
/* RECON: different 33:15376 */ {
    hostStatsManager()->newGame();
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
PyObject* timer_getWallTime(PyObject*, PyObject*)
{
    return PyFloat_FromDouble(g_system->getExactTime());
}

 
 
 
 
PyObject* timer_getTimers(PyObject*, PyObject*)
/* RECON: different 33:62668 */ {
    PythonHostData* const data = g_pyHostData;
    PyObject* const result = PyTuple_New(static_cast<int>(data->m_timers.size()));
    if (!result)
        return 0;

    int index = 0;
    for (std::set<PyRef>::const_iterator it = data->m_timers.begin();
         it != data->m_timers.end(); ++it)
    {
        PyObject* const timer = it->get();
        Py_INCREF(timer);
        PyTuple_SET_ITEM(result, index, timer);
    }
    return result;
}

PyObject* timer_created(PyObject*, PyObject* args)
/* RECON: unverified 33:67023 */ {
    PyObject* timer = 0;
    if (py_arg<PyObject*>(args, 0, timer))
        return 0;
    pythonHost()->insertTimer(timer);
    Py_INCREF(Py_None);
    return Py_None;
}

PyObject* timer_destroy(PyObject*, PyObject* args)
/* RECON: unverified 33:41452 */ {
    PyObject* timer = 0;
    if (py_arg<PyObject*>(args, 0, timer))
        return 0;
    pythonHost()->removeTimer(timer);
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
PyObject* rcon_invoke(PyObject*, PyObject* args)
{
    std::string command;
    std::string output;
    if (py_arg<std::string>(args, 0, command))
        return 0;
    if (command.empty())
        return PyString_FromString("");

    if (command[command.size() - 1] != '\n')
        command.append("\n");

    io::mainConsole->executeLine(command, output, false, false, false, false, false);
    if (output.empty() || output[output.size() - 1] != '\n')
        output.append("\n");
    return PyString_FromString(output.c_str());
}

 
 
 
PyObject* rcon_feedback(PyObject*, PyObject* args)
/* RECON: different 33:31779 */ {
    int connectionId = 0;
    std::string input;
    if (py_arg<int>(args, 0, connectionId) + py_arg<std::string>(args, 1, input))
        return 0;

    struct SendDataBlockRequest
    {
        int connectionId;
        std::string text;
    } request;
    request.connectionId = connectionId;
    request.text = std::string("rcon: ") + input;
    eventManager->postEvent(ECNetwork, 19, &request, 0.0f);
    Py_INCREF(Py_None);
    return Py_None;
}

 
 
PyObject* pers_plrRequestUnlocks(PyObject*, PyObject* args)
/* RECON: different 33:10981 */ {
    int playerId, asynchronous;
    if (py_arg<int>(args, 0, playerId) + py_arg<int>(args, 1, asynchronous))
        return 0;
    world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
    if (!player)
    {
        PyErr_SetString(PyExc_RuntimeError, "no such player");
        return 0;
    }
    std::vector<int> unlocks;
    PlayerUnlocks* request = new PlayerUnlocks;
    IGameServer* server = game
        ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    if (server)
        server->addPersistenceConnection(static_cast<HTTPRequest*>(request));
    return PyInt_FromLong(request->getUnlocks(player->getProfileId(), asynchronous != 0, unlocks));
}
 
PyObject* pers_plrRequestStats(PyObject*, PyObject* args)
/* RECON: different 33:32154 */ {
    int playerId, asynchronous;
    std::string query;
    if (py_arg<int>(args, 0, playerId) + py_arg<int>(args, 1, asynchronous)
        + py_arg<std::string>(args, 2, query))
        return 0;
    int profileId = playerId;
    if (playerId <= 255)
    {
        world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
        if (!player)
        {
            PyErr_SetString(PyExc_RuntimeError, "no such player");
            return 0;
        }
        profileId = player->getProfileId();
    }
    PlayerStats* request = new PlayerStats;
    IGameServer* server = game
        ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    if (server)
        server->addPersistenceConnection(static_cast<HTTPRequest*>(request));
    return PyInt_FromLong(request->getStats(profileId, query, asynchronous != 0, true));
}
 
PyObject* pers_plrRequestAwards(PyObject*, PyObject* args)
/* RECON: different 33:64978 */ {
    int playerId, asynchronous;
    std::string query;
    if (py_arg<int>(args, 0, playerId) + py_arg<int>(args, 1, asynchronous)
        + py_arg<std::string>(args, 2, query))
        return 0;
    int profileId = playerId;
    if (playerId <= 255)
    {
        world::IPlayer* player = world::playerManager->getPlayerFromId(playerId);
        if (!player)
        {
            PyErr_SetString(PyExc_RuntimeError, "no such player");
            return 0;
        }
        profileId = player->getProfileId();
    }
    PlayerAwards* request = new PlayerAwards;
    IGameServer* server = game
        ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    if (server)
        server->addPersistenceConnection(static_cast<HTTPRequest*>(request));
    return PyInt_FromLong(request->getAwards(profileId, 0, asynchronous != 0, true));
}
 
 
struct ScriptEventMapEntry { const char* name; int event; };
const ScriptEventMapEntry scriptEventMap[] =
{
    { "Reset",                       0 },  { "PlayerKilled",               1 },
    { "PlayerRevived",               2 },  { "PlayerDeath",                3 },
    { "PickupKit",                   4 },  { "DropKit",                    5 },
    { "PlayerChangeWeapon",          6 },  { "PlayerChangeTeams",          7 },
    { "DeployGrapplingHook",         8 },  { "DeployZipLine",              9 },
    { "DeployTactical",             10 },  { "PlayerChangedSquad",        11 },
    { "ChangedCommander",           12 },  { "ChangedSquadLeader",        13 },
    { "PlayerConnect",              14 },  { "PlayerDisconnect",          15 },
    { "PlayerBanned",               16 },  { "PlayerKicked",              17 },
    { "PlayerUnlocksResponse",      18 },  { "PlayerStatsResponse",       19 },
    { "PlayerAwardsResponse",       20 },  { "EnterVehicle",              21 },
    { "ExitVehicle",                22 },  { "PlayerSpawn",               23 },
    { "VehicleDestroyed",           24 },  { "ControlPointChangedOwner",  25 },
    { "TicketLimitReached",         26 },  { "TimeLimitReached",          27 },
    { "PlayerScore",                28 },  { "PlayerRepairPoint",         29 },
    { "PlayerHealPoint",            30 },  { "PlayerGiveAmmoPoint",       31 },
    { "PlayerTeamDamagePoint",      32 },  { "ConsoleSendCommand",        33 },
    { "ClientCommand",              34 },  { "ServerReady",               35 },
    { "BeginRound",                 36 },  { "EndRound",                  37 },
    { "RemoteCommand",              38 },  { "ChatMessage",               39 },
    { "ValidatePlayerNameResponse", 40 },  { "SpottedMessageSent",        41 },
    { 0,                             0 },
};

 
 
 
PyObject* registerHandler(PyObject*, PyObject* args)
/* RECON: different 33:60606 */ {
    if (pyHostData()->m_byte01)                           
    {
        Py_INCREF(Py_None);
        return Py_None;
    }

    std::string name;
    PyObject* callable = 0;
    int alwaysCall = 0;

    const int failed = py_arg<std::string>(args, 0, name)
                     + py_arg<PyObject*>(args, 1, callable);
    if (failed)
        return 0;
    if (PyTuple_Size(args) > 2 && py_arg<int>(args, 2, alwaysCall))
        return 0;

    if (!PyCallable_Check(callable))
    {
        PyErr_SetString(PyExc_RuntimeError, "not callable");
        return 0;
    }

    const ScriptEventMapEntry* entry = scriptEventMap;
    for (; entry->name; ++entry)
    {
        if (std::strcmp(entry->name, name.c_str()) == 0)
            break;
    }
    if (!entry->name)
    {
        PyErr_SetString(PyExc_RuntimeError, "illegal event name");
        return 0;
    }

    std::vector<std::pair<PyRef, bool> >& slot = pyHostData()->m_vector28[entry->event];
    for (std::vector<std::pair<PyRef, bool> >::const_iterator it = slot.begin();
         it != slot.end(); ++it)
    {
        if (it->first.get() == callable)                  
        {
            Py_INCREF(Py_None);
            return Py_None;
        }
    }
    slot.push_back(std::make_pair(PyRef(callable), alwaysCall > 0));

    Py_INCREF(Py_None);
    return Py_None;
}

 
 
 
 
PyObject* pmgr_getPlayers(PyObject*, PyObject*)
{
    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();    

    PyObject* const tuple = PyTuple_New(players.size());
    if (!tuple)
        return 0;

    int index = 0;
    for (std::list<world::IPlayer*>::const_iterator it = players.begin();
         it != players.end(); ++it)
    {
        PyTuple_SetItem(tuple, index++, PyInt_FromLong((*it)->getId()));    
    }
    return tuple;
}

 
static int stub_86(int*) /* RECON: stub 33:44821 */ { int a[40]; a[0] = 0; stub_86(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_86(a); } return x+y+z; }  
PyObject* pmgr_isIndexValid(PyObject*, PyObject* args)
{
    int id;
    if (py_arg<int>(args, 0, id))
        return 0;
    return PyInt_FromLong(world::playerManager->getPlayerFromId(id) != 0);
}


 
PyMethodDef method_table[] =
{
    { "log",                         log_write,                          METH_VARARGS, 0 },
    { "rcon_invoke",                 rcon_invoke,                        METH_VARARGS, 0 },
    { "rcon_feedback",               rcon_feedback,                      METH_VARARGS, 0 },
    { "pmgr_getNumberOfPlayers",     pmgr_getNumberOfPlayers,            METH_VARARGS, 0 },
    { "pmgr_getPlayers",             pmgr_getPlayers,                    METH_VARARGS, 0 },
    { "pmgr_getCommander",           pmgr_getCommander,                  METH_VARARGS, 0 },
    { "pmgr_isIndexValid",           pmgr_isIndexValid,                  METH_VARARGS, 0 },
    { "pmgr_p_get",                  pmgr_p_get,                         METH_VARARGS, 0 },
    { "pmgr_p_set",                  pmgr_p_set,                         METH_VARARGS, 0 },
    { "pmgr_getScore",               pmgr_getScore,                      METH_VARARGS, 0 },
    { "pmgr_setScore",               pmgr_setScore,                      METH_VARARGS, 0 },
    { "pmgr_enableScoreEvents",      pmgr_enableScoreEvents,             METH_VARARGS, 0 },
    { "timer_getWallTime",           timer_getWallTime,                  METH_VARARGS, 0 },
    { "timer_getTimers",             timer_getTimers,                    METH_VARARGS, 0 },
    { "timer_created",               timer_created,                      METH_VARARGS, 0 },
    { "timer_destroy",               timer_destroy,                      METH_VARARGS, 0 },
    { "registerHandler",             registerHandler,                    METH_VARARGS, 0 },
    { "registerGameStatusHandler",   registerGameStatusHandler,          METH_VARARGS, 0 },
    { "unregisterGameStatusHandler", unregisterGameStatusHandler,        METH_VARARGS, 0 },
    { "omgr_getObjectsOfType",       omgr_getObjectsOfType,              METH_VARARGS, 0 },
    { "omgr_getObjectsOfTemplate",   omgr_getObjectsOfTemplate,          METH_VARARGS, 0 },
    { "sgl_getModDirectory",         sgl_getModDirectory,                METH_VARARGS, 0 },
    { "sgl_getMapName",              sgl_getMapName,                     METH_VARARGS, 0 },
    { "sgl_getWorldSize",            sgl_getWorldSize,                   METH_VARARGS, 0 },
    { "sgl_setParam",                sgl_setParam,                       METH_VARARGS, 0 },
    { "sgl_getParam",                sgl_getParam,                       METH_VARARGS, 0 },
    { "sgl_endGame",                 sgl_endGame,                        METH_VARARGS, 0 },
    { "sgl_getControlPointsInGroup", sgl_getControlPointsInGroup,        METH_VARARGS, 0 },
    { "sgl_getIsAIGame",             sgl_getIsAIGame,                    METH_VARARGS, 0 },
    { "sgl_sendGameLogicEvent",      sgl_sendGameLogicEvent,             METH_VARARGS, 0 },
    { "sgl_sendPythonEvent",         sgl_sendPythonEvent,                METH_VARARGS, 0 },
    { "sgl_sendMedalEvent",          sgl_sendMedalEvent,                 METH_VARARGS, 0 },
    { "sgl_sendRankEvent",           sgl_sendRankEvent,                  METH_VARARGS, 0 },
    { "sgl_sendHudEvent",            sgl_sendHudEvent,                   METH_VARARGS, 0 },
    { "sgl_sendTextMessage",         sgl_sendTextMessage,                METH_VARARGS, 0 },
    { "gl_sendEndOfRoundData",       gl_sendEndOfRoundData,              METH_VARARGS, 0 },
    { "ss_getParam",                 ss_getParam,                        METH_VARARGS, 0 },
    { "sgl_getSettingsBool",         sgl_getSettingsBool,                METH_VARARGS, 0 },
    { "sh_setEnableCommander",       sh_setEnableCommander,              METH_VARARGS, 0 },
    { "pers_plrAwardMedal",          pers_plrAwardMedal,                 METH_VARARGS, 0 },
    { "pers_plrSetUnlocks",          pers_plrSetUnlocks,                 METH_VARARGS, 0 },
    { "pers_plrRequestUnlocks",      pers_plrRequestUnlocks,             METH_VARARGS, 0 },
    { "pers_plrRequestStats",        pers_plrRequestStats,               METH_VARARGS, 0 },
    { "pers_plrRequestAwards",       pers_plrRequestAwards,              METH_VARARGS, 0 },
    { "pers_getStatsKeyVal",         pers_getStatsKeyVal,                METH_VARARGS, 0 },
    { "pers_gamespyStatsSendSnapshotUpdate", pers_gamespyStatsSendSnapshotUpdate, METH_VARARGS, 0 },
    { "pers_gamespyStatsSendSnapshotFinal",  pers_gamespyStatsSendSnapshotFinal,  METH_VARARGS, 0 },
    { "pers_gamespyStatsEndGame",    pers_gamespyStatsEndGame,           METH_VARARGS, 0 },
    { "pers_gamespyStatsNewGame",    pers_gamespyStatsNewGame,           METH_VARARGS, 0 },
    { "trig_create",                 trig_create,                        METH_VARARGS, 0 },
    { "trig_getObjects",             trig_getObjects,                    METH_VARARGS, 0 },
    { "trig_destroy",                trig_destroy,                       METH_VARARGS, 0 },
    { "trig_destroyAll",             trig_destroyAll,                    METH_VARARGS, 0 },
    { 0, 0, 0, 0 }                                        
};

 
 
 
PyObject* log_write(PyObject*, PyObject* args)
/* RECON: different 33:47676 */ {
    std::string text;
    if (py_arg<std::string>(args, 0, text))           
        return 0;                                     

    PythonHostData* const d = pyHostData();
    if (d->m_captureStream)                           
    {
         
        *d->m_captureStream << text << '\n';
    }

    Py_INCREF(Py_None);
    return Py_None;
}

void createHostModule()
/* RECON: different 33:23872 */ {
    PythonHostData* const d = pyHostData();

     
     
    {
        PyRef module(Py_InitModule4(const_cast<char*>("host"), method_table,
                                   0, 0, PYTHON_API_VERSION));
        Py_XDECREF(d->m_hostModule);
        d->m_hostModule = module.get();
        Py_XINCREF(d->m_hostModule);
    }
    if (!d->m_hostModule || PyErr_Occurred())
    {
        Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 175)
            << "host module creation failed: " << pythonHost()->getExceptionText();
        d->m_hostModule = 0;                              
    }
}

 
 
 
 
 
bool PythonHost::initialize(bool minimal)
/* RECON: different 33:44939 */ {
    PythonHostData* const d = m_data;

    if (d->m_initialized)                                 
        return false;

    d->m_byte01 = minimal;                                

     
    Py_NoSiteFlag = 1;

    Py_Initialize();
     
    std::string modDir = settings->stringGet(std::string("GSModDirectory"), std::string());
    for (std::string::size_type i = 0; i < modDir.length(); ++i)
        if (modDir[i] == '\\')                            
            modDir[i] = '/';

    std::string extra;
    if (!modDir.empty() && modDir.compare("mods/bf2") != 0)
        extra = "'" + modDir + "/python' , ";             

    const std::string script =
        std::string("import sys\nsys.path = [ 'pylib-2.3.4.zip', '") + "python" + "' , "
        + extra + "'mods/bf2/python' , 'admin' ]";
    PyRun_SimpleString(const_cast<char*>(script.c_str()));

    createHostModule();

     
    if (!minimal)
    {
         
        PyObject* const className = PyString_FromString("Object");
        PyObject* const classDict = PyDict_New();
        d->m_objectClass = PyClass_New(0, classDict, className);           
        if (!d->m_objectClass)
        {
            Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 250)
                << "failed to create host.Object class type";
            return false;                                 
        }

         
        d->m_bf2Module = PyImport_ImportModule(const_cast<char*>("bf2"));   
        if (!d->m_bf2Module)
        {
            Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 257)
                << "couldn't import the bf2 module: " << getExceptionText();
            return false;
        }

         
        d->m_vector28.resize(42);                         

        PyObject* const bf2Dict = PyModule_GetDict(d->m_bf2Module);

         
         
         
        {
            PyRef converter(PyDict_GetItemString(bf2Dict, "playerConvFunc"));
            Py_XDECREF(d->m_playerConvFunc);
            d->m_playerConvFunc = converter.get();
            Py_XINCREF(d->m_playerConvFunc);
        }
        if (!PyCallable_Check(d->m_playerConvFunc))
        {
            Debug(DEBUGTYPE_6, "Game/Python/PythonHost.cpp", 271)
                << "IPlayer_to_python not callable";
            d->m_playerConvFunc = 0;
        }

         
        PyObject* const initModule = PyDict_GetItemString(bf2Dict, "init_module");
        if (initModule && PyCallable_Check(initModule))
        {
            PyObject* const result = PyObject_CallObject(initModule, 0);
            if (result)
            {
                Py_DECREF(result);
            }
            else
            {
                 
                Debug(DEBUGTYPE_7, "Game/Python/PythonHost.cpp", 281)
                    << "bf2 init_module failed: " << getExceptionText();
            }
        }

         
        eventManager->registerEventHandler(static_cast<EventCategory>(0), this, 0);
    }

    d->m_initialized = true;
    return true;
}


 
 
bool PythonHost::isInitialized() const
{
    return m_data->m_initialized;                             
}

 
 
 
 
static inline void releasePythonObject(PyObject*& object)
/* RECON: unverified */ {
    Py_XDECREF(object);
}

static inline void clearPythonObject(PyObject*& object)
/* RECON: unverified */ {
    releasePythonObject(object);
    object = 0;
}

bool PythonHost::shutdown()
{
    BF_ASSERT(m_data);
    if (m_data->m_dword44)
    {
        PyObject* adminShutdown = m_data->m_dword44;
        PyAutoRef result(PyObject_CallFunction(adminShutdown, 0), false);
        if (!result.get())
        {
            Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 491).getStream()
                << "failed to shut down admin module: " << getExceptionText();
        }
    }

    m_data->m_timers.clear();
    m_data->m_vector28.clear();

    clearPythonObject(m_data->m_bf2Module);
    clearPythonObject(m_data->m_hostModule);
    clearPythonObject(m_data->m_playerConvFunc);

    m_data->m_list14.resize(0);
    m_data->m_triggers.clear();
    m_data->m_triggerCursor = m_data->m_triggers.begin();
    m_data->m_initialized = false;

    clearPythonObject(m_data->m_adminScriptUpdate);
    clearPythonObject(m_data->m_dword44);

    eventManager->unregisterEventHandler(static_cast<EventCategory>(0), this);
    if (Py_IsInitialized())
        Py_Finalize();
    return true;
}

void PythonHost::update()
/* RECON: different 33:58809 */ {
    if (!m_data->m_initialized)
        return;

    if (m_data->m_adminScriptUpdate)
    {
         
        PyAutoRef result(PyObject_CallFunction(m_data->m_adminScriptUpdate, 0));

        if (!result.get())
        {
             
             
            Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 551)
                << "error: admin update failed: " << getExceptionText();

             
             
            clearRef(m_data->m_adminScriptUpdate);
        }
    }

    if (!m_data->m_byte4C)
    {
        updateTimers();
        updateTriggers();
    }
}

 
 
 
 
template <class T> bool extractField(PyObject* object, const char* name, T& out)
/* RECON: different 33:37188 33:44225 */ {
    if (PyErr_Occurred())
        return false;
    if (!object)
    {
        PyErr_SetString(PyExc_RuntimeError, "no object");
        return false;
    }

    PyObject* const attr = PyObject_GetAttrString(object, const_cast<char*>(name));
    if (!attr)
        return false;

    const int failed = parse_arg(attr, out);
    Py_DECREF(attr);
    return failed != 1;
}

 
 
 
 
 
void PythonHost::updateTimers()
/* RECON: different 33:15284 */ {
     
     
    std::set<PyRef> rescheduled;

    const double now = g_system->getExactTime();              

    std::set<PyRef>::iterator it = m_data->m_timers.begin();
    while (it != m_data->m_timers.end())
    {
        double triggerTime   = 0.0;
        double interval      = 0.0;
        int    alwaysTrigger = 0;
        bool   drop          = false;

         
         
        PyRef timer(*it);

        if (!extractField<double>(timer, "time", triggerTime))
            drop = true;
        if (!extractField<double>(timer, "interval", interval))
            drop = true;
        if (!extractField<int>(timer, "alwaysTrigger", alwaysTrigger))
            alwaysTrigger = 0;                                

        if (!drop && now >= triggerTime)
        {
            if (alwaysTrigger > 0 ||
                (gameLogic &&
                 gameLogic->getGameStatus() == GameStatus_Playing &&
                 static_cast<int>(gameLogic->getBeginRoundState()) == BeginRoundState_Running))
            {
                PyObject* result = PyObject_CallMethod(timer, (char*)"onTrigger", 0);
                if (result)
                {
                    Py_DECREF(result);
                }
                else
                {
                    PyErr_Clear();                            
                    drop = true;
                }
            }

            if (drop || interval <= 0.0)
            {
                drop = true;                                  
            }
            else
            {
                PyObject* next = PyFloat_FromDouble(interval + now);

                 
                if (PyObject_SetAttrString(timer, (char*)"time", next) == -1)
                {
                    PyErr_Clear();
                    drop = true;
                }
                else
                {
                    rescheduled.insert(timer);
                }
            }
        }

        if (drop)
            m_data->m_timers.erase(it++);                     
        else
            ++it;
    }

     
    m_data->m_timers.insert(rescheduled.begin(), rescheduled.end());

     
    for (std::list<PyRef>::iterator dead = m_data->m_timersToRemove.begin();
         dead != m_data->m_timersToRemove.end(); ++dead)
    {
        m_data->m_timers.erase(*dead);
    }
    m_data->m_timersToRemove.clear();
}

 
 
 
void PythonHost::insertTimer(PyObject* timer)
{
    m_data->m_timers.insert(PyRef(timer));
}

void PythonHost::removeTimer(PyObject* timer)
{
    m_data->m_timersToRemove.push_back(PyRef(timer));
}

 
 
 
 
void getAllPlayers(world::IObject* obj, std::list<world::IPlayer*>& out);

 
 
 
void PythonHost::fireTriggerEvent(RadiusTrigger& trigger, TriggerMode mode, world::IObject* object)
/* RECON: different 33:46188 */ {
    int argc = 4;
    if (trigger.m_userData.isValid())
        argc = 5;

    const bool allowed =
        trigger.m_alwaysTrigger != 0
        || (gameLogic
            && gameLogic->getGameStatus() == GameStatus_Playing
            && static_cast<int>(gameLogic->getBeginRoundState()) == BeginRoundState_Running);
    if (!allowed)
        return;

    PyAutoRef args(PyTuple_New(argc));

    PyTuple_SetItem(args.get(), 0, PyInt_FromLong(trigger.m_id));

    world::IObject* const source =
        trigger.m_source.m_ctrl ? trigger.m_source.m_ctrl->target : 0;
    PyTuple_SetItem(args.get(), 1, wrapObject(source));
    PyTuple_SetItem(args.get(), 2, wrapObject(object));
    PyTuple_SetItem(args.get(), 3, PyInt_FromLong(mode == 0));

    if (argc == 5)
    {
        PyObject* const data = trigger.m_userData.get();
        Py_INCREF(data);                                                       
        PyTuple_SetItem(args.get(), 4, data);
    }

    PyAutoRef result(PyObject_CallObject(trigger.m_callback.get(), args.get()));
    if (!result.get())
        PyErr_Clear();
}

bool PythonHost::initializeAdminMod(const std::string& moduleName)  // [CHOSEN, not recovered] place in the file chosen by registers
{
    PyAutoRef module(PyImport_ImportModule(const_cast<char*>(moduleName.c_str())), false);  // [CHOSEN, not recovered] holder class name is a guess
    if (!module)  // [CHOSEN, not recovered] holder operator inferred from branch layout
    {
        std::string exceptionText = getExceptionText();
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 302)
            << "admin: failed to import " << moduleName << ": " << exceptionText;
        return false;
    }
    PyObject* dict = PyModule_GetDict(module.get());
    PyRef init(PyDict_GetItemString(dict, const_cast<char*>("init")));
    PyRef shutdown(PyDict_GetItemString(dict, const_cast<char*>("shutdown")));
    PyRef update(PyDict_GetItemString(dict, const_cast<char*>("update")));
    if (!init || !shutdown || !update || !PyCallable_Check(init)
        || !PyCallable_Check(shutdown) || !PyCallable_Check(update))
    {
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 314)
            << "admin: " << moduleName
            << ": you must provide the functions init, shutdown and update -- can't enable admin";
        return false;
    }
    PyAutoRef result(PyObject_CallFunction(init, 0), false);  // [CHOSEN, not recovered] flag argument inferred from register choice
    if (!result)  // [CHOSEN, not recovered] holder operator inferred from branch layout
    {
        std::string exceptionText = getExceptionText();
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 320)
            << "admin: " << moduleName << ": init function failed: " << exceptionText;
        return false;
    }
    m_data->adminUpdate() = update;  // [CHOSEN, not recovered] inline accessor inferred from load order
    m_data->adminShutdown() = shutdown;  // [CHOSEN, not recovered] inline accessor inferred from load order
    return true;
}

 
 
static int stub_100(int*) /* RECON: stub 33:12697 */ { int a[40]; stub_100(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_100(a); } return x+y+z; }  
bool TemplatePredicator::predicate(world::IObject* object)
{
     
    return world::object_detail::LayoutAccess::objectTemplate(object) == m_objectTemplate;
}

unsigned int TemplatePredicator::getFlags() const     { return 0; }
bool TemplatePredicator::performCulling(world::IObject*) { return true; }

bool PCOPredicator::predicate(world::IObject* object)
{
    if (!object->queryInterface(world::IID_IPlayerControlObject))
        return false;

    std::list<world::IPlayer*> players;
    getAllPlayers(object, players);
    return players.size() != 0;
}

unsigned int PCOPredicator::getFlags() const          { return 0; }
bool PCOPredicator::performCulling(world::IObject*)   { return true; }




void PythonHost::updateTriggersFromObject(world::IObject* object)
/* RECON: different 33:49622 */ {
    const Vec3& objectPosition = object->getAbsolutePosition();

    for (std::list<RadiusTrigger>::iterator it = m_data->m_triggers.begin();
         it != m_data->m_triggers.end(); ++it)
    {
        RadiusTrigger& trigger = *it;
        world::IObject* const source = trigger.m_source.get();
        if (!source)
            continue;

        const Vec3& sourcePosition = source->getAbsolutePosition();
        Vec3 delta; // [CHOSEN, not recovered] local name chosen
        {  // [CHOSEN, not recovered] inner block form, original may be inlined operator
            const Vec3 from(sourcePosition);  // [CHOSEN, not recovered] copy proven, local and name guessed
            const Vec3 to(objectPosition);  // [CHOSEN, not recovered] copy proven, local and name guessed
            delta.x = to.x - from.x;  // [CHOSEN, not recovered] statement form guessed
            delta.y = to.y - from.y;  // [CHOSEN, not recovered] statement form guessed
            delta.z = to.z - from.z;  // [CHOSEN, not recovered] statement form guessed
        }
        const float distanceSquared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;

        if (distanceSquared < trigger.m_radius * trigger.m_radius)
        {
            if (trigger.m_cullBehind)
            {
                const Mat4& transform = source->getAbsoluteTransformation();
                const Vec3& axis = *reinterpret_cast<const Vec3*>(&transform.m[4]);  // [CHOSEN, not recovered] row reference form and name guessed
                if (axis.x * delta.x + axis.y * delta.y + axis.z * delta.z < 0.0f) // [CHOSEN, not recovered] factor order chosen, function not exact
                    continue;
            }

            std::set<WeakPtr<world::IObject> >::iterator inside = // [CHOSEN, not recovered] local name chosen
                trigger.m_inside.find(object->getWeakPtr());
            if (inside == trigger.m_inside.end())
            {
                trigger.m_inside.insert(object->getWeakPtr());
                fireTriggerEvent(trigger, static_cast<TriggerMode>(0), object);
            }
        }
        else
        {
            std::set<WeakPtr<world::IObject> >::iterator inside = // [CHOSEN, not recovered] local name chosen
                trigger.m_inside.find(object->getWeakPtr());
            if (inside != trigger.m_inside.end())
            {
                trigger.m_inside.erase(inside);
                fireTriggerEvent(trigger, static_cast<TriggerMode>(1), object);
            }
        }
    }
}

std::string PythonHost::execute(const std::string&)  // [CHOSEN, not recovered] place in the file chosen by registers
{
    return "tl: This was only a debug feature!";
}

void PythonHost::uninitializeGameMode()  // [CHOSEN, not recovered] place in the file chosen by registers
/* RECON: different 33:24988 */ {
    if (!g_pyHostData->m_gameModeDeinit)
        return;

    PyObjectHolder result(PyObject_CallFunction(g_pyHostData->m_gameModeDeinit, 0));
    if (result.get())
    {
        PyObject*& deinit = g_pyHostData->m_gameModeDeinit;
        Py_XDECREF(deinit);
        deinit = 0;
    }
    else
    {
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 399)
            << "python game mode failed to deinitialize: " << getExceptionText();
    }
}

struct TriggerTransform  // [CHOSEN, not recovered] stands for the row-wise Mat4 copy
{
    Vec4 rows[4];

    static void setRow(float* row, float x, float y, float z, float w)  // [CHOSEN, not recovered] helper and its name are guessed
    /* RECON: unverified */ {
        row[0] = x;
        row[1] = y;
        row[2] = z;
        row[3] = w;
    }

    explicit TriggerTransform(const Mat4& source)  // [CHOSEN, not recovered] part of the invented type
    /* RECON: unverified */ {
        setRow(&rows[0].x, source.m[0], source.m[1], source.m[2], source.m[3]);
        setRow(&rows[1].x, source.m[4], source.m[5], source.m[6], source.m[7]);
        setRow(&rows[2].x, source.m[8], source.m[9], source.m[10], source.m[11]);
        setRow(&rows[3].x, source.m[12], source.m[13], source.m[14], source.m[15]);
    }

    Vec3& translation() /* RECON: unverified */ { return *reinterpret_cast<Vec3*>(&rows[3]); }  // [CHOSEN, not recovered] accessor name is guessed
};

struct PositionSum : public Vec3  // [CHOSEN, not recovered] stands for the Vec3 sum temporary
{
    PositionSum(const Vec3& position, const Vec3& offset)  // [CHOSEN, not recovered] part of the invented type
        : Vec3(position.x + offset.x, position.y + offset.y, position.z + offset.z) /* RECON: unverified */ {}
};

static inline bool isSamePosition(const std::list<RadiusTrigger>::iterator& a, const std::list<RadiusTrigger>::iterator& b)  // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    return a == b;
}

static inline std::list<RadiusTrigger>& triggersOf(PythonHostData* data)  // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    return data->m_triggers;
}

void PythonHost::updateTriggers()  // [CHOSEN, not recovered] place in the file chosen by registers
{
    if (m_data->m_triggers.empty())
        return;

    bool wrapped   = false;
    int  remaining = 5;

    std::vector<world::IObject*> objects(16);

    TemplatePredicator templatePredicator;
    PCOPredicator      pcoPredicator;

    do  // [CHOSEN, not recovered] form of the outer loop guessed
    {
        if (m_data->m_triggerCursor == m_data->m_triggers.end())
        {
            if (wrapped)
                break;
            m_data->m_triggerCursor = m_data->m_triggers.begin();
            wrapped = true;
        }

        while (--remaining >= 0 && !isSamePosition(m_data->m_triggerCursor, m_data->m_triggers.end()))  // [CHOSEN, not recovered] loop form inferred from register order
        {
            RadiusTrigger& trigger = *m_data->m_triggerCursor;
            templatePredicator.m_objectTemplate = trigger.m_objectTemplate;

            world::IObject* source = trigger.m_source.get();
            BF_ASSERT(source); // [CHOSEN, not recovered] removed diagnostic, text guessed
            if (!source)
            {
                triggersOf(m_data).erase(m_data->m_triggerCursor++);  // [CHOSEN, not recovered] inline accessor inferred from argument order
            }
            else
            {
                const Vec3& sourcePosition = source->getAbsolutePosition();
                Vec3 centre(sourcePosition.x, sourcePosition.y, sourcePosition.z);
                TriggerTransform xform(source->getAbsoluteTransformation());

                bool soldiersOnly = false;

                if (source->getTemplate()->getClassID() == world::CID_ControlPointTemplate)
                {
                    world::IControlPointTemplate* controlPoint =
                        static_cast<world::IControlPointTemplate*>(
                            source->getTemplate()->queryInterface(world::IID_IControlPointTemplate));

                    if (controlPoint)
                    {
                        soldiersOnly = controlPoint->getForSoldierOnly();

                        {
                            const PositionSum moved(centre, controlPoint->getRadiusOffset());  // [CHOSEN, not recovered] local temporary and name guessed
                            centre.set(moved.x, moved.y, moved.z);
                        }
                        {
                            const PositionSum moved(xform.translation(), controlPoint->getRadiusOffset());  // [CHOSEN, not recovered] local temporary and name guessed
                            xform.translation().set(moved.x, moved.y, moved.z);
                        }
                    }
                }

                objects.clear();

                world::ObjectPredicator* const predicator =  // [CHOSEN, not recovered] local variable and name guessed
                    trigger.m_onlyPCO ? static_cast<world::ObjectPredicator*>(&pcoPredicator)
                                      : static_cast<world::ObjectPredicator*>(&templatePredicator);
                world::objectManager->getObjectsFromGrid(centre, trigger.m_radius, objects, predicator);

                if (trigger.m_cullBehind)
                {
                    for (std::vector<world::IObject*>::size_type i = 0; i < objects.size(); )
                    {
                        const Vec3& objectPosition = objects[i]->getAbsolutePosition();
                        const Vec3 position(objectPosition.x, objectPosition.y, objectPosition.z);
                        const Vec3 delta(position.x - centre.x, position.y - centre.y, position.z - centre.z);

                        if (delta.x * xform.rows[1].x + delta.y * xform.rows[1].y + delta.z * xform.rows[1].z < 0.0f)
                            objects.erase(objects.begin() + i);
                        else
                            ++i;
                    }
                }

                std::set<WeakPtr<world::IObject> > inside;
                for (std::vector<world::IObject*>::size_type i = 0; i < objects.size(); ++i)
                    inside.insert(objects[i]->getWeakPtr());

                std::list<WeakPtr<world::IObject> > changed;
                std::set_symmetric_difference(inside.begin(), inside.end(),
                                              trigger.m_inside.begin(), trigger.m_inside.end(),
                                              std::back_inserter(changed));

                std::list<WeakPtr<world::IObject> > entered;
                std::set_difference(changed.begin(), changed.end(),
                                    trigger.m_inside.begin(), trigger.m_inside.end(),
                                    std::back_inserter(entered));

                std::list<WeakPtr<world::IObject> > exited;
                std::set_difference(changed.begin(), changed.end(),
                                    inside.begin(), inside.end(),
                                    std::back_inserter(exited));

                trigger.m_inside = inside;

                for (std::list<WeakPtr<world::IObject> >::iterator it = entered.begin();
                     it != entered.end(); ++it)
                {
                    world::IObject* object = it->get();
                    if (object)
                    {
                        bool accepted;  // [CHOSEN, not recovered] local variable and name guessed
                        if (!soldiersOnly)
                            accepted = true;
                        else
                            accepted = object->getTemplate()->getClassID() == world::CID_SoldierTemplate;

                        if (accepted)
                            fireTriggerEvent(trigger, (TriggerMode)0, object);
                    }
                }

                for (std::list<WeakPtr<world::IObject> >::iterator it = exited.begin();
                     it != exited.end(); ++it)
                {
                    fireTriggerEvent(trigger, (TriggerMode)1, it->get());
                }

                ++m_data->m_triggerCursor;
            }
        }
    }
    while (remaining >= 0);  // [CHOSEN, not recovered] form of the outer loop guessed
}

bool PythonHost::initializeGameMode(const std::string& gameMode)
/* RECON: different 33:20042 */ {
    BF_ASSERT(!gameMode.empty()); // [CHOSEN, not recovered] removed diagnostic, text guessed

    if (gameMode.empty())
        return false;


    std::string mode = getLowerCase(gameMode);
    std::string charset("abcdefghijklmnopqrstuvwxyz0123456789_");
    for (unsigned int i = 0; i < mode.length(); ++i)
    {
        if (charset.find(mode[i], 0) == std::string::npos)
        {
            BF_ASSERT(false);  // [CHOSEN, not recovered] guessed assertion in character loop
            return false;
        }
    }



    std::string modeName;
    std::ostringstream pathStream;
    pathStream << "python/game/gamemodes/" << mode << ".py";
    if (!io::fileManager->fileExists(pathStream.str()))
        modeName = "gpm_cq";
    else
        modeName = mode;



    std::ostringstream deadScript;
    deadScript << "import game.gamemodes." << modeName << "\n";
    deadScript << "game.gamemodes." << modeName << ".init()\n";

    PyObjectHolder module(PyImport_ImportModule(
        const_cast<char*>((std::string("game.gamemodes.") + modeName).c_str())));
    if (!module)
    {
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 369)
            << "couldn't import game mode " << modeName << ": " << getExceptionText();
        return false;
    }

    PyObject* dict = PyModule_GetDict(module.get());
    PyRef init(PyDict_GetItemString(dict, "init"));
    if (!init)
    {
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 377)
            << "python game mode " << modeName << " doesn't have an init function";
        return false;
    }

    PyObjectHolder result(PyObject_CallFunction(init.get(), 0));
    if (!result)
    {
        Debug(DEBUGTYPE_8, "Game/Python/PythonHost.cpp", 383)
            << "python game mode " << modeName << " failed to initialize: " << getExceptionText();
    }
    else
    {
        PyRef deinit(PyDict_GetItemString(dict, "deinit"));
        *reinterpret_cast<PyRef*>(&g_pyHostData->m_gameModeDeinit) = deinit;  // [CHOSEN, not recovered] cast of the member guessed
        return true;
    }
    return false;
}




 
bool PythonHost::exceptionOccured() const { return PyErr_Occurred() != 0; }
void PythonHost::clearExceptions() { PyErr_Clear(); }

 
static int stub_113(int*) /* RECON: stub 33:49297 */ { int a[40]; a[0] = 0; a[1] = 0; stub_113(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_113(a); } return x+y+z; }  
std::string PythonHost::getExceptionText() const
{
    std::ostringstream out;
    m_data->m_captureStream = &out;                           
    PyErr_Print();
    m_data->m_captureStream = 0;
    return out.str();
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:1193 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:40930 dice::hfe::world::ObjectPredicator::predicateSurface */
