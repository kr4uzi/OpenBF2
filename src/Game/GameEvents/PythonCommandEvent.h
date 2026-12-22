/* RECON: partial */ #line 1 "Game/GameEvents/PythonCommandEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_PYTHONCOMMANDEVENT_H      
#define GAME_GAMEEVENTS_PYTHONCOMMANDEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class PythonCommandEvent : public GameEvent                   
{
public:
     
    enum { MaxArgs = 4 };

     
     
    PythonCommandEvent(int commandId, int playerId, bool executeLocally, bool asClient,
                       int arg0, int arg1, int arg2, int arg3);
    PythonCommandEvent();                                     
    virtual ~PythonCommandEvent() /* RECON: different 33:53812 33:66165 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);             
    virtual bool deSerialize(io::BitStream* stream);          
    virtual bool serialize(io::BitStream* stream);

protected:
      int m_field0C;                    
      int m_playerId;
      int m_commandId;
      int m_args[MaxArgs];
      int m_argCount;
};

}  
}  

#endif  
