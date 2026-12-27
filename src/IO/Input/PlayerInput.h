/* RECON: partial */ #line 1 "IO/Input/PlayerInput.h"
 

#ifndef IO_INPUT_PLAYERINPUT_H      
#define IO_INPUT_PLAYERINPUT_H

#include "Input.h"       

namespace dice {
namespace hfe {
namespace io {

 
class PlayerInput : public Input<PlayerInputMap, 64>
{
public:
    bool isMapped(int index) const /* RECON: unverified */ { return (mappingFlags >> index) & 1; }
    float getValue(int index) const /* RECON: unverified */ { return isMapped(index) ? inputs[index] : 0.0f; }
    bool isPressed(int index) const /* RECON: unverified */ { return isMapped(index) && inputs[index] > 0.5f; }
};

}  
}  
}  

#endif  
