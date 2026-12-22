/* RECON: partial 33:4637 */ #line 1 "IO/Network/ProtocolLayer/PacketBuffer.cpp"
 

#include "PacketBuffer.h"

#include "../../../Core/Debug.h"
#include "../../../Core/StringUtil.h"         

#include <cstring>                            

namespace dice {
namespace hfe {
namespace io {

 
PacketBuffer::PacketBuffer(unsigned int capacity)
    : m_count(0)                                         
    , m_tail(0)                                          
    , m_head(0)                                          
    , m_packets(0)                                       
    , m_payload(0)                                       
    , m_capacity(0)                                      
    , m_mask(0)                                          
/* RECON: different 33:31991 33:41370 */ {
    m_packets = new Packet[capacity];                    
    for (unsigned int i = 0; i < capacity; ++i)
        m_packets[i].pvoid14 = 0;

    if (!m_packets)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/PacketBuffer.cpp", 36)
            << formatString("Failed to allocate memory for PacketBuffer");
        return;
    }

    m_capacity = capacity;                               
    m_mask     = capacity - 1;                           

    m_payload = new unsigned char[kPacketPayloadSize * capacity];
    if (!m_payload)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/PacketBuffer.cpp", 50)
            << formatString("Failed to allocate memory for PacketBuffer");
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
}

 
 
PacketBuffer::PacketBuffer()
/* RECON: different 33:56130 */ {
     
    PacketBuffer temp(0x40);
    (void)temp;
}

 
 
PacketBuffer::~PacketBuffer()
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

 
 
void PacketBuffer::clear()
{
    m_tail  = 0;
    m_head  = 0;
    m_count = 0;
}

 
 
Packet* PacketBuffer::getNewPacketPtr()
/* RECON: different 33:26537 */ {
    const unsigned int count = m_count;

    if (!count)
    {
        m_tail  = m_mask & (m_tail + 1);
        m_head  = m_tail;                                
        m_count = count + 1;
        return &m_packets[m_tail];
    }

    if (count < m_capacity)
    {
        m_tail  = m_mask & (m_tail + 1);
        m_count = count + 1;
        return &m_packets[m_tail];
    }

    return 0;                                            
}

 
 
bool PacketBuffer::pushBack(const Packet& packet)
/* RECON: unverified */ {
    if (packet.size > kPacketPayloadSize)                
        return false;

    Packet* const slot = getNewPacketPtr();
    if (!slot)
        return false;                                    

    void* const buffer = const_cast<void*>(slot->pvoid14);    
    slot->dword8                    = packet.dword8;
    slot->size                      = packet.size;
    slot->currBytePositionBitStream = packet.currBytePositionBitStream;
    slot->dword10                   = packet.dword10;
     

    memcpy(buffer, packet.pvoid14, packet.size);         
    return true;
}

 

 
 
bool PacketBuffer::popFront()
{
    if (!m_count)
        return false;

    m_packets[m_head].size = 0;                          

    --m_count;
    m_head = m_mask & (m_head + 1);
    return true;
}

 
Packet* PacketBuffer::getFront()
/* RECON: different 33:44784 */ {
    return m_count ? &m_packets[m_head] : 0;
}

}  
}  
}  
