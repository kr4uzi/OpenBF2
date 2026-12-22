/* RECON: partial 33:974 */ #line 1 "Game/GameServer/VoipServerInternal.cpp"
 
 
 
 

#include "VoipServerInternal.h"

#include "../../Core/System.h"

namespace dice {
namespace hfe {

VoipServerInternalHookThread::VoipServerInternalHookThread()
    : Thread()
    , m_state(0)
    , m_mutex(0)
    , m_stopFlag(false)
    , m_server(0)
{
}

VoipServerInternalHookThread::~VoipServerInternalHookThread()
{
}

void VoipServerInternalHookThread::init(BF2VoipServer::CBF2VoipServer* server, Mutex* mutex)
{
    m_server = server;
    m_mutex = mutex;
}

void VoipServerInternalHookThread::requestStop()
/* RECON: unverified */ {
    m_stopFlag = true;
}

 
 
void VoipServerInternalHookThread::run()
/* RECON: different 33:43210 */ {
    m_mutex->lock();
    if (!m_stopFlag)
    {
        bool keepGoing;
        do
        {
            m_server->Update();
            m_state = 1;
            m_mutex->unlock();
            g_system->sleep(10);
            m_mutex->lock();
            keepGoing = (m_stopFlag == 0);
            m_state = 2;
        }
        while (keepGoing);
    }
    m_mutex->unlock();
}

VoipServerInternal::VoipServerInternal()
    : m_facade()
    , m_hookThread()
    , m_server()
    , m_mutex()
/* RECON: different 33:18662 33:67545 */ {
}

VoipServerInternal::~VoipServerInternal()
/* RECON: different 33:51683 33:57317 */ {
}

 
 
void VoipServerInternal::Start(const std::string& password, unsigned int port)
/* RECON: different 33:37074 */ {
    m_server.Initialize(false);
    int instanceId = -1;
    m_server.CreateInstance(port, password, instanceId);
    m_hookThread.init(&m_server, &m_mutex);
    m_hookThread.start(0, Thread::Priority_AboveNormal);
}

void VoipServerInternal::Stop()
/* RECON: different 33:58604 */ {
    m_mutex.lock();
    m_hookThread.requestStop();
    m_mutex.unlock();
    m_hookThread.stop();
    m_server.Shutdown();
}

}  
}  
