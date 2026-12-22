/* RECON: partial */ #line 1 "Game/Objects/IAnimatedBundle.h"
 
 

#ifndef GAME_OBJECTS_IANIMATEDBUNDLE_H      
#define GAME_OBJECTS_IANIMATEDBUNDLE_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IAnimatedBundle : public IBase
{
public:
    virtual void  setTriggerMessage(int message) {}           
    virtual void  clearTriggerMessage(int message) {}         
    virtual void  setActiveAnimationSystem(int index) = 0;    
    virtual void* getActiveAnimationSystem() = 0;             

protected:
    ~IAnimatedBundle() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
