/* RECON: partial */ #line 1 "Core/IModule.h"
 
 
 

#ifndef CORE_IMODULE_H           
#define CORE_IMODULE_H

#include <vector>

#include "ClassManager.h"        

namespace dice {
namespace hfe {

 
class IModule : public IClassServer
{
public:

    virtual bool  init() = 0;                                        
     
    virtual bool  close() = 0;                                       

protected:
     
     
    ~IModule() /* RECON: unverified */ {}
};

}  
}  

#endif  
