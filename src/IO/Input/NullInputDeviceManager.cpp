/* RECON: partial 33:4729 */ #line 1 "IO/Input/NullInputDeviceManager.cpp"
 

#include "NullInputDeviceManager.h"
#include "../../Core/Ids.h"                 

namespace dice {
namespace hfe {
namespace io {

 
 
NullInputDeviceManager::NullInputDeviceManager()
    : m_refCount(1)              
/* RECON: unverified */ {
     
     
}

 

 
void NullInputDeviceManager::addRef()
{
    ++m_refCount;
}


int NullInputDeviceManager::getRef()
{
    return m_refCount;
}

 
 
int NullInputDeviceManager::release()
/* RECON: different 33:29223 */ {
    int count = m_refCount;
    --count;
    m_refCount = count;

    if (count == 0)
        delete this;             

    return count;
}

 
 
void* NullInputDeviceManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<NullInputDeviceManager*>(this);
    if (iid == IID_IInputDeviceManager)
        return const_cast<NullInputDeviceManager*>(this);
    return 0;
}

 

 
bool NullInputDeviceManager::initDevices(unsigned int*  )
{
    return true;
}

 
IInputDevice* NullInputDeviceManager::getInputDevice(InputDeviceFlags  ) const
{
    return 0;
}

 
unsigned int NullInputDeviceManager::getInputDevices() const
{
    return 0;
}

 
bool NullInputDeviceManager::activateDevices(unsigned int  )
{
    return true;
}

 
bool NullInputDeviceManager::deActivateDevices(unsigned int  )
{
    return true;
}

 
void NullInputDeviceManager::update(float  )
{
}

 
unsigned int NullInputDeviceManager::getActiveInputDevices() const
{
    return 0;
}

 
 
void* NullInputDeviceManager::getAllDevices()
{
    return &m_devices;
}

 
IBase* NullInputDeviceManager::create(unsigned int iid, IBase* outer)
/* RECON: different 33:59944 */ {
    if (outer != 0)
        return 0;

    NullInputDeviceManager* self = new NullInputDeviceManager();     
    void* itf = self->queryInterface(iid);                           
    if (itf == 0)
        self->release();                                             
    return static_cast<IBase*>(itf);
}

}  
}  
}  
