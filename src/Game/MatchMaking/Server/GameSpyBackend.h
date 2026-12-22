#line 1 "Game/MatchMaking/Server/GameSpyBackend.h"
 
 

#ifndef GAME_MATCHMAKING_SERVER_GAMESPYBACKEND_H
#define GAME_MATCHMAKING_SERVER_GAMESPYBACKEND_H

#include <string>

#include "MMBackend.h"
#include "MatchMakingServer.h"         

namespace dice {
namespace hfe {

 
 
class GameSpyBackend : public MMBackend
{
public:
    explicit GameSpyBackend(MatchMakingServer::Server* mmServer);
    virtual ~GameSpyBackend();

    virtual bool isInitialized() const;
    virtual const char* getName() const;
    virtual GameSpyCDKeyAuthenticator* getAuthenticator();          
    virtual void update();                                          
    virtual void shutdown();                                        

    void registerKeys();                                           

private:
    bool                       m_isInitialized;      
    MatchMakingServer::Server*  m_matchmakingSv;
    void*                       m_qr2;               
    int                        m_gameSpyPort;
    std::string                m_gameSpyIP;
    bool                       m_allowNATNegotiation;
    GameSpyCDKeyAuthenticator  m_cdkAuth;            
};

}  
}  

#endif  
