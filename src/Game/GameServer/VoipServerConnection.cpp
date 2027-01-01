/* RECON: partial 33:965 */ #line 1 "Game/GameServer/VoipServerConnection.cpp"
 
 
 
#include <iostream>
#include "VoipServerConnection.h"
#include "../../Platform/X87Compat.h"

#if defined(_WIN32)
# include <winsock2.h>
#else
# include <arpa/inet.h>
#endif

#include <cstdio>     
#include <cstdlib>    
#include <cmath>      
#include "ServerSettings.h"
#if !DEDICATED
#include "../GameServerSettings.h"           
#include "../Main/Game.h"                    
#endif
#include "../../Core/ClassManager.h"
#include "../../Core/Ids.h"
#include "../../Core/SystemInfo.h"
#include "../../IO/Network/NetworkLayer/Socket/UDPSocket.h"
#include "../../IO/Network/ProtocolLayer/NetServer.h"
#include "../../Scene/Object/PlayerManager.h"
#include "../IGame.h"
#include "../IGameServer.h"
#include "../Objects/IPlayer.h"
#include "../../External/GameSpy/md5.h"             
#include "VoipServerInternal.h"

#include <cerrno>
#include <cstring>
#include <fstream>
#include "../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {

extern ClassManager* classManager;                     

 
 
VoipServerConnection* VoipServerConnection::_instance = 0;
std::string  VoipServerConnection::m_sharedSecret;
unsigned int VoipServerConnection::m_textCount = 0;
char         VoipServerConnection::m_textBuffer[100];
unsigned int VoipServerConnection::m_versionCount = 0;
char         VoipServerConnection::m_versionBuffer[100];

namespace {
void clearFailedVoipSocketError()
/* RECON: unverified */ {
#if defined(_WIN32)
     
    (void)WSAGetLastError();
    WSASetLastError(0);
#else
    errno = 0;
#endif
}

void voipPacketInvariantFailure()
/* RECON: unverified */ {
#if defined(_MSC_VER)
     
     
    __debugbreak();
#else
    std::abort();
#endif
}

void storeNativeWord(unsigned char* destination, unsigned short value)
/* RECON: unverified */ {
    std::memcpy(destination, &value, sizeof(value));
}
}  

 
VoipServerConnection* VoipServerConnection::GetInstance()
/* RECON: unverified 33:32617 */ {
    if (!_instance)
        _instance = new VoipServerConnection();
    return _instance;
}

void VoipServerConnection::ReleaseInstance()
/* RECON: unverified 33:24763 */ {
    if (_instance)
    {
        delete _instance;
        _instance = 0;
    }
}

 
 
VoipServerConnection::~VoipServerConnection()
/* RECON: different 33:14098 33:24245 33:26718 */ {
    const bool localResourceLive = !m_infoByte4315 && m_localVoipServer440C != 0;
    if (localResourceLive || m_routingLog4414 || m_channel)
        ReleaseEnabledVoipResources();
}

void VoipServerConnection::ReleaseEnabledVoipResources()
/* RECON: unverified */ {
    if (!m_infoByte4315 && m_localVoipServer440C)
    {
        m_localVoipServer440C->Stop();
        delete m_localVoipServer440C;
        m_localVoipServer440C = 0;
    }

    if (m_routingLog4414)
    {
        m_routingLog4414->close();
        delete m_routingLog4414;
        m_routingLog4414 = 0;
    }

    if (m_channel)
    {
        m_channel->close();
        delete m_channel;
        m_channel = 0;
    }
}

 
VoipServerConnection::VoipServerConnection()
/* RECON: different 33:12199 33:57916 */ {
    m_channel = 0;                                      
    memset(m_packet, 0, sizeof(m_packet));              
    m_fullRoutingTimer = 0.0f;                          
    memset(_pad4310, 0, sizeof(_pad4310));              
    m_infoByte4314  = 0;                                
    m_infoByte4315  = 0;                                
    memset(_pad4316, 0, sizeof(_pad4316));
    m_infoDword4318 = 0;                                
    memset(_pad431C, 0, sizeof(_pad431C));
    m_infoWord4400  = 0;                                
    m_infoDword4404 = 0;                                
    m_infoWord4408  = 0;                                
    m_localVoipServer440C  = 0;                         
    m_infoDword4410 = 3;                                
    m_routingLog4414 = 0;                               

    m_sharedSecret  = "";                               

     
    m_textCount = 0;
    memset(m_textBuffer, 0, sizeof(m_textBuffer));
    for (int i = 19; i >= 0; --i)
    {
        unsigned int c = m_textCount;
        if (c <= 0x63)
        {
            m_textBuffer[c] = ' ';
            m_textCount = ++c;
            m_textBuffer[c] = 0;
        }
    }

    m_versionCount = 0;                                 
    memset(m_versionBuffer, 0, sizeof(m_versionBuffer));
}

 
 
bool VoipServerConnection::GetVoipServerSettings(ServerSettings* value)
/* RECON: different 33:67578 */ {
    if (!value)
        return false;

    m_infoByte4314  = (value->m_voipEnabled == true);
    m_infoByte4315  = (value->m_voipServerRemote == true);
    m_infoDword4410 = value->m_voipQuality;

    if (m_infoByte4315)
        m_infoDword4318 = (int)inet_addr(value->m_voipServerRemoteIP.c_str());
    else
        m_infoDword4318 = 1;

    m_infoWord4400  = value->m_voipServerPort;
    m_infoDword4404 = value->m_voipBFServerPort;
    m_infoWord4408  = value->m_voipBFClientPort;
    m_sharedSecret  = value->m_voipSharedPassword;
    return true;
}

#if !DEDICATED
 
bool VoipServerConnection::GetVoipServerSettings(IGameServerSettings* value)
/* RECON: unverified */ {
    if (!value)
        return false;

    m_infoByte4314  = (value->getVoipEnabled() == 1);
    m_infoByte4315  = (value->getVoipServerRemote() == 1);
    m_infoDword4410 = value->getVoipQuality();

    if (!m_infoByte4315)
        m_infoDword4318 = 1;
    else
        m_infoDword4318 = (int)inet_addr(value->getVoipServerRemoteIP().c_str());

    m_infoWord4400  = value->getVoipServerPort();
    m_infoDword4404 = value->getVoipBFServerPort();
    m_infoWord4408  = value->getVoipBFClientPort();
    m_sharedSecret  = value->getVoipSharedPassword();
    return true;
}
#endif

 
 
bool VoipServerConnection::Init()
/* RECON: different 33:10657 */ {
     
     
     
     
#if !DEDICATED
     
     
     
    IBase* gameServerSettings = classManager->getSingleton("GameServerSettings");
    if (isDedicated())
    {
        if (!GetVoipServerSettings(serverSettings))
            return false;
    }
    else if (!GetVoipServerSettings(static_cast<IGameServerSettings*>(gameServerSettings)))
    {
        return false;
    }
#else
    classManager->getSingleton("GameServerSettings");

    if (!GetVoipServerSettings(serverSettings))
        return false;
#endif

    if (!m_infoByte4314)
        return true;

    return InitEnabledVoip();
}

 
 
 
 
bool VoipServerConnection::InitEnabledVoip()
/* RECON: unverified */ {
    char version[256];
    sprintf(version, "%06d%06d%06d%06d", 1, 5, 3153, 0);
    std::size_t versionLength = std::strlen(version);
    if (versionLength <= 0x63)
    {
        m_versionCount = static_cast<int>(versionLength);
        std::memcpy(m_versionBuffer, version, versionLength);
        m_versionBuffer[versionLength] = 0;
    }

    m_channel = new io::UDPSocket();
    if (!m_channel)
        return false;

    char listenAddress[128];
    sprintf(listenAddress, ":%d", m_infoDword4404);
    if (!m_channel->listen(std::string(listenAddress), false))
    {
         
#if defined(_WIN32)
        (void)WSAGetLastError();
        WSASetLastError(0);
#else
        errno = 0;
#endif
    }

    io::ISocket::Address address;
    std::memset(&address, 0, sizeof(address));
    *reinterpret_cast<unsigned short*>(&address.sockaddr[0]) = 2;                        
    unsigned short peerPort = static_cast<unsigned short>(m_infoWord4400);
    *reinterpret_cast<unsigned short*>(&address.sockaddr[2]) =
        static_cast<unsigned short>((peerPort >> 8) | (peerPort << 8));                   
    unsigned int peerAddress = static_cast<unsigned int>(m_infoDword4318);
    if (peerAddress == 1)
    {
         
        std::string localAddress("127.0.0.1");
        IGameServer* gameServer = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
        if (gameServer)
        {
            io::NetServer* netServer = gameServer->getNetServer();
            if (netServer)
                localAddress = netServer->getServerAddress();
        }
        peerAddress = static_cast<unsigned int>(inet_addr(localAddress.c_str()));
    }
    *reinterpret_cast<unsigned int*>(&address.sockaddr[4]) = peerAddress;
    address.length = 16;
    m_channel->setPeerAddress(address);

    if (m_infoByte4315)
        return true;                                    

    m_localVoipServer440C = new VoipServerInternal();
    if (!m_localVoipServer440C)
        return true;

     
     
     
     
    const int letterCount = bf2crt::rand() % 10 + 8;
    m_sharedSecret = static_cast<char>(118);             
    for (int i = 0; i < letterCount; ++i)
        m_sharedSecret += static_cast<char>(bf2crt::rand() % 26 + 'a');
    m_localVoipServer440C->Start(m_sharedSecret, static_cast<unsigned int>(m_infoWord4400));
    return true;
}

 
 
 
void VoipServerConnection::PacketAppendVersionAndSessionId(int& cursor)
/* RECON: different 33:35419 */ {
    if (m_versionCount != 24)
        voipPacketInvariantFailure();
    if (m_versionCount == 24)
    {
        std::memcpy(m_packet + cursor, m_versionBuffer, 24);
        cursor += m_versionCount;
    }

    if (m_textCount != 20)
        voipPacketInvariantFailure();
    if (m_textCount == 20)
    {
        std::memcpy(m_packet + cursor, m_textBuffer, 20);
        cursor += m_textCount;
    }
}

 
 
 
bool VoipServerConnection::UpdatePlayerRouting(world::IPlayer* player)
/* RECON: different 33:40056 */ {
    if (!m_channel || !world::playerManager)
        return false;

    unsigned char routing[8];
    std::memset(routing, 0, sizeof(routing));

    unsigned short playerId = 255;
    if (player->getId() != -1)
        playerId = static_cast<unsigned short>(player->getId());
    storeNativeWord(routing + 6, playerId);
    routing[0] = static_cast<unsigned char>(player->getTeam());

     
    (void)game->queryInterface(IID_IGameServer);
    std::string unusedAddress;
    (void)unusedAddress;

    const unsigned short sessionId = player->getVoipSessionId();
    int cursor = 0;

    if (player->getIsCommander())
    {
        routing[1] = 1;
        routing[2] = 0;
        routing[3] = 0;
        storeNativeWord(routing + 4, sessionId);
    }
    else if (player->getIsSquadLeader()
          && static_cast<unsigned int>(player->getSquadId()) != 0
          && static_cast<unsigned int>(player->getSquadId()) <= 10u)
    {
        routing[1] = 0;
        routing[2] = 1;
        routing[3] = static_cast<unsigned char>(player->getSquadId());
        storeNativeWord(routing + 4, sessionId);
    }
    else
    {
        if (static_cast<unsigned int>(player->getSquadId()) == 0
         || static_cast<unsigned int>(player->getSquadId()) > 10u)
        {
            storeNativeWord(m_packet, sessionId);
            cursor = 2;
            PacketAppendVersionAndSessionId(cursor);
            m_packet[cursor] = 101;
            goto packet_ready;
        }

        routing[1] = 0;
        routing[2] = 0;
        routing[3] = static_cast<unsigned char>(player->getSquadId());
        storeNativeWord(routing + 4, sessionId);
    }

    std::memcpy(m_packet, routing, sizeof(routing));
    cursor = 8;
    PacketAppendVersionAndSessionId(cursor);
    m_packet[cursor] = 100;

packet_ready:
    ++cursor;
    if (!m_channel->send(m_packet, cursor))
        clearFailedVoipSocketError();

    if (m_routingLog4414)
    {
        *m_routingLog4414 << std::endl
                          << "-----------------------------------------------------------------------------------------"
                          << std::endl;
        *m_routingLog4414 << systemInfo()->getDateTimeString().c_str() << std::endl;

        const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
        for (std::list<world::IPlayer*>::const_iterator it = players.begin();
             it != players.end(); ++it)
        {
            world::IPlayer* const current = *it;
            if (!current->getIsAIPlayer())
            {
                *m_routingLog4414 << "Player: " << current->getId() << ", "
                                  << current->getName()
                                  << "  Commander: " << current->getIsCommander()
                                  << "  SquadLeader: " << current->getIsSquadLeader()
                                  << "  SquadID: "
                                  << static_cast<unsigned int>(current->getSquadId())
                                  << std::endl;
            }
        }
    }

    return true;
}

 
 
 
 
int VoipServerConnection::ResetPlayerRouting()
/* RECON: different 33:64844 */ {
    if (!m_channel)
        return 0;

    int cursor = 0;
    PacketAppendVersionAndSessionId(cursor);
    m_packet[cursor] = 102;                             
    ++cursor;
    if (!m_channel->send(m_packet, cursor))
        clearFailedVoipSocketError();
    return 1;
}

 
 
void VoipServerConnection::Update(float dt)
{
    if (!m_infoByte4314)
        return;

    FullRoutingUpdate(dt);
#if !defined(_WIN32)
    UpdateDebugLogging(dt);  
#endif
    Receive();
}

 
bool VoipServerConnection::IsServerID(int id) const { return id == 255 || id == -1; }
void VoipServerConnection::UpdateDebugLogging(float) {}

 
 
 
 
 
void VoipServerConnection::FullRoutingUpdate(float dt)
/* RECON: different 33:27247 */ {
    m_fullRoutingTimer -= dt;
    if (m_fullRoutingTimer >= 0.0f)
        return;

    m_fullRoutingTimer += 5.0f;
    if (!world::playerManager)
        return;

    unsigned int table[65];
    std::memset(table, 0, sizeof(table));

    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
        world::IPlayer* const player = *it;
        if (player->getIsAIPlayer())
            continue;

        unsigned char flags = 0;
        if (player->getTeam() == 2)
            flags = 0x80;

        const unsigned int squadId = static_cast<unsigned int>(player->getSquadId());
        if (player->getIsCommander())
        {
            flags = static_cast<unsigned char>(flags | 0x40);
        }
        else if (player->getIsSquadLeader() && squadId != 0 && squadId <= 10u)
        {
            flags = static_cast<unsigned char>(flags | (squadId | 0x20u));
        }
        else if (squadId != 0 && squadId <= 10u)
        {
            flags = static_cast<unsigned char>(flags | (squadId & 0x0Fu));
        }
        else
        {
            continue;
        }

        const unsigned short sessionId = player->getVoipSessionId();
        const unsigned int entry = (static_cast<unsigned int>(sessionId) << 16) | flags;

        const int id = player->getId();
        if (IsServerID(id))
            table[64] = entry;
        else if (id >= 0 && id < 64)
            table[id] = entry;
    }

    std::memcpy(m_packet, table, sizeof(table));
    int cursor = 260;
    PacketAppendVersionAndSessionId(cursor);
    m_packet[cursor] = 103;
    ++cursor;
    if (!m_channel->send(m_packet, cursor))
        clearFailedVoipSocketError();
}

 
 
 
int VoipServerConnection::ExtractPacketId(unsigned char* buffer, int& length, unsigned char& packetId)
{
    unsigned char scratch[312];
    if (length > 0)
    {
        packetId = buffer[length - 1];
        --length;
        return 1;
    }
    return 0;
}

 
 
 
 
 
void VoipServerConnection::Receive()
/* RECON: different 33:56957 */ {
    if (!m_channel)
        return;

    const int received = m_channel->receiveFrom(m_packet, 16896);

     
     
     
    const io::ISocket::Address peerAddress = m_channel->getPeerAddress();
    (void)peerAddress;

    if (received == -1)
        clearFailedVoipSocketError();

    if (received <= 0)
        return;

    int length = received;
    unsigned char packetId = 0;
    ExtractPacketId(m_packet, length, packetId);
    if (packetId == 104)
        HandlePacketChallengeString(reinterpret_cast<char*>(m_packet), length);
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void VoipServerConnection::HandlePacketChallengeString(char* data, int length)
/* RECON: unverified */ {
    if (length != 10)
        return;

    char challenge[11];
    std::memcpy(challenge, data, 10);
    challenge[10] = 0;

    char joined[256];
    std::sprintf(joined, "%s%s", challenge, m_sharedSecret.c_str());

    char digest[33];
    MD5Digest(reinterpret_cast<unsigned char*>(joined),
              static_cast<unsigned int>(m_sharedSecret.size()) + 10u, digest);

    const int digestLength = static_cast<int>(std::strlen(digest));
    if (digestLength <= 0x63)
    {
        m_textCount = static_cast<unsigned int>(digestLength);
        std::memcpy(m_textBuffer, digest, static_cast<std::size_t>(digestLength));
        m_textBuffer[digestLength] = 0;
    }
    if (m_textCount > 20)
    {
        m_textCount = 20;
        m_textBuffer[20] = 0;
    }
}

 
 
 
int VoipServerConnection::CreateClientSessionId(int playerId)
{
    unsigned char scratch[312];
    unsigned short id = 0;
    if (world::playerManager)
    {
        const int range = (int)powf(256.0f, 2.0f);
        id = static_cast<unsigned short>(bf2crt::rand()) % range;
        if (false)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
            std::printf("CreateClientSessionId: %d %d %d %d %d\n", playerId, 0, 0, 0, 0);

        const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();

        std::list<world::IPlayer*>::const_iterator it = players.begin();
        while (it != players.end())
        {
            if ((*it)->getVoipSessionId() == id)
            {
                id += 1 + (bf2crt::rand() % 500);
                it = players.begin();
            }
            else
            {
                ++it;
            }
        }
    }
    return id;
}

}  
}  
