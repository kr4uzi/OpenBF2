#line 1 "Game/GameServer/ClientInfo.h"
 
 
 

#ifndef GAME_GAMESERVER_CLIENTINFO_H      
#define GAME_GAMESERVER_CLIENTINFO_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

class ClientInfo
{
public:
    ClientInfo();
    ~ClientInfo();                                        

     
    void setFromDataBlock(const void* data, unsigned int size);

     
    const unsigned char* getNetBuffer();
    unsigned int         getNetBufferSize();

     
    void updateNetBuffer();
    void setGameSpyAuth(const std::string& auth);

     
     
     
     
    void setPlayerName(const std::string& name) { m_playerName = name; m_shouldUpdateNetBuffer = true; }
     
    void setClanTag(const std::string& tag)     { m_clanTag = tag;     m_shouldUpdateNetBuffer = true; }

      std::string   m_playerName;               
      std::string   m_clanTag;                  
      unsigned int  m_playerNameHash;           
      int           m_profileId;                
      std::string   m_gameSpyAuthString;        
      bool          m_usesVoip;                 
      bool          m_shouldUpdateNetBuffer;    
      std::vector<unsigned char> m_netBuffer;   
};                                                        

}  
}  

#endif  
