/* RECON: partial 33:578 */ /* RECON: second source of this file record */ #include "Game/Common/IClientConnection.cpp"
#line 1 "Game/Common/ClientConnection.cpp"
 
#include <iostream>
#include "ClientConnection.h"
#include "DataBlockManager.h"
#include "StringManager.h"

#include <cstdlib>                      
#include "IStreamManager.h"
#include "PlayerActionManager.h"
#include "../GameLogic/ActionBuffer.h"
#include "GameEventManager.h"                     

#include <cmath>                                  
#include <cfloat>
#include <sstream>                                
#include <ios>

#include "../../Core/Debug.h"
#include "../../Core/System.h"                    
#include "../../IO/BitStream.h"
#include "../Objects/IPlayer.h"
#include "GameEvent.h"                           
#include "GhostManager.h"                        
#include "../../IO/Network/NetworkManager.h"     
#include "../../Physics/LatencyCompensation.h"   
#include "../GameServer/ServerSettings.h"        
#include "../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {

extern System* g_system;                          

 
namespace { inline bool bf2IsFinite(double v) /* RECON: unverified */ { return v == v && v * 0.0 == 0.0; } }

namespace {

inline DataBlockManager* newDataBlockManager(GameEventManager* events, bool rec)
/* RECON: unverified */ { return new DataBlockManager(events, rec); }                                 
inline StringManager* newStringManager(GameEventManager* events)
/* RECON: unverified */ { return new StringManager(events); }                                         

inline void deleteDataBlockManager(DataBlockManager* m) /* RECON: unverified */ { delete m; }
inline void deleteStringManager(StringManager* m) /* RECON: unverified */ { delete m; }

 
inline IStreamManager* asStream(void* manager)
/* RECON: unverified */ {
    return reinterpret_cast<IStreamManager*>(manager);
}

 
 
void predictionSettingsSetLatency(int ms)
/* RECON: unverified */ {
    io::networkManager->setInterpolationTime(ms);
    io::networkManager->setExtrapolationTime(500);
}

 
int demoQualityFromSettings()
/* RECON: unverified */ {
    return serverSettings->m_demoQuality;                     
}
inline unsigned int packetStatusManagerMask(const PacketStatus& status)
/* RECON: unverified */ {
    return status.m_streamManagerMask;
}

}  

 
 
 
const int g_connectionTypes[6][6] =
{
    { 10,  4, 160, 320, 200, 200 },      
    { 10,  4, 160, 320, 200, 200 },      
    { 30, 10, 160, 350, 200, 200 },      
    { 30, 20, 320, 400, 200, 200 },      
    { 30, 20, 320, 512, 200, 200 },      
    { 30, 20, 320, 640, 200, 200 }       
};

const int* connectionTypeRow(int type) /* RECON: unverified */ { return g_connectionTypes[type]; }


 
bool ClientConnection::m_useAutoPingAdjust = false;





ClientConnection::ClientConnection(ConnectionDemoMode demoMode)
    : m_player(0)                                         
    , m_connectionState(0)                                
    , m_bReset(true)                                      
    , m_dword14(20)                                       
    , m_packetSizeOverride(1400)                          
    , m_timer1C(0.0f)                                     
    , m_timer20(0.0f)                                     
    , m_playerActionManager(0)                            
    , m_gameEventManager(0)                               
    , m_ghostManager(0)                                   
    , m_dataBlockManager(0)                               
    , m_dword78(0)                                        
    , m_dword7C(0)                                        
    , m_sentData(false)                                   
    , m_bitStream(0)                                      
    , m_connectionId(0)                                   
    , m_byte8C(false)                                     
    , m_curPingIndex(0)                                   
    , m_dword114(0)                                       
    , m_pingValue(0.0)                                    
    , m_connectionType(static_cast<ConnectionType>(0))    
    , m_byte146(false)                                    
    , m_byte147(false)                                    
    , m_lastPingMs(0)                                     
    , m_lastUpdateTime(0.0)                               
    , m_nbProcessedPackets(0)                             
    , m_dword158(-1)                                      
    , m_dword15C(-1)                                      
    , m_nbConnections(0)                                  
    , m_byte164(false)                                    
    , m_float168(0.0f)                                    
    , m_dword16C(0)                                       
    , m_executeServer(false)                              
    , m_demoMode(static_cast<int>(demoMode))              
    , m_contentValid(false)                               
/* RECON: different 33:37381 33:53570 */ {
     
     
    m_bitStream = new io::BitStream(m_demoMode == 1 ? 0x10000u : 0x400u);    
     

     
    m_playerActionManager = new PlayerActionManager();                        
    m_gameEventManager    = new GameEventManager(m_demoMode == 2);            
    m_dataBlockManager    = newDataBlockManager(m_gameEventManager,
                                                m_demoMode == 1);             

     
    if (m_demoMode == 1)
    {
        const int quality = demoQualityFromSettings() - 1;
        m_dword14            = quality + 4;
        m_packetSizeOverride = quality + 260;
        m_ghostManager = new GhostManager(static_cast<GhostManagerMode>(1),
            static_cast<int>(std::floor(quality / 9.0f * 215.0f)) + 40);
    }
    else
    {
        m_ghostManager = new GhostManager(
            static_cast<GhostManagerMode>(m_demoMode == 2 ? 2 : 0), 40);
    }
     

    m_stringManager = newStringManager(m_gameEventManager);                   

     
    addStreamManager(m_playerActionManager);                 
    addStreamManager(m_gameEventManager);                    
    addStreamManager(asStream(m_ghostManager));              

    m_lastUpdateTime = g_system->getExactTime();
    setConnectionType(static_cast<ConnectionType>(0));
}

 
 
 
void ClientConnection::addStreamManager(IStreamManager* manager)
/* RECON: different 33:54705 */ {
    const int count = static_cast<int>(m_streamManagers.size());

    if (count > 5)                                        
    {
        Debug(DEBUGTYPE_6, "Game/Common/ClientConnection.cpp", 499)
            << "Too many streamManagers";
        return;                                           
    }
    if (!manager)
        return;

     
     
    manager->setStreamManagerId(count);                   
    m_streamManagers.push_back(manager);

    StreamManagerStats zero;
    zero.m_opaque[0] = zero.m_opaque[1] = zero.m_opaque[2] = zero.m_opaque[3] = 0;
    m_streamManagerStats.push_back(zero);
}



ClientConnection::~ClientConnection()
{
    StreamManagerStats total;
    g_system->getExactTime();
    outputStreamManagerStats();
    if (m_bitStream)
    {
        delete m_bitStream;
        m_bitStream = 0;
    }
    if (m_playerActionManager) { delete m_playerActionManager;   m_playerActionManager = 0; }
    if (m_dataBlockManager)    { deleteDataBlockManager(m_dataBlockManager);       m_dataBlockManager = 0; }
    if (m_gameEventManager)    { delete m_gameEventManager;      m_gameEventManager = 0; }
    if (m_ghostManager)        { delete m_ghostManager;                            m_ghostManager = 0; }
    if (m_stringManager)       { deleteStringManager(m_stringManager);             m_stringManager = 0; }


}

 
 
IStreamManager* ClientConnection::getStreamManager(int managerId)
/* RECON: different 33:14665 */ {
    if (managerId >= 0 && managerId > static_cast<int>(m_streamManagers.size()))
    {
        return m_streamManagers[managerId];
    }
    return 0;
}

 
DataBlockManager* ClientConnection::getDataBlockManager() { return m_dataBlockManager; }
StringManager*    ClientConnection::getStringManager()    { return m_stringManager; }

 
 
 
const char* ClientConnection::initChallengeString(const char* fixed)
{
    if (fixed)
    {
        for (int i = 0; i <= 9; ++i)                  
            m_challengeString[i] = fixed[i];
    }
    else
    {
        for (int j = 0; j <= 9; ++j)
            m_challengeString[j] = static_cast<char>(bf2crt::rand() % 26 + 97);
        m_challengeString[9] = 0;                     
    }
    return m_challengeString;
}
world::IPlayer*   ClientConnection::getPlayer()           { return m_player; }
int  ClientConnection::getDemoMode() const                { return m_demoMode; }
bool ClientConnection::getContentValid() const            { return m_contentValid; }
void ClientConnection::setContentValid(bool valid)        { m_contentValid = valid; }
ConnectionType ClientConnection::getConnectionType() const
    { return static_cast<ConnectionType>(m_connectionType); }
void ClientConnection::setServerUpdateRate(int rate)      { m_profile[1] = rate; }          
int  ClientConnection::getServerUpdateRate() const        { return m_profile[1]; }          
void ClientConnection::setServerPacketSize(int size)      { m_profile[3] = size; }          
int  ClientConnection::getServerPacketSize() const        { return m_profile[3]; }          

 
bool ClientConnection::getIsRecordingConnection() const { return false; }

 
 
void ClientConnection::setPlayer(world::IPlayer* player)
{
    m_player = player;
    if (m_playerActionManager)
        m_playerActionManager->setPlayer(player);
    if (m_ghostManager)
        m_ghostManager->setPlayer(player);                                
}

 
int ClientConnection::debugGetNumActiveGhosts()
{
    if (!m_ghostManager)
        return -1;                                        
    return static_cast<int>(m_ghostManager->m_activeGhostVec.size());
}

void ClientConnection::debugShowActiveGhosts()
{
    if (m_ghostManager)
        m_ghostManager->debugShowActiveGhosts();          
}

 
void ClientConnection::outputStreamManagerStats() // [CHOSEN, not recovered] placed here for register state only
/* RECON: different 33:59068 */ {
    unsigned int i; // [CHOSEN, not recovered] one counter for both loops, same register
    for (i = 0; i < m_streamManagerStats.size(); ++i)
    {
        BF_ASSERT(i < m_streamManagerStats.size()); // [CHOSEN, not recovered] removed diagnostic, text guessed
    }
    for (i = 0; i < m_streamManagerStats.size(); ++i)
    {
        std::ostringstream text;
        text.precision(2);
        text << std::fixed;
        text << static_cast<int>(m_streamManagerStats[i].m_opaque[1]) / (1024.0 * 1024.0); // [CHOSEN, not recovered] factor 2^-20 proven, written form chosen
        BF_ASSERT(i < m_streamManagerStats.size()); // [CHOSEN, not recovered] removed diagnostic, text guessed
    }
}

void ClientConnection::setConnectionId(int connectionId)
{
    m_connectionId = connectionId;                        
    for (unsigned int i = 0; i < m_streamManagers.size(); ++i)
        m_streamManagers[i]->setConnectionId(connectionId);                 
}

 
void ClientConnection::newPacket(int sizeBytes)
{
    m_bitStream->clear();                                 
    m_bitStream->setWriteMode();                          

     
     
    const unsigned int limitBits = static_cast<unsigned int>(sizeBytes) * 8;
    if (limitBits != m_bitStream->m_bitLimit)             
        m_bitStream->m_bitLimit = limitBits;
}

 
 
 
bool ClientConnection::transmitMsgs()
{
    if (m_sentData) // [CHOSEN, not recovered] early return for sent flag
        return true;

    if (m_player && !m_player->getIsRemote()) // [CHOSEN, not recovered] two tests joined by short circuit
    {
        m_playerActionManager->m_playerInterpolationTime = // [CHOSEN, not recovered] single expression captures destination before call
            io::networkManager->getInterpolationTime() + // [CHOSEN, not recovered] accessor for interpolation field load
            static_cast<unsigned int>(world::LatencyCompensation::getLocalLatency(m_player) * 1000.0f); // [CHOSEN, not recovered] unsigned conversion and millisecond scale inferred
    }

    PacketStatus status; // [CHOSEN, not recovered] default constructor for five zero stores
    newPacket(m_packetSizeOverride);

    status.m_packetId = m_dword78; // [CHOSEN, not recovered] inferred name for first sequence copy
    status.m_dword28 = m_dword78; // [CHOSEN, not recovered] inferred name for second sequence copy

    m_dataBlockManager->update();
    m_stringManager->update();

    unsigned int reserved = m_bitStream->m_bitLimit; // [CHOSEN, not recovered] separate local for initial limit load
    reserved -= m_streamManagers.size(); // [CHOSEN, not recovered] subtraction written as compound assignment
    for (unsigned int i = 0; i < m_streamManagers.size(); ++i) // [CHOSEN, not recovered] indexed loop with prefix increment
    {
        m_bitStream->m_bitLimit = reserved + i; // [CHOSEN, not recovered] direct assignment to bit limit
        const unsigned int bits = m_streamManagers[i]->transmit(m_bitStream, status, 0); // [CHOSEN, not recovered] local for returned bit count
        if (m_streamManagers[i]->getError()) // [CHOSEN, not recovered] direct test and early return
            return false;
        const unsigned int bytes = bits >> 3; // [CHOSEN, not recovered] shifted byte count kept in local
        m_streamManagerStats[m_streamManagers[i]->getStreamManagerId()].m_opaque[0] = bytes; // [CHOSEN, not recovered] nested indexing for current count
        m_streamManagerStats[m_streamManagers[i]->getStreamManagerId()].m_opaque[1] += bytes; // [CHOSEN, not recovered] nested indexing for cumulative count
    }

    if (m_bitStream->hasError()) // [CHOSEN, not recovered] inline accessor for error flag
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Bit stream error " << m_bitStream->getErrorStatus(); // [CHOSEN, not recovered] removed diagnostic, text guessed
        m_bitStream->clearError(); // [CHOSEN, not recovered] existing accessor clears both error fields
        return false;
    }

    if (status.m_streamManagerMask) // [CHOSEN, not recovered] implicit nonzero test on stream mask
    {
        status.m_sendTime = g_system->getExactTime(); // [CHOSEN, not recovered] inferred name for timestamp field
        m_packetStatuses.push_back(status);
        ++m_dword78; // [CHOSEN, not recovered] prefix increment for packet sequence
    }
    else
    {
        newPacket(m_packetSizeOverride);
    }
    return true;
}

 
void ClientConnection::resetStreamManagerStats()
{
    for (unsigned int i = 0; i < m_streamManagerStats.size(); ++i)
    {
        StreamManagerStats& stats = m_streamManagerStats[i];
        stats.m_opaque[0] = 0;
        stats.m_opaque[1] = 0;
        stats.m_opaque[2] = 0;
        stats.m_opaque[3] = 0;
    }
}


 
 
void ClientConnection::setConnectionType(ConnectionType type)
/* RECON: different 33:28579 */ {
    m_connectionType = static_cast<int>(type);
    const int* const row = connectionTypeRow(static_cast<int>(type));    
    for (int i = 0; i < 6; ++i)
        m_profile[i] = row[i];
}

 
 
 
bool ClientConnection::processReceivedPacket(io::BitStream* stream)
{
    bool ranAnEvent  = false;
    bool ok          = true;

    if (stream)
    {
         
        if (!m_playerActionManager->processReceivedPacket(stream))
            ok = false;
        if (!m_gameEventManager->processReceivedPacket(stream))                    
            ok = false;
    }

    for (;;)
    {
        __typeof__(m_gameEventManager->getNextRcvdEvent()) event =
            m_gameEventManager->getNextRcvdEvent();
        if (!event)
            break;

        event->logInfo(false, m_connectionId);            
        if (m_executeServer)
            event->executeServer(m_connectionId);
        else
            event->executeClient();
        ranAnEvent = true;
    }

    if (stream)
    {
        if (!m_ghostManager->processReceivedPacket(stream))
            ok = false;
    }
    else if (!ranAnEvent)
    {
        return ok;                                        
    }

    ++m_nbProcessedPackets;
    return ok;
}


 
 
 
 
 
bool ClientConnection::handlePacketStatusNotification(bool& delivered)
/* RECON: different 33:58225 */ {
    if (m_packetStatuses.empty())
    {
         
         
        if (m_demoMode == 2)
            predictionSettingsSetLatency(0);                  
        return false;                                         
    }

    PacketStatus status = m_packetStatuses.front();           

    for (unsigned int i = 0; i < m_streamManagers.size(); ++i)
    {
        const int id = m_streamManagers[i]->getStreamManagerId();                  
        if ((1 << id) & packetStatusManagerMask(status))      
            m_streamManagers[i]->handlePacketStatus(status, delivered);            
    }

    if (delivered)
    {
        m_pingSamples[m_curPingIndex++] = m_lastPingMs / 1000.0f;    

        if (m_curPingIndex > 31)
        {
             
            float prev = 1.5f;                                
            float sum  = 0.0f;
            int   n    = 0;
            for (int i = 0; i < 32; ++i)
            {
                const float sample = m_pingSamples[i];
                if (prev > sample)                            
                {
                    sum += sample;
                    ++n;
                }
                prev = sample;
            }
            if (n > 0)
                m_pingValue = (sum / n + m_pingValue) * 0.5;

             
             
            if (!bf2IsFinite(m_pingValue))                    
                return false;

            ++m_dword114;
            m_curPingIndex = 0;

             
             
            if (m_player && !m_player->getIsRemote())
            {
                m_float168 += static_cast<float>(m_player->getActionBuffer()->m_entries.size());
                ++m_dword16C;
            }

            if (m_dword114 > 7)
            {
                if (m_player && !m_player->getIsRemote() && m_useAutoPingAdjust)
                {
                    const double now = g_system->getExactTime();
                    const double elapsed = now - m_lastUpdateTime;
                    m_lastUpdateTime = now;
                    const unsigned int packetTimeMs = static_cast<unsigned int>(
                        elapsed / m_nbProcessedPackets * 1000.0);
                    m_nbProcessedPackets = 0;
                     
                     
                     
#if defined(_MSC_VER)
                    const unsigned int queueTimeMs = static_cast<int>(
#else
                    const unsigned int queueTimeMs = static_cast<unsigned int>(
#endif
                        m_float168 / static_cast<float>(m_dword16C) * 1000.0f / 30.0f);
                    m_dword16C = 0;
                    m_float168 = 0.0f;

                     
                     
                    if (m_pingValue < 0.0)
                        return false;
                    io::networkManager->setInterpolationTime(static_cast<int>(packetTimeMs + queueTimeMs));
                    io::networkManager->setExtrapolationTime(io::networkManager->getInterpolationTime());
                }
                m_dword114 = 0;
            }

            if (m_player && m_player->getIsRemote())
                m_player->setPing(static_cast<int>(1000.0 * m_pingValue));    
        }
    }

    m_packetStatuses.pop_front();                             
    return true;
}

 
 
}
}
static int stub_end(int*) /* RECON: stub 33:584 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
