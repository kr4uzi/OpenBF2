#line 1 "IO/Network/NetworkLayer/Socket/UDPSocket.h"
 
 

#ifndef IO_NETWORK_NETWORKLAYER_SOCKET_UDPSOCKET_H    
#define IO_NETWORK_NETWORKLAYER_SOCKET_UDPSOCKET_H

#include <string>
#include <list>
#include <vector>
#include <stdint.h>

#include "ISocket.h"

 
struct sockaddr_in;

namespace dice {
namespace hfe {
namespace io {

class UDPSocket : public ISocket
{
public:
     
     
     
#if defined(_WIN64)
    typedef uintptr_t SocketHandle;
#else
    typedef int SocketHandle;
#endif

    UDPSocket();
    virtual ~UDPSocket();

     
    virtual void close();                                                
     
    virtual int  send(const unsigned char*, int);                        
    virtual int  receiveFrom(unsigned char*, int);                       
    virtual int  receive(unsigned char*, int);                           
    virtual bool setBroadcast(unsigned short);                           
    virtual void setPeerAddress(const Address&);                         
    virtual const Address& getPeerAddress() const;                       
    virtual unsigned int   getChallengeIp(const Address&) const;         
     
     
    virtual bool addressToString(const Address&, std::string*);          
    virtual bool getPacketInfo(PacketInfo*);                             
    virtual bool getBlockingMode() const;                                
    virtual bool setBlockingMode(bool);                                  

     
    bool listen(std::string addressAndPort, bool blocking);
    bool create(bool blocking);
    bool connect(const Address&, bool);
    void showError();

     
    static bool stringToNameAndPort(const std::string&, std::string*, unsigned short*);
    static bool stringToAddress(const std::string&, struct sockaddr_in*);
     
     
    static int nameToAddress(const std::string&, Address*, std::list<Address>*);
    static bool equalAddressAndPort(const Address*, const Address*);
    static bool equalAddress(const Address*, const Address*);
     
    static bool UDPaddressToString(const Address&, std::string*);
    float getPacketDropRatio() const;
    void  setPacketDropRatio(float);
    bool  getNonLocalInterfaceList(std::vector<Address>&);

public:
      SocketHandle m_socket;         
      Address      m_address;        
      bool         m_useOwnAddress;  
      Address      m_peerAddress;    
                                               
      bool         m_blocking;       
                                               
                                               
      float        m_float2C;        
      unsigned int m_packetsSent;     
                                               
};

}  
}  
}  

#endif  
