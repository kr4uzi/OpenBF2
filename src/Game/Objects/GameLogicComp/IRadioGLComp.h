/* RECON: partial */ #line 1 "Game/Objects/GameLogicComp/IRadioGLComp.h"
 
 
 
 

#ifndef GAME_OBJECTS_GAMELOGICCOMP_IRADIOGLCOMP_H      
#define GAME_OBJECTS_GAMELOGICCOMP_IRADIOGLCOMP_H

#include "../IObjectComponent.h"

namespace dice {
namespace hfe {
namespace world {

class IRadioGLComp : public IObjectComponent
{
public:
    virtual void  playFailMessage(bool warn) = 0;            
    virtual void  setFailMessageEnabled(bool enabled) = 0;   
    virtual void  playUseMessage(bool warn) = 0;             
    virtual void  setUseMessageEnabled(bool enabled) = 0;    
    virtual void  playDestroyedMessage() = 0;                
    virtual void  playRepairedMessage() = 0;                 
    virtual void* getGLInfo() = 0;                           

    virtual ~IRadioGLComp() /* RECON: unverified */ {}                               
};

}  
}  
}  

#endif  
