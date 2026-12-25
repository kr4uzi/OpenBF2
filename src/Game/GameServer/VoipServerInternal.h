/* RECON: partial */ #line 1 "Game/GameServer/VoipServerInternal.h"
 
 
 
 
 
 
 
 

#ifndef GAME_GAMESERVER_VOIPSERVERINTERNAL_H    
#define GAME_GAMESERVER_VOIPSERVERINTERNAL_H

#include <string>

#include "../../Core/Mutex.h"
#include "../../Core/Thread.h"
#include "../../VoipServer/VoipServerApi.h"

namespace dice {
namespace hfe {

 
class VoipServerInternalHookThread : public Thread
{
public:
    VoipServerInternalHookThread();
    virtual ~VoipServerInternalHookThread();

     
    void init(BF2VoipServer::CBF2VoipServer* server, Mutex* mutex);

     
    void requestStop() /* RECON: unverified */ { m_stopFlag = true; }

    virtual void run();

private:
    unsigned int m_state;                         
    Mutex* m_mutex;                               
    bool m_stopFlag;                              
    BF2VoipServer::CBF2VoipServer* m_server;      
};

 
class VoipServerInternal : public BF2VoipServer::CBF2VoipServer
{
public:
    VoipServerInternal();
    ~VoipServerInternal();

     
    void Start(const std::string& password, unsigned int port);

     
    void Stop();

private:
    VoipServerInternalHookThread m_hookThread;    
    BF2VoipServer::CBF2VoipServer m_server;       
    Mutex m_mutex;                                
};

}  
}  

#endif  
