/* RECON: partial 33:4648 */ #line 1 "IO/Network/ProtocolLayer/SWConnection.cpp"
 
#include <iostream>
#include "SWConnection.h"

#include "../../BitStream.h"
#include "../../../Core/Debug.h"
#include "../../../Core/StringUtil.h"         

#include <cstring>                            

 
#if defined(_WIN32)
#  include <windows.h>
#else
#  include <sys/time.h>
#endif

namespace dice {
namespace hfe {
namespace io {

bool writeBasicHeader(BitStream* stream, unsigned char connectionId, unsigned int type);
bool writeExtendedHeader(BitStream* stream, unsigned int localCounter,
                         unsigned int remoteCounter, unsigned int delayScaleFactor);

 
static inline void touchStatsBuffer(const char*) /* RECON: unverified */ {}

void SWConnection::outputStats() const
{
    char scratch[0x148];
    touchStatsBuffer(scratch);
}

#if !defined(_WIN32)
 
 
 
 
 
template <class Stamp>
inline void gettimeofdayInto(Stamp& stamp)
/* RECON: unverified */ {
    struct timeval now;
    gettimeofday(&now, 0);
    stamp.tv_sec  = now.tv_sec;
    stamp.tv_usec = now.tv_usec;
}
#endif

namespace {

 
void seedTimeStamp(SWConnection::TimeStamp& ts)
/* RECON: unverified */ {
#if defined(_WIN32)
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    unsigned long long t = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    t -= 116444736000000000ULL;                      
    ts.tv_sec  = (long)(t / 10000000ULL);
    ts.tv_usec = (long)((t % 10000000ULL) / 10);
#else
    gettimeofdayInto(ts);
#endif
}

}  

 
 
SWConnection::SWConnection()
    : m_dword4(0)                                        
    , m_dword08(0)
    , m_dword0C(0)
    , m_dword10(0)
    , m_dword14(0)
    , m_dword18(0)
    , m_dword1C(0)
    , m_dword20(0)
    , m_dword24(0)
    , m_dword28(0)
    , m_recvBuffer(0)                                    
    , m_sendBuffer(0)                                    
    , m_sendStream(0)                                    
    , m_handshakeState(0)                                       
    , m_connectionId(-1)                                 
    , m_dwordCC(0)                                       
/* RECON: different 33:65644 33:67185 */ {
     
     
    for (int i = 0; i < 16; ++i)
        m_address.sockaddr[i] = 0;
    m_address.length = 0x10;                             

    seedTimeStamp(m_time);                               

    m_recvBuffer = new PacketQueue(0x100);               
    if (!m_recvBuffer)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 37)
            << formatString("Failed to create recv queue");
        return;                                          
    }

    m_sendBuffer = new PacketBuffer(0x20);               
    if (!m_sendBuffer)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 44)
            << formatString("Failed to create send buffer");
        return;
    }

    m_sendStream = new BitStream(0, 0);                  
    if (!m_sendStream)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 51)
            << formatString("Failed to create packetStream");
        return;
    }

    reset();                                             
}

 
SWConnection::~SWConnection()
{
    reset();                                             

    if (m_recvBuffer)
    {
        delete m_recvBuffer;
        m_recvBuffer = 0;
    }
    if (m_sendBuffer)
    {
        delete m_sendBuffer;
        m_sendBuffer = 0;
    }
    if (m_sendStream)
    {
        delete m_sendStream;
        m_sendStream = 0;
    }
    if (m_dword4)
    {
        delete[] m_dword4;                               
        m_dword4 = 0;
    }
     
}

 
 
void SWConnection::reset()
/* RECON: different 33:64759 */ {
    m_state = 10;                                        

    m_dword08 = 0;                                       
    m_dword0C = 0;
    m_dword10 = 0;
    m_dword14 = 0;
    m_dword18 = 0;
    m_dword1C = 0;
    m_dword20 = 0;
    m_dword24 = 0;
    m_dword28 = 0;

    m_dword2C = 0;                                       
    m_byte30  = true;                                    
    m_dword34 = 0;                                       
    m_hasReservedSlot  = false;                                   

    m_dword48             = 1;                           
    m_remotePacketCounter = 0;                       
    m_dword50             = 0;                           
    m_localPacketCounter = -1;                       

    m_dword58 = 0;
    m_dword5C = 0;
    m_dword60 = 0;
    m_dword64 = 0;
    m_dword68 = 0;
    m_dword6C = 0;
    m_dword70 = 0;
    m_dword74 = 0;

    m_byte104 = false;                                   

    m_recvBuffer->clear();                               
    m_sendBuffer->clear();                               
    m_sendStream->clear();                               

    m_dword80 = 0;                                       
    m_lastPingSentMs = 0;                                
    m_dword88 = 0;
    m_dword8C = 0;
    m_dword90 = 0;
    m_dword94 = 0;
    m_dword98 = 0;
    m_dword9C = 0;

    m_handshakeStampMs = 0;                                       
    m_dwordCC = 0;                                       

    seedTimeStamp(m_time);                               

    m_dword78 = 0;                                       
    m_dwordD0 = 0;                                       
    m_dwordD4 = 0;                                       
    m_delayScaleFactor = 0;                              

     
    while (!m_ackWindow.empty())
        m_ackWindow.pop_front();
}

 
const ISocket::Address& SWConnection::getPeerAddress() const
{
    return m_address;                                    
}

void SWConnection::setPeerAddress(const ISocket::Address& address)
/* RECON: different 33:32139 */ {
    ISocket::Address* dst = &m_address;
    m_address.length = address.length;                   
    if (m_address.length > 16u)                          
        dst->length = 16;

    const int count = dst->length;
    for (int i = 0; i < count; ++i)
        m_address.sockaddr[i] = address.sockaddr[i];     
}

 
 
void SWConnection::setConnectionId(int id)
{
    m_connectionId = id;
}

static inline unsigned int getUsedBytes(const BitStream* stream) // [CHOSEN, not recovered] helper name and placement guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] helper body, rounding form guessed
    const unsigned int bytes = stream->m_highWaterBits >> 3; // [CHOSEN, not recovered] statement split and name guessed
    return (stream->m_highWaterBits & 7) ? bytes + 1 : bytes; // [CHOSEN, not recovered] rounding written as conditional
} // [CHOSEN, not recovered] end of guessed helper

int SWConnection::addPacketToSendBuffer(unsigned char* src, unsigned int n, unsigned int  ) // [CHOSEN, not recovered] place in file chosen for registers
{
    if (m_connectionId == -1)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 364).getStream()
            << formatString("connection ID must be set");
        return 9;
    }

    if (n + 14 > 1472)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 370).getStream()
            << formatString("Packet to big %d, packet splitting is not supported.", n);
        return 16;
    }

    Packet* const slot = m_sendBuffer->getNewPacketPtr();
    if (!slot)
        return 15;

    m_sendStream->setBuffer(static_cast<unsigned char*>(const_cast<void*>(slot->pvoid14)), 0x5C1u);
    m_sendStream->setBitSize(0);

    writeBasicHeader(m_sendStream, static_cast<unsigned char>(m_connectionId), 15);
    writeExtendedHeader(m_sendStream, 0, 0, 0);

    m_sendStream->writeUnsigned(n, 16); // [CHOSEN, not recovered] form of length write chosen

    const unsigned int padding = getUsedBytes(m_sendStream) * 8 - m_sendStream->getBitPosition(); // [CHOSEN, not recovered] local name and helper call guessed
    if (padding != 0)
    {
        m_sendStream->skipBits(padding);
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 395).getStream()
            << "Padding should not be needed"; // [CHOSEN, not recovered] message form without formatString chosen
    }

    slot->size                      = getUsedBytes(m_sendStream); // [CHOSEN, not recovered] call of the guessed helper
    slot->currBytePositionBitStream = getUsedBytes(m_sendStream); // [CHOSEN, not recovered] call of the guessed helper
    unsigned char* const payload = static_cast<unsigned char*>(const_cast<void*>(slot->pvoid14)) // [CHOSEN, not recovered] local name and statement split guessed
                                       + slot->currBytePositionBitStream; // [CHOSEN, not recovered] second line of the guessed local
    slot->dword8                    = m_dword48 & 0x3Fu;

    std::memcpy(payload, src, n);
    slot->currBytePositionBitStream += n;
    slot->size                      += n;

    ++m_dword48;
    return 0;
}

 
 
unsigned int SWConnection::send(ISocket* socket) // [CHOSEN, not recovered] moved here only for register state
{
    if (!socket)
        return 5;

    socket->setPeerAddress(m_address);

    while (m_sendBuffer->m_count != 0)
    {
        Packet* const front = m_sendBuffer->getFront();
        if (front)
        {

            if (((front->dword8 - m_dword50) & 0x3Fu) > 0x1Eu)
            {
                ++m_dword78;
                return 15;
            }

            if (assertionsEnabled && front->size > kPacketPayloadSize)
                Debug(DebugTypeAssert, __FILE__, __LINE__, "send")
                    << formatString("Packet size %u exceeds limit", front->size);

            m_sendStream->setBuffer(
                static_cast<unsigned char*>(const_cast<void*>(front->pvoid14)), 0x5C1u);
            writeBasicHeader(m_sendStream, static_cast<unsigned char>(m_connectionId), 15);
            writeExtendedHeader(m_sendStream, front->dword8, m_remotePacketCounter, m_delayScaleFactor);

            if (!static_cast<unsigned char>(socket->send(
                    static_cast<const unsigned char*>(front->pvoid14),
                    static_cast<int>(front->size))))
                return 6;

            m_localPacketCounter = static_cast<int>(front->dword8);
            ++m_dword58;
            m_dword68 += front->size;
            m_sendBuffer->popFront();
        }
    }

    updateStats();
    return 0;
}

bool SWConnection::confirmPacket(unsigned int ackSequence, unsigned int ackBitmask)
{
    const unsigned int advance = (ackSequence - m_dword50) & 0x3F;
    if (advance > 0x1F)
        return true;

    m_dword50 = ackSequence;
    if (advance)
    {
        BF_ASSERT(advance <= 0x1F);

        for (int i = advance - 1; i >= 0; --i)
        {
            if (((1 << i) & ackBitmask) == 0)
            {
                ++m_dword74;
                m_ackWindow.push_back(false);
            }
            else
            {
                m_ackWindow.push_back(true);
            }
            ++m_dword5C;
        }

        if (m_dword5C > m_dword58)
            return false;
    }
    return true;
}

bool SWConnection::getPacketDeliveryStatus(bool& delivered)
{
    if (m_ackWindow.empty())
        return false;
    delivered = m_ackWindow.front();
    m_ackWindow.pop_front();
    return true;
}

int SWConnection::addPacketToRecvQueue(Packet& packet)
{
    return m_recvBuffer->insert(packet);
}

bool SWConnection::getConnectionStats(CONNSTATSENTRY* stats) // [CHOSEN, not recovered] moved here only for register state
/* RECON: different 33:32193 */ {
    if (!m_byte30 || !m_dword4)
        return false;

    stats->ping = 0;
    stats->bytesSentPerSecond = 0.0f;
    stats->bytesReceivedPerSecond = 0.0f;
    stats->packetsSentPerSecond = 0.0f;
    stats->packetsReceivedPerSecond = 0.0f;
    stats->packetsLostReceivePerSecond = 0.0f;
    stats->packetsLostSendPerSecond = 0.0f;
    stats->unknown18 = 0;
    stats->unknown1C = 0;

    for (int i = 0; i < static_cast<int>(m_state); ++i)
    {
        stats->bytesSentPerSecond += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].bytesSentPerSecond;
        stats->bytesReceivedPerSecond += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].bytesReceivedPerSecond;
        stats->packetsSentPerSecond += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].packetsSentPerSecond;
        stats->packetsReceivedPerSecond += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].packetsReceivedPerSecond;
        stats->packetsLostReceivePerSecond += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].packetsLostReceivePerSecond;
        stats->packetsLostSendPerSecond += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].packetsLostSendPerSecond;
        stats->ping += reinterpret_cast<CONNSTATSENTRY*>(m_dword4)[i].ping;
    }
    stats->bytesSentPerSecond /= static_cast<float>(static_cast<int>(m_state));
    stats->bytesReceivedPerSecond /= static_cast<float>(static_cast<int>(m_state));
    stats->packetsSentPerSecond /= static_cast<float>(static_cast<int>(m_state));
    stats->packetsReceivedPerSecond /= static_cast<float>(static_cast<int>(m_state));
    stats->packetsLostReceivePerSecond /= static_cast<float>(static_cast<int>(m_state));
    stats->packetsLostSendPerSecond /= static_cast<float>(static_cast<int>(m_state));
    stats->ping /= m_state;
    return true;
}

 
unsigned int SWConnection::sendPingResponse(BitStream* stream, unsigned char connectionId, // [CHOSEN, not recovered] moved here only for register state
                                            unsigned int echoTimeStamp, unsigned int serverTimeStamp)
/* RECON: different 33:13701 */ {
    if (!writeBasicHeader(stream, connectionId, 8)
        || !writeExtendedHeader(stream, m_localPacketCounter,
                                m_remotePacketCounter, m_delayScaleFactor))
    {
        return 9;
    }

    stream->writeBool(m_localPacketCounter != -1);
    stream->writeUnsigned(echoTimeStamp, 32);
    stream->writeUnsigned(serverTimeStamp, 32);

    if (stream->hasError())
    {
        stream->clearError();
        return 9;
    }
    return 0;
}

 
 
unsigned int SWConnection::sendPingRequest(BitStream* stream, unsigned char connectionId, // [CHOSEN, not recovered] moved here only for register state
                                           unsigned int timeStamp)
/* RECON: different 33:26871 */ {
    if (!writeBasicHeader(stream, connectionId, 7)
        || !writeExtendedHeader(stream, m_localPacketCounter,
                                m_remotePacketCounter, m_delayScaleFactor))
    {
        return 9;
    }

    stream->writeBool(m_localPacketCounter != -1);
    stream->writeUnsigned(timeStamp, 32);

    if (stream->hasError())
    {
        stream->clearError();
        return 9;
    }
    return 0;
}

int SWConnection::getPacketPtrFromRecvQueue(unsigned char** buff, unsigned int* length)
{
    Packet* const front = m_recvBuffer->getFront();
    if (!front)
        return 8;

    const int ev = front->connectionEventType;
    if (ev == 0 && front->size != 0)
    {

#if defined(_WIN32)
        const unsigned short len = *reinterpret_cast<const unsigned short*>(
            static_cast<const unsigned char*>(front->pvoid14) + front->currBytePositionBitStream);
#else

        const unsigned short len = *reinterpret_cast<const unsigned short*>(
            static_cast<const unsigned char*>(front->pvoid14) + front->currBytePositionBitStream);
#endif
        if (len == 0)
        {
            m_recvBuffer->popFront();
            return 9;
        }


        *length = len;
        *buff   = const_cast<unsigned char*>(static_cast<const unsigned char*>(front->pvoid14) + front->currBytePositionBitStream + 2);
    }

    m_recvBuffer->popFront();
    return ev;
}

void SWConnection::updateStats()
/* RECON: different 33:42612 */ {
    if (!m_byte30)                                   
        return;

    if (!m_dword4)                                  
    {
        m_dword4 = new unsigned char[36u * m_state];
        std::memset(m_dword4, 0, 36u * m_state);    
        if (!m_dword4)
            return;                                 
    }

    SWConnection::TimeStamp now;
    seedTimeStamp(now);                             

     
    const int nowMs = static_cast<int>(m_dwordCC)
        + (now.tv_usec - m_time.tv_usec) / 1000
        + 1000 * (now.tv_sec - m_time.tv_sec);

    const unsigned int elapsed = static_cast<unsigned int>(nowMs - static_cast<int>(m_dword2C));
    if (elapsed <= 0x1F3u)                           
        return;

    const float perSec = 1000.0f / static_cast<float>(elapsed);

    const unsigned int idx = m_dword34;             
    float* const rec  = reinterpret_cast<float*>(m_dword4 + 36u * idx);
     
    float* const prev = reinterpret_cast<float*>(&m_dword08);

    rec[0] = (static_cast<float>(m_dword68) - prev[0]) * perSec;
    rec[1] = (static_cast<float>(m_dword6C) - prev[1]) * perSec;
    rec[2] = (static_cast<float>(m_dword58) - prev[2]) * perSec;
    rec[3] = (static_cast<float>(m_dword60) - prev[3]) * perSec;
    rec[4] = (static_cast<float>(m_dword70) - prev[4]) * perSec;
    rec[5] = (static_cast<float>(m_dword74) - prev[5]) * perSec;
    *reinterpret_cast<unsigned int*>(m_dword4 + 36u * idx + 32) = m_dword88;    

    m_dword2C = static_cast<unsigned int>(nowMs);   
    m_dword34 = (idx + 1) % m_state;                

    prev[0] = static_cast<float>(m_dword68);
    prev[1] = static_cast<float>(m_dword6C);
    prev[2] = static_cast<float>(m_dword58);
    prev[3] = static_cast<float>(m_dword60);
    prev[4] = static_cast<float>(m_dword70);
    prev[5] = static_cast<float>(m_dword74);
}

 

 
 
 
 
 
 
 
int SWConnection::getPacketFromRecvQueue(unsigned char* dest, unsigned int* length)
{
    BF_ASSERT(dest && length);

    Packet* const front = m_recvBuffer->getFront();
    if (!front)
        return 8;

    const int ev = front->connectionEventType;
    if (ev == 0 && front->size != 0)
    {
        unsigned short len = *reinterpret_cast<const unsigned short*>(
            static_cast<const unsigned char*>(front->pvoid14) + front->currBytePositionBitStream);

        if (front->currBytePositionBitStream + len > front->size)
            len = front->size - front->currBytePositionBitStream;

        if (len == 0)
        {
             
            Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/SWConnection.cpp", 574)
                << "how did we end up here?";
            m_recvBuffer->popFront();
            return 9;
        }

        *length = len;
        std::memcpy(dest, static_cast<const unsigned char*>(front->pvoid14)
                              + front->currBytePositionBitStream + 2, len);
    }

    m_recvBuffer->popFront();
    return ev;
}

}  
}  
}  
