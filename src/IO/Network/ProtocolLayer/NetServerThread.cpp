/* RECON: partial 33:4631 */ #line 1 "IO/Network/ProtocolLayer/NetServerThread.cpp"
 
#include <iostream>
#include "NetServerThread.h"

#include "NetServer.h"
#include "../SocketManager.h"                 
#include "../NetworkLayer/Socket/UDPSocket.h"    
                                               
                                               

#include <vector>

namespace dice {
namespace hfe {
namespace io {

 
NetServerThread::NetServerThread(NetServer* server)
    : m_netServer(server)                                
{
}

 
NetServerThread::~NetServerThread()
{
}

 
 
 
 
 
void NetServerThread::run()
/* RECON: different 33:37139 */ {
     
    std::vector<ISocket*> sockets;
    sockets.push_back(m_netServer->m_listenSocket);      

    for (;;)
    {
        m_netServer->m_stopMutex.lock();                  
        if (m_netServer->m_stopRequested)                      
            break;                                       
        m_netServer->m_stopMutex.unlock();

        socketManager->sleep(sockets, 4.0f);             

        m_netServer->m_mutex.lock();                     

        int status = 0;                                  
        m_netServer->_updateConnections(&status);

        int result;
        do
        {
            result = m_netServer->_update(&status);
        }
        while (result != 8 && result != 14);             

        const bool leaving = m_netServer->m_shuttingDown;     
        m_netServer->m_mutex.unlock();

        if (leaving)
            return;                                      
    }

     
     
     
    m_netServer->m_stopMutex.unlock();
}

}  
}  
}  
