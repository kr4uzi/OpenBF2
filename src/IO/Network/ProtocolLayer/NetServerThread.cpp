/* RECON: partial 33:4631 */ #line 1 "IO/Network/ProtocolLayer/NetServerThread.cpp"
 
#include <iostream>
#include "NetServerThread.h"

#include "NetServer.h"
#include "../../../Core/Debug.h"
#include "../SocketManager.h"                 
#include "../NetworkLayer/Socket/UDPSocket.h"    
                                               
                                               

#include <vector>

namespace dice {
namespace hfe {
namespace io {

class ScopedLock
{
public:
    explicit ScopedLock(Mutex* mutex) : m_mutex(mutex) /* RECON: unverified */ { m_mutex->lock(); }
    ~ScopedLock() /* RECON: unverified */ { m_mutex->unlock(); }

private:
    Mutex* m_mutex;

    ScopedLock(const ScopedLock&);
    ScopedLock& operator=(const ScopedLock&);
};


NetServerThread::NetServerThread(NetServer* server)
    : m_netServer(server)                                
{
}

 
NetServerThread::~NetServerThread()
{
}

 
 
 
 
 
void NetServerThread::run()
{
     
    std::vector<ISocket*> sockets;
    sockets.push_back(reinterpret_cast<ISocket*&>(m_netServer->m_listenSocket));

    for (;;)
    {
        {
            ScopedLock lock(&m_netServer->m_stopMutex);
            if (m_netServer->m_stopRequested)
                break;
        }

        socketManager->sleep(sockets, 3.0f);

        m_netServer->m_mutex.lock();

        int connectionId;
        m_netServer->_updateConnections(&connectionId);

        int result;
        do
        {
            result = m_netServer->_update(&connectionId);
        }
        while (result != PResult_8 && result != PResult_14);
        BF_ASSERT(result == PResult_8);  // [CHOSEN, not recovered] assertion condition is guessed

        const bool leaving = m_netServer->m_shuttingDown;
        m_netServer->m_mutex.unlock();

        if (leaving)
            break;
    }
}

}  
}  
}  
