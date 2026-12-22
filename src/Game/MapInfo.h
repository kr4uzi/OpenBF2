#line 1 "Game/MapInfo.h"
 
 
 

#ifndef GAME_MAPINFO_H      
#define GAME_MAPINFO_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

class MapInfo
{
public:
     
    MapInfo();
    void clear();

    const std::string& getGameMode() const;                 
    void               setGameMode(const std::string&);     
    const std::string& getLevelPath() const;                
    void               setLevelPath(const std::string&);    
    const std::string& getMapName() const;                  
    void               setMapName(const std::string&);      

    int  getMaxNumberOfPlayers() const;                     
    void setMaxNumberOfPlayers(int);                        
    int  getChallengeOrdinal() const;                       
    void setChallengeOrdinal(int);                          

     
     
    void setCommanderEnabled(bool);                         
     
    bool getCommanderEnabled() const;

     
    const void* getNetBuffer();                             
    int         getNetBufferSize();
    void        updateNetBuffer();                          
    void        setFromDataBlock(const void*, unsigned int);
                                                               
                                                               

private:
      std::string m_gameMode;
      std::string m_levelPath;
      std::string m_mapName;
      int         m_maxNumberOfPlayers;    
      bool        m_commanderEnabled;      
                                                    
                                                    
      int         m_challengeOrdinal;
      bool        m_field18;               
      bool        m_field19;               
      bool        m_netBufferDirty;        
     
     
     
     
      std::vector<unsigned char> m_netBuffer;
};

}  
}  

#endif
