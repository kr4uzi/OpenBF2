/* RECON: partial */ #line 1 "IO/IInputFilter.h"
 
 

#ifndef IO_IINPUTFILTER_H            
#define IO_IINPUTFILTER_H

namespace dice {
namespace hfe {
namespace io {

class GameInput;       
class PlayerInput;     

 
class IInputFilter
{
public:
    virtual ~IInputFilter() /* RECON: unverified */ {}

     
    virtual bool filterGameInput(GameInput& input) = 0;        
    virtual bool filterPlayerInput(PlayerInput& input) = 0;    
};

}  
}  
}  

#endif
