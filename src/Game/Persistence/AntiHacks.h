#line 1 "Game/Persistence/AntiHacks.h"
 
 
 

#ifndef GAME_PERSISTENCE_ANTIHACKS_H      
#define GAME_PERSISTENCE_ANTIHACKS_H

#include <string>

namespace dice {
namespace hfe {

class AntiHacks
{
public:
    static AntiHacks* instance();                         

    void addPlayerName(const std::string& name);          
    void addPlayerID(const std::string& id);              
    void addGSAuth(const std::string& auth);              

    ~AntiHacks();                                         

      int         m_playerNameHash;             
      int         m_playerIdHash;               
      std::string m_gsAuth;                     

private:
    AntiHacks();                                          

    static AntiHacks* theInstance;                        
};

}  
}  

#endif  
