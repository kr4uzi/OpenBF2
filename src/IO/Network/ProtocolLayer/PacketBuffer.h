#line 1 "IO/Network/ProtocolLayer/PacketBuffer.h"
 

#ifndef IO_NETWORK_PROTOCOLLAYER_PACKETBUFFER_H       
#define IO_NETWORK_PROTOCOLLAYER_PACKETBUFFER_H

#include "Packet.h"

namespace dice {
namespace hfe {
namespace io {

class PacketBuffer
{
public:
     
    PacketBuffer();
    explicit PacketBuffer(unsigned int capacity);
    ~PacketBuffer();

    void    clear();
    Packet* getNewPacketPtr();
    bool    pushBack(dice::hfe::io::Packet& packet);
    bool    popFront();
    Packet* getFront();

public:
      unsigned int   m_count;
      unsigned int   m_tail;
      unsigned int   m_head;
      Packet*        m_packets;
      unsigned char* m_payload;
      unsigned int   m_capacity;
      unsigned int   m_mask;
};

}  
}  
}  

#endif  
