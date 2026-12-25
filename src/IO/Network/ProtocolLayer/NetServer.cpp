/* RECON: partial 33:4622 */ #line 1 "IO/Network/ProtocolLayer/NetServer.cpp"
 

#include "NetServer.h"
#include "../../../Game/GameServer/BanList.h"    
#include "SWConnection.h"                     
#include "NetServerThread.h"                  
#include "../NetworkLayer/Socket/UDPSocket.h"  
#include "../SocketManager.h"                 
#include "../../BitStream.h"                  
#include "../../../Core/StringUtil.h"         
#include "../../../Core/Debug.h"              
#include "../../../Core/SettingsRepostitory.h"  
#include "../../../Core/Ids.h"                 
#include <cstring>                            

 
#if defined(_WIN32)
#  include <winsock2.h>
#  include <windows.h>
#else
#  include <sys/time.h>
#  include <arpa/inet.h>
#endif

namespace dice {
namespace hfe {
namespace io {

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

 
 
NetServer::NetServer()
    : m_refCount(1)                                      
     
    , m_receiveCursor(m_connections.end())                        
    , m_pendingRemovalCount(0)                                      
    , m_maxNumberOfConnections(64)                       
    , m_port(16567)                                      
    , m_listenSocket2(0)                                 
    , m_listenSocket(0)                                  
    , m_byte46C(false)                                   
    , m_packetOutBuffer(0)                               
    , m_bitStreamOut(0)                                  
    , m_bitStreamIn(0)                                   
    , m_bInit(false)                                     
    , m_shuttingDown(false)                              
    , m_version(0)                                       
    , m_connectionTimeOut(10000)                         
    , m_time(0)                                          
    , m_processedPacketCount(0)                          
    , m_dword4B0(0)                                      
    , m_reconnectPasswordSize(0)                         
    , m_reservedPasswordSize(0)                          
    , m_dword4BC(0)                                      
    , m_netServerThread(0)                               
    , m_totalTimeSeconds(0)                              
    , m_lastUpdateMs(0)                                      
    , m_reconnectTimeout(0)                              
    , m_bDebugNetwork(false)                             
    , m_swConnections(0)                                 
    , m_stopRequested(false)                             
/* RECON: different 33:18893 33:24073 */ {
     
    m_dataPacket.pvoid14 = 0;                            

     
#if defined(_WIN32)
     
     
     
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    unsigned __int64 ticks = ((unsigned __int64)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    ticks -= 116444736000000000ULL;                      
    m_initTime.tv_sec  = (long)(ticks / 10000000ULL);
    m_initTime.tv_usec = (long)((ticks % 10000000ULL) / 10ULL);
#else
    gettimeofdayInto(m_initTime);    
#endif
}

 
float NetServer::getPacketDropRatio() const
{
    return m_listenSocket2 ? m_listenSocket2->getPacketDropRatio() : 0.0f;
}
void NetServer::setPacketDropRatio(float ratio)
{
    if (m_listenSocket2)
        m_listenSocket2->setPacketDropRatio(ratio);
}

 
void NetServer::setConnectionTimeOut(unsigned int timeout) { m_connectionTimeOut = timeout; }
unsigned int NetServer::getConnectionTimeOut() const { return m_connectionTimeOut; }

void NetServer::setName(std::string name) { m_name.assign(name); }

 
std::string NetServer::getName() const { return m_name; }

 
void         NetServer::setVersion(unsigned int version) { m_version = version; }
unsigned int NetServer::getVersion() const               { return m_version; }

 
 
bool NetServer::setPassword(const std::string& password)
{
    if (password.length() > 32)
        return false;                                    
    m_password.assign(password);                         
    return true;
}
bool NetServer::setReservedPassword(const std::string& password, int slots)
{
    if (password.length() > 32)
        return false;
    m_reservedPassword.assign(password);
    m_reservedPasswordSize = slots;
    m_dword4BC = slots;
    return true;
}


 
bool NetServer::setReconnectPassword(const std::string& password, int slots)
{
    if (password.length() > 4)
        return false;
    m_reconnectPassword.assign(password);
    m_reconnectPasswordSize = slots;
    m_reconnectTimeout = 180000;
    return true;
}
const std::string& NetServer::getPassword() const { return m_password; }
void NetServer::setMaxNumberOfConnections(unsigned int count)
{
    if (count > 256)
        return;                                          
    m_maxNumberOfConnections = count;                    
}
unsigned int NetServer::getMaxNumberOfConnections() const { return m_maxNumberOfConnections; }

 
void NetServer::setStatsGatheringEnabled(int connectionId, bool enabled)
/* RECON: different 33:22648 */ {
    const std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    if (it != m_connections.end() && it->second)
        it->second->m_byte30 = enabled;
}

 
 
bool NetServer::getStatsGatheringEnabled(int connectionId)
/* RECON: different 33:49514 */ {
    const std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    return it != m_connections.end() && it->second && it->second->m_byte30;
}

 
 
bool NetServer::getConnectionStatus(int connectionId, ConnectionStatus& status)
/* RECON: different 33:65962 */ {
    CONNSTATSENTRY stats = {};
    const std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    if (it == m_connections.end() || !it->second || !it->second->getConnectionStats(&stats))
        return false;
    status.bytesReceivedPerSecond = stats.bytesReceivedPerSecond;
    status.packetsReceivedPerSecond = stats.packetsReceivedPerSecond;
    status.bytesSentPerSecond = stats.bytesSentPerSecond;
    status.packetsSentPerSecond = stats.packetsSentPerSecond;
    status.packetsLostSendPerSecond = stats.packetsLostSendPerSecond;
    status.packetsLostReceivePerSecond = stats.packetsLostReceivePerSecond;
    status.ping = stats.ping;
    return true;
}

int NetServer::addRef() { return ++m_refCount; }

 
 
int NetServer::getRef() { return m_refCount; }

int NetServer::release()
{
    const int remaining = --m_refCount;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
 
void* NetServer::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<NetServer*>(this);
    return iid == IID_INetServer ? const_cast<NetServer*>(this) : 0;
}

 
unsigned int NetServer::getNumberOfConnections() const
{
    return static_cast<unsigned int>(m_connections.size());
}

 
unsigned int NetServer::getMaxPacketSize() const { return 1472; }

 
int NetServer::getTime() const
/* RECON: different 33:45394 */ {
    TimeStamp now;
#if defined(_WIN32)
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    unsigned __int64 ticks = ((unsigned __int64)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    ticks -= 116444736000000000ULL;
    now.tv_sec  = (long)(ticks / 10000000ULL);
    now.tv_usec = (long)((ticks % 10000000ULL) / 10ULL);
#else
    gettimeofdayInto(now);
#endif

    return (int)((now.tv_sec  - m_initTime.tv_sec)  * 1000
               + (now.tv_usec - m_initTime.tv_usec) / 1000
               + (int)m_time);                           
}

 
 
int NetServer::init(const std::string& address, unsigned int port, bool  
)
/* RECON: different 33:39142 */ {
     
     
    FilteringAgent* agent = new PunkBusterFilterAgent();
    if (!agent)
        return 7;
    m_packetFilter.registerAgent(FILTEREDPACKETTYPE_0, agent);

     
    if (!socketManager)                                           
        return 6;
    if (!socketManager->init())                                   
        return 6;

     
    m_time = 0;
#if defined(_WIN32)
    {
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        unsigned __int64 ticks = ((unsigned __int64)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
        ticks -= 116444736000000000ULL;
        m_initTime.tv_sec  = (long)(ticks / 10000000ULL);
        m_initTime.tv_usec = (long)((ticks % 10000000ULL) / 10ULL);
    }
#else
    gettimeofdayInto(m_initTime);
#endif

     
    const std::string name = formatString("%s:%d", address.c_str(), port);

     
    m_listenSocket = reinterpret_cast<UDPSocket*>(socketManager->listen(name, false));    
    if (!m_listenSocket)
    {
        shutDown();                                               
        return 6;
    }

    m_listenAddrPort.assign(name);
    m_port          = port;                                       
    m_listenSocket2 = m_listenSocket;                             

     
    m_dataPacket.pvoid14 = new unsigned char[0x5C1];
    if (!m_dataPacket.pvoid14)
        return 7;                                                 
    m_packetOutBuffer = new unsigned char[0x5C1];
    if (!m_packetOutBuffer)
        return 7;

     
    m_bitStreamOut = new BitStream(0, 0);                         
    if (!m_bitStreamOut)
        return 7;
    m_bitStreamIn = new BitStream(0, 0);
    if (!m_bitStreamIn)
        return 7;

     
    m_dataPacket.size = 0;
    m_swConnections = new SWConnection*[64];                      
    for (int i = 0; i <= 63; ++i)
        m_swConnections[i] = new SWConnection();                  
     

     
     
    if (!startReceiveThread())
    {
        shutDown();
        return 9;
    }

     
    m_receiveCursor = m_connections.begin();

     
    for (int id = (int)m_maxNumberOfConnections - 1; id >= 0; --id)
        m_freeConnectionIds.push_back(id);

     
    m_bInit = true;
    m_bDebugNetwork = settings->boolGet(std::string("GSDebugNetwork"), false);
    return 0;                                                     
}

 
unsigned int NetServer::elapsedMsSinceInit() const
/* RECON: unverified */ {
    TimeStamp now;
#if defined(_WIN32)
     
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    unsigned __int64 ticks = ((unsigned __int64)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    ticks -= 116444736000000000ULL;
    now.tv_sec  = (long)(ticks / 10000000ULL);
    now.tv_usec = (long)((ticks % 10000000ULL) / 10ULL);
#else
    gettimeofdayInto(now);
#endif

     
    return (unsigned int)((now.tv_usec - m_initTime.tv_usec) / 1000
                        + 1000 * (now.tv_sec - m_initTime.tv_sec));
}

 
 
int NetServer::_updateConnections(int* outConnectionId)
/* RECON: different 33:37382 */ {
     
    if (!m_lastUpdateMs)                                             
        m_lastUpdateMs = elapsedMsSinceInit();

    const unsigned int nowMs = elapsedMsSinceInit();

     
    for (std::map<int, SWConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        SWConnection* const c = it->second;

        if (nowMs > c->m_lastPingSentMs + 3000)                      
            sendPingRequest(it->first);

         
        if (!m_bDebugNetwork)
        {
            const unsigned int state = c->m_handshakeState;                 
            if ((state == 1 || state == 2) &&
                nowMs > c->m_handshakeStampMs + m_connectionTimeOut)   
            {
                *outConnectionId = it->first;
                if (c->m_handshakeState == 1)                               
                {
                     
                     
                    _closeConnection(*outConnectionId, PResult_10, std::string());
                }
                else
                {
                    storeConnectionEvent(*outConnectionId, PResult_10);
                }
            }
        }
    }

     
     
    m_reconnectTimeout -= (nowMs - m_lastUpdateMs);
    if (m_reconnectPasswordSize > 0 && (int)m_reconnectTimeout < 0)
        m_reconnectPasswordSize = 0;

     
    if (m_pendingRemovalCount)                                       
    {
        for (unsigned int i = 0; i < m_pendingRemovalCount; ++i)
        {
            const int id = m_pendingRemovals[i];                     
            std::map<int, SWConnection*>::iterator it = m_connections.find(id);

            freeConnection(it->second);
            m_freeConnectionIds.push_back(id);                       
            m_connections.erase(it);                                 
        }
         
        m_receiveCursor       = m_connections.begin();
        m_pendingRemovalCount = 0;
    }

    m_lastUpdateMs = nowMs;
    return 0;
}

int NetServer::_update(int* outConnectionId)
/* RECON: different 33:15464 */ {
    if (!m_totalTimeSeconds)                                         
        m_totalTimeSeconds = elapsedMsSinceInit();

    for (;;)
    {
        const int size = m_listenSocket2->receiveFrom(
            static_cast<unsigned char*>(const_cast<void*>(m_dataPacket.pvoid14)),
            (int)kPacketPayloadSize);                                
        if (size <= 0)
            break;                                                   

        if (!m_packetFilter.processPacket(
                static_cast<const unsigned char*>(m_dataPacket.pvoid14),
                (unsigned int)size))
        {
             
            std::string address;
            m_listenSocket2->addressToString(m_listenSocket2->getPeerAddress(), &address);
             
            m_packetFilter.storePacket(
                static_cast<const unsigned char*>(m_dataPacket.pvoid14),
                (unsigned int)size, FILTEREDPACKETTYPE_0, address.c_str());
            continue;
        }

         
        ++m_processedPacketCount;                                    
        m_bitStreamIn->setBuffer(
            static_cast<unsigned char*>(const_cast<void*>(m_dataPacket.pvoid14)),
            (unsigned int)size);
        m_bitStreamIn->setReadMode();                                

        unsigned char connectionId = 0;
        unsigned int  type         = 0;
        if (!readBasicHeader(m_bitStreamIn, connectionId, type))
        {
            m_dataPacket.size = 0;                                   
            continue;
        }

        m_dataPacket.dword10 = elapsedMsSinceInit();                 

        if (type == 9)                                               
        {
            m_dataPacket.size = 0;
            handleServerInfoRequest();                               
            continue;
        }
        if (type == 1)                                               
        {
            m_dataPacket.size = 0;
            handleConnectRequest();
            continue;
        }

         
        std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
        SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;

        ISocket::Address peer = m_listenSocket2->getPeerAddress();
        if (!c || !UDPSocket::equalAddressAndPort(&peer, &c->m_address))
        {
            m_dataPacket.size = 0;                                   
            continue;
        }

        c->m_handshakeStampMs = m_dataPacket.dword10;                  

        if (type == 4)                                               
        {
            m_dataPacket.size = 0;
            *outConnectionId  = connectionId;
            if (!handleConnectAcceptAck(*outConnectionId))           
                storeConnectionEvent(*outConnectionId, PResult_1);   
            continue;
        }

        const unsigned int state = c->m_handshakeState;                     
        if (state == 1)
        {
             
            c->m_handshakeState = 1;                                        
            c->m_handshakeStampMs = m_time + elapsedMsSinceInit();     
            sendConnectAccept(connectionId);                         
            continue;
        }
        if (state != 2)
        {
            m_dataPacket.size = 0;
            continue;
        }

        switch (type)
        {
        case 7:                                                      
            *outConnectionId  = connectionId;
            m_dataPacket.size = 0;
            handlePingRequest(*outConnectionId);
            break;
        case 8:                                                      
            *outConnectionId = connectionId;
            handlePingResponse(*outConnectionId);
            break;                                                   
        case 15:                                                     
            *outConnectionId  = connectionId;
            m_dataPacket.size = (unsigned int)size;                  
            handleDataPacket(*outConnectionId, (unsigned int)size);
            break;
        case 5:                                                      
            m_dataPacket.size = 0;
            *outConnectionId  = connectionId;
            handleDisconnect(*outConnectionId);
            break;
        default:
            m_dataPacket.size = 0;
            break;
        }
    }

    m_dataPacket.size = 0;
    return 8;                                                        
}

 
 
bool writeBasicHeader(BitStream* stream, unsigned char connectionId, unsigned int type)
/* RECON: different 33:17093 */ {
    unsigned int t = type;
    stream->writeBits(&t, 4);                            
    unsigned int id = connectionId;
    stream->writeBits(&id, 8);

    if (!stream->hasError())
        return true;

    stream->clearError();
    return false;
}

bool writeExtendedHeader(BitStream* stream, unsigned int localCounter,
                         unsigned int remoteCounter, unsigned int delayScaleFactor)
/* RECON: different 33:53824 */ {
    unsigned int local = localCounter & 0x3F;                
    stream->writeBits(&local, 6);

    unsigned int remote = remoteCounter & 0x3F;
    stream->writeBits(&remote, 6);

    unsigned int delay = delayScaleFactor;                   
    stream->writeBits(&delay, 32);

    if (!stream->hasError())
        return true;

    stream->clearError();
    return false;
}

 
 
bool readBasicHeader(BitStream* stream, unsigned char& connectionId, unsigned int& type)
/* RECON: different 33:14986 */ {
    unsigned int t = 0;
    stream->readBits(&t, 4);                             
    type = t;

    unsigned int id = 0;
    stream->readBits(&id, 8);                            
    connectionId = (unsigned char)id;

    if (!stream->hasError())                             
        return true;

    stream->clearError();                                
    return false;                                        
}

 
 
bool readExtendedHeader(BitStream* stream, unsigned int& localCounter,
                        unsigned int& remoteCounter, unsigned int& delayScaleFactor)
/* RECON: different 33:21571 */ {
    unsigned int local = 0;
    stream->readBits(&local, 6);
    localCounter = local;

    unsigned int remote = 0;
    stream->readBits(&remote, 6);
    remoteCounter = remote;

    unsigned int delay = 0;
    stream->readBits(&delay, 32);
    delayScaleFactor = delay;

    if (!stream->hasError())
        return true;

    stream->clearError();
    return false;
}

 
 
extern "C" bool isPbSvEnabled();

 
 
bool NetServer::getConnectionIp(int connectionId, std::string& out)
/* RECON: different 33:51181 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return false;

    return m_listenSocket2->addressToString(c->getPeerAddress(), &out);
}

 
 
void NetServer::send(int connectionId)
/* RECON: different 33:47575 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return;                                              

    m_mutex.lock();
    c->send(m_listenSocket2);                                
    m_mutex.unlock();
}

 
 

 
 
void NetServer::send()
/* RECON: different 33:57194 */ {
    if (!m_bInit)
        return;                                              

    m_mutex.lock();
    for (std::map<int, SWConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        it->second->send(m_listenSocket2);                   
    }
    m_mutex.unlock();
}

 
 
unsigned int NetServer::sendPingRequest(int connectionId)
/* RECON: different 33:50305 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return 5;

    const unsigned int nowMs = m_time + elapsedMsSinceInit();
    c->m_lastPingSentMs = nowMs;                     

    m_bitStreamOut->setBuffer(m_packetOutBuffer, 0x5C1u);
    m_bitStreamOut->setBitSize(0);

    if (c->sendPingRequest(m_bitStreamOut, m_byte46C, nowMs) != 0)
        return 9;

    m_listenSocket2->setPeerAddress(c->getPeerAddress());

    unsigned int bytes = m_bitStreamOut->m_highWaterBits >> 3;
    if ((m_bitStreamOut->m_highWaterBits & 7) != 0)
        ++bytes;
    return m_listenSocket2->send(m_packetOutBuffer, bytes) ? 0u : 6u;    
}

 
 
unsigned int NetServer::sendConnectAccept(int connectionId)
/* RECON: different 33:20769 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return 5;

    m_bitStreamOut->setBuffer(m_packetOutBuffer, 0x5C1u);
    m_bitStreamOut->setBitSize(0);
    writeBasicHeader(m_bitStreamOut, m_byte46C, 2);

    unsigned int id = static_cast<unsigned int>(connectionId);
    m_bitStreamOut->writeBits(&id, 8);

    unsigned int nowMs = m_time + elapsedMsSinceInit();
    m_bitStreamOut->writeBits(&nowMs, 32);

    unsigned int pb = isPbSvEnabled() ? 1u : 0u;
    m_bitStreamOut->writeBits(&pb, 1);

    if (m_bitStreamOut->hasError())
    {
        m_bitStreamOut->clearError();
        return 9;
    }

    m_listenSocket2->setPeerAddress(c->getPeerAddress());

    unsigned int bytes = m_bitStreamOut->m_highWaterBits >> 3;
    if ((m_bitStreamOut->m_highWaterBits & 7) != 0)
        ++bytes;
    return m_listenSocket2->send(m_packetOutBuffer, bytes) ? 0u : 6u;
}

 
 
unsigned int NetServer::sendConnectDenied(unsigned int reason)
/* RECON: different 33:35998 */ {
    m_bitStreamOut->setBuffer(m_packetOutBuffer, 0x5C1u);
    m_bitStreamOut->setBitSize(0);
    writeBasicHeader(m_bitStreamOut, m_byte46C, 3);

    unsigned int r = reason;
    m_bitStreamOut->writeBits(&r, 32);

    unsigned int wrongMod = (reason == 36u) ? 1u : 0u;
    m_bitStreamOut->writeBits(&wrongMod, 1);

    if (reason == 36u)
    {
        char mod[32];
        std::strncpy(mod, settings->stringGet(std::string("GSModDirectory"),
                                              std::string("mods/bf2")).c_str(), 32);
        m_bitStreamOut->writeBits(mod, 256);             
    }

    if (m_bitStreamOut->hasError())
    {
        m_bitStreamOut->clearError();
        return 9;
    }

    unsigned int bytes = m_bitStreamOut->m_highWaterBits >> 3;
    if ((m_bitStreamOut->m_highWaterBits & 7) != 0)
        ++bytes;
    return m_listenSocket2->send(m_packetOutBuffer, bytes) ? 0u : 6u;
}

 
void NetServer::sendDisconnect(unsigned int reason, const std::string& text)
/* RECON: different 33:20718 */ {
    m_bitStreamOut->setBuffer(m_packetOutBuffer, 0x5C1u);
    m_bitStreamOut->setBitSize(0);
    writeBasicHeader(m_bitStreamOut, m_byte46C, 5);

    unsigned int r = reason;
    m_bitStreamOut->writeBits(&r, 32);

    const std::string message(text, 0, 200);             
    unsigned int length = static_cast<unsigned short>(message.size());
    m_bitStreamOut->writeBits(&length, 16);
    m_bitStreamOut->writeBits(message.c_str(), 8 * length);

    if (m_bitStreamOut->hasError())
    {
        m_bitStreamOut->clearError();
        return;                                          
    }

    unsigned int bytes = m_bitStreamOut->m_highWaterBits >> 3;
    if ((m_bitStreamOut->m_highWaterBits & 7) != 0)
        ++bytes;
    m_listenSocket2->send(m_packetOutBuffer, bytes);
}

 
unsigned int NetServer::handleConnectAcceptAck(int connectionId)
/* RECON: different 33:33086 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;

    if (!c || c->m_handshakeState != 1)
        return 11;

    c->m_handshakeState = 2;                             
    c->setConnectionId(connectionId);                    
    c->m_handshakeStampMs = m_time + elapsedMsSinceInit();
    return 0;
}

unsigned int NetServer::handleConnectRequest()
/* RECON: different 33:65892 */ {
     
     
    ISocket::Address peerAddress = m_listenSocket2->getPeerAddress();

    std::string peerText;
    UDPSocket::UDPaddressToString(peerAddress, &peerText);    

    if (BanList::getInstance()->isAddressBanned(&peerAddress))
    {
        sendConnectDenied(22);
        return 22;
    }

    const unsigned int nowMs = elapsedMsSinceInit();

     
    bool          sameSocket = false;
    SWConnection* existing   = 0;
    int           existingId = -1;

    for (std::map<int, SWConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        existing   = it->second;
        existingId = it->first;

        if (UDPSocket::equalAddressAndPort(&peerAddress, &existing->getPeerAddress()))
        {
            sameSocket = true;                               
            break;
        }

        if (UDPSocket::equalAddress(&peerAddress, &existing->getPeerAddress())
            && existing->m_handshakeState != 2
            && (nowMs - existing->m_handshakeStampMs) <= m_connectionTimeOut)
            return 4;                                        
    }

     
    unsigned int protocolVersion = 0;
    m_bitStreamIn->readBits(&protocolVersion, 32);
    unsigned int buildVersion = 0;
    m_bitStreamIn->readBits(&buildVersion, 32);
    unsigned int clientHasPb = 0;
    m_bitStreamIn->readBits(&clientHasPb, 1);
    char reconnectPassword[4];
    m_bitStreamIn->readBits(reconnectPassword, 32);
    char password[32];
    m_bitStreamIn->readBits(password, 256);
    char modName[32];
    m_bitStreamIn->readBits(modName, 256);

    if (m_bitStreamIn->hasError())                           
    {
        m_bitStreamIn->clearError();
        return 9;
    }

    if (isPbSvEnabled() && !clientHasPb)
    {
        sendConnectDenied(31);
        return 31;
    }

    if (compareIgnoreCase(settings->stringGet(std::string("GSModDirectory"),
                                              std::string("mods/bf2")),
                          std::string(modName)))
    {
        sendConnectDenied(36);
        return 36;
    }

    const bool passwordOk = checkPassword(std::string(password));
    const bool reservedOk = checkReservedPassword(std::string(password));

    if (m_reservedPasswordSize <= 0)
    {
        if (!passwordOk)
        {
            sendConnectDenied(17);
            return 17;
        }
    }
    else if (!passwordOk && !reservedOk)
    {
        sendConnectDenied(30);
        return 30;
    }

    const unsigned int versionDenial = checkVersion(protocolVersion, buildVersion);
    if (versionDenial)
    {
        sendConnectDenied(versionDenial);                    
        return 9;                                            
    }

     
    if (sameSocket)
    {
        if (static_cast<float>(m_time + elapsedMsSinceInit())
                > static_cast<float>(existing->m_handshakeStampMs) + 20.0f)
        {
            _closeConnection(existingId, 4, std::string());    
            return 9;
        }

        existing->m_handshakeState = 1;
        m_listenSocket2->setPeerAddress(peerAddress);
        existing->m_handshakeStampMs = m_time + elapsedMsSinceInit();
        sendConnectAccept(existingId);
        return 0;
    }

     
    if (m_reservedPasswordSize > 0)
    {
        if (!reservedOk)
        {
            if (m_dword4BC + m_reconnectPasswordSize + m_connections.size()
                    >= m_maxNumberOfConnections)
            {
                if (m_dword4BC > 0)
                {
                    sendConnectDenied(30);                   
                    return 30;
                }
                sendConnectDenied(2);                        
                return 9;
            }
        }
        else
        {
            --m_dword4BC;                                    
        }
    }

     
    if (m_reconnectPasswordSize > 0)
    {
        char candidate[5];
        for (int i = 0; i <= 3; ++i)
            candidate[i] = reconnectPassword[i];
        candidate[4] = 0;

        if (!checkReconnectPassword(candidate))
        {
            if (m_dword4BC + m_connections.size() + m_reconnectPasswordSize
                    >= m_maxNumberOfConnections)
            {
                sendConnectDenied(2);
                return 9;
            }
        }
        else
        {
            --m_reconnectPasswordSize;                       
        }
    }

     
    if (m_connections.size() < m_maxNumberOfConnections)
    {
        int connectionId = -1;
        if (!m_freeConnectionIds.empty())                    
        {
            connectionId = m_freeConnectionIds.back();
            m_freeConnectionIds.pop_back();
        }
        if (connectionId == -1)
            return 7;                                        

        SWConnection* const c = allocConnection();
        if (!c)
            return 7;                                        

        c->m_handshakeState = 1;                             
        c->setPeerAddress(peerAddress);
        m_listenSocket2->setPeerAddress(peerAddress);
        m_connections.insert(std::make_pair(connectionId, c));
        c->m_handshakeStampMs = m_time + elapsedMsSinceInit();

        if (m_reservedPasswordSize > 0 && reservedOk)
            c->m_hasReservedSlot = true;                     

        sendConnectAccept(connectionId);
        return 0;
    }

    m_listenSocket2->setPeerAddress(peerAddress);
    sendConnectDenied(2);
    return 0;                                                
}

 

 
 
bool NetServer::getPing(int connectionId, int* ping) const
/* RECON: different 33:32786 */ {
    std::map<int, SWConnection*>::const_iterator it = m_connections.find(connectionId);
    const SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return false;
    *ping = static_cast<int>(c->m_dword88);                  
    return true;
}

void NetServer::bufferPacket(int connectionId, unsigned char* src, unsigned int n, unsigned int extra)
/* RECON: different 33:30390 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return;                                              

    c->addPacketToSendBuffer(src, n, extra);
}

 
 
int NetServer::bufferPacket(int connectionId, BitStream* stream, unsigned int bytes)
/* RECON: different 33:63329 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return 5;                                            

    unsigned int n = stream->m_highWaterBits >> 3;
    if ((stream->m_highWaterBits & 7) != 0)
        ++n;

     
    return c->addPacketToSendBuffer(stream->getBuffer(), n, bytes);
}

 
bool NetServer::getPacketDeliveryStatus(int connectionId, bool& delivered)
/* RECON: different 33:19612 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return false;

    m_mutex.lock();
    const bool result = c->getPacketDeliveryStatus(delivered);
    m_mutex.unlock();
    return result;
}

 
 
namespace {
struct NetServerLock
{
    NetServerLock(Mutex* mutex) : m_mutex(mutex) /* RECON: unverified */ { m_mutex->lock(); }
    ~NetServerLock() /* RECON: unverified */ { m_mutex->unlock(); }
    Mutex* m_mutex;
};
}

NetServer::~NetServer()
{
}

SWConnection* NetServer::allocConnection()
/* RECON: different 33:54384 */ {
    m_mutex4E4.lock();                                   

    for (int i = 0; i <= 63; ++i)
    {
        SWConnection* const c = m_swConnections[i];      
        if (c)
        {
            m_swConnections[i] = 0;
            c->reset();
            m_mutex4E4.unlock();
            return c;
        }
    }

    m_mutex4E4.unlock();
    return 0;
}

 
 
void NetServer::freeConnection(SWConnection* connection)
/* RECON: different 33:57841 */ {
    m_mutex4E4.lock();
    for (int i = 0; i <= 63; ++i)
    {
        if (!m_swConnections[i])
        {
            m_swConnections[i] = connection;
            m_mutex4E4.unlock();
            return;
        }
    }
    Debug(DEBUGTYPE_6, std::string("IO/Network/ProtocolLayer/NetServer.cpp"), 236, std::string())
        << "broken connection pool behaviour, this can't really happen";
    m_mutex4E4.unlock();                                  
}

 
void NetServer::shutDown()
/* RECON: different 33:47741 */ {
    m_mutex.lock();
    for (std::map<int, SWConnection*>::iterator it = m_connections.begin();
         it != m_connections.end(); ++it)
    {
        const unsigned int state = it->second->m_handshakeState;      
        if (state == 2 || state == 1)
            _closeConnection(it->first, PResult_13, std::string(""));
    }
    m_mutex.unlock();

    endReceiveThread();

    if (m_dataPacket.pvoid14)                                          
    {
        delete[] static_cast<unsigned char*>(const_cast<void*>(m_dataPacket.pvoid14));
        m_dataPacket.pvoid14 = 0;
    }
    if (m_packetOutBuffer)                                             
    {
        delete[] m_packetOutBuffer;
        m_packetOutBuffer = 0;
    }
    if (m_bitStreamIn)                                                 
    {
        delete m_bitStreamIn;
        m_bitStreamIn = 0;
    }
    if (m_bitStreamOut)                                                
    {
        delete m_bitStreamOut;
        m_bitStreamOut = 0;
    }
    if (m_listenSocket)                                                
    {
        delete m_listenSocket;
        m_listenSocket = 0;
    }
    if (m_swConnections)                                               
    {
        for (int i = 0; i <= 63; ++i)
        {
            SWConnection* const c = m_swConnections[i];
            if (c)
                delete c;                                              
        }
        if (m_swConnections)                                           
            delete[] m_swConnections;                                  
    }
}

 
void NetServer::receive(int* connectionId, unsigned char* dest, unsigned int* length)
/* RECON: different 33:19241 */ {
    m_mutex.lock();

    while (m_receiveCursor != m_connections.end())
    {
        SWConnection* const c = m_receiveCursor->second;
        *connectionId         = m_receiveCursor->first;

        const int ev = c->getPacketFromRecvQueue(dest, length);
        if (ev != 8)
        {
            m_mutex.unlock();
             
             
            return;
        }

        ++m_receiveCursor;
    }

    m_receiveCursor = m_connections.begin();
    m_mutex.unlock();
}

 
 
int NetServer::receive(int* connectionId, BitStream* stream)
/* RECON: different 33:52145 */ {
    m_mutex.lock();

    while (m_receiveCursor != m_connections.end())
    {
        SWConnection* const c = m_receiveCursor->second;          
        *connectionId         = m_receiveCursor->first;           

        unsigned char* buffer = 0;
        unsigned int   size   = 0;
        const int ev = c->getPacketPtrFromRecvQueue(&buffer, &size);

        if (ev == 0)                                              
        {
            stream->setBuffer(buffer, size);
            stream->resetPositions();
            stream->setReadMode();                                
        }

        if (ev != 8)
        {
            m_mutex.unlock();
            return ev;
        }

        ++m_receiveCursor;                                        
    }

    m_receiveCursor = m_connections.begin();                      
    m_mutex.unlock();
    return 8;                                                     
}

 
unsigned int NetServer::getChallengeIp(int connectionId) const
/* RECON: different 33:24144 */ {
    if (connectionId == -1)
    {
        ISocket::Address addr = ISocket::Address();                  
        if (UDPSocket::nameToAddress(m_listenAddrPort, &addr, 0))    
            return 0;
        return m_listenSocket2->getChallengeIp(addr);
    }

    std::map<int, SWConnection*>::const_iterator it = m_connections.find(connectionId);
    if (it == m_connections.end() || !it->second)
        return 0;
    return m_listenSocket2->getChallengeIp(it->second->getPeerAddress());
}

 
 
std::string NetServer::getServerAddress() const
/* RECON: different 33:47247 */ {
    static std::string address;                              

    std::string text;                                        

    if (address.length() == 0 && m_listenSocket2)
    {
        ISocket::Address addr;
        std::memset(addr.sockaddr, 0, sizeof(addr.sockaddr));
        addr.length = 16;                                    

        if (UDPSocket::nameToAddress(m_listenAddrPort, &addr, 0) != 0)
        {
            address.assign("(dns error)", std::strlen("(dns error)"));
        }
        else if (m_listenSocket2->addressToString(addr, &text))           
        {
            unsigned short port;                             
            UDPSocket::stringToNameAndPort(text, &address, &port);
        }
    }

    return address;
}

 
 
void NetServer::update(int* outConnectionId)
/* RECON: different 33:63297 */ {
    if (!m_bInit)
        return;
    _updateConnections(outConnectionId);
    _update(outConnectionId);
}

 

 
 
 
 
unsigned int NetServer::sendPingResponse(int connectionId, unsigned int echoTimeStamp)
/* RECON: different 33:45501 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return 9;

    const unsigned int serverTimeStamp = m_time + elapsedMsSinceInit();
    m_bitStreamOut->setBuffer(m_packetOutBuffer, 0x5C1u);
    m_bitStreamOut->setBitSize(0);

    if (c->sendPingResponse(m_bitStreamOut, m_byte46C, echoTimeStamp, serverTimeStamp) != 0)
        return 9;

    m_listenSocket2->setPeerAddress(c->getPeerAddress());

    unsigned int bytes = m_bitStreamOut->m_highWaterBits >> 3;
    if ((m_bitStreamOut->m_highWaterBits & 7) != 0)
        ++bytes;
    return m_listenSocket2->send(m_packetOutBuffer, bytes) ? 0u : 6u;    
}

 
 
 
void NetServer::sendServerInfo()
/* RECON: different 33:27323 */ {
     
     
}

 
 
unsigned int NetServer::closeConnection(int connectionId, unsigned int reason, const std::string& text)
{
    NetServerLock lock(&m_mutex);
    return _closeConnection(connectionId, reason, text);
}

 
 
unsigned int NetServer::_closeConnection(int connectionId, unsigned int reason, const std::string& text)
/* RECON: different 33:39324 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return 9;

    for (unsigned int i = 0; i < m_pendingRemovalCount; ++i)    
        if (m_pendingRemovals[i] == connectionId)
            return 9;                                    

    m_listenSocket2->setPeerAddress(c->getPeerAddress());

    if (c->m_hasReservedSlot)                                     
        ++m_dword4BC;
     
    if (static_cast<int>(m_dword4BC) > static_cast<int>(m_reservedPasswordSize))
        m_dword4BC = m_reservedPasswordSize;

    for (unsigned int i = 0; i <= 2; ++i)                
        sendDisconnect(reason, text);

    m_pendingRemovals[m_pendingRemovalCount] = connectionId;
    ++m_pendingRemovalCount;
    return 0;
}

 
void NetServer::handleDisconnect(int connectionId)
/* RECON: different 33:21826 */ {
    unsigned int reason = 0;
    m_bitStreamIn->readBits(&reason, 32);
    if (m_bitStreamIn->hasError())
    {
        m_bitStreamIn->clearError();
        return;                                           
    }
    storeConnectionEvent(connectionId, static_cast<PResult>(reason));    
    storeConnectionEvent(connectionId, PResult_13);       
}

 
 
 
void NetServer::handlePingResponse(int connectionId)
/* RECON: different 33:31759 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
    {
        m_dataPacket.size = 0;
        return;                                           
    }

    unsigned int extLocal = 0, extRemote = 0, extDelay = 0;
    if (!readExtendedHeader(m_bitStreamIn, extLocal, extRemote, extDelay))
        return;                                           

    unsigned int haveSent = 0;
    m_bitStreamIn->readBits(&haveSent, 1);
    const bool sentFlag = (haveSent == 1);

    unsigned int echoStamp = 0;
    m_bitStreamIn->readBits(&echoStamp, 32);              
    unsigned int clientStamp = 0;
    m_bitStreamIn->readBits(&clientStamp, 32);            

    if (m_bitStreamIn->hasError())
    {
        m_bitStreamIn->clearError();
        return;                                           
    }

    if (sentFlag)
        pingConfirmation(c, extLocal);
    const bool confirmed = c->confirmPacket(extRemote, extDelay);

     
     
    const unsigned int rtt = elapsedMsSinceInit() - echoStamp;
    ++c->m_dword94;
    const bool underThreshold = (rtt <= c->m_dword98);
    c->m_dword88 = rtt;
    if (underThreshold)
    {
        if (rtt < c->m_dword8C)
            c->m_dword8C = rtt;
    }
    else
    {
        c->m_dword98 = rtt;
    }
    c->m_dword90 += c->m_dword88;

    if (!confirmed)
        storeConnectionEvent(connectionId, PResult_13);
    m_dataPacket.size = 0;                                
}

 
void NetServer::handlePingRequest(int connectionId)
/* RECON: different 33:31791 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return;                                           

    unsigned int extLocal = 0, extRemote = 0, extDelay = 0;
    if (!readExtendedHeader(m_bitStreamIn, extLocal, extRemote, extDelay))
        return;                                           

    unsigned int haveSent = 0;
    m_bitStreamIn->readBits(&haveSent, 1);
    const bool sentFlag = (haveSent == 1);

    unsigned int timeStamp = 0;
    m_bitStreamIn->readBits(&timeStamp, 32);

    if (m_bitStreamIn->hasError())
    {
        m_bitStreamIn->clearError();
        return;                                           
    }

    if (sentFlag)
        pingConfirmation(c, extLocal);
    const bool confirmed = c->confirmPacket(extRemote, extDelay);

    if (sendPingResponse(connectionId, timeStamp))        
    {
        storeConnectionEvent(connectionId, PResult_6);
    }
    else
    {
        if (!confirmed)
            storeConnectionEvent(connectionId, PResult_13);
        m_dataPacket.size = 0;                            
    }
}

 
static int stub_63(int*) /* RECON: stub 33:31791 */ { int a[40]; a[0] = 0; stub_63(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_63(a); } return x+y+z; }  
bool NetServer::checkPassword(std::string password)
{
    if (m_password.compare("") == 0)                     
        return true;
    if (password.compare(m_password) == 0)
        return true;
    return false;
}

 
bool NetServer::checkReservedPassword(std::string password)
{
    if (m_reservedPassword.compare("") == 0)
        return true;
    if (password.compare(m_reservedPassword) == 0)
        return true;
    return false;
}


 
 
bool NetServer::checkReconnectPassword(char* password)
{
    if (m_reconnectPassword.compare("") == 0)            
        return true;

    for (int i = 0; i <= 3; ++i)
        if (password[i] != m_reconnectPassword[i])
            return false;

    return true;
}


 
unsigned int NetServer::checkVersion(unsigned int protocolVersion, unsigned int version)
/* RECON: different 33:59914 */ {
    if (protocolVersion != 0x1002u)
        return protocolVersion < 0x1002u ? 23u : 24u;

    if (version != m_version)                            
        return version < m_version ? 23u : 24u;

    return 0;
}

void NetServer::handleServerInfoRequest()
{
    sendServerInfo();                                    
}

void NetServer::pingConfirmation(SWConnection* c, unsigned int ackSequence)
/* RECON: different 33:65872 */ {
    if (!c)
    {
        m_dataPacket.size = 0;
        return;                                           
    }
    const unsigned int advance = (ackSequence - c->m_remotePacketCounter) & 0x3F;
    if (ackSequence == c->m_remotePacketCounter || advance > 0x1F)
    {
        m_dataPacket.size = 0;
        return;                                           
    }
    if (advance > 1)
    {
        c->m_dword70 += advance - 1;
        c->m_delayScaleFactor <<= advance - 1;
    }
    ++c->m_dword70;
    c->m_delayScaleFactor *= 2;
    c->m_remotePacketCounter = ackSequence;
    m_dataPacket.size = 0;                                
}

 
 
void NetServer::handleDataPacket(int connectionId, unsigned int size)
/* RECON: different 33:43588 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
    {
        m_dataPacket.size = 0;
        return;                                           
    }

    ++c->m_dword60;                                       

    unsigned int local = 0, remote = 0, delay = 0;
    readExtendedHeader(m_bitStreamIn, local, remote, delay);

     
    const unsigned int advance = (local - c->m_remotePacketCounter) & 0x3F;
    if (local == c->m_remotePacketCounter || advance > 0x1F)
        return;                                           

    if (!c->confirmPacket(remote, delay))
        storeConnectionEvent(connectionId, PResult_13);

     
    bool full = true;
    if (c->m_recvBuffer)
        full = (int)(256 - c->m_recvBuffer->m_count) <= 0;
    if (full)
    {
        m_dataPacket.size = 0;
        const unsigned int behind = (local - c->m_remotePacketCounter) & 0x3F;
        if (behind > 1)
        {
            c->m_dword70 += behind - 1;
            c->m_delayScaleFactor <<= behind - 1;
        }
        c->m_delayScaleFactor *= 2;
        ++c->m_dword70;
        c->m_remotePacketCounter = local;
        storeConnectionEvent(connectionId, PResult_14);
        return;                                           
    }

     
    m_dataPacket.size = size;
    m_dataPacket.currBytePositionBitStream = m_bitStreamIn->getBitPosition() >> 3;    
    m_dataPacket.dword8 = local;
    const unsigned int behind = (local - c->m_remotePacketCounter) & 0x3F;
    if (behind > 1)
    {
        c->m_dword70 += behind - 1;
        c->m_delayScaleFactor <<= behind - 1;
    }
    c->m_delayScaleFactor = (2 * c->m_delayScaleFactor) | 1;
    ++c->m_dword64;                                       
    c->m_remotePacketCounter = local;
    c->m_dword6C += size;                                 
    m_dataPacket.connectionEventType = 0;                 
    c->addPacketToRecvQueue(m_dataPacket);
    m_dataPacket.size = 0;                                
}

 
 
void NetServer::storeConnectionEvent(int connectionId, PResult reason)
/* RECON: different 33:39954 */ {
    std::map<int, SWConnection*>::iterator it = m_connections.find(connectionId);
    SWConnection* const c = (it == m_connections.end()) ? 0 : it->second;
    if (!c)
        return;

    m_dataPacket.connectionEventType = static_cast<unsigned int>(reason);    
    c->addPacketToRecvQueue(m_dataPacket);
}

static int stub_71(int*) /* RECON: stub 33:39954 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_71(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_71(a); } return x+y+z; }  
bool NetServer::startReceiveThread()
{
    m_netServerThread = new NetServerThread(this);        
    if (!m_netServerThread)
    {
        Debug(DEBUGTYPE_6, "IO/Network/ProtocolLayer/NetServer.cpp", 1961)
            << "serverReceiveThread was not created successfully";
        return false;                                     
    }

     
    m_netServerThread->start("NetServerThread", Thread::Priority_AboveNormal);
    return true;
}

 
 
void NetServer::endReceiveThread()
/* RECON: different 33:39338 */ {
    if (!m_netServerThread)
        return;

    m_shuttingDown = true;                                

    m_stopMutex.lock();
    m_stopRequested = true;                               
    m_stopMutex.unlock();

    m_netServerThread->stop();                            
    delete m_netServerThread;                             
    m_netServerThread = 0;
}

 
 
 
 
 
void NetServer::sendRawPacket(const char* address, unsigned short port, const char* data, int size)
/* RECON: different 33:36796 */ {
    m_mutex.lock();
    sockaddr_in nativeAddress = {};
    nativeAddress.sin_addr.s_addr = ::inet_addr(address);
    nativeAddress.sin_family = AF_INET;
    nativeAddress.sin_port = htons(port);    
    ISocket::Address peer = {};
    std::memcpy(peer.sockaddr, &nativeAddress, 16);
    peer.length = 16;
    m_listenSocket2->setPeerAddress(peer);
    m_listenSocket2->send(reinterpret_cast<const unsigned char*>(data), size);
    m_mutex.unlock();
}

}  
}  
}  
/* RECON: missing 33:21506 _ZSt6__copyISt15_Deque_iteratorIiRKiPS1_ES0_IiRiPiEET0_T_S9_S8_St26random_access_iterator_tag */
