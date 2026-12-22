#line 1 "Game/GameLogic/ActionBuffer.h"
 
 
 
 

#ifndef GAME_GAMELOGIC_ACTIONBUFFER_H      
#define GAME_GAMELOGIC_ACTIONBUFFER_H

#include <list>

#include "../Common/PlayerAction.h"     
                                        

namespace dice {
namespace hfe {

 
 
class ActionBufferEntry                       
{
public:
    PlayerAction m_action;
};

class ActionBuffer                            
{
public:
    ActionBuffer();
    ~ActionBuffer();

     
    ActionBufferEntry* add(const PlayerAction& action);
                                                           
    void removeOlderThanIndex(int index);
    void clear(int index);
    int  size() const;
    bool pushBack(PlayerAction& action);

     
     
     
    void popFront();

      std::list<ActionBufferEntry> m_entries;    
      int          m_lastInputIndex;
      int          m_currentInputIndex;
      PlayerAction m_current;
     
     
      int          m_replayCount;   
};

}  
}  

#endif  
