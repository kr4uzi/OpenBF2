#line 1 "Game/GameServerSettings.h"
 
#ifndef GAME_GAMESERVERSETTINGS_H
#define GAME_GAMESERVERSETTINGS_H
#include "../Core/IBase.h"
#include <string>
#if !DEDICATED
namespace dice { namespace hfe {

 
 
 
class IGameServerSettings : public IBase {
public:
    virtual std::string getFileName() = 0;         
    virtual std::string getSettingsScript() = 0;
    virtual bool apply() = 0;
    virtual void reset() = 0;                      
    virtual std::string getServerName() = 0;       
    virtual void setServerName(std::string) = 0;   
    virtual std::string getPassword() = 0;         
    virtual void setPassword(std::string) = 0;     
    virtual bool getInternet() = 0;                
    virtual void setInternet(bool) = 0;            
    virtual int getBandwidthChoke() = 0;           
    virtual void setBandwidthChoke(int) = 0;       
    virtual int getMaxPlayers() = 0;               
    virtual void setMaxPlayers(int) = 0;           
    virtual std::string getGameMode() = 0;         
    virtual void setGameMode(std::string) = 0;     
    virtual int getStartDelay() = 0;               
    virtual void setStartDelay(int) = 0;           
    virtual int getEndDelay() = 0;                 
    virtual void setEndDelay(int) = 0;             
    virtual float getSpawnTime() = 0;              
    virtual void setSpawnTime(float) = 0;          
    virtual float getManDownTime() = 0;            
    virtual void setManDownTime(float) = 0;        
    virtual int getTicketRatio() = 0;              
    virtual void setTicketRatio(int) = 0;          
    virtual int getRoundsPerMap() = 0;             
    virtual void setRoundsPerMap(int) = 0;         
    virtual int getTimeLimit() = 0;                
    virtual void setTimeLimit(int) = 0;            
    virtual int getScoreLimit() = 0;               
    virtual void setScoreLimit(int) = 0;           
    virtual int getSoldierFF() = 0;                
    virtual void setSoldierFF(int) = 0;            
    virtual int getVehicleFF() = 0;                
    virtual void setVehicleFF(int) = 0;            
    virtual int getSoldierSplashFF() = 0;          
    virtual void setSoldierSplashFF(int) = 0;      
    virtual int getVehicleSplashFF() = 0;          
    virtual void setVehicleSplashFF(int) = 0;      
    virtual bool getPunishTeamKills() = 0;         
    virtual void setPunishTeamKills(bool) = 0;     
    virtual int getVoteTime() = 0;                 
    virtual void setVoteTime(int) = 0;             
    virtual int getMinPlayersForVoting() = 0;      
    virtual void setMinPlayersForVoting(int) = 0;  
    virtual bool getTeamVoteOnly() = 0;            
    virtual void setTeamVoteOnly(bool) = 0;        
    virtual bool getVoipEnabled() = 0;             
    virtual void setVoipEnabled(bool) = 0;         
    virtual int getVoipQuality() = 0;              
    virtual void setVoipQuality(int) = 0;          
    virtual bool getVoipServerRemote() = 0;        
    virtual void setVoipServerRemote(bool) = 0;    
    virtual std::string getVoipServerRemoteIP() = 0;      
    virtual void setVoipServerRemoteIP(std::string) = 0;  
    virtual int getVoipServerPort() = 0;           
    virtual void setVoipServerPort(int) = 0;       
    virtual int getVoipBFClientPort() = 0;         
    virtual void setVoipBFClientPort(int) = 0;     
    virtual int getVoipBFServerPort() = 0;         
    virtual void setVoipBFServerPort(int) = 0;     
    virtual std::string getVoipSharedPassword() = 0;      
    virtual void setVoipSharedPassword(std::string) = 0;  
    virtual int getGameSpyPort() = 0;              
    virtual void setGameSpyPort(int) = 0;          
    virtual bool getAllowNATNegotiation() = 0;     
    virtual void setAllowNATNegotiation(bool) = 0; 
    virtual std::string getInterfaceIP() = 0;      
    virtual void setInterfaceIP(std::string) = 0;  
    virtual bool getAutoRecord() = 0;              
    virtual void setAutoRecord(bool) = 0;          
    virtual std::string getDemoIndexURL() = 0;     
    virtual void setDemoIndexURL(std::string) = 0; 
    virtual std::string getDemoDownloadURL() = 0;  
    virtual void setDemoDownloadURL(std::string) = 0;  
    virtual std::string getDemoHook() = 0;         
    virtual void setDemoHook(std::string) = 0;     
    virtual std::string getAdminScript() = 0;      
    virtual void setAdminScript(std::string) = 0;  
    virtual float getTimeBeforeRestartMap() = 0;   
    virtual void setTimeBeforeRestartMap(float) = 0;  
    virtual std::string getSponsorText() = 0;      
    virtual void setSponsorText(std::string) = 0;  
    virtual std::string getSponsorLogoURL() = 0;   
    virtual void setSponsorLogoURL(std::string) = 0;  
    virtual bool getAutoBalanceTeam() = 0;         
    virtual void setAutoBalanceTeam(bool) = 0;     
    virtual int getAutoRecordRounds() = 0;         
    virtual void setAutoRecordRounds(int) = 0;     
    virtual float getTeamRatio() = 0;              
    virtual void setTeamRatio(float) = 0;          
    virtual bool getSvPunkBuster() = 0;            
    virtual void setSvPunkBuster(bool) = 0;        
     
     
    virtual std::string getField1D8() = 0;
    virtual void setField1D8(std::string) = 0;     
    virtual bool getFriendlyFireWithMines() = 0;   
    virtual void setFriendlyFireWithMines(bool) = 0;  
    virtual float getCoopBotRatio() = 0;           
    virtual void setCoopBotRatio(float) = 0;       
    virtual int getCoopBotCount() = 0;             
    virtual void setCoopBotCount(int) = 0;         
    virtual float getCoopBotDifficulty() = 0;      
    virtual void setCoopBotDifficulty(float) = 0;  
    virtual bool getNoVehicles() = 0;              
    virtual void setNoVehicles(bool) = 0;          
     
};

struct GameServerSettingsFixture;
class GameServerSettings  : public IGameServerSettings {
public:
    GameServerSettings();                          
     
     
    ~GameServerSettings();                         
    static IBase* create(unsigned int iid, IBase* outer);
    void addRef() ;                        
    int getRef() ;                         
    int release() ;
    void* queryInterface(unsigned int iid) const ;
    std::string getFileName() ;
    std::string getSettingsScript() ;
    bool apply() ;
    void reset() ;
    std::string getServerName() ;            void setServerName(std::string value) ;
    std::string getPassword() ;              void setPassword(std::string value) ;
    bool getInternet() ;                     void setInternet(bool value) ;
    int getBandwidthChoke() ;                void setBandwidthChoke(int value) ;
    int getMaxPlayers() ;                    void setMaxPlayers(int value) ;
    std::string getGameMode() ;              void setGameMode(std::string value) ;
    int getStartDelay() ;                    void setStartDelay(int value) ;
    int getEndDelay() ;                      void setEndDelay(int value) ;
    float getSpawnTime() ;                   void setSpawnTime(float value) ;
    float getManDownTime() ;                 void setManDownTime(float value) ;
    int getTicketRatio() ;                   void setTicketRatio(int value) ;
    int getRoundsPerMap() ;                  void setRoundsPerMap(int value) ;
    int getTimeLimit() ;                     void setTimeLimit(int value) ;
    int getScoreLimit() ;                    void setScoreLimit(int value) ;
    int getSoldierFF() ;                     void setSoldierFF(int value) ;
    int getVehicleFF() ;                     void setVehicleFF(int value) ;
    int getSoldierSplashFF() ;               void setSoldierSplashFF(int value) ;
    int getVehicleSplashFF() ;               void setVehicleSplashFF(int value) ;
    bool getPunishTeamKills() ;              void setPunishTeamKills(bool value) ;
    int getVoteTime() ;                      void setVoteTime(int value) ;
    int getMinPlayersForVoting() ;           void setMinPlayersForVoting(int value) ;
    bool getTeamVoteOnly() ;                 void setTeamVoteOnly(bool value) ;
    bool getVoipEnabled() ;                  void setVoipEnabled(bool value) ;
    int getVoipQuality() ;                   void setVoipQuality(int value) ;
    bool getVoipServerRemote() ;             void setVoipServerRemote(bool value) ;
    std::string getVoipServerRemoteIP() ;    void setVoipServerRemoteIP(std::string value) ;
    int getVoipServerPort() ;                void setVoipServerPort(int value) ;
    int getVoipBFClientPort() ;              void setVoipBFClientPort(int value) ;
    int getVoipBFServerPort() ;              void setVoipBFServerPort(int value) ;
    std::string getVoipSharedPassword() ;    void setVoipSharedPassword(std::string value) ;
    int getGameSpyPort() ;                   void setGameSpyPort(int value) ;
    bool getAllowNATNegotiation() ;          void setAllowNATNegotiation(bool value) ;
    std::string getInterfaceIP() ;           void setInterfaceIP(std::string value) ;
    bool getAutoRecord() ;                   void setAutoRecord(bool value) ;
    std::string getDemoIndexURL() ;          void setDemoIndexURL(std::string value) ;
    std::string getDemoDownloadURL() ;       void setDemoDownloadURL(std::string value) ;
    std::string getDemoHook() ;              void setDemoHook(std::string value) ;
    std::string getAdminScript() ;           void setAdminScript(std::string value) ;
    float getTimeBeforeRestartMap() ;        void setTimeBeforeRestartMap(float value) ;
    std::string getSponsorText() ;           void setSponsorText(std::string value) ;
    std::string getSponsorLogoURL() ;        void setSponsorLogoURL(std::string value) ;
    bool getAutoBalanceTeam() ;              void setAutoBalanceTeam(bool value) ;
    int getAutoRecordRounds() ;              void setAutoRecordRounds(int value) ;
    float getTeamRatio() ;                   void setTeamRatio(float value) ;
    bool getSvPunkBuster() ;                 void setSvPunkBuster(bool value) ;
    std::string getField1D8() ;              void setField1D8(std::string value) ;
    bool getFriendlyFireWithMines() ;        void setFriendlyFireWithMines(bool value) ;
    float getCoopBotRatio() ;                void setCoopBotRatio(float value) ;
    int getCoopBotCount() ;                  void setCoopBotCount(int value) ;
    float getCoopBotDifficulty() ;           void setCoopBotDifficulty(float value) ;
    bool getNoVehicles() ;                   void setNoVehicles(bool value) ;
private:
    friend struct GameServerSettingsFixture;
    int m_refCount;                        
    std::string m_serverName;              
    std::string m_password;                
    bool m_internet;                       
    int m_bandwidthChoke;                  
    int m_maxPlayers;                      
    std::string m_gameMode;                
    int m_startDelay;                      
    int m_endDelay;                        
    float m_spawnTime;                     
    float m_manDownTime;                   
    int m_ticketRatio;                     
    int m_roundsPerMap;                    
    int m_timeLimit;                       
    int m_scoreLimit;                      
    int m_soldierFF;                       
    int m_vehicleFF;                       
    int m_soldierSplashFF;                 
    int m_vehicleSplashFF;                 
    bool m_punishTeamKills;                
    bool m_votingEnabled;                  
    int m_voteTime;                        
    int m_minPlayersForVoting;             
    bool m_teamVoteOnly;                   
    bool m_voipEnabled;                    
    int m_voipQuality;                     
    bool m_voipServerRemote;               
    std::string m_voipServerRemoteIP;      
    int m_voipServerPort;                  
    int m_voipBFClientPort;                
    int m_voipBFServerPort;                
    std::string m_voipSharedPassword;      
    int m_gameSpyPort;                     
    bool m_allowNATNegotiation;            
    std::string m_interfaceIP;             
    bool m_autoRecord;                     
    std::string m_demoIndexURL;            
    std::string m_demoDownloadURL;         
    std::string m_demoHook;                
    std::string m_adminScript;             
    float m_timeBeforeRestartMap;          
    std::string m_sponsorText;             
    std::string m_sponsorLogoURL;          
    bool m_autoBalanceTeam;                
    int m_autoRecordRounds;                
    float m_teamRatio;                     
    bool m_svPunkBuster;                   
    std::string m_field1D8;                
    bool m_friendlyFireWithMines;          
    float m_coopBotRatio;                  
    int m_coopBotCount;                    
    float m_coopBotDifficulty;             
    bool m_noVehicles;                     
};

} }
#endif
#endif
