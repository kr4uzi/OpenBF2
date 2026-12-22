/* RECON: partial */ #line 1 "Game/IGameServer.h"
 
 
 

#ifndef GAME_IGAMESERVER_H      
#define GAME_IGAMESERVER_H

#include <string>
#include <iosfwd>

#include "../Core/IBase.h"
#include "IGame.h"                                 
#include "../IO/Network/ProtocolLayer/PResult.h"    

namespace dice {
namespace hfe {

class AutoRecorder;                       
class IPlayerUnlockInfo;

class GameEvent;
class EventNode;
class HTTPRequest;                                 
class IClientConnection;
namespace world { class IPlayer; }
namespace io {
    struct NetworkableDescriptor;
    class  NetServer;
    struct ConnectionStatus;                       
}
 

#ifndef ENUMDEF_ConnectionType
#define ENUMDEF_ConnectionType
enum ConnectionType {
    CTConnecting = 0,
    CTModem28Kbps = 1,
    CTModem56Kbps = 2,
    CTCable128Kbps = 3,
    CTCable256Kbps = 4,
    CTLanT1 = 5,
    CTNumTypes = 6
};
#endif


std::istream& operator>>(std::istream& in, ConnectionType& type);
std::ostream& operator<<(std::ostream& out, ConnectionType type);

class IGameServer : public IBase
{
public:
     
    virtual void addScopableGhost(io::NetworkableDescriptor* descriptor) = 0;    
    virtual void removeGhost(io::NetworkableDescriptor* descriptor) = 0;         
    virtual void addStaticGhost(io::NetworkableDescriptor* descriptor) = 0;      

    virtual bool startServer(const std::string& name, int port, int unused) = 0;     
     
    virtual int createPlayer(const std::string& name, bool isAI) = 0;               
    virtual int createAndSpawnAIPlayer(const std::string& name, int teamId, int kitId) = 0;    
    virtual void destroyPlayer(world::IPlayer* player) = 0;                     
    virtual void challengeResponse(int connectionId, GameEvent* event) = 0;     
    virtual void setConnectionType(int connectionId, ConnectionType type) = 0;  
    virtual void chokeBandwidth() = 0;                                          
    virtual bool changePlayerName(int playerId, const std::string& name) = 0;   
    virtual IClientConnection* getConnection(int connectionId) const = 0;       
    virtual int  getConnectionState(int connectionId) const = 0;                
    virtual bool getConnectionStatus(int connectionId, io::ConnectionStatus& out) = 0;    
    virtual void toggleFreeCamera(world::IPlayer* player) = 0;                  
    virtual void resetConnections() = 0;                                        
    virtual void debugShowActiveGhosts(int connectionId) = 0;                   
    virtual void debugShowStreamManagerSizes() = 0;                             
    virtual void debugShowGhostPriorities(int connectionId) = 0;                
    virtual int  getTotalActiveGhosts() = 0;                                    
    virtual bool getPlayerConnectionIp(world::IPlayer* player, std::string& out) = 0;         
    virtual bool getPlayerConnectionIpAndPort(world::IPlayer* player, std::string& out) = 0;  
    virtual void updatePlayersVoipStatusOnAllClients(int playerId, bool status) = 0;          
    virtual void kickPlayer(int playerId, io::PResult reason, const std::string& text) = 0;   
     
     
    virtual std::string consoleKickPlayer(const std::string& name) = 0;         
    virtual void* getStatsManager() = 0;                                        
    virtual int  getNumberOfConnectedClients() const = 0;                       
    virtual int  getNumberOfConnectingClients() const = 0;                      
    virtual int  getNumDroppedFrames() const = 0;                               
    virtual int  getNumOvershotFrames() const = 0;                              
    virtual bool getInitComplete() const = 0;                                   
    virtual bool getIsInternetServer() const = 0;                               
    virtual void sendUDPPacket(const char* address, unsigned short port, void* data, int size) = 0;    
    virtual bool say(const std::string& text) = 0;                              
    virtual bool sayAll(const std::string& text) = 0;                           
    virtual bool sayTeam(int team, const std::string& text) = 0;                
    virtual bool say(const std::string& text, TargetChannel channel, ChannelMessageType type,
                     unsigned int, unsigned int) = 0;                           
    virtual void enqueueRadioMessage(EventNode* node) = 0;                      
    virtual bool addPersistenceConnection(HTTPRequest* request) = 0;            
    virtual bool removePersistenceConnection(HTTPRequest* request) = 0;         
    virtual void setCurrentPersistenceObject(IBase* object) = 0;                
    virtual IBase* getCurrentPersistenceObject() = 0;                           
     
    virtual AutoRecorder* getAutoRecorder() = 0;                                
    virtual io::NetServer* getNetServer() = 0;                                  
    virtual void onContentCheckEvent(int, const unsigned char*, const unsigned char*,
                                     const unsigned char*) = 0;                 
    virtual bool useContentChecking() = 0;                                      
    virtual bool isClientReady(int connectionId) = 0;                           
    virtual IPlayerUnlockInfo* getPlayerUnlockInfo() = 0;                         
    virtual bool isPythonValid() = 0;                                           
    virtual void setPythonValid(int, bool valid) = 0;                           
     
    virtual std::string getServerAddress() const = 0;                          
    virtual std::string getName() const = 0;                                   

protected:
    ~IGameServer() /* RECON: unverified */ {}
};

}  
}  

#endif  
