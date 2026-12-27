#line 1 "Game/Python/PythonHost.h"
 
 
 
 
 

#ifndef GAME_PYTHON_PYTHONHOST_H      
#define GAME_PYTHON_PYTHONHOST_H

#include <map>
#include <string>
#include <vector>

#include <Python.h>                       
#include "../IEventListener.h"            

namespace dice {
namespace hfe {

 

#ifndef ENUMDEF_ScriptEvent
#define ENUMDEF_ScriptEvent
enum ScriptEvent { ScriptEvent_UNRECOVERED = 0 };
#endif


class Team;
namespace world { class IObject; class IPlayer; }
namespace python { class PythonHost; }
python::PythonHost* pythonHost();

namespace python {

class PythonHostData;                     
class RadiusTrigger;                      

 
 
class PythonHost : public IEventListener
{
public:
     
     
    
#ifndef ENUMDEF_TriggerMode
#define ENUMDEF_TriggerMode
enum TriggerMode { TriggerMode_UNRECOVERED = 0 };
#endif


    static PythonHost instance;

    PythonHost();
    ~PythonHost();

     
     
    virtual void handleEvent(EventCategory, unsigned int, EventNode*, void*);

     
     
     
    bool isInitialized() const;
     
    bool initialize(bool minimal);
     
     
     
     
    bool shutdown();                                     
     
    bool reinitialize();

     
     
     
    bool initializeGameMode(const std::string&);
    void uninitializeGameMode();                          
    bool initializeAdminMod(const std::string&);          

     
    std::string execute(const std::string&);

     
    void update();
    void updateTimers();
    void updateTriggers();
    void updateTriggersFromObject(world::IObject*);

     
    void insertTimer(PyObject*);
    void removeTimer(PyObject*);
    void fireTriggerEvent(RadiusTrigger&, TriggerMode, world::IObject*);

     
     
     
     
    bool exceptionOccured() const;
    void clearExceptions();
    std::string getExceptionText() const;

     
    void handleEvent(ScriptEvent, PyObject*);             
                                                          
                                                          
    void removePlayer(world::IPlayer*);

     
     
     
    bool consoleSendCommand(std::string, std::string, std::string, std::string, std::string,
                            std::string, std::string, std::string, std::string);

private:
    PythonHostData* m_data;                               
};

 
 
 
PythonHostData* pyHostData();

 
PyObject* pyHostObjectClass();

 
using ::dice::hfe::pythonHost;

 
 
PyObject* wrapObject(world::IObject*);

 
 
class PyRef;
PyRef buildArgs(const int& a0);                               
PyRef buildArgs(const int& a0, const int& a1);                
PyRef buildArgs(world::IObject* const& a0, const int& a1);    
PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1);                 
PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1, world::IObject* const& a2);
PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1, const bool& a2);  
PyRef buildArgs(world::IPlayer* const& a0, world::IObject* const& a1, world::IObject* const& a2);  
PyRef buildArgs(world::IPlayer* const& a0);                   
PyRef buildArgs(world::IPlayer* const& a0, const int& a1);    
PyRef buildArgs(world::IPlayer* const& a0, const bool& a1);   
 
PyRef buildArgs(world::IObject* const& a0, world::IPlayer* const& a1);
PyRef buildArgs(world::IPlayer* const& a0, world::IPlayer* const& a1, world::IObject* const& a2,
                const std::map<world::IPlayer*, int>& a3, world::IObject* const& a4);
                                                              
PyRef buildArgs(world::IPlayer* const& a0, world::IPlayer* const& a1, world::IObject* const& a2,
                world::IObject* const& a3, world::IObject* const& a4);
PyRef buildArgs(const int& a0, const char* const& a1);
 
 
 
PyRef buildArgs(const int& a0, const std::string& a1);
 
PyRef buildArgs(world::IPlayer* const& a0, const int& a1, const int& a2);                
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, world::IPlayer* const& a2);    
PyRef buildArgs(Team* const& a0, world::IPlayer* const& a1, world::IPlayer* const& a2);  
PyRef buildArgs(const int& a0, const std::string& a1, const std::string& a2,
                const int& a3);                                                          

 
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, const std::vector<int>& a2);
 
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, const std::string& a2);
 
PyRef buildArgs(const std::string&, const std::string&, const int&, const int&, world::IPlayer* const&);
PyRef buildArgs(const int& a0, world::IPlayer* const& a1, const std::vector<std::vector<int> >& a2);

}  
}  
}  

#endif  
