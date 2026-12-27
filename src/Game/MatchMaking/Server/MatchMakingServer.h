/* RECON: partial */ #line 1 "Game/MatchMaking/Server/MatchMakingServer.h"
 
 

#ifndef GAME_GAMESERVER_MATCHMAKINGSERVER_H      
#define GAME_GAMESERVER_MATCHMAKINGSERVER_H

#include <list>

namespace dice {
namespace hfe {

class GameServer;
class MMBackend;

 
 
namespace gamespy {
extern int g_gameID;         
extern int g_XPackGameID;    
extern const char* const g_gameName;    
}  

 
 
 
 

#ifndef ENUMDEF_AuthResult
#define ENUMDEF_AuthResult
enum AuthResult
{
    AR_AUTHORIZED   = 0,    
    AR_FAILURE_19   = 1,    
    AR_KEY_REJECTED = 2,    
    AR_NO_AUTH      = 3,    
    AR_KEY_DISABLED = 4     
};
#endif


 
typedef void (*AuthStatusCallback)(int localId, AuthResult result, void* context);

 
class Authenticator
{
public:
     
    virtual ~Authenticator() = 0;
    virtual void setStatusCallback(AuthStatusCallback callback, void* context) = 0;
    virtual const char* getChallengeString() = 0;
    virtual unsigned int connectPlayer(int gameId, int localId, unsigned int userIp,
                                      const char* challenge, const char* response) = 0;
    virtual void disconnectPlayer(int gameId, int localId) = 0;
    virtual void update() = 0;
};

 
 
class GameSpyCDKeyAuthenticator : public Authenticator
{
public:
    explicit GameSpyCDKeyAuthenticator(bool internetServer);
    virtual ~GameSpyCDKeyAuthenticator();                                     

    virtual void setStatusCallback(AuthStatusCallback callback, void* context);   
    virtual const char* getChallengeString();                                
     
     
     
    virtual unsigned int connectPlayer(int gameId, int localId, unsigned int userIp,
                                       const char* challenge, const char* response);   
    virtual void disconnectPlayer(int gameId, int localId);                  
    virtual void update();                                                    

     
      AuthStatusCallback m_statusCallback;    
      void*              m_gameServer;         
      bool               m_internetServer;    
};

 
 
class MatchMakingServer
{
public:
    explicit MatchMakingServer(GameServer* gameServer);
    ~MatchMakingServer();                                  
    bool initializeServices(bool internetServer);          
    bool shutdownServices();                               
    GameSpyCDKeyAuthenticator* getAuthenticator() const;
    void update();                                         

     
    struct Server
    {
        explicit Server(GameServer* server)
            : gameServer(server)
            , authenticator(0)
            , internetServer(false)
            , queryCacheUpdateCount(30)
            , updateCount(0)
        /* RECON: unverified */ {
        }

          GameServer*                gameServer;
          GameSpyCDKeyAuthenticator* authenticator;    
        std::list<MMBackend*>      backends;         
          bool                       internetServer;
          int                        queryCacheUpdateCount;    
          int                        updateCount;              
    };

private:
      Server* m_server;
};

 
void addBackend(MMBackend* backend, MatchMakingServer::Server* mmSv);

}  
}  

#endif  
