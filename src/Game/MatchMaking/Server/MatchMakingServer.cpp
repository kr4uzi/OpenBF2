/* RECON: partial 33:732 */ #line 1 "Game/MatchMaking/Server/MatchMakingServer.cpp"
 
#include <iostream>
#include "MatchMakingServer.h"

#include <cstdio>
#include <cstdlib>

#include "../../../Core/StringUtil.h"         

extern "C" {
#include "../../../External/GameSpy/gcdkey/gcdkeys.h"    
}

#include "MMBackend.h"
#include "GameSpyBackend.h"
#include "ServerQueryCache.h"       
#include "../../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {

namespace gamespy {
const char* const g_gameName = "battlefield2";    
int g_gameID      = 1059;    
int g_XPackGameID = 1256;    
                             
}  

 
 
 
 
static AuthResult mapGcdResult(int authenticated, char* errmsg)
/* RECON: unverified */ {
    if (authenticated)
        return AR_AUTHORIZED;
    if (errmsg && *errmsg)
        return (compareIgnoreCase(errmsg,
                    "Your CD Key is disabled. Contact customer service.") == 0)
               ? AR_KEY_DISABLED : AR_KEY_REJECTED;
    return AR_NO_AUTH;
}

 
Authenticator::~Authenticator() {}

 
void auth_cb_(int  , int localId, int authenticated, char* errmsg, void* instance)
/* RECON: different 33:12821 */ {
    GameSpyCDKeyAuthenticator* a = static_cast<GameSpyCDKeyAuthenticator*>(instance);
    a->m_statusCallback(localId, mapGcdResult(authenticated, errmsg), a->m_gameServer);
}

 
 
 
 
 
 
void refresh_cb_(int  , int localId, int authenticated, char* errmsg, void* instance)
/* RECON: different 33:41303 */ {
    GameSpyCDKeyAuthenticator* a = static_cast<GameSpyCDKeyAuthenticator*>(instance);
    a->m_statusCallback(localId, mapGcdResult(authenticated, errmsg), a->m_gameServer);
}

 
GameSpyCDKeyAuthenticator::GameSpyCDKeyAuthenticator(bool internetServer)
    : m_statusCallback(0)
    , m_gameServer(0)
    , m_internetServer(internetServer)
{
}

 
 
GameSpyCDKeyAuthenticator::~GameSpyCDKeyAuthenticator()
{
}

const char* GameSpyCDKeyAuthenticator::getChallengeString()
/* RECON: different 33:60924 */ {
    static const char alphabet[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:,;!#$%&/()=+-^";
    static char challenge[9] = {};
    if (!challenge[0])
    {
        for (unsigned int i = 0; i < 8; ++i)
            challenge[i] = alphabet[bf2crt::rand() % (sizeof(alphabet) - 1)];
        challenge[8] = 0;
    }
    return challenge;
}

 
 
void GameSpyCDKeyAuthenticator::setStatusCallback(AuthStatusCallback callback, void* context)
{
    m_statusCallback = callback;
    m_gameServer = context;
}

 
 
unsigned int GameSpyCDKeyAuthenticator::connectPlayer(int gameId, int localId, unsigned int userIp,
                                                      const char* challenge, const char* response)
/* RECON: different 33:60959 */ {
    if (m_internetServer)
        gcd_authenticate_user(gameId, localId, userIp, challenge, response,
                              &auth_cb_, &refresh_cb_, this);
    else
        m_statusCallback(localId, AR_AUTHORIZED, m_gameServer);    
    return 0;    
}

void GameSpyCDKeyAuthenticator::disconnectPlayer(int gameId, int localId)
/* RECON: different 33:56879 */ {
    if (m_internetServer)
        gcd_disconnect_user(gameId, localId);    
}

void GameSpyCDKeyAuthenticator::update()
{
    if (m_internetServer)
        gcd_think();    
}

 
MatchMakingServer::MatchMakingServer(GameServer* gameServer)
/* RECON: different 33:31934 33:48756 */ {
    m_server = new Server;
    m_server->gameServer            = gameServer;
    m_server->authenticator         = 0;
     
    m_server->internetServer        = false;
    m_server->queryCacheUpdateCount = 30;      
    m_server->updateCount           = 0;
}

 
 
 
 
MatchMakingServer::~MatchMakingServer()
/* RECON: different 33:18329 33:64172 */ {
    if (m_server)
    {
        shutdownServices();    
        delete m_server;
    }
}

 
 
bool MatchMakingServer::initializeServices(bool internetServer)
/* RECON: different 33:28591 */ {
     
    if (!m_server->backends.empty())
        return false;
    m_server->internetServer = internetServer;
    if (!serverQueryCache)
        serverQueryCache = new ServerQueryCache();    
    GameSpyBackend* backend = new GameSpyBackend(m_server);
    addBackend(backend, m_server);
    return !m_server->backends.empty();
}

 
bool MatchMakingServer::shutdownServices()
/* RECON: different 33:61672 */ {
    for (std::list<MMBackend*>::iterator it = m_server->backends.begin();
         it != m_server->backends.end(); ++it)
        delete *it;
    m_server->backends.clear();
    return true;
}

void MatchMakingServer::update()
{
    if (++m_server->updateCount == m_server->queryCacheUpdateCount)
    {
        m_server->updateCount = 0;
        serverQueryCache->update();
    }
    for (std::list<MMBackend*>::iterator it = m_server->backends.begin();
         it != m_server->backends.end(); ++it)
        (*it)->update();
}

GameSpyCDKeyAuthenticator* MatchMakingServer::getAuthenticator() const
{
    return m_server->authenticator;
}

 
 
void addBackend(MMBackend* backend, MatchMakingServer::Server* mmSv)
/* RECON: unverified */ {
    if (backend && backend->isInitialized())
    {
        mmSv->backends.push_back(backend);
        mmSv->authenticator = backend->getAuthenticator();
    }
    else
    {
        delete backend;
    }
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:738 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
