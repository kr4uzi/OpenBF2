#line 1 "IO/Console/IConsoleSaveable.h"
 
 
 
 

#ifndef IO_CONSOLE_ICONSOLESAVEABLE_H      
#define IO_CONSOLE_ICONSOLESAVEABLE_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace io {

class IStream;

class IConsoleSaveable : public IBase
{
public:
     
     
     
    virtual bool makeScript(IStream*) = 0;
};

}  
}  
}  

#endif  
