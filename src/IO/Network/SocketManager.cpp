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
ISocket* SocketManager::listen(const std::string& addressAndPort, bool b)
{
    UDPSocket* socket = new UDPSocket();                     

    if (socket->listen(addressAndPort, b))
        return socket;

    delete socket;
    return 0;
}
static inline bool connectSocket(UDPSocket* socket, const std::string& address, bool blocking)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    ISocket::Address peer;
    std::memset(&peer, 0, sizeof(peer));
    peer.length = 16;
    bool result;
    if (address.empty() || UDPSocket::nameToAddress(address, &peer, 0) != 0)
        result = false;
    else
        result = socket->connect(peer, blocking);
    return result;
}

ISocket* SocketManager::connect(const std::string& address, bool blocking)
/* RECON: different 33:39802 */ {
    UDPSocket* socket = new UDPSocket();
    if (connectSocket(socket, address, blocking))
        return socket;

    delete socket;
    return 0;
}

 
 
static int stub_6(int*) /* RECON: stub 33:39802 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
ISocket* SocketManager::createSocket()
{
    UDPSocket* socket = new UDPSocket();
    if (!socket->create(false))
    {
        delete socket;
        return 0;
    }
    return socket;
}

 
 
std::string SocketManager::getHostName()
{
    char name[256];
    ::gethostname(name, 256);
    return std::string(name);
}

 
 
 
bool SocketManager::isInitialized() { return true; }    

 
 
bool SocketManager::isLinkActive()  { return true; }    

 
 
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

 
 
 
 
void SocketManager::sleep(std::vector<ISocket*>& sockets, float seconds)
{
#if !defined(_WIN64)
    int maxFd = 0;
#endif
    struct timeval timeout;
    timeout.tv_sec  = (long)seconds;
     
    timeout.tv_usec = (long)((seconds - (unsigned int)seconds) * 1000.0f);

    fd_set readfds;
    FD_ZERO(&readfds);                                   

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
