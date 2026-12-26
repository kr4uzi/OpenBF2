/* RECON: partial */ #line 1 "IO/Network/ProtocolLayer/SWConnection.h"
 
 

#ifndef IO_NETWORK_PROTOCOLLAYER_SWCONNECTION_H        
#define IO_NETWORK_PROTOCOLLAYER_SWCONNECTION_H

#include <deque>

#include "../NetworkLayer/Socket/ISocket.h"            
#include "PacketQueue.h"
#include "PacketBuffer.h"

namespace dice {
namespace hfe {
namespace io {

class BitStream;

 
struct CONNSTATSENTRY
{
    float bytesSentPerSecond;              
    float bytesReceivedPerSecond;          
    float packetsSentPerSecond;            
    float packetsReceivedPerSecond;        
    float packetsLostReceivePerSecond;     
    float packetsLostSendPerSecond;        
    unsigned int unknown18;                
    unsigned int unknown1C;                
    unsigned int ping;                     
};


class SWConnection
{
public:
    SWConnection();
    ~SWConnection();

    void reset();

    bool isRecvQueueFull() const
    /* RECON: unverified */ {
        if (m_recvBuffer)
        {
            const int space = 256 - m_recvBuffer->m_count;
            return space <= 0;
        }
        return true;
    }

     
     
    int  getPacketPtrFromRecvQueue(unsigned char** buff, unsigned int* length);

     
     
     
    const ISocket::Address& getPeerAddress() const;
    void setPeerAddress(const ISocket::Address&);
    int  addPacketToRecvQueue(Packet& packet);
     
     
     
    void setConnectionId(int id);

     
     
    int  addPacketToSendBuffer(unsigned char* src, unsigned int n, unsigned int unused);

     
     
    unsigned int sendPingRequest(BitStream* stream, unsigned char connectionId,
                                 unsigned int timeStamp);
    int  getPacketFromRecvQueue(unsigned char* dest, unsigned int* length);

     
     
    bool confirmPacket(unsigned int ackSequence, unsigned int ackBitmask);
     
     
     
    bool getPacketDeliveryStatus(bool& delivered);
     
     
    unsigned int sendPingResponse(BitStream* stream, unsigned char connectionId,
                                  unsigned int echoTimeStamp,
                                  unsigned int serverTimeStamp);

     
     
    unsigned int send(ISocket*);

     
     
     
    void updateStats();
    void outputStats() const;
    bool getConnectionStats(CONNSTATSENTRY*);

public:
     
      unsigned int   m_state;               
      unsigned char* m_dword4;              
      unsigned int   m_dword08;
      unsigned int   m_dword0C;
      unsigned int   m_dword10;
      unsigned int   m_dword14;
      unsigned int   m_dword18;
      unsigned int   m_dword1C;
      unsigned int   m_dword20;
      unsigned int   m_dword24;
      unsigned int   m_dword28;
      unsigned int   m_dword2C;             
      bool           m_byte30;              
      unsigned int   m_dword34;             
     
      bool           m_hasReservedSlot;     
      PacketQueue*   m_recvBuffer;          
      PacketBuffer*  m_sendBuffer;          
      BitStream*     m_sendStream;          
      unsigned int   m_dword48;             
     
     
      unsigned int   m_remotePacketCounter;   
      unsigned int   m_dword50;               
      int            m_localPacketCounter;    
      unsigned int   m_dword58;
      unsigned int   m_dword5C;
      unsigned int   m_dword60;
      unsigned int   m_dword64;
      unsigned int   m_dword68;
      unsigned int   m_dword6C;
      unsigned int   m_dword70;
      unsigned int   m_dword74;
      unsigned int   m_dword78;
     
      unsigned int   m_handshakeStampMs;    
      unsigned int   m_dword80;
     
      unsigned int   m_lastPingSentMs;      
      unsigned int   m_dword88;
      unsigned int   m_dword8C;
      unsigned int   m_dword90;
      unsigned int   m_dword94;
      unsigned int   m_dword98;
      unsigned int   m_dword9C;
     
      unsigned int   m_handshakeState;      
      int            m_connectionId;        
      ISocket::Address m_address;           

     
     
    struct TimeStamp { long tv_sec; long tv_usec; };   
      TimeStamp      m_time;
      TimeStamp      m_time2;               

      unsigned int   m_dwordCC;             
      unsigned int   m_dwordD0;             
      unsigned int   m_dwordD4;             
     
      unsigned int   m_delayScaleFactor;    

     
      std::deque<bool> m_ackWindow;         

      bool           m_byte104;             
};

}  
}  
}  

#endif  
