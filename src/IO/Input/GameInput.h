#line 1 "IO/Input/GameInput.h"
 
 

#ifndef IO_INPUT_GAMEINPUT_H
#define IO_INPUT_GAMEINPUT_H

#include "Input.h"

namespace dice {
namespace hfe {
namespace io {

class GameInput : public Input<GameInputMap, 74>
{
public:
#if !DEDICATED
     
     
    bool getInputAsBool(GameInputMap index) const;
#endif
};

}  
}  
}  

#endif  
