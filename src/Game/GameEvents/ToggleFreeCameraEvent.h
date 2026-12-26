/* RECON: partial */ #line 1 "Game/GameEvents/ToggleFreeCameraEvent.h"
 
 

#ifndef GAME_GAMEEVENTS_TOGGLEFREECAMERAEVENT_H      
#define GAME_GAMEEVENTS_TOGGLEFREECAMERAEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class ToggleFreeCameraEvent : public GameEvent                
{
public:
    ToggleFreeCameraEvent() /* RECON: unverified */ {}
    virtual ~ToggleFreeCameraEvent() /* RECON: different 33:40074 33:41691 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);          
    virtual bool serialize(io::BitStream* stream);            
};

}  
}  

#endif  
