#line 1 "IO/Input/ControlMapManager.h"
 
 
 
 
 

#ifndef IO_INPUT_CONTROLMAPMANAGER_H             
#define IO_INPUT_CONTROLMAPMANAGER_H

#include <map>
#include <string>

#include "Input.h"
#include "../../Core/IBase.h"
#include "../../Core/Hash.h"

namespace dice {
namespace hfe {
namespace io {

 
class ControlMapManager : public IControlMapManager
{
public:
    ControlMapManager();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;        

     
    virtual void         update(float deltaTime);                

     
     
    virtual IControlMap* create(const std::string& name);        

    virtual IControlMap* getControlMap(const std::string& name) const;   
    virtual IControlMap* getControlMap(int id) const;            
    virtual void         deleteControlMap(const std::string& name);      
    virtual void         deleteControlMap(int id);               
    virtual void         deleteControlMap(const IControlMap* map);       
    virtual void         setActive(const std::string& name);     
    virtual void         setActive(const IControlMap* map);      
    virtual IControlMap* getActive() const;                      
    virtual int          mapNextInput(IControlMap* map, int id, bool a, bool b, bool c, bool d,
                                      std::string& out);         
    virtual float        getRepeatRate(int id, bool b);          
    virtual void         applyActive();                          

     
    virtual ~ControlMapManager();

     
     
     
    static IBase* create(unsigned int iid, IBase* outer);

     
    bool allowDuplicate(int id, bool playerMap);                 

private:
    friend struct ControlMapFixture;
      volatile int                          m_refCount;
      std::map<int, IControlMap*>  m_byId;
      int                          m_nextId;        
      Hash<std::string, const IControlMap*, StringHashFunc> m_byName;
      IControlMap*                 m_active;
};

}  
}  
}  

#endif  
