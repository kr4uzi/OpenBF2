/* RECON: partial 33:1083 */ #line 1 "Game/Main/StatusMonitor.cpp"
 
 
#include <iostream>
#include "StatusMonitor.h"
#include "../PunkBuster/PbGlue.h"
#include "StatusMonitorImpl.h"

#include "../../IO/Network/ProtocolLayer/NetServer.h"
#include "../../IO/Network/NetworkStats.h"    

#include <string>
#include <vector>
#include <sstream>

#include "../GameServer/ServerSettings.h"    
#include "../../IO/Console/Console.h"        
#include "../MapList.h"                      
#include "../IGame.h"                        
#include "../../Core/SettingsRepostitory.h"  
#include "../GameLogic/ServerGameLogic.h"    
#include "../IGameServer.h"                  

 
static std::string getTimeString(unsigned int seconds);
extern "C" bool isPbSvEnabled();    

 
 
 
namespace dice { namespace hfe { std::string formatString(const char* fmt, ...); } }

 
 
static std::string getTimeString(unsigned int seconds)
{
    unsigned int hours   = seconds / 3600u;
    unsigned int rest    = seconds - hours * 3600u;
    unsigned int minutes = rest / 60u;
    unsigned int secs    = rest - minutes * 60u;

    if (hours   >= 100u) hours   = 0u;
    if (minutes >=  60u) minutes = 0u;
    if (secs    >=  60u) secs    = 0u;

    return dice::hfe::formatString("%02d:%02d:%02d", hours, minutes, secs);
}

namespace dice {
namespace hfe {

extern SettingsRepostitory* settings;
extern IGame*               game;

 
 
 
class BF2Engine { public: float getAverageFPS() const; };

 
class IGameLogic;
extern IGameLogic* gameLogic;                
extern BF2Engine*  bf2Engine;                
extern const unsigned int IID_IGameServer;

std::string formatString(const char* fmt, ...);
void        setLowerCase(std::string&);
namespace WorldPref { int getTickCount(); }
namespace BuildNrUtil { const char* getBuildNrString(); }

 
namespace {

 
std::string g_versionString;

 
 
 
std::string g_bfversion;

}  


 
 
StatusMonitor::StatusMonitor()
    : m_impl(StatusMonitorImpl::createInstance())
/* RECON: different 33:34192 33:61867 */ {
    std::ostringstream version;
     
     
     
    version << "v" << BuildNrUtil::getBuildNrString()
            << (sizeof(void*) == 8 ? "(x86-64)" : "(IA-32)");
    g_versionString.assign(version.str());               

     
     
}

 
StatusMonitor::~StatusMonitor()
{
    delete m_impl;
}

void StatusMonitor::update(bool duringLoad)
/* RECON: different 33:36872 */ {
     
     
    if (!m_impl->shouldUpdate(duringLoad))
        return;

     
     
     
    ServerGameLogic* svGameLogic     = 0;
    IGameServer*     gameSvInterface = 0;
    if (gameLogic && game)
    {
        gameSvInterface = (IGameServer*)game->queryInterface(IID_IGameServer);    
        if (gameSvInterface)
            svGameLogic = (ServerGameLogic*)gameLogic;
    }

    const MapList::Entry* entry = 0;
    if (svGameLogic)
        entry = mapList->getEntry(svGameLogic->getCurrentLevel());

     
     
     
    std::string modDir = settings->stringGet("GSModDirectory", "mods/bf2");
    setLowerCase(modDir);
    const std::string::size_type slash = modDir.find('/');
    if (slash != std::string::npos)
    {
        std::string::size_type n = slash + 1;
        if (n >= modDir.size())
            n = modDir.size();
        modDir.erase(0, n);
    }

     
     
    int width = 0, height = 0;
    m_impl->getDimensions(width, height);

    std::string title = "Battlefield 2 Dedicated Server " + g_versionString;
    if (serverSettings->getRanked())
        title.append(" - Official rankings enabled");

    m_impl->clearScreen();                               
    m_impl->outputString(0, 0, title);                   

    std::ostringstream o;
    int nextRow;

    if (settings->boolGet("GSShowNetGraph", false))
    {
         
        m_impl->outputString(0, 1, "Network Statistics");

        o.str(""); o.precision(4); o << "Avg FPS:" << bf2Engine->getAverageFPS();
        m_impl->outputString(53, 1, o.str());

        nextRow = 2;

         
         
         
         
        if (svGameLogic && game->getNetworkStats())
        {
            const float* readPercent = static_cast<const io::BasicNetworkStats*>(
                game->getNetworkStats())->getStreamManagerReadPercent();
            const float* writePercent = static_cast<const io::BasicNetworkStats*>(
                game->getNetworkStats())->getStreamManagerWritePercent();
            m_impl->outputString(0, 2, formatString(
                "SM w[%]: (%2.1f, %2.1f, %2.1f) r[%]: (%2.1f, %2.1f, %2.1f)",
                writePercent[0], writePercent[1], writePercent[2],
                readPercent[0], readPercent[1], readPercent[2]));

            const io::ConnectionStatus& byteRates = static_cast<const io::BasicNetworkStats*>(
                game->getNetworkStats())->getConnectionStatus();
            m_impl->outputString(53, 2, formatString("R:%3.1f S:%3.1f kB/s",
#if defined(_WIN32)
                 
                 
                static_cast<double>(byteRates.bytesReceivedPerSecond) * 0.001f,
                static_cast<double>(byteRates.bytesSentPerSecond) * 0.001f));
#else
                byteRates.bytesReceivedPerSecond / 1000.0, byteRates.bytesSentPerSecond / 1000.0));
#endif

            const io::ConnectionStatus& packetRates = static_cast<const io::BasicNetworkStats*>(
                game->getNetworkStats())->getConnectionStatus();
            m_impl->outputString(53, 3, formatString("RP:%4.0f SP:%4.0f Pkt/s",
                packetRates.packetsReceivedPerSecond, packetRates.packetsSentPerSecond));

            nextRow = 3;
        }
    }
    else
    {
         
        o.str(""); o << '"' << serverSettings->m_serverName << '"';      
        m_impl->outputString(0, 1, o.str());

        if (svGameLogic)
        {
            o.str(""); o.precision(4);
            o << "Average FPS:" << bf2Engine->getAverageFPS()
              << " [d:" << gameSvInterface->getNumDroppedFrames()
              << ", o:" << gameSvInterface->getNumOvershotFrames() << "]";
            m_impl->outputString(41, 1, o.str());

            std::string address = "(unknown)";
            int         port    = 0;
            io::NetServer* netServer = gameSvInterface->getNetServer();
            if (netServer)
            {
                address = netServer->getServerAddress();
                 
                 
                port = (int)netServer->m_port;                      
            }

            o.str(""); o << "IP: " << address << " Port: " << port << ' ';
            if (!serverSettings->m_internet)    o << "(LAN)";         
            if (isPbSvEnabled())                o << " (PB)";
            m_impl->outputString(0, 2, o.str());
        }

        o.str(""); o << "Map: ";
        if (entry) o << entry->name;
        m_impl->outputString(41, 2, o.str());

        o.str(""); o << "Game mode: ";
        if (entry)
        {
             
             
            o << entry->gameMode << "/"
              << (game ? game->getCurrentMapSize() : entry->mapSize);    
        }
        if (serverSettings->getNoVehicles())    o << " (No Vehicles)";
        m_impl->outputString(0, 3, o.str());

        m_impl->outputString(41, 3, "Mod: " + modDir);

         
         
        if (svGameLogic && svGameLogic->getNextStateChangeAtTick())
        {
             
             
            const int ticks = svGameLogic->getNextStateChangeAtTick() - WorldPref::getTickCount();
            m_impl->outputString(61, 3, "TimeLeft: " + getTimeString((unsigned int)(ticks / 30)));
        }

        nextRow = 4;

        if (svGameLogic)
        {
            o.str("");
            o << "Players: " << gameSvInterface->getNumberOfConnectedClients()
              << "/" << serverSettings->getMaxPlayers()
              << " (" << serverSettings->getNumReservedSlots() << " r)"
              << " (" << gameSvInterface->getNumberOfConnectingClients() << " connecting)";
            m_impl->outputString(0, 4, o.str());

             
             
             
            const int roundsPerMap = serverSettings->m_roundsPerMap;              
             
            const int remaining    = roundsPerMap - (svGameLogic->m_roundsPlayed + 1);
            o.str("");
            if (remaining == -1) o << "Round: N/A";
            else                 o << "Round: " << (roundsPerMap - remaining) << "/" << roundsPerMap;
            m_impl->outputString(41, 4, o.str());
        }

        const char* status = "[no game]";
        if (svGameLogic)
        {
            switch (svGameLogic->getGameStatus())
            {
            case 1:  status = "[playing]";      break;
            case 2:  status = "[endgame]";      break;
            case 3:  status = "[pregame]";      break;
            case 4:  status = "[paused]";       break;
            case 5:  status = "[restart]";      break;
            case 6:  status = "[disconnected]"; break;
            default: status = "[unknown]";      break;
            }
        }
        o.str(""); o << "Status: " << status;
        m_impl->outputString(61, 4, o.str());
    }

     
    const int separatorRow = nextRow + 1;
    const std::string separator(79, '-');
    m_impl->outputString(0, separatorRow, separator);

    const int firstConsoleRow = separatorRow + 1;
    const int available       = height - firstConsoleRow;

    std::vector<std::string> lines;
    io::mainConsole->getLines(available, lines);         

     
     
     
    for (std::vector<std::string>::size_type i = 0; i < lines.size(); ++i)
        m_impl->outputString(0, height - (int)lines.size() + (int)i, lines[i]);

    m_impl->flushToScreen();                             
}


}  
}  
