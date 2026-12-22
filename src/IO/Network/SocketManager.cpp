/* RECON: partial 33:4654 */ #line 1 "IO/Network/SocketManager.cpp"
 

#include "SocketManager.h"

 
 
#if defined(_WIN32)
#  include <winsock2.h>
#else
#  include <sys/select.h>
#  include <sys/time.h>
#  include <unistd.h>
#endif

#include <cstring>
#include <new>
#include "NetworkLayer/Socket/UDPSocket.h"

namespace {
#if defined(_WIN32)
typedef SOCKET NativeSocketHandle;
#else
typedef int NativeSocketHandle;
#endif
}  

namespace dice {
namespace hfe {
namespace io {

 
 
SocketManager* socketManager = 0;

 
 
 
SocketManager::SocketManager()
{
}

 
 
SocketManager::~SocketManager()
{
    close();  
}

 
 
 
bool SocketManager::init()                              
{
#if defined(_WIN32)
    WSADATA wsaData;
    if (::WSAStartup(MAKEWORD(1, 1), &wsaData) != 0)
        return false;
    if (LOBYTE(wsaData.wVersion) != 1 || HIBYTE(wsaData.wVersion) != 1)
    {
        ::WSACleanup();
        return false;
    }
#endif
    return true;
}

 
 
void SocketManager::close()
{
#if defined(_WIN32)
    ::WSACleanup();
#endif
}
bool SocketManager::isInitialized() { return true; }    
bool SocketManager::isLinkActive()  { return true; }    

 
 
 
ISocket* SocketManager::connect(const std::string& address, bool blocking)
/* RECON: different 33:39802 */ {
    UDPSocket* socket = new UDPSocket();
    ISocket::Address peer;
    std::memset(peer.sockaddr, 0, sizeof(peer.sockaddr));
    peer.length = 16;
    if (!address.empty() && UDPSocket::nameToAddress(address, &peer, 0) == 0
        && socket->connect(peer, blocking))
        return socket;

    delete socket;
    return 0;
}

 
 
ISocket* SocketManager::createSocket()
/* RECON: different 33:18640 */ {
    UDPSocket* socket = new UDPSocket();
    if (!socket->create(false))
    {
        delete socket;
        return 0;
    }
    return socket;
}

 
 
 
std::string SocketManager::getHostName()
/* RECON: different 33:17227 */ {
    char name[256];
    ::gethostname(name, sizeof(name));
    return std::string(name);
}

 
 
SocketManager* setSocketManager()
/* RECON: unverified 33:31027 */ {
    SocketManager* manager = new SocketManager();
    socketManager = manager;                         
    return manager;
}

 
 
void shutdownSocketManager()
/* RECON: unverified 33:12490 */ {
    if (socketManager)                               
    {
        socketManager->close();                      
        ::operator delete(socketManager);
        socketManager = 0;
    }
}

 
 
 
ISocket* SocketManager::listen(const std::string& addressAndPort, bool b)
/* RECON: different 33:57552 */ {
    UDPSocket* socket = new UDPSocket();                     

    if (!socket->listen(addressAndPort, b))                  
    {
        delete socket;                                       
        return 0;
    }
    return socket;
}

 
 
 
 
void SocketManager::sleep(std::vector<ISocket*>& sockets, float seconds)
/* RECON: different 33:26156 */ {
    struct timeval timeout;
    timeout.tv_sec  = (long)seconds;
     
    timeout.tv_usec = (long)((seconds - seconds) * 1000.0f);

    fd_set readfds;
    FD_ZERO(&readfds);                                   

#if !defined(_WIN64)
    int maxFd = 0;
#endif
    for (std::vector<ISocket*>::const_iterator i = sockets.begin(); i != sockets.end(); ++i)
    {
         
        UDPSocket* const s = static_cast<UDPSocket*>(*i);
        FD_SET(static_cast<NativeSocketHandle>(s->m_socket), &readfds);
#if !defined(_WIN64)
        if (s->m_socket > maxFd)
            maxFd = s->m_socket;
#endif
    }

     
#if defined(_WIN64)
    ::select(0, &readfds, 0, 0, &timeout);              
#else
    ::select(maxFd + 1, &readfds, 0, 0, &timeout);       
#endif
}

}  
}  
}  
