#line 1 "IO/Input/NullInputDeviceManager.h"
 
 
 
 

#ifndef IO_INPUT_NULLINPUTDEVICEMANAGER_H        
#define IO_INPUT_NULLINPUTDEVICEMANAGER_H

#include <map>

#include "Input.h"
#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

 
class NullInputDeviceManager : public IInputDeviceManager
{
public:
     
    NullInputDeviceManager();                                    

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;        

     
    virtual bool          initDevices(unsigned int* deviceMask);
    virtual IInputDevice* getInputDevice(InputDeviceFlags flags) const;
    virtual unsigned int  getInputDevices() const;
    virtual bool          activateDevices(unsigned int deviceMask);
    virtual bool          deActivateDevices(unsigned int deviceMask);
    virtual void          update(float deltaTime);
    virtual unsigned int  getActiveInputDevices() const;
    virtual void*         getAllDevices();

     
     
    static IBase* create(unsigned int iid, IBase* outer);

private:
      volatile int                                        m_refCount;
      std::map<InputDeviceFlags, IInputDevice*>  m_devices;
};

}  
}  
}  

#endif  
