#line 1 "Core/SystemInfo.h"
 
 
 
 

#ifndef CORE_SYSTEMINFO_H            
#define CORE_SYSTEMINFO_H

#include <string>

namespace dice {
namespace hfe {

 
class ISystemInfo
{
public:
    ISystemInfo();

     

    virtual ~ISystemInfo() = 0;

     
     
    virtual const std::string& getComputerName() const = 0;

     
     
     
    virtual std::string getDateTimeString() const = 0;

     
    virtual unsigned int getNumberOfPageFaults() const = 0;

     
     
    virtual unsigned int getMemoryUsage() const = 0;

     
    virtual void getMemoryInfo(unsigned int& totalPhysical,
                               unsigned int& availablePhysical) const = 0;

     
    virtual bool getIsDebuggerInstalled() const = 0;
};

 
class PosixSystemInfo : public ISystemInfo
{
public:
    PosixSystemInfo();
    virtual ~PosixSystemInfo();


    virtual const std::string& getComputerName() const;       
    virtual std::string        getDateTimeString() const;     
    virtual unsigned int       getNumberOfPageFaults() const; 
    virtual unsigned int       getMemoryUsage() const;        
    virtual void               getMemoryInfo(unsigned int& totalPhysical,
                                             unsigned int& availablePhysical) const;
                                                              
    virtual bool               getIsDebuggerInstalled() const; 

private:
     
    mutable std::string m_computerName;
};

 
ISystemInfo* systemInfo();

}  
}  

#endif  
