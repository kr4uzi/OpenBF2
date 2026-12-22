#line 1 "Game/GameServer/ServerSettings.h"
 
 
 

#ifndef GAME_GAMESERVER_SERVERSETTINGS_H      
#define GAME_GAMESERVER_SERVERSETTINGS_H

#include <iosfwd>
#include <string>
#include <vector>       

namespace dice {
namespace hfe {

 
class ServerSettings
{
public:
     
     
     
    ServerSettings();

     
    static ServerSettings* instance();
    bool load();                                        
     
     
     
    bool save();
    void save(std::ostream&);                           

     
    int  getCoopBotCount() const;
     
    float getCoopBotDifficulty() const;
    float getCoopBotRatio() const;
    float getManDownTime() const;
    int  getMaxPlayers() const;
     
     
    bool getNoVehicles();
    int  getNumPlayersNeededToStart() const;
    int  getNumReservedSlots() const;                   
    const std::string& getPassword() const;
     
     
    bool getRanked() const;
     
     
     
    float getSpawnTime();
    bool getSvPunkBuster() const;
    float getTeamRatioPercent() const;

    int  getTicketRatio() const;
    bool getUseGlobalRank() const;
    bool getUseGlobalUnlocks() const;

     
    void setAllowExternalViews(bool);
    void setAllowFreeCam(bool);
    void setAllowNoseCam(bool);
     
    void setCoopBotCount(int);                          
    void setEndDelay(int);
    void setEndOfRoundDelay(int);
    void setFriendlyFireWithMines(bool);
    void setHitIndicator(bool);
     
    std::string setInternet(bool);
     
    std::string setMaxPlayers(int);
     
    std::string setNoVehicles(bool);                    
    std::string setNumReservedSlots(int);               
    std::string setPassword(const std::string&);        
    void setRadioBlockedDurationTime(int);
    void setRadioMaxSpamFlagCount(int);
    void setRadioSpamInterval(int);
    void setRanked(bool);                               
    std::string setServerPort(int);                     
    void setTKPunishByDefault(bool);
    void setTeamVoteOnly(bool);
    void setTimeLimit(int);
    void setVotingEnabled(bool);
    void setWelcomeMessage(const std::string&);

     
     
     
    std::string m_serverName;        
     
    std::string m_serverIP;          
    int         m_serverPort;        
                                     
    bool  m_internet;                
    bool  m_allowFreeCam;            
    bool  m_allowExternalViews;      
    int   m_maxPlayers;              
     
     
     
    int   m_endDelay;                
    float m_spawnTime;               
    float m_manDownTime;             
    int   m_ticketRatio;             
    int   m_roundsPerMap;            

     
     
    int   m_soldierFriendlyFire;         
    int   m_vehicleFriendlyFire;         
    int   m_soldierSplashFriendlyFire;   
    int   m_vehicleSplashFriendlyFire;   

    bool  m_ranked;                  
    int   m_numReservedSlots;        
    bool  m_friendlyFireWithMines;   
    bool  m_noVehicles;              

     
     
    std::string m_configFile;             
                                          
                                          
     
    std::string m_password;               
     
    int   m_bandwidthChoke;               
     
     
    int   m_maxConnectionType;            
    std::string m_welcomeMessage;         
     
    bool  m_votingEnabled;                
    int   m_voteTime;                     
    int   m_minPlayersForVoting;          
    bool  m_teamVoteOnly;                 
    bool  m_voipEnabled;                  
    int   m_voipQuality;                  
    bool  m_voipServerRemote;             
    std::string m_voipServerRemoteIP;     
    int   m_voipServerPort;               
    int   m_voipBFClientPort;             
    int   m_voipBFServerPort;             
     
     
     
    std::string m_voipSharedPassword;     
     
    bool  m_allowNoseCam;                 
    bool  m_hitIndicator;                 
     
     
    int   m_playersNeededToStart;         
    float m_notEnoughPlayersRestartDelay; 
    int   m_startDelay;                   
     
     
    int   m_timeLimit;                    
    int   m_scoreLimit;                   
     
    char  m_gap90[8];                     
                                          
    bool  m_tkPunishEnabled;              
    int   m_tkNumPunishToKick;            
    bool  m_tkPunishDefault;              
    std::string m_interfaceIP;            
    int   m_gameSpyPort;                  
    bool  m_allowNATNegotiation;          
    bool  m_autoRecord;                   
    std::string m_demoIndexURL;           
    std::string m_demoDownloadURL;        
    std::string m_autoDemoHook;           
    int   m_demoQuality;                  
    std::string m_adminScript;            
     
     
    float m_timeBeforeRestartMap;         
    bool  m_autoBalanceTeam;              
    float m_teamRatioPercent;             
    float m_coopBotRatio;                 
    int   m_coopBotCount;                 
    float m_coopBotDifficulty;            
    std::string m_sponsorText;            
    std::string m_sponsorLogoURL;         
    std::string m_communityLogoURL;       
    int   m_radioSpamInterval;            
    int   m_radioMaxSpamFlagCount;        
    int   m_radioBlockedDuration;         
     
    bool  m_punkBuster;                   
     
    bool  m_useGlobalRank;                
    bool  m_useGlobalUnlocks;             
    int   m_endOfRoundDelay;              
     
};

 
class ReservedSlots
{
public:
    ReservedSlots();
    ~ReservedSlots();

    static ReservedSlots* instance();
    bool load();                                        
     
    bool save();
    void save(std::ostream&);                           
    void clear();
    std::string list();
    void addNick(const std::string&);
    void removeNick(const std::string&);
    bool isNickReserved(const std::string&) const;      

    const std::string& getConfigFile() const;
    void setConfigFile(const std::string&);

public:
      std::string              m_configFile;  
                                                        
      std::vector<std::string> m_nicks;       
                                                        
};

extern ServerSettings* serverSettings;    
extern ReservedSlots*  reservedSlots;     

}  
}  

#endif
