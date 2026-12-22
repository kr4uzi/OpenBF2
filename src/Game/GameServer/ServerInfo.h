#line 1 "Game/GameServer/ServerInfo.h"
 
 
 
 
 

#ifndef GAME_GAMESERVER_SERVERINFO_H      
#define GAME_GAMESERVER_SERVERINFO_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

struct ServerInfoBlock                                
{
    ServerInfoBlock();

      std::string   gameName;               
      std::vector<std::string> welcomeMessages;    
      unsigned char requestResponse;        
                                                      
      unsigned char voipEnabled;            
      unsigned char allowNoseCam;           
      unsigned char hitIndicator;           
      unsigned char tkPunishDefault;        
      unsigned char allowFreeCam;           
      unsigned char allowExternalViews;     
      unsigned int  voipServerAddress;      
      unsigned short voipServerPort;        
      unsigned short voipBFClientPort;      
      int           voipQuality;            
      int           radioSpamInterval;      
      int           radioMaxSpamFlagCount;  
      int           radioBlockedDuration;   
      unsigned short gameSpyPort;           
      unsigned char useContentChecking;     
                                                      
                                                      
                                                      
                                                      
      unsigned char votingEnabled;          
      unsigned short numPlayersNeededToStart;    
      unsigned char friendlyFireWithMines;  
      unsigned char teamVoteOnly;           
      unsigned char noVehicles;             
      unsigned char alwaysTrue;             
      int           roundsPerMap;           
      int           spawnTime;              
      int           timeLimit;              
      int           ticketRatio;            
      int           teamRatioPercent;       
      unsigned char autoBalanceTeam;        
      unsigned char useGlobalUnlocks;       
      int           coopBotRatio;           
      int           coopBotCount;           
      int           coopBotDifficulty;      
};

class ServerInfo
{
public:
    static ServerInfo* instance();                    

    ServerInfo();
    ~ServerInfo();                                    

    const std::string& getWelcomeMsg(int index) const;
    void setWelcomeMsg(int index, const std::string& message);
    const std::string& getGameName() const;
    void setGameName(const std::string& name);                       
    bool isDirty() const;
    void setDirty(bool dirty);
    void internalSetDirty();                                         
    void getDataBlock(const void** outData, unsigned int* outSize, bool full);    
    unsigned char getRequestResponse() const;
    void generateDataBlock(bool full);                               
    void updateFromDataBlock(const unsigned char* data, unsigned int size);
                                                                     

     
     
      bool            m_dirty;              
      ServerInfoBlock m_block;
      std::vector<unsigned char> m_dataBlock;    
                                                      
};

extern ServerInfo* serverInfo;                        

}  
}  

#endif  
