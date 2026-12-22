/* RECON: partial */ #line 1 "AI/AIInterface/AIInstance.h"
 
 
 

#ifndef AI_AIINTERFACE_AIINSTANCE_H      
#define AI_AIINTERFACE_AIINSTANCE_H

#include "../../Core/IBase.h"            

namespace dice {
namespace hfe {
namespace ai {

 
class IAIInstance
{
public:
    virtual ~IAIInstance() = 0;                       
    virtual bool init()                       = 0;    
    virtual bool clear()                      = 0;    
    virtual bool shutdown()                   = 0;    
     
    virtual int  getSettingsFromMenu(bool)    = 0;    
    virtual int  update(double dt)             = 0;    
    virtual bool isInitialized() const         = 0;    
    virtual bool isShuttingDown() const        = 0;    

     
     
    void setFlag14(bool b)        /* RECON: unverified */ { getSettingsFromMenu(b); }    
    bool isBotsGame()             /* RECON: unverified */ { return isInitialized(); }
};

 
 
inline IAIInstance::~IAIInstance() /* RECON: unverified */ {}

extern IBase* g_aiInstance;                           

 
 
inline IAIInstance* aiInstance() /* RECON: unverified */ { return reinterpret_cast<IAIInstance*>(g_aiInstance); }

class AIInstanceServer
{
public:
    static void updateInstance();
};

}  
}  
}  

#endif  
