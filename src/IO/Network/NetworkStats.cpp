/* RECON: partial 33:4615 */ #line 1 "IO/Network/NetworkStats.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../Platform/NumericPolicyCheck.h"
#endif

 

#if !defined(_MSC_VER)
#include "../../Platform/X87Compat.h"  
#endif

 
#if !DEDICATED && defined(BF2X87_CLIENT_FLOAT)
typedef float NetworkStatsReal;
#else
typedef long double NetworkStatsReal;
#endif
#include "NetworkStats.h"
#include "../../Platform/FloatPrecision.h"
#include "NetworkStatsGraph.h"
#include "../../Core/ClassManager.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../Game/IGame.h"
#include "../../Game/IGameClient.h"
#include "../../Game/IGameServer.h"
#include "../../Game/Common/IClientConnection.h"
#include "../../Game/Common/IStreamManager.h"
#include "../../Game/Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"
#include <new>

namespace dice {
namespace hfe {
extern ClassManager* classManager;
namespace io {

 
 
BasicNetworkStats::BasicNetworkStats()
{
    m_streamManagerReadBits.resize(3, 0.0f);
    m_streamManagerWriteBits.resize(3, 0.0f);
    for (unsigned int i = 0; i < 3; ++i) {
        m_streamManagerReadPercent[i] = 0.0f;
        m_streamManagerWritePercent[i] = 0.0f;
    }
}

 
 
 
BasicNetworkStats::~BasicNetworkStats()
{
}

 
 
void BasicNetworkStats::sampleNetworkableWriteStats()
/* RECON: different 33:27299 */ {
    std::map<std::string, RegistredNetworkStats*>* stats =
        RegistredNetworkStats::getNetworkStatsMap();
    m_networkableWriteBits.resize(0);
    for (std::map<std::string, RegistredNetworkStats*>::iterator it = stats->begin();
         it != stats->end(); ++it) {
        m_networkableWriteBits.push_back(static_cast<float>(it->second->m_writeBits));
        it->second->m_writeBits = 0;
    }
}

 
void BasicNetworkStats::sampleNetworkableReadStats()
/* RECON: different 33:43820 */ {
    std::map<std::string, RegistredNetworkStats*>* stats =
        RegistredNetworkStats::getNetworkStatsMap();
    m_networkableReadBits.resize(0);
    for (std::map<std::string, RegistredNetworkStats*>::iterator it = stats->begin();
         it != stats->end(); ++it) {
        m_networkableReadBits.push_back(static_cast<float>(it->second->m_readBits));
        it->second->m_readBits = 0;
    }
}

 
 
void BasicNetworkStats::sampleStreamManagerReadStats(IClientConnection* connection, bool accumulate)
{
    for (unsigned int i = 0; i < 3; ++i) {
        if (!accumulate)
            m_streamManagerReadBits[i] = 0.0f;
        float& sample = m_streamManagerReadBits[i];
        const int bits = connection->getStreamManager(i)->getReadBits();
#if !DEDICATED || defined(_WIN32)
         
         
        sample = static_cast<float>(static_cast<double>(bits) + sample);
#else
        sample = static_cast<float>(bits) + sample;
#endif
        connection->getStreamManager(i)->setReadBits(0);
    }
}

 
void BasicNetworkStats::sampleStreamManagerWriteStats(IClientConnection* connection, bool accumulate)
{
    for (unsigned int i = 0; i < 3; ++i) {
        if (!accumulate)
            m_streamManagerWriteBits[i] = 0.0f;
        float& sample = m_streamManagerWriteBits[i];
        const int bits = connection->getStreamManager(i)->getWriteBits();
#if !DEDICATED || defined(_WIN32)
        sample = static_cast<float>(static_cast<double>(bits) + sample);
#else
        sample = static_cast<float>(bits) + sample;
#endif
        connection->getStreamManager(i)->setWriteBits(0);
    }
}

 
void BasicNetworkStats::updateClientStats()
/* RECON: unverified 33:12711 */ {
    if (!game)
        return;
    IGameClient* client = static_cast<IGameClient*>(game->queryInterface(IID_IGameClient));
    if (client)
        client->getConnectionStatus(m_connectionStatus);
}

 
 
void BasicNetworkStats::updateServerStats()
/* RECON: different 33:34635 */ {
    if (!game)
        return;
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return;

    const std::list<world::IPlayer*>& players = world::playerManager->getPlayers();
    m_connectionStatus.packetsLostSendPerSecond = 0.0f;
    m_connectionStatus.packetsLostReceivePerSecond = 0.0f;
    m_connectionStatus.ping = 0;
    m_connectionStatus.bytesReceivedPerSecond = 0.0f;
    m_connectionStatus.packetsReceivedPerSecond = 0.0f;
    m_connectionStatus.bytesSentPerSecond = 0.0f;
    m_connectionStatus.packetsSentPerSecond = 0.0f;

    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it) {
        world::IPlayer* player = *it;
        if (!player->getIsRemote())
            break;
        ConnectionStatus status;
        if (server->getConnectionStatus(player->getId(), status)) {
            m_connectionStatus.packetsSentPerSecond += status.packetsSentPerSecond;
            m_connectionStatus.packetsReceivedPerSecond += status.packetsReceivedPerSecond;
            m_connectionStatus.bytesSentPerSecond += status.bytesSentPerSecond;
            m_connectionStatus.bytesReceivedPerSecond += status.bytesReceivedPerSecond;
        }
    }

#if !DEDICATED || defined(_WIN32)
     
     
     
    float readTotal = m_streamManagerReadBits[0] + m_streamManagerReadBits[1];
    readTotal = readTotal + m_streamManagerReadBits[2];
    const NetworkStatsReal writeTotal = static_cast<NetworkStatsReal>(m_streamManagerWriteBits[0]) +
        m_streamManagerWriteBits[1] + m_streamManagerWriteBits[2];
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
     
    float readTotal = 0.0L;
    float writeTotal = 0.0L;
    for (unsigned int i = 0; i < 3; ++i) {
        readTotal += m_streamManagerReadBits[i];
        writeTotal += m_streamManagerWriteBits[i];
    }
#else
     
    long double readTotal = 0.0L;
    long double writeTotal = 0.0L;
    for (unsigned int i = 0; i < 3; ++i) {
        readTotal += m_streamManagerReadBits[i];
        writeTotal += m_streamManagerWriteBits[i];
    }
#endif
#endif
    for (unsigned int i = 0; i < 3; ++i) {
        if (readTotal > 0.0f) {
#if !DEDICATED || defined(_WIN32)
            m_streamManagerReadPercent[i] = static_cast<float>(
                static_cast<NetworkStatsReal>(m_streamManagerReadBits[i]) / readTotal * NetworkStatsReal(100.0f));
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
            m_streamManagerReadPercent[i] = static_cast<float>(
                static_cast<float>(m_streamManagerReadBits[i]) * float(100.0f) / readTotal);
#else
            m_streamManagerReadPercent[i] = static_cast<float>(
                static_cast<long double>(m_streamManagerReadBits[i]) * 100.0L / readTotal);
#endif
#endif
        }
        if (writeTotal > 0.0f) {
#if !DEDICATED || defined(_WIN32)
            m_streamManagerWritePercent[i] = static_cast<float>(
                static_cast<NetworkStatsReal>(m_streamManagerWriteBits[i]) / writeTotal * NetworkStatsReal(100.0f));
#else
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
     
            m_streamManagerWritePercent[i] = static_cast<float>(
                static_cast<float>(m_streamManagerWriteBits[i]) * float(100.0f) / writeTotal);
#else
            m_streamManagerWritePercent[i] = static_cast<float>(
                static_cast<long double>(m_streamManagerWriteBits[i]) * 100.0L / writeTotal);
#endif
#endif
        }
         
        m_streamManagerReadBits[i] = 0.0f;
        m_streamManagerWriteBits[i] = 0.0f;
    }
}

 
void BasicNetworkStats::update()
{
    updateClientStats();
    updateServerStats();
}

 
unsigned int getStatsSize()
{
    return static_cast<unsigned int>(RegistredNetworkStats::getNetworkStatsMap()->size());
}

 
bool getNetworkableColors(unsigned int* colors)
/* RECON: different 33:37800 */ {
    std::map<std::string, RegistredNetworkStats*>* stats = RegistredNetworkStats::getNetworkStatsMap();
    unsigned int index = 0;
    for (std::map<std::string, RegistredNetworkStats*>::iterator it = stats->begin(); it != stats->end(); ++it) {
        const Vec3& color = it->second->m_colour;
        colors[index++] = 0xff000000u | ((static_cast<int>(color.x) & 0xffu) << 16) |
            ((static_cast<int>(color.y) & 0xffu) << 8) | (static_cast<int>(color.z) & 0xffu);
    }
    return true;
}

 
 
GraphicalNetworkStats::GraphicalNetworkStats()
    : m_sentGraph(0), m_receivedGraph(0), m_streamGraph(0), m_ghostGraph(0)
{
}

 
 
 
GraphicalNetworkStats::~GraphicalNetworkStats()
{
    if (m_sentGraph) {
        ::operator delete(m_sentGraph);
        ::operator delete(m_receivedGraph);
        ::operator delete(m_streamGraph);
        ::operator delete(m_ghostGraph);
    }
}

 
 
void GraphicalNetworkStats::initGraphs()
/* RECON: different 33:26173 */ {
    if (m_sentGraph)
        return;
    NetworkGraphRenderer* renderer = static_cast<NetworkGraphRenderer*>(
        classManager->getSingleton(std::string("DebugLineGraphRenderer")));
    m_sentGraph = static_cast<NetworkLineGraph*>(
        classManager->createInstance(geom::CID_DebugLineGraphD3D, geom::IID_IDebugGraph, 0));
    if (!m_sentGraph)
        Debug(DebugTypeError, "IO/Network/NetworkStats.cpp", 259, "") << "Failed to create sentgraph";
    m_sentGraph->setHistorySize(200);
    m_sentGraph->setName(std::string("BandWidth [Kb/s]"));
    const float bandwidthRect[] = { 10.0f, 400.0f, 200.0f, 80.0f };
    m_sentGraph->setRect(bandwidthRect);
    m_sentGraph->setColors(0xffffc8c8u, 0xffffc8c8u, 0xffffc8c8u);
    m_sentGraph->addLegend(std::string("Sent"), 0xffffc8c8u);
    m_sentGraph->addLegend(std::string("Rcvd"), 0xffc8ffc8u);
    m_sentGraph->setRange(0.0f, 12.0f);
    m_sentGraph->setEnabled(1);
    m_sentGraph->setBounds(0.0f, 12.0f);
    m_sentGraph->addSample(1.0f);
    m_sentGraph->setDrawValue(1);
    m_sentGraph->setValueSuffix(std::string("kB/s"));
    m_sentGraph->setValuePosition(0, 80);
    if (renderer)
        renderer->addGraph(m_sentGraph);

    m_receivedGraph = static_cast<NetworkLineGraph*>(
        classManager->createInstance(geom::CID_DebugLineGraphD3D, geom::IID_IDebugGraph, 0));
    if (!m_receivedGraph)
        Debug(DebugTypeError, "IO/Network/NetworkStats.cpp", 287, "") << "Failed to create sentgraph";
    m_receivedGraph->setHistorySize(200);
    const float receivedRect[] = { 10.0f, 400.0f, 200.0f, 80.0f };
    m_receivedGraph->setRect(receivedRect);
    m_receivedGraph->setColors(0xffc8ffc8u, 0xffc8ffc8u, 0xffc8ffc8u);
    m_receivedGraph->setRange(0.0f, 12.0f);
    m_receivedGraph->setEnabled(1);
    m_receivedGraph->setBounds(0.0f, 12.0f);
    m_receivedGraph->addSample(1.0f);
    m_receivedGraph->setDrawValue(1);
    m_receivedGraph->setValueSuffix(std::string("kB/s"));
    m_receivedGraph->setValuePosition(100, 80);
    if (renderer)
        renderer->addGraph(m_receivedGraph);

    m_streamGraph = static_cast<NetworkBlockGraph*>(
        classManager->createInstance(geom::CID_DebugBlockGraphD3D, geom::IID_IDebugGraph, 0));
    if (!m_streamGraph)
        Debug(DebugTypeError, "IO/Network/NetworkStats.cpp", 306, "") << "Failed to create rcvdMngrGraph";
    m_streamGraph->initialize(200, 3);
    m_streamGraph->setName(std::string("StreamManagers rcvd"));
    m_streamGraph->setColor(0xffffffffu);
    const unsigned int streamColors[] = { 0xffff0000u, 0xff00ff00u, 0xff0000ffu };
    m_streamGraph->setColors(streamColors);
    m_streamGraph->addLegend(std::string("Player"), streamColors[0]);
    m_streamGraph->addLegend(std::string("Event"), streamColors[1]);
    m_streamGraph->addLegend(std::string("Ghost"), streamColors[2]);
    const float streamRect[] = { 10.0f, 250.0f, 200.0f, 80.0f };
    m_streamGraph->setRect(streamRect);
    m_streamGraph->setRange(0.0f, 5120.0f);
    if (renderer)
        renderer->addGraph(m_streamGraph);

    m_ghostGraph = static_cast<NetworkBlockGraph*>(
        classManager->createInstance(geom::CID_DebugBlockGraphD3D, geom::IID_IDebugGraph, 0));
    if (!m_ghostGraph)
        Debug(DebugTypeError, "IO/Network/NetworkStats.cpp", 324, "") << "Failed to create sentgraph";
    m_ghostGraph->initialize(200, getStatsSize());
    m_ghostGraph->setName(std::string("GhostGraph"));
    m_ghostGraph->setColor(0xffffffffu);
    const float ghostRect[] = { 10.0f, 10.0f, 200.0f, 80.0f };
    m_ghostGraph->setRect(ghostRect);
    unsigned int* colors = new unsigned int[getStatsSize()];
    if (getNetworkableColors(colors)) {
        colors[getStatsSize() - 1] = 0xffffffffu;
        m_ghostGraph->setColors(colors);
    }
    delete[] colors;
    std::map<std::string, RegistredNetworkStats*>* stats = RegistredNetworkStats::getNetworkStatsMap();
    for (std::map<std::string, RegistredNetworkStats*>::iterator it = stats->begin(); it != stats->end(); ++it) {
        const Vec3& color = it->second->m_colour;
        m_ghostGraph->addLegend(it->first, 0xff000000u |
            ((static_cast<int>(color.x) & 0xffu) << 16) |
            ((static_cast<int>(color.y) & 0xffu) << 8) | (static_cast<int>(color.z) & 0xffu));
    }
    m_ghostGraph->addLegend(std::string("Unknown"), 0xffffffffu);
    m_ghostGraph->setRange(0.0f, 5120.0f);
    if (renderer)
        renderer->addGraph(m_ghostGraph);
}

 
void GraphicalNetworkStats::updateGraphs()
/* RECON: different 33:23052 */ {
    if (!m_networkableReadBits.empty()) {
        if (!m_receivedGraph)
            initGraphs();
#if !DEDICATED || defined(_WIN32)
         
         
         
        m_sentGraph->addSample(static_cast<float>(static_cast<NetworkStatsReal>(m_connectionStatus.bytesSentPerSecond) * 0.001f));
        m_receivedGraph->addSample(static_cast<float>(static_cast<NetworkStatsReal>(m_connectionStatus.bytesReceivedPerSecond) * 0.001f));
#else
        m_sentGraph->addSample(m_connectionStatus.bytesSentPerSecond / 1000.0f);
        m_receivedGraph->addSample(m_connectionStatus.bytesReceivedPerSecond / 1000.0f);
#endif
        m_ghostGraph->addSamples(&m_networkableReadBits[0]);
        m_streamGraph->addSamples(&m_streamManagerReadBits[0]);
    }
}

 
RegistredNetworkStats::RegistredNetworkStats(const std::string& name, const Vec3& colour)
    : m_name(name)
/* RECON: different 33:37522 33:64456 */ {
    m_writeBits = 0;                                      
    m_readBits  = 0;                                      
    m_colour    = colour;                                 
    internal_getNetworkStatsMap()->insert(std::make_pair(std::string(name), this));
}

 
 
RegistredNetworkStats* RegistredNetworkStats::getNetWorkStats(const std::string& name)
/* RECON: different 33:42695 */ {
    std::map<std::string, RegistredNetworkStats*>* map = internal_getNetworkStatsMap();
    std::map<std::string, RegistredNetworkStats*>::iterator it = map->find(name);
    return it != map->end() ? it->second : 0;
}

 
 
 
std::map<std::string, RegistredNetworkStats*>* RegistredNetworkStats::getNetworkStatsMap()
{
    return internal_getNetworkStatsMap();
}

 
std::map<std::string, RegistredNetworkStats*>* internal_getNetworkStatsMap()
/* RECON: different 33:28004 */ {
    static std::map<std::string, RegistredNetworkStats*> networkStatsMap;
    return &networkStatsMap;
}


void GraphicalNetworkStats::update()
{
    BasicNetworkStats::update();
    updateGraphs();
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:4621 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
