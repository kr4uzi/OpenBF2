#line 1 "IO/Network/ProtocolLayer/PacketQueue.h"
 
 

#ifndef IO_NETWORK_PROTOCOLLAYER_PACKETQUEUE_H        
#define IO_NETWORK_PROTOCOLLAYER_PACKETQUEUE_H

#include "Packet.h"

namespace dice {
namespace hfe {
namespace io {

class PacketQueue
{
public:
     
    PacketQueue();
    explicit PacketQueue(unsigned int capacity);
    ~PacketQueue();

    void    clear();
    bool    insert(dice::hfe::io::Packet& packet);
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
      bool           m_byte1C;      
};

}  
}  
}  

#endif  
