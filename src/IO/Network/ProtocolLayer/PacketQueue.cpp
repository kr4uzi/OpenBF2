/* RECON: partial 33:4640 */ #line 1 "IO/Network/ProtocolLayer/PacketQueue.cpp"
 

#include "PacketQueue.h"

#include "../../../Core/Debug.h"
#include "../../../Core/StringUtil.h"         

#include <cstring>                            

namespace dice {
namespace hfe {
namespace io {

 
 
PacketQueue::PacketQueue()
/* RECON: unverified */ {
    m_byte1C = false;                                    

    PacketQueue temp(0x40);                              
    (void)temp;
}

 
 
PacketQueue::PacketQueue(unsigned int capacity)
    : m_count(0)                                         
    , m_tail(0)                                          
    , m_head(0)                                          
    , m_packets(0)                                       
    , m_payload(0)                                       
    , m_capacity(0)                                      
    , m_mask(0)                                          
    , m_byte1C(false)                                    
/* RECON: different 33:15832 33:55743 */ {
    m_packets = new Packet[capacity];                    
    for (unsigned int i = 0; i < capacity; ++i)
        m_packets[i].pvoid14 = 0;                        

    if (!m_packets)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/PacketQueue.cpp", 34)
            << formatString("Failed to allocate memory for PacketQueue");
        return;
    }

    m_capacity = capacity;                               
    m_mask     = capacity - 1;                           

    m_payload = new unsigned char[kPacketPayloadSize * capacity];
    if (!m_payload)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/PacketQueue.cpp", 48)
            << formatString("Failed to allocate memory for PacketQueue");
        return;
    }

    unsigned int offset = 0;
    for (unsigned int i = 0; i < m_capacity; ++i)
    {
        m_packets[i].size    = 0;
        m_packets[i].dword8  = 0;
        m_packets[i].pvoid14 = m_payload + offset;       
        offset += kPacketPayloadSize;
    }

    m_byte1C = false;                                    
}

 
PacketQueue::~PacketQueue()
{
    if (m_payload)
    {
        delete[] m_payload;
        m_payload = 0;
    }
    if (m_packets)
    {
        delete[] m_packets;
        m_packets = 0;
    }
    m_capacity = 0;                                      
}

 
void PacketQueue::clear()
{
    m_tail  = 0;                                         
    m_head  = 0;                                         
    m_count = 0;                                         
}

 
 
bool PacketQueue::insert(dice::hfe::io::Packet& packet)
/* RECON: different 33:20554 */ {
    const unsigned int count = m_count;

    if (count)
    {
        if (count >= m_capacity)
            return false;                                
        m_tail = m_mask & (m_tail + 1);
    }
    else
    {
        m_tail = m_mask & (m_tail + 1);
        m_head = m_tail;                                 
    }
    m_count = count + 1;

    Packet& slot = m_packets[m_tail];
    slot.connectionEventType = packet.connectionEventType;       

    if (packet.connectionEventType == 0)                         
    {
        void* const buffer = const_cast<void*>(slot.pvoid14);    
        slot.dword8                   = packet.dword8;
        slot.size                     = packet.size;
        slot.currBytePositionBitStream = packet.currBytePositionBitStream;
        slot.dword10                  = packet.dword10;

         
         
         
        memcpy(buffer, packet.pvoid14, packet.size);
    }
    return true;
}

 

 
 
bool PacketQueue::popFront()
{
    if (!m_count)
        return false;

    m_packets[m_head].size   = 0;
    m_packets[m_head].dword8 = 0;                        

    --m_count;
    m_head = m_mask & (m_head + 1);
    return true;
}

 
Packet* PacketQueue::getFront()
/* RECON: different 33:57913 */ {
    return m_count ? &m_packets[m_head] : 0;
}

}  
}  
}  
