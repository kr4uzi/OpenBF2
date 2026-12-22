#line 1 "Game/Objects/IKitPart.h"
 
 

#ifndef GAME_OBJECTS_IKITPART_H      
#define GAME_OBJECTS_IKITPART_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IKitPart : public IBase
{
public:
    virtual int getRank() const = 0;           
    virtual int getKitPartIndex() = 0;         
};

}  
}  
}  

#endif  
