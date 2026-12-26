/* RECON: partial 33:4655 */ #line 1 "IO/Network/NetworkLayer/Socket/UDPSocket.cpp"
 
 

#include "UDPSocket.h"
#include "../../../../Core/Debug.h"
#include "../../../../Math/EventValueArithmetic.h"

#if defined(_WIN32)
#  include <winsock2.h>
#  include <ws2tcpip.h>
#else
#  include <sys/types.h>
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <arpa/inet.h>
#  include <netdb.h>        
#  include <unistd.h>
#  include <fcntl.h>
#  include <errno.h>
#endif

#include <cstdio>         
#include <cstring>
#include <cstdlib>

namespace {

#if defined(_WIN32)
typedef SOCKET NativeSocket;
#else
typedef int NativeSocket;
#endif

 
inline void closeSocketHandle(dice::hfe::io::UDPSocket::SocketHandle handle)
/* RECON: unverified */ {
#if defined(_WIN32)
    ::closesocket(static_cast<SOCKET>(handle));
#else
    ::close(handle);
#endif
}




}  

namespace dice {
namespace hfe {
namespace io {

 
 

 
 
 
UDPSocket::UDPSocket()
    : m_socket(-1)                                       
    , m_useOwnAddress(false)                             
    , m_blocking(false)                                  
    , m_float2C(100.0f)                                  
    , m_packetsSent(0)                                   
/* RECON: different 33:18006 33:48839 */ {
     
    for (int i = 0; i < 16; ++i)
    {
        m_address.sockaddr[i]     = 0;                   
        m_peerAddress.sockaddr[i] = 0;                   
    }
    m_address.length     = 0x10;                         
    m_peerAddress.length = 0x10;                         
}

 
 
UDPSocket::~UDPSocket()
{
    close();
}

 
 
void UDPSocket::close()
{
    if (m_socket != -1)
    {
        closeSocketHandle(m_socket);                     
        m_socket = -1;
    }
}

 
 
 
bool UDPSocket::setBroadcast(unsigned short port)
/* RECON: different 33:58815 */ {
    int option = port != 0;
    m_useOwnAddress = port != 0;
    if (::setsockopt(static_cast<NativeSocket>(m_socket), SOL_SOCKET, SO_BROADCAST,
                     reinterpret_cast<const char*>(&option), 1) != 0)
    {
        m_useOwnAddress = false;
        return false;
    }
    if (m_useOwnAddress)
    {
        struct sockaddr_in address;
        std::memset(&address, 0, sizeof(address));
        address.sin_addr.s_addr = htonl(INADDR_BROADCAST);    
        address.sin_family = AF_INET;
        address.sin_port = htons(port);    
        std::memcpy(m_address.sockaddr, &address, 16);
    }
    return true;
}

 
 
void UDPSocket::showError()
/* RECON: different 33:48345 */ {
#if defined(_WIN32)
    ::WSASetLastError(0);                                
#else
    errno = 0;
#endif
}

 
 
 
 
 
int UDPSocket::send(const unsigned char* buffer, int size)
{
     
    const ISocket::Address& to = m_useOwnAddress ? m_address : m_peerAddress;

    if (::sendto(static_cast<NativeSocket>(m_socket),
                 reinterpret_cast<const char*>(buffer), size, 0,
                 reinterpret_cast<const struct sockaddr*>(to.sockaddr), 16) == -1)
    {
        showError();
        return 0;
    }

    ++m_packetsSent;                                     
    return 1;                                            
}

static int stub_7(int*) /* RECON: stub 33:56715 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }  
int UDPSocket::receiveFrom(unsigned char* buffer, int size)
{
#if defined(_WIN32)
    int addrLen = 16;
#else
    socklen_t addrLen = 16;
#endif
     
    const int result = ::recvfrom(static_cast<NativeSocket>(m_socket),
                                  reinterpret_cast<char*>(buffer), size, 0,
                                  reinterpret_cast<struct sockaddr*>(m_peerAddress.sockaddr),
                                  &addrLen);
    if (result == -1)
    {
        showError();
        return 0;                                        
    }
    return result;
}

 
int UDPSocket::receive(unsigned char* buffer, int size)
{
    const int result = ::recv(static_cast<NativeSocket>(m_socket),
                              reinterpret_cast<char*>(buffer), size, 0);
    if (result == -1)
    {
        showError();
        return 0;                                        
    }
    return result;
}

 
 
 
bool UDPSocket::getBlockingMode() const
{
    return m_blocking;                                   
}

 
bool UDPSocket::setBlockingMode(bool blocking)
/* RECON: different 33:53880 */ {
#if defined(_WIN32)
     
     
    u_long nonBlocking = blocking ? 0u : 1u;
    if (::ioctlsocket(static_cast<SOCKET>(m_socket), FIONBIO, &nonBlocking) != 0)
        return false;
#else
    const int flags  = ::fcntl(m_socket, F_GETFL, 0);
    const int wanted = blocking ? (flags & ~O_NONBLOCK)  
                                : (flags |  O_NONBLOCK);
    if (::fcntl(m_socket, F_SETFL, wanted) != 0)
        return false;
#endif
    m_blocking = blocking;                               
    return true;
}

 
bool UDPSocket::stringToNameAndPort(const std::string& s, std::string* name, unsigned short* port)
/* RECON: different 33:14335 */ {
    *port = 0;                                           

    const std::string::size_type colon = s.rfind(':');   
    if (colon != std::string::npos)
    {
        *port = (unsigned short)atoi(s.substr(colon + 1).c_str());
        *name = s.substr(0, colon);
    }
    else
    {
        *name = s;                                       
    }
    return true;
}

 
bool UDPSocket::stringToAddress(const std::string& s, struct sockaddr_in* addr)
{
    std::string name;
    unsigned short port;
    memset(addr, 0, 16);                                 

    stringToNameAndPort(s, &name, &port);

    if (name.length())
        addr->sin_addr.s_addr = ::inet_addr(name.c_str());
    else
        addr->sin_addr.s_addr = 0;
    addr->sin_family = AF_INET;                          
    addr->sin_port   = htons(port);                      
    return true;
}

 
 
int UDPSocket::nameToAddress(const std::string& addressAndPort, Address* out,
                             std::list<Address>* extraAddresses)
/* RECON: different 33:22756 */ {
     
     
    Address extra;
    std::memset(extra.sockaddr, 0, sizeof(extra.sockaddr));
    extra.length = 16;

    std::string    name;
    unsigned short port = 0;
    stringToNameAndPort(addressAndPort, &name, &port);

    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;                           

     
    unsigned long ip = INADDR_NONE;                      
    if (name != "")
        ip = ::inet_addr(name.c_str());

    if (ip != INADDR_NONE)
    {
        if (name.length() > 15u)                         
            return 2;

        addr.sin_port        = htons(port);              
        addr.sin_addr.s_addr = static_cast<unsigned int>(ip);
        std::memcpy(out->sockaddr, &addr, 16);           
        return 0;
    }

     
    if (name == "")
    {
        char host[256];
        host[0] = '\0';
        std::memset(host + 1, 0, sizeof(host) - 1);      
        if (::gethostname(host, sizeof(host)) == 0)
            name.assign(host, std::strlen(host));
    }

    struct hostent* const he = ::gethostbyname(name.c_str());
    if (!he)
    {
        std::memset(out->sockaddr, 0, 16);               
        return 1;
    }

    for (int i = 0; i < he->h_length / 4; ++i)           
    {
        unsigned int hostIp;
        std::memcpy(&hostIp, he->h_addr_list[i], sizeof(hostIp));

        addr.sin_addr.s_addr = hostIp;
        addr.sin_port        = htons(port);

        if (i)
        {
             
             
             
            std::memcpy(extra.sockaddr, &addr, 16);
            extraAddresses->push_back(extra);
        }
        else
        {
            std::memcpy(out->sockaddr, &addr, 16);
            if (!extraAddresses)                         
                break;
        }
    }
    return 0;
}

 
 
bool UDPSocket::equalAddressAndPort(const Address* a, const Address* b)
{
    const struct sockaddr_in* const sa = reinterpret_cast<const struct sockaddr_in*>(a->sockaddr);
    const struct sockaddr_in* const sb = reinterpret_cast<const struct sockaddr_in*>(b->sockaddr);

    if (sa->sin_addr.s_addr == sb->sin_addr.s_addr)
    {
        if (sa->sin_port == sb->sin_port)
            return true;
    }
    return false;
}

 
 
bool UDPSocket::equalAddress(const Address* a, const Address* b)
{
    const struct sockaddr_in* const sa = reinterpret_cast<const struct sockaddr_in*>(a->sockaddr);
    const struct sockaddr_in* const sb = reinterpret_cast<const struct sockaddr_in*>(b->sockaddr);
    return sa->sin_addr.s_addr == sb->sin_addr.s_addr;    
}

 
 
bool UDPSocket::UDPaddressToString(const Address& address, std::string* out)
/* RECON: different 33:12018 */ {
    char s[32];
    std::memset(s, 0, sizeof(s));

    const struct sockaddr_in* const sa =
        reinterpret_cast<const struct sockaddr_in*>(address.sockaddr);
    const unsigned int   ip   = static_cast<unsigned int>(sa->sin_addr.s_addr);
    const unsigned short port = sa->sin_port;

    std::sprintf(s, "%d.%d.%d.%d:%d",
                 (int)( ip        & 0xFFu),
                 (int)((ip >>  8) & 0xFFu),
                 (int)((ip >> 16) & 0xFFu),
                 (int)((ip >> 24) & 0xFFu),
                 (int)(unsigned short)((port >> 8) | (port << 8)));    

    out->assign(s, std::strlen(s));
    return true;                                         
}

 
 
void UDPSocket::setPeerAddress(const Address& address)
/* RECON: different 33:54291 */ {
    m_peerAddress.length = address.length;               
    if (m_peerAddress.length > 16u)
        m_peerAddress.length = 16;

    const unsigned int count = m_peerAddress.length;
    for (unsigned int i = 0; i < count; ++i)
        m_peerAddress.sockaddr[i] = address.sockaddr[i];    

    m_useOwnAddress = false;                             
}

 
 
 
 
 
 
unsigned int UDPSocket::getChallengeIp(const Address& address) const
{
    const struct sockaddr_in* const sa =
        reinterpret_cast<const struct sockaddr_in*>(address.sockaddr);
    return static_cast<unsigned int>(sa->sin_addr.s_addr);
}

 
 
 
const ISocket::Address& UDPSocket::getPeerAddress() const
{
    return m_peerAddress;
}

 
 
 
bool UDPSocket::addressToString(const Address& address, std::string* out)
{
    return UDPaddressToString(address, out);
}

 
 
 
 
 
static int stub_21(int*) /* RECON: stub 33:21774 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_21(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_21(a); } return x+y+z; }  
bool UDPSocket::listen(std::string addressAndPort, bool blocking)
{
    m_socket = 0;                                        

    struct sockaddr_in addr;
    stringToAddress(addressAndPort, &addr);

    m_socket = static_cast<SocketHandle>(::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
    if (m_socket == -1)
        return false;                                    

     
    if (addr.sin_port != 0)
    {
        int optval = 1;
        if (::setsockopt(static_cast<NativeSocket>(m_socket), SOL_SOCKET, SO_REUSEADDR,
                         reinterpret_cast<const char*>(&optval), sizeof(optval)) == -1)
        {
            closeSocketHandle(m_socket);                 
            return false;
        }
    }

    if (::bind(static_cast<NativeSocket>(m_socket),
               reinterpret_cast<const struct sockaddr*>(&addr), 16) != 0)
    {
#if defined(__APPLE__)
         
         
        if (std::getenv("BF2_HOST_TRACE"))
            std::fprintf(stderr, "[host] UDPSocket::listen bind %s failed errno %d\n", addressAndPort.c_str(), errno);
#endif
        closeSocketHandle(m_socket);
        return false;
    }

    if (!setBlockingMode(blocking))                      
    {
        closeSocketHandle(m_socket);
        return false;
    }
    return true;
}

 
 
 
bool UDPSocket::create(bool blocking)
{
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = 0;                                 
    addr.sin_addr.s_addr = INADDR_ANY;

    memcpy(m_peerAddress.sockaddr, &addr, 16);           

    m_socket = static_cast<SocketHandle>(::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
    if (m_socket == -1)
    {
#if defined(_WIN32)
         
        if (::WSAGetLastError() == WSAEMFILE)
            Debug(DebugTypeError, "IO/Network/NetworkLayer/Socket/UDPSocket.cpp", 213, "")
                << "out of socket descs";
#endif
        return false;
    }

    if (::bind(static_cast<NativeSocket>(m_socket),
               reinterpret_cast<const struct sockaddr*>(&addr), 16) == -1)
    {
        closeSocketHandle(m_socket);                     
        return false;
    }

    if (!setBlockingMode(blocking))
    {
        closeSocketHandle(m_socket);
        return false;
    }
    return true;
}

 
 
static int stub_23(int*) /* RECON: stub 33:53880 */ { int a[40]; a[0] = 0; a[1] = 0; stub_23(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_23(a); } return x+y+z; }  
bool UDPSocket::connect(const Address& address, bool)
{
    const bool result = create(false);
    std::memcpy(m_peerAddress.sockaddr, address.sockaddr, 16);
    return result;
}

 
 
 
bool UDPSocket::getPacketInfo(PacketInfo* info)
{
    info->value04 = 1448;
    info->value00 = 1;
    info->value08 = 1064;
#if defined(_WIN32)
    info->value10 = 1;
    info->value0C = 28;
#endif
    return true;
}

 
 
float UDPSocket::getPacketDropRatio() const
{
#if defined(_WIN32)
    return 1.0f - m_float2C * 0.01f;
#else
    return 1.0f - m_float2C / 100.0f;
#endif
}

 
 
void UDPSocket::setPacketDropRatio(float ratio)
/* RECON: different 33:16695 */ {
#if DEDICATED && !defined(_MSC_VER)
    m_float2C = event_arithmetic::packetAcceptance(ratio);
#else
    if (ratio > 1.0f)
        ratio = 1.0f;
    else if (ratio < 0.0f)
        ratio = 0.0f;
    m_float2C = (1.0f - ratio) * 100.0f;
#endif
}
static int stub_27(int*) /* RECON: stub 33:16695 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_27(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_27(a); } return x+y+z; }
#if !defined(_WIN32)
bool UDPSocket::getNonLocalInterfaceList(std::vector<Address>& addresses)
{
    Debug(DebugTypeError, "IO/Network/NetworkLayer/Socket/UDPSocket.cpp", 623, "")
        << "getNonLocalInterfaceList";
    return addresses.size() != 0;
}
#endif

}  
}  
}  
