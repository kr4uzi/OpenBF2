/* RECON: partial */ #line 1 "Game/GameServer/GameServer.h"
 
 
 
 

#ifndef GAME_GAMESERVER_GAMESERVER_H      
#define GAME_GAMESERVER_GAMESERVER_H

#include <string>
#include <map>
#include <list>
#include <set>

#include "ServerSettings.h"
#include "../Main/Game.h"
#include "../Main/StatsMonitor.h"
#include "../IEventListener.h"
#include "../IGameServer.h"                        
#include "../MapList.h"
#include "../MapInfo.h"
#include "../../Core/Debug.h"
#include "../../IO/Input/PlayerInput.h"
namespace dice {
namespace hfe {

namespace io { class NetServer; class BitStream; class BasicNetworkStats; }
namespace world { class IPlayer; }
class IClientConnection;
class DemoRecorder;                                
class MatchMakingServer;                           
class IStatsManager;                               
class IPlayerUnlockInfo;
class HTTPRequest;                                 
class AutoRecorder;                                
class EventNode;                                   
class StringReceivedEvent;                         
class ServerConnection;                            
class RadioMessageReceivedEvent;                   
class ServerConnection;
class ClientInfo;

struct DisconnectType
{
    DisconnectType() /* RECON: unverified */ {} // [CHOSEN, not recovered] empty default constructor is guessed
    DisconnectType(int id, unsigned int why, const std::string& message)
        : connectionId(id), reason(why), text(message) /* RECON: unverified */ {}

    int connectionId;
    unsigned int reason;
    std::string text;
};

 
 
class GameServer : public Game, public IGameServer, public IEventListener
{
public:
    GameServer();
    virtual ~GameServer();
    static IBase* create(unsigned int iid, IBase* outer);

     
     
     
     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual bool init();                                       
    virtual void shutdown();                                   
    virtual bool load();                                       
    virtual bool loadPath(const std::string&);                 
    virtual StatsMonitor* getStatsMonitor() const;             
    virtual int getCurrentInputIndex();                         
    virtual bool destroyObject(world::IObject*);                
    bool destroyObject(int networkId);
    void removeGhostRecursive(world::IObject* object);
    virtual std::string listPlayers() const;                    
     
    virtual bool update(int steps, float dt);                  
    virtual bool radioMessage(TargetChannel, const std::string&, world::IPlayer*,
                              unsigned int, bool, bool);         
    virtual bool radioMessageFromPlayer(TargetChannel, const std::string&, unsigned int,
                                        unsigned int, bool, bool);  
    virtual bool gameInfoMessage(TargetChannel, const std::string&, unsigned int,
                                 unsigned int, bool);            
    virtual bool unload();                                     
     
    virtual world::IObject* createObjectOnAllClients(const world::IObjectTemplate* objectTemplate,
                                                     Vec3 position, Vec3 rotation, bool playingOnly,
                                                     int unused, int defaultTeam);    
     
    virtual bool enterVehicle(world::IPlayer* player, world::IObject* object,
                              bool setAsDefaultVehicle);               
    virtual void confirmGhost(int connectionId, unsigned int objectId);    
    virtual void confirmReset(int connectionId);                           
    virtual void sendGameEventToAllPlaying(GameEvent* event);        
    virtual void sendGameEventIfPlaying(unsigned int connectionId, GameEvent* event);  
    virtual void sendGameEventToAll(GameEvent* event);               
    virtual void sendGameEvent(unsigned int connectionId, GameEvent* event);    
    virtual void sendGameEventToAllConnected(GameEvent* event);      
    virtual void sendGameEventIfConnected(unsigned int connectionId, GameEvent* event);  
    virtual void sendMissileMessageToOccupyingPlayers(world::IObject*,
                                                       world::MissileLockMessage);  
    virtual bool exitVehicle(world::IPlayer*, bool, bool);           
    virtual void recordDemo(DemoRecorder*);                          
    virtual void stopRecording();                                    
    virtual bool isPlayingDemo();                                    
    virtual void setSimulationRate(int);                             
    virtual int getSimulationRate();                                 
    virtual void debugShowActiveGhosts(int connectionId);      
    virtual const io::BasicNetworkStats* getNetworkStats() const;  
    virtual void sendUDPPacket(const char*, unsigned short, void*, int);  
    virtual void addTextToChatWindow(const char*);              
    virtual bool isPunkBusterEnabled() const;                   
    virtual bool say(const std::string&);                       

     
     
    virtual void destroyPlayer(world::IPlayer* player);

     
     
     
    virtual bool sayAll(const std::string& text);                                       
    virtual bool sayTeam(int team, const std::string& text);                            
    virtual bool say(const std::string&, TargetChannel, ChannelMessageType,
                     unsigned int, unsigned int);                                      
    virtual int createPlayer(const std::string& name, bool isAI);                       
    virtual int createAndSpawnAIPlayer(const std::string&, int, int);                   
    virtual void resetConnections();                                                    
    virtual void addScopableGhost(io::NetworkableDescriptor*);                          
    virtual void removeGhost(io::NetworkableDescriptor*);                               
    virtual void addStaticGhost(io::NetworkableDescriptor*);                            
    virtual bool startServer(const std::string&, int, int);                             
    virtual void challengeResponse(int, GameEvent*);                                    
    virtual void setConnectionType(int, ConnectionType);                                
    virtual void chokeBandwidth();                                                      
    virtual IClientConnection* getConnection(int) const;                                
    virtual bool getConnectionStatus(int, io::ConnectionStatus&);                       
    virtual int getConnectionState(int) const;                                          
    virtual void handleEvent(EventCategory, unsigned int, EventNode*, void*);            

     
     
    void handleHudEvent(unsigned int, EventNode*, void*);
     
    void handleNetworkEvent(unsigned int, EventNode*, void*);
     
     
    void handleDataBlock(EventNode*, void*);
     
     
    class IEventWrapper
    {
    public:
        virtual ~IEventWrapper() {}                                 
        virtual int  getSenderId() = 0;                             
        virtual int  getTargetId();                                 
        virtual int  getChannel() = 0;                              
        virtual int  getFlags() = 0;                                
        virtual void sendMessage(ServerConnection* connection) = 0;    
    };

     
    void handleStringReceivedEvent(StringReceivedEvent*, void*);
    void adminToPlayerEvent(IEventWrapper& wrapper);
    void playerMessageEvent(IEventWrapper& wrapper);
    void serverPlayerMessageEvent(IEventWrapper& wrapper);
    bool filterMessage(IEventWrapper& wrapper, world::IPlayer* sender,
                       world::IPlayer* receiver);
     
     
    bool filterTeamTail(IEventWrapper& wrapper, world::IPlayer* sender, world::IPlayer* receiver);
    bool filterLocalTail(IEventWrapper& wrapper, world::IPlayer* sender, world::IPlayer* receiver);
    void handleRadioMessageReceivedEvent(RadioMessageReceivedEvent*, void*);
    void sendRadioMessageToAI(IEventWrapper&, int);                                      
     
    void clientAckedEndOfRoundGuard(int connectionId);
    virtual bool changePlayerName(int, const std::string&);                             
    virtual bool getPlayerConnectionIp(world::IPlayer*, std::string&);                  
    virtual bool getPlayerConnectionIpAndPort(world::IPlayer*, std::string&);           
    virtual void toggleFreeCamera(world::IPlayer*);                                     
    virtual void debugShowStreamManagerSizes();                                         
    virtual void debugShowGhostPriorities(int);                                         
    virtual int getTotalActiveGhosts();                                                 
    virtual void kickPlayer(int, io::PResult, const std::string&);                      
    virtual std::string consoleKickPlayer(const std::string&);                          
    virtual void updatePlayersVoipStatusOnAllClients(int, bool);                        
    virtual void* getStatsManager();                                                    
    virtual int getNumberOfConnectedClients() const;                                    
    virtual int getNumberOfConnectingClients() const;                                   
    virtual int getNumDroppedFrames() const;                                            
    virtual int getNumOvershotFrames() const;                                           
    virtual bool getInitComplete() const;                                               
    virtual bool getIsInternetServer() const;                                           
    virtual std::string getServerAddress() const;                                      
    virtual std::string getName() const;                                               
    virtual bool addPersistenceConnection(HTTPRequest*);                               
    virtual bool removePersistenceConnection(HTTPRequest*);                            
    virtual void setCurrentPersistenceObject(IBase*);                                   
    virtual IBase* getCurrentPersistenceObject();                                       
    virtual AutoRecorder* getAutoRecorder();                                            
    virtual io::NetServer* getNetServer();                                              
    virtual void onContentCheckEvent(int, const unsigned char*, const unsigned char*,
                                     const unsigned char*);                             
    virtual bool useContentChecking();                                                  
    virtual bool isClientReady(int);                                                    
    virtual void enqueueRadioMessage(EventNode*);                                       
    virtual IPlayerUnlockInfo* getPlayerUnlockInfo();                                    
    virtual bool isPythonValid();                                                       
    virtual void setPythonValid(int, bool);                                             

     
    world::IPlayer* createPlayerWithValidName(const std::string& name, int id);

     
    void limitCoopPlayers();                                   
    void waitForClients();                                     
    bool handleUnloadLevel();                                  
    void findNetworkableObjects();                             
    void clientLoadLevel(int);                                 
                                                               
    void clientUnloadLevel(int);                               
    void sendClientMapInfo(int connectionId);                  
    void sendDataBlockToAll(unsigned int, const void*, unsigned int, bool onlyStarted);
    void sendDataBlock(int, unsigned int, const void*, unsigned int, bool onlyStarted);
    bool onNewConnection(int connectionId);
     
     
    void authOk(int connectionId);
    void authDrm(int connectionId);
    void authXPack(int connectionId);
    void authFailed(int connectionId, unsigned int reason);     
    void handleClientInfo(int, ClientInfo*);
                                                               
                                                               
    void flushDemoPackets(ServerConnection*, int);

     
     
    void onAutoRecordingAvailable(const std::string& fileName, const std::string& mapName);
    void clientLoadComplete(int);
    void clientSendPlayerDatabase(int);                        
    void clientSendDatabase(int);
    void clientSendDatabaseComplete(int);
                                                               
                                                               
     
     
    world::IPlayer* getPlayer(int id) const;

     
    void closeClientConnection(int connectionId, unsigned int reason, const std::string& text);

    bool getConnectionIpAndPort(int playerId, std::string& out);
    IClientConnection* getClient(int connectionId) const;      
                                                               
    void _sendGameEventToAll(GameEvent* event, bool connectedOnly, bool playingOnly);
    void _sendGameEvent(unsigned int connectionId, GameEvent* event, bool connectedOnly,
                        bool playingOnly);
    void resetGhost(io::NetworkableDescriptor* descriptor);
    bool LoadLevelFingerprint();                               
    bool loadStdArchiveFingerprints(const std::string&, std::map<int, std::string>&);
    bool loadMiscFingerprints();
                                                               

     
     
     
    void processLocalPlayersInputs(int steps);                 
    void processReceivedPackets();
    void processEnqueuedRadioMessages();                       
    void removeAllEnquedRadioMessages();                       
    void updateStateMasks();                                   
    void updateConnections(float dt);
    void processGameStateAndSendPackets(float dt);             
    bool isRecordingDemo() const;                              
    void clearPlayerActions();                                 
    void destroyPlayers();                                     
    bool simulateFrame(float dt);                              
    bool simulatePlayersUpdate(float dt);                      
    bool simulatePlayerUpdate(world::IPlayer* player, float dt);       
    bool simulatePlayersPhysics(float dt);                     
     
     
    bool simulatePlayerPhysics(world::IPlayer* player, float dt);      
    void simulatePlayersCollisions(float dt);                  
     
     
     
    void simulatePlayerCollisions(world::IPlayer* player, float dt);   
    void updatePortals(float dt);                              
     
     
     
    volatile int     m_refCount;                                        
    std::list<world::IPlayer*> m_playersToDestroy;             
    int     m_frameCount;                                      
    io::NetServer* m_netServer;                                
    std::map<int, DisconnectType> m_disconnectTypes;           
    std::map<unsigned char, IClientConnection*> m_connections; 
    int     m_numPlayers;                                      
     
    int     m_maxConnectionType;                               
    int     m_bandwidthChoke;                                  
    int     m_currentInputIndex;                               
    int     m_svStartTime;                                     
    int     m_port;                                            
    double  m_initTime;                                        
    int     m_loadState;                                       
    io::BitStream* m_bitStream;                                
    float   m_messageDistanceSqA;                              
    float   m_messageDistanceSqB;                              
    float   m_messageDistanceSqC;                              
    float   m_messageDistanceSqD;                              
    bool    m_sampleStreamManagerReadStats;                    
    io::BasicNetworkStats* m_networkableStats;                 
    int     m_mapListSendInterval;                             
    int     m_mapListSendCounter;                              
    int     m_serverInfoSendInterval;                          
    int     m_serverInfoSendCounter;                           
    DemoRecorder* m_demoRecorder;                              
    MatchMakingServer* m_matchMakingServer;                    
    IStatsManager* m_statsManager;                             
    std::set<HTTPRequest*> m_httpRequests;                     
    std::list<HTTPRequest*> m_httpRequestsToRemove;            
    IBase* m_currentPersistenceObject;                         
    int     m_httpUpdateCounter;                               
    int     m_httpUpdateInterval;                              
    bool    m_shutdownComplete;                                
    AutoRecorder* m_autoRecorder;                              
    int     m_numberOfDroppedFrames;                           
    int     m_numberOvershotFrames;                            
    bool    m_isInternetServer;                                
    bool    m_initComplete;                                    
    StatsMonitor* m_statsMonitor;                              
    std::string m_miscHashMd5;                                
    std::map<int, std::string> m_stdArchiveMd5;                
    std::map<int, std::string> m_stdArchiveModMd5;             
    std::map<int, std::string> m_bstArchiveMd5;                
    std::map<int, std::string> m_bstArchiveModMd5;             
    std::map<int, std::string> m_levelFingerprintStrings;      
    bool    m_useContentChecking;                              
    unsigned char m_levelFingerprint;                          
    std::list<EventNode*> m_radioMessages;                     
    int     m_radioMessagesPerTick;                            
    bool    m_isPunkBusterEnabled;                             
    bool    m_isWaitingForClients;                             
    unsigned int m_clientAckedEndOfRoundGuard;                 
    IPlayerUnlockInfo* m_playerUnlockInfo;                     
    bool    m_pythonValid[2];                                  
};

}  
}  

#endif
