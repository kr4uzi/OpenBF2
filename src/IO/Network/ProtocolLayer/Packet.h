/* RECON: partial */ #line 1 "IO/Network/ProtocolLayer/Packet.h"
 

#ifndef IO_NETWORK_PROTOCOLLAYER_PACKET_H             
#define IO_NETWORK_PROTOCOLLAYER_PACKET_H

namespace dice {
namespace hfe {
namespace io {

 
struct Packet
{
    Packet() : pvoid14(0) /* RECON: unverified */ {}

    unsigned int size;                        
    unsigned int currBytePositionBitStream;   
    unsigned int dword8;                      
    unsigned int connectionEventType;         
    unsigned int dword10;                     
    const void*  pvoid14;                     
};

 
const unsigned int kPacketPayloadSize = 1472;         

}  
}  
}  

#endif  
