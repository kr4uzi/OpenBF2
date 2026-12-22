/* RECON: partial */ #line 1 "Core/IProfilerClient.h"
 
 
 
 

#ifndef CORE_IPROFILERCLIENT_H       
#define CORE_IPROFILERCLIENT_H

#include "IBase.h"

#include <string>

namespace dice {
namespace hfe {

class IProfilerClient : public IBase
{
public:
     

    virtual void  startGlobalTimer()                                            = 0;   
    virtual void  stopGlobalTimer()                                             = 0;   
    virtual void  startTimer(unsigned int& id, const char* name, float guardTime) = 0; 
    virtual void  stopTimer(unsigned int id)                                    = 0;   
    virtual void  getTimerIdByName(const char* name, unsigned int& id)          = 0;   
    virtual void  setEnable(bool enable)                                        = 0;   
    virtual bool  getEnable()                                                   = 0;   
    virtual void  pauseVTune(bool pause)                                        = 0;   
    virtual bool  getEnablePageFaults() const                                   = 0;   
    virtual void  setEnablePageFaults(bool enable)                              = 0;   
    virtual bool  reportToFile(const std::string& fileName)                     = 0;   


protected:
     
     
    ~IProfilerClient() /* RECON: unverified */ {}
};

extern IProfilerClient* profilerClient;      

}  
}  

#endif  
