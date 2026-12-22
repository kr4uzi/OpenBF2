#line 1 "IO/Network/NetworkLayer/Socket/ISocket.h"
 
 

#ifndef IO_NETWORK_NETWORKLAYER_SOCKET_ISOCKET_H      
#define IO_NETWORK_NETWORKLAYER_SOCKET_ISOCKET_H

#include <string>

namespace dice {
namespace hfe {
namespace io {

class ISocket
{
public:
     
    struct Address
    {
        unsigned char sockaddr[16];       
        unsigned char length;             
    };

     
    struct PacketInfo
    {
        unsigned int value00;  
        unsigned int value04;  
        unsigned int value08;  
        unsigned int value0C;  
        unsigned int value10;  
    };

    virtual ~ISocket() {}                                                      

    virtual void close()                                                 = 0;  
    virtual int  send(const unsigned char* data, int size)               = 0;  
    virtual int  receiveFrom(unsigned char* buffer, int size)            = 0;  
    virtual int  receive(unsigned char* buffer, int size)                = 0;  
    virtual bool setBroadcast(unsigned short)                            = 0;  
    virtual void setPeerAddress(const Address&)                          = 0;  
    virtual const Address& getPeerAddress() const                        = 0;  
    virtual unsigned int   getChallengeIp(const Address&) const          = 0;  
     
    virtual bool addressToString(const Address&, std::string*)           = 0;  
     
    virtual bool getPacketInfo(PacketInfo*)                              = 0;  
    virtual bool getBlockingMode() const                                 = 0;  
    virtual bool setBlockingMode(bool)                                   = 0;  
};

}  
}  
}  

#endif  
