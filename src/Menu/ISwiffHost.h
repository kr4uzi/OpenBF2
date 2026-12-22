/* RECON: partial */ #line 1 "Menu/ISwiffHost.h"
 
#ifndef MENU_ISWIFFHOST_H
#define MENU_ISWIFFHOST_H
#include "../Core/IBase.h"
#include <stdint.h>
#include "../Game/IModInfo.h"
#include "../Game/Persistence/PlayerAwards.h"       
#include "../Game/Persistence/PlayerRankInfo.h"
#include "../Game/Persistence/PlayerUnlocks.h"
#include "../Game/GameLogic/TicketHistory.h"         
#include <ctime>
#include <string>
#include <vector>
#if !DEDICATED
namespace dice { namespace hfe {

 
 
struct MenuEvent
{
    int                       type;
    std::vector<std::string>  args;
    MenuEvent() : type(0) /* RECON: unverified */ {}
};

 
 
struct SwiffPlayerStatsWeapon
{
    std::string time;         
    int         kills;        
    int         deaths;       
    int         accuracy;     
    std::string kd;           
    SwiffPlayerStatsWeapon() : kills(0), deaths(0), accuracy(0) /* RECON: unverified */ {}
};
struct SwiffPlayerStatsArmy
{
    std::string time;         
    int         wins;         
    int         losses;       
    int         bestRound;    
    SwiffPlayerStatsArmy() : wins(0), losses(0), bestRound(0) /* RECON: unverified */ {}
};
struct SwiffPlayerStatsKit
{
    std::string time;         
    int         kills;        
    int         deaths;       
    std::string kd;           
    SwiffPlayerStatsKit() : kills(0), deaths(0) /* RECON: unverified */ {}
};
struct SwiffPlayerStatsVehicle
{
    std::string time;         
    int         kills;        
    int         deaths;       
    std::string kd;           
    int         roadKills;    
    SwiffPlayerStatsVehicle() : kills(0), deaths(0), roadKills(0) /* RECON: unverified */ {}
};
struct SwiffPlayerStatsMapRow    
{
    int         id;           
    int         wins;         
    int         losses;       
    std::string time;         
    SwiffPlayerStatsMapRow() : id(0), wins(0), losses(0) /* RECON: unverified */ {}
};
struct SwiffPlayerStatsRecord
{
    int         playerId;                      
    std::string nick;                          
    int         scor, wins, loss;              
    std::string jond, lbtl;                    
    int         twsc, cpcp, cacp, dfcp, kila, heal, rviv, rsup, rpar, tgte;    
    int         dkas_dsab;                     
    int         cdsc, rank;                    
    int         cmsc, kick, ban, kill, deth, suic;    
    std::string ospm, klpm, dtpm, klpr, dtpr;  
    int         bksk, wdsk, bbrs;              
    std::string tcdr, tsql, tsqm, tlwf;        
    std::string mvns;                          
    int         mvks, mvrs;                    
    std::string vmns;                          
    int         vmks, vmrs;                    
    SwiffPlayerStatsWeapon  weapons[19];       
    SwiffPlayerStatsArmy    armies[10];        
    int         osaa;                          
    SwiffPlayerStatsKit     kits[7];           
    int         vrk;                           
    SwiffPlayerStatsVehicle vehicles[13];      
    int         fkit; std::string fkitTime;    
    int         fveh; std::string fvehTime;    
    int         fwea; std::string fweaTime;    
    int         fmap; std::string fmapTime;    
    std::vector<SwiffPlayerStatsMapRow> maps;  
    time_t      fetchedAt;                     
    int         de6, de7, de8;                 
     
    SwiffPlayerStatsRecord()
        : playerId(0), scor(0), wins(0), loss(0),
          twsc(0), cpcp(0), cacp(0), dfcp(0), kila(0), heal(0), rviv(0), rsup(0), rpar(0), tgte(0),
          dkas_dsab(0), cdsc(0), rank(0), cmsc(0), kick(0), ban(0), kill(0), deth(0), suic(0),
          bksk(0), wdsk(0), bbrs(0), mvks(0), mvrs(0), vmks(0), vmrs(0), osaa(0), vrk(0),
          fkit(0), fveh(0), fwea(0), fmap(0), fetchedAt(0), de6(0), de7(0), de8(0)
    /* RECON: unverified */ {
        time(&fetchedAt);
    }
};

 
 
 
 
 
struct SwiffLeaderboardScoreRow
{
    int         n;                         
    int         pid;                       
    std::string nick;                      
    int         values[2];                 
    int         playerRank;                
    std::string countryCode;               
};
struct SwiffLeaderboardRisingStarRow      
{
     
    SwiffLeaderboardRisingStarRow() /* RECON: unverified */ { pid = 0; }
    int         n;                         
    int         pid;                       
    std::string nick;                      
    std::string weeklyScore;               
    int         totalTime;                 
    std::string date;                      
    int         playerRank;                
    std::string countryCode;               
};
struct SwiffLeaderboardRow                
{
    int         n;                         
    int         pid;                       
    std::string nick;                      
    int         values[3];                 
    int         playerRank;                
    std::string countryCode;               
};
struct SwiffLeaderboardWeaponRow
{
    int         n;                         
    int         pid;                       
    std::string nick;                      
    int         values[4];                 
    int         playerRank;                
    std::string countryCode;               
};
template <class Row>
struct SwiffLeaderboardGroup
{
    int              numPlayers;           
    std::string      updated;              
    time_t           createdAt;            
    std::vector<Row> rows;                 
    SwiffLeaderboardGroup() : numPlayers(0), createdAt(0) /* RECON: unverified */ { time(&createdAt); }
};
struct SwiffLeaderboardCache
{
    SwiffLeaderboardGroup<SwiffLeaderboardScoreRow>      overall;        
    SwiffLeaderboardGroup<SwiffLeaderboardRisingStarRow> risingStar;     
    SwiffLeaderboardGroup<SwiffLeaderboardScoreRow>      commander;      
    SwiffLeaderboardGroup<SwiffLeaderboardRow>           combat;         
    SwiffLeaderboardGroup<SwiffLeaderboardScoreRow>      teamwork;       
    SwiffLeaderboardGroup<SwiffLeaderboardRow>           kits[7];        
    SwiffLeaderboardGroup<SwiffLeaderboardWeaponRow>     weapons[12];    
    SwiffLeaderboardGroup<SwiffLeaderboardRow>           vehicles[7];    
    int                                                  position;       
     
    SwiffLeaderboardCache() : position(0) /* RECON: unverified */ {}
};

struct SwiffHostMessage
{
    int         type;
    int         code;
    std::string text;
    SwiffHostMessage() : type(0), code(0) /* RECON: unverified */ {}
     
    SwiffHostMessage(int aType, const std::string& aText, int aCode) : type(aType), code(aCode), text(aText) /* RECON: unverified */ {}
};

 
struct SwiffSinglePlayerLevel
{
    int         index;
    std::string name;
    std::string map;
    std::string mode;
    SwiffSinglePlayerLevel() : index(0) /* RECON: unverified */ {}
};

 
struct SwiffServerEntry
{
    std::string map;         
    std::string gameMode;    
    int         size;        
    SwiffServerEntry() : size(0) /* RECON: unverified */ {}
};

 
 
struct SwiffStringIntEntry
{
    std::string text;
    int         value;
    SwiffStringIntEntry() : value(0) /* RECON: unverified */ {}
};

 
 
struct SwiffRankRecord
{
    int         a;
    int         b;
    int         c;
    std::string name;
    SwiffRankRecord() : a(0), b(0), c(0) /* RECON: unverified */ {}
};

 
struct SwiffEndOfRoundPlayer
{
    std::string name;             
    int         kills;            
    int         deaths;           
    int         score;            
    int         teamScore;        
    int         rank;             
    int         cmdScore;         
    bool        isSquadMate;      
    bool        isCommander;      
    bool        isLocalPlayer;    
    SwiffEndOfRoundPlayer()
        : kills(0), deaths(0), score(0), teamScore(0), rank(0), cmdScore(0),
          isSquadMate(false), isCommander(false), isLocalPlayer(false) /* RECON: unverified */ {}
};

 
struct SwiffEndOfRoundTeam
{
    std::string                        name;             
    std::vector<SwiffEndOfRoundPlayer> players;          
    int                                bestSquadScore;   
    std::string                        bestSquadName;    
    SwiffEndOfRoundPlayer              squadLeader;      
    std::vector<SwiffEndOfRoundPlayer> squadMembers;     
    int                                roundsWon;        
    SwiffEndOfRoundTeam() : bestSquadScore(0), roundsWon(0) /* RECON: unverified */ {}
};

 
struct SwiffEndOfRoundTopPlayer
{
    std::string      name;                
    int              kills;               
    int              deaths;              
    int              skillScore;          
    int              teamScore;           
    int              rank;                
    int              cmdScore;            
    bool             isSquadMate;         
    bool             isCommander;         
    bool             isLocalPlayer;       
    int              favouriteKit;        
    int              favouriteVehicle;    
    std::vector<int> kits;                
    float            accuracy;            
    int              bulletsFired;        
    int              bulletsHit;          
    std::string      team;                
    SwiffEndOfRoundTopPlayer()
        : kills(0), deaths(0), skillScore(0), teamScore(0), rank(0), cmdScore(0),
          isSquadMate(false), isCommander(false), isLocalPlayer(false),
          favouriteKit(-1), favouriteVehicle(-1), accuracy(0.0f), bulletsFired(0), bulletsHit(0) /* RECON: unverified */ {}
};

 
 
struct SwiffEndOfRoundHighScore
{
    std::string name;             
    int         rank;             
    int         score;            
    SwiffEndOfRoundHighScore() : rank(0), score(0) /* RECON: unverified */ {}
};

 
struct SwiffEndOfRoundAward
{
    int         score;            
    std::string name;             
    int         rank;             
    SwiffEndOfRoundAward() : score(0), rank(0) /* RECON: unverified */ {}
};

struct SwiffEndOfRoundInfo                         
{
    std::string              mapName;              
    std::string              gameMode;             
    int                      maxPlayers;           
    int                      mapSize;              
    SwiffEndOfRoundTeam      teams[2];             
    SwiffEndOfRoundTopPlayer topPlayers[3];        
    SwiffEndOfRoundHighScore kitLeaders[7];        
    SwiffEndOfRoundHighScore vehicleLeaders[7];    
    SwiffEndOfRoundAward     awards[11];           
    int                      winner;               
    int                      victoryType;          
     
     
     
    SwiffEndOfRoundInfo() : maxPlayers(0), mapSize(0), winner(0), victoryType(0) /* RECON: unverified */ {}
};

 
struct SwiffEndOfRoundSummaryPlayer
{
    std::string name;             
    std::string text1C;           
    int         score;            
    int         teamScore;        
    int         kills;            
    int         deaths;           
    int         field48;          
    SwiffEndOfRoundSummaryPlayer() : score(0), teamScore(0), kills(0), deaths(0), field48(0) /* RECON: unverified */ {}
};
struct SwiffEndOfRoundSummaryTeam                  
{
    std::string                               name;        
    std::vector<SwiffEndOfRoundSummaryPlayer> players;     
    int                                       roundsWon;   
    SwiffEndOfRoundSummaryTeam() : roundsWon(0) /* RECON: unverified */ {}
};
struct SwiffEndOfRoundSummary                      
{
    SwiffEndOfRoundSummaryTeam teams[2];           
    int                        winner;             
    TicketHistory              ticketHistory;      
    SwiffEndOfRoundSummary() : winner(0) /* RECON: unverified */ {}
};

namespace ui {

struct IServerBrowser;    

struct ISwiffHost : public IBase
{
     
    virtual bool init() = 0;                                                         
    virtual bool loadCredits() = 0;                                                  
    virtual bool recreateControlMap(const std::string& name) = 0;                    
    virtual bool deleteControlMap(const std::string& name) = 0;                      
    virtual void update() = 0;                                                       
    virtual void onMenuActivated() = 0;                                              
    virtual bool pollEvent(MenuEvent& out) = 0;                                      
    virtual int  pushEvent(MenuEvent& event) = 0;                                    
     
    virtual IBase* getPlayerStats() = 0;                                             
    virtual IBase* getPlayerAwards() = 0;                                            
    virtual IBase* getPlayerUnlocks() = 0;                                           
    virtual IBase* getSearchForPlayer() = 0;                                         
    virtual IBase* getLeaderBoard() = 0;                                             
    virtual IBase* getDemoLibrary() = 0;                                             
    virtual IBase* getPlayerUnlockInfo() = 0;                                        
    virtual IBase* getServerLogoManager() = 0;                                       
    virtual IBase* getMenuTeamManager() = 0;                                         
    virtual IBase* getPlayerRankInfo() = 0;                                          
     
    virtual std::string getCurrentMapName() = 0;                                     
    virtual std::string getCurrentMapGameMode() = 0;                                 
    virtual int  getCurrentMapMaxPlayers() = 0;                                      
    virtual int  getCurrentMapSize() = 0;                                            
 
 
 
    virtual bool setPlayerRenderCapability0(intptr_t value) = 0;                          
    virtual void* getCursor(int which) = 0;                                          
    virtual bool setPlayerRenderCapability1(intptr_t value) = 0;                          
    virtual void setFlag28(bool value) = 0;                                          
    virtual bool getFlag28() = 0;                                                    
    virtual IServerBrowser* getServerList(const std::string& name) = 0;              
    virtual bool getPlayerName(std::string& out, const std::string& fallback) = 0;   
    virtual bool setPlayerName(const std::string& name) = 0;                         
    virtual bool getCommandLineFile(std::string& out) = 0;                           
    virtual bool setCommandLineFile(const std::string& commandLine) = 0;             
    virtual void setLoadingProgress(float value) = 0;                                
    virtual float getLoadingProgress() = 0;                                          
    virtual int  getGameStatus() = 0;                                                
    virtual float getTimeUntilRestartMap() = 0;                                      
    virtual std::string getLoadingRecordString() = 0;                                
    virtual bool getSpStartupMap(std::string& out) = 0;                              
    virtual bool getLocalizedString(std::wstring& out, const std::string& key) = 0;  
    virtual bool requestEvent1() = 0;                                                
    virtual bool requestQuit() = 0;                                                  
    virtual bool requestShutdownGame() = 0;                                          
    virtual bool isGameRunning(bool* out) = 0;                                       
    virtual int  getMessageId() = 0;                                                 
    virtual void setMessageId(int id) = 0;                                           
    virtual std::string getFrameLabel() = 0;                                         
    virtual void setFrameLabel(const std::string& label) = 0;                        
    virtual bool getFlag7B8() = 0;                                                   
    virtual void setFlag7B8(bool value) = 0;                                         
    virtual bool getGameStarting() = 0;                                              
    virtual void setGameStarting(bool value) = 0;                                    
    virtual std::string getJoinAddressSetting() = 0;                                 
    virtual std::string getPasswordSetting() = 0;                                    
    virtual int  getPortSetting() = 0;                                               
    virtual bool requestHostServer(const SwiffSinglePlayerLevel* level) = 0;         
    virtual bool getSinglePlayerLevels(std::vector<SwiffSinglePlayerLevel>& out) = 0;    
    virtual bool getMapListCount(int* out) = 0;                                      
    virtual bool clearServerEntries() = 0;                                           
    virtual bool setServerEntries(const std::vector<SwiffServerEntry>& entries) = 0;    
    virtual bool getServerEntries(std::vector<SwiffServerEntry>& out) = 0;           
    virtual bool joinServer(const std::string& address, int port, int queryPort) = 0;    
    virtual bool hostServer() = 0;                                                   
    virtual bool isGameSpyAvailable() = 0;                                           
    virtual void setSelectedServer(const std::string& address, int queryPort, int hostPort) = 0;    
    virtual void getSelectedServer(std::string& address, int* queryPort, int* hostPort) = 0;        
    virtual int  getIndexedInt(int index) = 0;                                       
    virtual void setIndexedInt(int index, int value) = 0;                            
    virtual bool getServerSettingsInfo(std::string& interfaceIP, int* queryPort, int* port) = 0;    
    virtual IBase* getModInfo() = 0;                                                 
    virtual std::string getModDirectorySetting() = 0;                                
    virtual bool addServerEntry(const std::string& map, const std::string& gameMode, int size) = 0;    
    virtual bool removeServerEntry(unsigned int index) = 0;                          
    virtual bool moveServerEntry(unsigned int index, bool up) = 0;                   
    virtual std::string getServerListKind() = 0;                                     
    virtual void setServerListKind(const std::string& kind) = 0;                     
     
    virtual int  getLeaderboardCategory() = 0;                                       
    virtual void setLeaderboardCategory(int category) = 0;                           
    virtual int  getLeaderboardId() = 0;                                             
    virtual void setLeaderboardId(int id) = 0;                                       
    virtual int  getLeaderboardPosition() = 0;                                       
    virtual void setLeaderboardPosition(int position) = 0;                           
    virtual void goLeaderboardPlayer(int playerId) = 0;                              
    virtual int  getLeaderboardPlayerPosition(int playerId, int request) = 0;        
    virtual void setIntE98(int value) = 0;                                           
    virtual int  getIntE98() = 0;                                                    
    virtual std::string getGameMode() = 0;                                           
    virtual void setGameMode(const std::string& mode) = 0;                           
    virtual bool playNow() = 0;                                                      
     
    virtual bool setEndOfRoundInfo(const std::string& data, float delay) = 0;        
    virtual int  resetEndOfRoundInfo() = 0;                                          
    virtual SwiffEndOfRoundInfo* getEndOfRoundInfo() = 0;                            
    virtual std::string getTeamName(int team) = 0;                                   
    virtual std::string getJoinPassword() = 0;                                       
    virtual void setJoinPassword(const std::string& password) = 0;                   
    virtual bool playSound(const std::string& name) = 0;                             
    virtual void slot18C(int a) = 0;                                                 
    virtual bool getModCount(int* out) = 0;                                          
    virtual bool getModAt(int index, IModInfo::Mod* out) = 0;                        
    virtual bool requestActivateMod(const std::string* mod) = 0;                     
    virtual bool requestBrowseModHomepage(const IModInfo::Mod* mod) = 0;             
    virtual bool getVersionString(std::string& out) = 0;                             
    virtual bool getEndOfRoundSummary(SwiffEndOfRoundSummary& out) = 0;              
    virtual bool isGameLogicServer() = 0;                                            
    virtual bool fetchPlayerStats(int playerId) = 0;                                 
    virtual bool getPlayerStatsRecord(int playerId, SwiffPlayerStatsRecord& out) = 0;    
    virtual std::string getRankName(int id) = 0;                                     
    virtual int  getRankB(int id) = 0;                                               
    virtual int  getRankC(int id) = 0;                                               
    virtual int  getRankCount() = 0;                                                 
    virtual bool getUnlocks(int playerId, IPlayerUnlocks::UnlockCache* out) = 0;     
    virtual bool fetchUnlocks(int playerId) = 0;                                     
     
     
    virtual bool getLeaderboard(SwiffLeaderboardCache* out, int request, int position) = 0;         
    virtual bool getLeaderboardPlayer(int playerId, SwiffLeaderboardCache* out, int request) = 0;   
    virtual bool fetchLeaderboard(int playerId, int request, int position) = 0;                     
    virtual void setViewportSize(int width, int height) = 0;                         
    virtual void getViewportSize(unsigned int* width, unsigned int* height) = 0;     
    virtual bool getComputerName(std::string& out) = 0;                              
    virtual bool postMessage(const SwiffHostMessage& message) = 0;                   
    virtual int  getMessageCount() = 0;                                              
    virtual SwiffHostMessage* getMessageByType(int index, int type) = 0;             
    virtual SwiffHostMessage* getMessage(int index) = 0;                             
    virtual bool removeMessageByType(int index, int type) = 0;                       
    virtual bool removeMessage(unsigned int index) = 0;                              
    virtual void clearMessages() = 0;                                                
    virtual int  countMessagesByType(int type) = 0;                                  
    virtual bool popLastMessage(SwiffHostMessage& out, bool remove) = 0;             
    virtual bool removeLastMessage() = 0;                                            
    virtual bool setMessagesEnabled(bool enabled) = 0;                               
    virtual bool areMessagesEnabled() = 0;                                           
    virtual bool getPendingRecord(int* outCode, std::string& outText) = 0;           
    virtual void setPendingRecord(int code, const std::string& text) = 0;            
    virtual int  getSelectedPlayerId() = 0;                                          
    virtual void setSelectedPlayerId(int id) = 0;                                    
    virtual std::string getSelectedPlayerName() = 0;                                 
    virtual bool getCachedAwards(int profileId, IPlayerAwards::AwardList* out) = 0;  
    virtual std::string formatDate(const time_t* time) = 0;                          
    virtual std::string formatDuration(int seconds) = 0;                             
    virtual std::string resolveMenuPath(const std::string& path) = 0;                
    virtual std::string getStorageString(const std::string& key, const std::string& fallback) = 0;    
    virtual void setStorageString(const std::string& key, const std::string& value) = 0;          
    virtual void removeStorageString(const std::string& key) = 0;                    
    virtual void handleProfileTransition(const std::string& name) = 0;               
    virtual std::string resolveHostName(const std::string& name) = 0;                
    virtual bool isPrivateAddress(const std::string& address) = 0;                   
    virtual bool isDottedQuad(const std::string& address) = 0;                       
    virtual void setJoinAddress(const std::string& address) = 0;                     
    virtual const std::string& getJoinAddress() = 0;                                 
    virtual void setIntE58(int value) = 0;                                           
    virtual int  getIntE58() = 0;                                                    
    virtual void requestRestartMenu() = 0;                                           
     
    virtual bool addServerToHistory(const std::string& address, int queryPort,
                                    const std::string& name) = 0;                    
    virtual bool validateProfileName(const std::string& name, std::string& error) = 0;    
    virtual std::string getVersionStringValue() = 0;                                 
    virtual void setFlagE80(bool value) = 0;                                         
    virtual bool getFlagE80OrNotE81() = 0;                                           
    virtual void setFlagE81(bool value) = 0;                                         
    virtual bool getFlagE81() = 0;                                                   
    virtual bool getRankInfo(int id, IPlayerRankInfo::RankInfo* out) = 0;            
    virtual bool clearRankNotification(int id) = 0;                                  
    virtual void clearLastFetchId() = 0;                                             
    virtual int  getIntE94() = 0;                                                    
    virtual void setIntE94(int value) = 0;                                           
    virtual bool requestBrowseUrl(const std::string& url) = 0;                       
    virtual void addRank(int id, int a, int b, int c, const std::string& name) = 0;  
    virtual void slot2A0(int a, int b, int c, int d, std::string mod) = 0;           
    virtual void addGameMode(const std::string& gameMode, const std::string& name) = 0;  
    virtual bool getFlagEA8() = 0;                                                   
    virtual void setFlagEA8(bool value) = 0;                                         
    virtual bool setBusy(int busy) = 0;                                              
    virtual void clearBusy() = 0;                                                    
    virtual int  getBusy() = 0;                                                      
    virtual int  getPage() = 0;                                                      
    virtual void setPage(int page) = 0;                                              
    virtual bool getFlagEC4() = 0;                                                   
    virtual void setFlagEC4(bool value) = 0;                                         
    virtual float getRankProgress() = 0;                                             
    virtual bool checkDisc() = 0;                                                    
    virtual void reportNoDisc() = 0;                                                 
    virtual void addEntryEC8(const std::string& text, int value) = 0;                
    virtual std::vector<SwiffStringIntEntry>* getEntriesEC8() = 0;                   
    virtual const std::string* getServerNameString() = 0;                            
    virtual void setStringED8(const std::string& value) = 0;                         
    virtual bool isLocalPlayerName(const std::string& playerName) = 0;               
    virtual void resetStatsCache() = 0;                                              
    virtual bool getFlagF04() = 0;                                                   
    virtual void setFlagF04(bool value) = 0;                                         
    virtual bool preloadTexture(const std::string& name) = 0;                        
    virtual void setStringE5C(const std::string& value) = 0;                         
    virtual const std::string& getStringE5C() = 0;                                   
    virtual int  getConnectToIpPort() = 0;                                           
    virtual void setConnectToIpPort(int port) = 0;                                   
    virtual std::string getConnectToIpHost() = 0;                                    
    virtual void setConnectToIpHost(const std::string& host) = 0;                    
    virtual int  getIntF08() = 0;                                                    
    virtual void setIntF08(int value) = 0;                                           
    virtual bool getRenderFlag() = 0;                                                
    virtual void setRenderFlag(bool value) = 0;                                      
    virtual bool isRunningWithUnsupportedDrivers() = 0;                              
    virtual float getFloatF0C() = 0;                                                 
    virtual void setFloatF0C(float value) = 0;                                       
    virtual void setFlagF10(bool value) = 0;                                         
    virtual bool getFlagF10() = 0;                                                   
    virtual int  getIntF14() = 0;                                                    
    virtual void setIntF14(int value) = 0;                                           
    virtual void setFlagF18(bool value) = 0;                                         
    virtual bool getFlagF18() = 0;                                                   
    virtual void getRect(int* out) = 0;                                              
    virtual void setRect(int x, int y, int width, int height) = 0;                   
    virtual void setServerMod(const std::string& mod) = 0;                           
    virtual const std::string& getServerMod() = 0;                                   
    virtual int  getIntF4C() = 0;                                                    
    virtual void setIntF4C(int value) = 0;                                           
    virtual bool isPlayingDemo() = 0;                                                
    virtual std::string getModName() = 0;                                            
     
     
    virtual bool slot368(const std::string& modPath, const std::string& address, int port) = 0;  
    virtual int  getExpansionPack(const std::string& modName) = 0;                   
    virtual std::string getLanguageSetting() = 0;                                    
    virtual void parseResolution(const std::string& text, int* width, int* height, int* hz) = 0;    
    virtual bool getFlagF2C() = 0;                                                   
    virtual void setFlagF2C(bool value) = 0;                                         
     
    virtual bool getServerInfoNoVehicles() = 0;                                      
    virtual bool getServerInfoAlwaysTrue() = 0;                                      
    virtual int  getServerInfoRoundsPerMap() = 0;                                    
    virtual int  getServerInfoSpawnTime() = 0;                                       
    virtual int  getServerInfoTimeLimit() = 0;                                       
    virtual int  getServerInfoTicketRatio() = 0;                                     
    virtual int  getServerInfoTeamRatioPercent() = 0;                                
    virtual bool getServerInfoAutoBalanceTeam() = 0;                                 
    virtual bool getServerInfoUseGlobalUnlocks() = 0;                                
    virtual float getServerInfoCoopBotRatio() = 0;                                   
    virtual int  getServerInfoCoopBotCount() = 0;                                    
    virtual float getServerInfoCoopBotDifficulty() = 0;                              
    virtual bool checkGameConnected() = 0;                                           
    virtual bool loadRanks() = 0;                                                    
};

}  
} }
#endif
#endif
