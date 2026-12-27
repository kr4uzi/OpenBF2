/* RECON: partial 33:711 */ #line 1 "Game/GameServer/ServerSettings.cpp"
 
#include <iostream>
#include "ServerSettings.h"
#include "ServerInfo.h"                      

#include "../IGame.h"                         
#include "../IGameServer.h"                   
#include "../IGameLogic.h"                    
#include "../GameEvents/BeginRoundEvent.h"    
#include "../../Core/ClassManager.h"          
#include "../../Core/SmartItf.h"              
#include "../../Core/SettingsRepostitory.h"   
#include "../../AI/AIInterface/AIInstance.h"  
#include "../../IO/Console/Console.h"         
#include "../../IO/File/FileManager.h"        
#if !DEDICATED
#include "../GeneralSettings.h"                
#endif

#include <algorithm>
#include <ostream>                           
#include <sstream>                           
#include <string>

namespace dice {
namespace hfe {

extern IGame*               game;                                         
extern const unsigned int   IID_IGameServer;
extern SettingsRepostitory* settings;                                     
const float RANKED_FIXED_SPAWN_TIME = 15.0f;   
 
const float RANKED_FIXED_COOP_50    = 50.0f;    
const float RANKED_FIXED_TEAM_RATIO = 100.0f;   
const std::string& getEmptyString();
int compareIgnoreCase(const std::string&, const std::string&);

 
 
 
ServerSettings* ServerSettings::instance()
/* RECON: different 33:45835 */ {
    static ServerSettings obj;
    return &obj;
}

 
 
 
ServerSettings::ServerSettings()
    : m_voipSharedPassword("")            
/* RECON: different 33:37673 33:58152 */ {
     
     
    m_internet                     = false;     
    m_bandwidthChoke               = 0;         
    m_maxConnectionType            = 5;         
    m_serverPort                   = 16567;     
    m_votingEnabled                = true;      
    m_voteTime                     = 60;        
    m_minPlayersForVoting          = 2;         
    m_teamVoteOnly                 = true;      
    m_voipEnabled                  = true;      
    m_voipQuality                  = 3;         
    m_voipServerRemote             = false;     
    m_voipServerPort               = 55125;     
    m_voipBFClientPort             = 55123;     
    m_voipBFServerPort             = 55124;     
    m_allowFreeCam                 = true;      
    m_notEnoughPlayersRestartDelay = 5.0f;      
    m_spawnTime                    = 5.0f;      
    m_manDownTime                  = 10.0f;     
    m_soldierFriendlyFire          = 100;       
    m_vehicleFriendlyFire          = 100;       
    m_allowExternalViews           = true;      
    m_allowNoseCam                 = true;      
    m_hitIndicator                 = true;      
    m_maxPlayers                   = 0;         
    m_playersNeededToStart         = 2;         
    m_startDelay                   = 2;         
    m_endDelay                     = 10;        
    m_ticketRatio                  = 100;       
    m_roundsPerMap                 = 3;         
    m_timeLimit                    = 0;         
    m_scoreLimit                   = 0;         
    m_soldierSplashFriendlyFire    = 100;       
    m_vehicleSplashFriendlyFire    = 100;       
    m_tkPunishEnabled              = false;     
    m_tkNumPunishToKick            = 3;         
    m_tkPunishDefault              = true;      
    m_allowNATNegotiation          = false;     
    m_gameSpyPort                  = 29900;     
    m_autoRecord                   = false;     
    m_demoQuality                  = 1;         
    m_autoBalanceTeam              = false;     
    m_timeBeforeRestartMap         = 30.0f;     
    m_teamRatioPercent             = 100.0f;    
    m_coopBotRatio                 = 50.0f;     
    m_coopBotCount                 = 16;        
    m_coopBotDifficulty            = 50.0f;     
    m_radioSpamInterval            = 6;         
    m_radioMaxSpamFlagCount        = 6;         
    m_radioBlockedDuration         = 30;        
    m_endOfRoundDelay              = 15;        
    m_numReservedSlots             = 0;         
    m_punkBuster                   = false;     
    m_ranked                       = false;     
    m_useGlobalRank                = true;      
    m_useGlobalUnlocks             = true;      
    m_friendlyFireWithMines        = false;     
    m_noVehicles                   = false;     

    setMaxPlayers(16);                          
}

 
 
bool ServerSettings::load()
/* RECON: different 33:28913 */ {
    if (m_configFile.empty()
        || !io::fileManager->fileExists(m_configFile))     
        return false;

    const bool useRelative = io::mainConsole->getUseRelativePaths();
    io::mainConsole->setUseRelativePaths(false);

    std::string out;
    io::mainConsole->run(m_configFile, "", "", "", "", "", "", "", "", out);   

    io::mainConsole->setUseRelativePaths(useRelative);
    return true;
}

 
 
bool ServerSettings::save()
/* RECON: different 33:13919 */ {
    if (m_configFile.empty())
        return false;
    io::IStream* stream = io::fileManager->open(m_configFile, io::FileMode(0), io::FileAccess(2), 0);
    if (!stream)
        return false;
    std::ostringstream text;
    save(text);
    const std::string script = text.str();
    const unsigned int written = stream->write(script.data(), static_cast<unsigned int>(script.size()));
    stream->release();
    return written == script.size();
}

 
 
 
 
void ServerSettings::save(std::ostream& out)
/* RECON: different 33:56902 */ {
    out << "sv.serverName \"" << m_serverName << '"' << std::endl;
    out << "sv.password \"" << m_password << '"' << std::endl;
    out << "sv.internet " << m_internet << std::endl;
    out << "sv.bandwidthChoke " << m_bandwidthChoke << std::endl;
    out << "sv.serverIP \"" << m_serverIP << "\"" << std::endl;
    out << "sv.serverPort " << m_serverPort << std::endl;
    out << "sv.welcomeMessage \"" << m_welcomeMessage << '"' << std::endl;
    out << "sv.punkBuster " << m_punkBuster << std::endl;
    out << "sv.allowFreeCam " << static_cast<int>(m_allowFreeCam) << std::endl;
    out << "sv.allowExternalViews " << static_cast<int>(m_allowExternalViews) << std::endl;
    out << "sv.allowNoseCam " << static_cast<int>(m_allowNoseCam) << std::endl;
    out << "sv.hitIndicator " << static_cast<int>(m_hitIndicator) << std::endl;
    out << "sv.maxPlayers " << m_maxPlayers << std::endl;
    out << "sv.numPlayersNeededToStart " << m_playersNeededToStart << std::endl;
    out << "sv.notEnoughPlayersRestartDelay " << m_notEnoughPlayersRestartDelay << std::endl;
    out << "sv.startDelay " << m_startDelay << std::endl;
    out << "sv.endDelay " << m_endDelay << std::endl;
    out << "sv.spawnTime " << m_spawnTime << std::endl;
    out << "sv.manDownTime " << m_manDownTime << std::endl;
    out << "sv.endOfRoundDelay " << m_endOfRoundDelay << std::endl;
    out << "sv.ticketRatio " << m_ticketRatio << std::endl;
    out << "sv.roundsPerMap " << m_roundsPerMap << std::endl;
    out << "sv.timeLimit " << m_timeLimit << std::endl;
    out << "sv.scoreLimit " << m_scoreLimit << std::endl;
    out << "sv.soldierFriendlyFire " << m_soldierFriendlyFire << std::endl;
    out << "sv.vehicleFriendlyFire " << m_vehicleFriendlyFire << std::endl;
    out << "sv.soldierSplashFriendlyFire " << m_soldierSplashFriendlyFire << std::endl;
    out << "sv.vehicleSplashFriendlyFire " << m_vehicleSplashFriendlyFire << std::endl;
    out << "sv.tkPunishEnabled " << m_tkPunishEnabled << std::endl;
    out << "sv.tkNumPunishToKick " << m_tkNumPunishToKick << std::endl;
    out << "sv.tkPunishByDefault " << m_tkPunishDefault << std::endl;
    out << "sv.votingEnabled " << m_votingEnabled << std::endl;
    out << "sv.voteTime " << m_voteTime << std::endl;
    out << "sv.minPlayersForVoting " << m_minPlayersForVoting << std::endl;
    out << "sv.teamVoteOnly " << m_teamVoteOnly << std::endl;
    out << "sv.gameSpyPort " << m_gameSpyPort << std::endl;
    out << "sv.allowNATNegotiation " << m_allowNATNegotiation << std::endl;
    out << "sv.interfaceIP " << m_interfaceIP << std::endl;
    out << "sv.autoRecord " << static_cast<int>(m_autoRecord) << std::endl;
    out << "sv.demoIndexURL \"" << m_demoIndexURL << '"' << std::endl;
    out << "sv.demoDownloadURL \"" << m_demoDownloadURL << '"' << std::endl;
    out << "sv.autoDemoHook \"" << m_autoDemoHook << '"' << std::endl;
    out << "sv.demoQuality " << m_demoQuality << std::endl;
    out << "sv.adminScript \"" << m_adminScript << '"' << std::endl;
    out << "sv.timeBeforeRestartMap " << m_timeBeforeRestartMap << std::endl;
    out << "sv.autoBalanceTeam " << m_autoBalanceTeam << std::endl;
    out << "sv.teamRatioPercent " << m_teamRatioPercent << std::endl;
    out << "sv.coopBotRatio " << m_coopBotRatio << std::endl;
    out << "sv.coopBotCount " << m_coopBotCount << std::endl;
    out << "sv.coopBotDifficulty " << m_coopBotDifficulty << std::endl;
    out << "sv.voipEnabled " << m_voipEnabled << std::endl;
    out << "sv.voipQuality " << m_voipQuality << std::endl;
    out << "sv.voipServerRemote " << m_voipServerRemote << std::endl;
    out << "sv.voipServerRemoteIP " << m_voipServerRemoteIP << std::endl;
    out << "sv.voipServerPort " << m_voipServerPort << std::endl;
    out << "sv.voipBFClientPort " << m_voipBFClientPort << std::endl;
    out << "sv.voipBFServerPort " << m_voipBFServerPort << std::endl;
    out << "sv.voipSharedPassword " << m_voipSharedPassword << std::endl;
    out << "sv.useGlobalRank " << m_useGlobalRank << std::endl;
    out << "sv.useGlobalUnlocks " << m_useGlobalUnlocks << std::endl;
    if (m_ranked)
        out << "sv.ranked " << m_ranked << std::endl;
    out << "sv.noVehicles " << m_noVehicles << std::endl;
    out << "sv.sponsorText \"" << m_sponsorText << '"' << std::endl;
    out << "sv.sponsorLogoURL \"" << m_sponsorLogoURL << '"' << std::endl;
    out << "sv.communityLogoURL \"" << m_communityLogoURL << '"' << std::endl;
    out << "sv.radioSpamInterval " << m_radioSpamInterval << std::endl;
    out << "sv.radioMaxSpamFlagCount " << m_radioMaxSpamFlagCount << std::endl;
    out << "sv.radioBlockedDurationTime " << m_radioBlockedDuration << std::endl;
    out << "sv.numReservedSlots " << m_numReservedSlots << std::endl;
    out << "sv.friendlyFireWithMines " << m_friendlyFireWithMines << std::endl;
}

 
 
ServerSettings* serverSettings = ServerSettings::instance();    

 
void ServerSettings::setTimeLimit(int value)
{
    char message[320];
    const int requested = (value < 0) ? 0 : value;
    const int previous  = m_timeLimit;                   
    m_timeLimit = requested;

    if (gameLogic == 0)
        return;
    if (!gameLogic->isServer())                                      
        return;
    if (gameLogic->getGameStatus() != GameStatus_Playing)            
        return;

    gameLogic->setNextStateChangeAtTick(                             
        gameLogic->getNextStateChangeAtTick() + 30 * (m_timeLimit - previous));    

    BeginRoundEvent* event = new BeginRoundEvent(
        gameLogic->getBeginRoundState(),                             
        gameLogic->getNextStateChangeAtTick(),                       
        serverSettings->getNoVehicles(),                             
        false);
    game->sendGameEventToAllConnected(event);                        
}

 
 
void ServerSettings::setEndOfRoundDelay(int value)
{
    int clamped = 15;
    if (value > 14)
    {
        clamped = value;
        if (value >= 31)
            clamped = 30;
    }
    m_endOfRoundDelay = clamped;                         
}

 
 
 
void ServerSettings::setEndDelay(int value)
{
    int clamped = 10;
    if (clamped < value)
        clamped = value;
    m_endDelay = clamped;
}

 
 
std::string ServerSettings::setMaxPlayers(int value)
/* RECON: different 33:62435 */ {
    IGameServer* server = 0;
    if (game != 0)
        server = (IGameServer*)game->queryInterface(IID_IGameServer);    

    if (value != m_maxPlayers && server != 0 && server->getInitComplete())    
        return std::string("Cannot change sv.maxPlayers while running.");

    int clamped = (value < 65) ? value : 64;               

    if (settings != 0)
    {
        const int commandLine = settings->intGet(std::string("GSCommandLineMaxNrOfPlayers"), 0);
        if (commandLine != 0)
        {
            m_maxPlayers = commandLine;                    
            return getEmptyString();
        }
        settings->intSet(std::string("GSMaxNrOfPlayers"), clamped);
    }
    m_maxPlayers = clamped;                                
    return getEmptyString();
}

 
 
void ServerSettings::setRanked(bool value)
/* RECON: different 33:20294 */ {
    if ((value && ai::g_aiInstance != 0)
        || !io::fileManager->fileExists(std::string("python/bf2/stats/medals.py"))
        || !io::fileManager->fileExists(std::string("python/bf2/stats/medal_data.py")))
    {
        m_ranked = false;                               
        return;
    }

    if (settings->boolGet(std::string("GSRanked"), false))
        m_ranked = true;
    else
        m_ranked = value;
}

 
 
bool ServerSettings::getRanked() const
/* RECON: different 33:61091 */ {
    if (ai::g_aiInstance != 0 || !m_internet)
        return false;

    std::string mode = settings->stringGet(std::string("GSGameMode"), std::string("gpm_cq"));
    if (compareIgnoreCase(mode, std::string("gpm_coop")) == 0)
        return false;

    return m_ranked;                                     
}

 
void ServerSettings::setAllowFreeCam(bool value)
{
    m_allowFreeCam = value;
    ServerInfo* info = serverInfo;
    info->m_block.allowFreeCam = value;
    info->internalSetDirty();
}

 
void ServerSettings::setAllowExternalViews(bool value)
{
    m_allowExternalViews = value;
    ServerInfo* info = serverInfo;
    info->m_block.allowExternalViews = value;
    info->internalSetDirty();
}

 
 
 
 
void ServerSettings::setAllowNoseCam(bool value)
{
    m_allowNoseCam = value;                              
    ServerInfo* info = serverInfo;
    info->m_block.allowNoseCam = value;
    info->internalSetDirty();
}

void ServerSettings::setHitIndicator(bool value)
{
    m_hitIndicator = value;                              
    ServerInfo* info = serverInfo;
    info->m_block.hitIndicator = value;
    info->internalSetDirty();
}

 
void ServerSettings::setTKPunishByDefault(bool value)
{
    m_tkPunishDefault = value;                           
    ServerInfo* info = serverInfo;
    info->m_block.tkPunishDefault = value;
    info->internalSetDirty();
}

void ServerSettings::setVotingEnabled(bool value)
{
    m_votingEnabled = value;                             
    ServerInfo* info = serverInfo;
    info->m_block.votingEnabled = (value != 0) ? 1 : 0;
    info->internalSetDirty();
}

void ServerSettings::setRadioSpamInterval(int value)
{
    m_radioSpamInterval = value;                         
    ServerInfo* info = serverInfo;
    info->m_block.radioSpamInterval = value;
    info->internalSetDirty();
}

void ServerSettings::setRadioMaxSpamFlagCount(int value)
{
    m_radioMaxSpamFlagCount = value;                     
    ServerInfo* info = serverInfo;
    info->m_block.radioMaxSpamFlagCount = value;
    info->internalSetDirty();
}

void ServerSettings::setRadioBlockedDurationTime(int value)
{
    m_radioBlockedDuration = value;                      
    ServerInfo* info = serverInfo;
    info->m_block.radioBlockedDuration = value;
    info->internalSetDirty();
}

 
std::string ServerSettings::setInternet(bool value)
/* RECON: different 33:63112 */ {
    IGameServer* server = 0;
    if (game != 0)
        server = (IGameServer*)game->queryInterface(IID_IGameServer);    

    if (value != m_internet)
    {
        if (server != 0 && server->getInitComplete())
            return std::string("Cannot change sv.internet while running.");
        m_internet = value;
    }
    return getEmptyString();
}

 
int ServerSettings::getNumReservedSlots() const
{
    return m_numReservedSlots;           
}

void ServerSettings::setFriendlyFireWithMines(bool value)
{
    m_friendlyFireWithMines = value;              
    serverInfo->m_block.friendlyFireWithMines = value;    
     
}

 
 
 
void ServerSettings::setTeamVoteOnly(bool value)
{
    m_teamVoteOnly = value;                              
    ServerInfo* info = serverInfo;
    info->m_block.teamVoteOnly = value;
    info->internalSetDirty();
}


 
 
 
const std::string& ServerSettings::getPassword() const
/* RECON: different 33:22375 */ {
    const std::string* result = &m_password;
    if (m_ranked)                                        
        return getEmptyString();
    return m_password;                                   
}


 
 
int ServerSettings::getMaxPlayers() const
{
    if (m_ranked)                        
    {
        const int current = m_maxPlayers;
        int result = 16;
        if (result < current)
            result = current;
        return result;
    }
    return m_maxPlayers;                 
}

 
 
int ServerSettings::getNumPlayersNeededToStart() const
{
    if (m_ranked)                        
        return (getMaxPlayers() >= 33 ? 1 : 0) * 2 + 6;
    return m_playersNeededToStart;       
}

 
 
float ServerSettings::getManDownTime() const
{
    return m_ranked ? 15.0f : m_manDownTime;
}

 
int ServerSettings::getTicketRatio() const
{
    return m_ranked ? 100 : m_ticketRatio;
}

 
float ServerSettings::getTeamRatioPercent() const
{
    return m_ranked ? 100.0f : m_teamRatioPercent;
}

 
 
 
float ServerSettings::getCoopBotRatio() const
{
    return m_ranked ? 50.0f : m_coopBotRatio;
}

 
 
 
int ServerSettings::getCoopBotCount() const
{
    return m_ranked ? 16 : m_coopBotCount;
}

 
float ServerSettings::getCoopBotDifficulty() const
{
    return m_ranked ? 50.0f : m_coopBotDifficulty;
}

 
 
bool ServerSettings::getUseGlobalUnlocks() const
{
    if (m_ranked)                        
        return true;
    return m_internet && m_useGlobalUnlocks;    
}

bool ServerSettings::getUseGlobalRank() const
/* RECON: different 33:44428 */ {
    int result = 0;
    if (m_ranked && m_internet)
    {
        if (m_useGlobalRank)
            result = 1;
    }
    return result != 0;
}

bool ServerSettings::getSvPunkBuster() const
/* RECON: different 33:26170 */ {
    bool result = false;
    if (!m_internet)
        return result;
    if (m_ranked)                                        
        return true;
    if (m_punkBuster)
        result = true;
    return result;
}

static int stub_36(int*) /* RECON: stub 33:26170 */ { int a[40]; a[0] = 0; a[1] = 0; stub_36(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_36(a); } return x+y+z; }  
bool ServerSettings::getNoVehicles()
{
    const char* defaultMode = "gpm_cq";
    const char* modeSetting = "GSGameMode";
    std::string mode(settings->stringGet(modeSetting, defaultMode));

    if (compareIgnoreCase(mode, "gpm_coop") == 0)
        m_noVehicles = false;            

    return m_noVehicles;
}

 
 
 
float ServerSettings::getSpawnTime()
{
    if (m_ranked)                        
        return RANKED_FIXED_SPAWN_TIME;  
    return m_spawnTime;                  
}

 
 
void ServerSettings::setCoopBotCount(int value)
/* RECON: unverified */ {
    int clamped = value;
    if (value >= 1)
    {
        if (value > 48)
            clamped = 48;
    }
    else
        clamped = 1;

    m_coopBotCount = clamped;                            

#if !DEDICATED
     
     
    GeneralSettings* generalSettings =
        static_cast<GeneralSettings*>(classManager->getSingleton(std::string("GeneralSettings")));    
    if (generalSettings)
    {
        generalSettings->setMaxBots(m_coopBotCount);         
        generalSettings->setCoopBotCount(m_coopBotCount);    
    }
#endif
}

 
 
 
 
void ServerSettings::setWelcomeMessage(const std::string& value)
{
    serverInfo->setWelcomeMsg(0, value);
    m_welcomeMessage = value;                            
}

 
std::string ServerSettings::setPassword(const std::string& value)
/* RECON: different 33:26636 */ {
    IGameServer* server = 0;
    if (game != 0)
        server = (IGameServer*)game->queryInterface(IID_IGameServer);    

    if (server == 0 || !server->getInitComplete())
    {
        m_password = value;
        return getEmptyString();
    }

    return std::string("Cannot change sv.setPassword while running.");
}

 
std::string ServerSettings::setServerPort(int value)
/* RECON: different 33:28752 */ {
    if (static_cast<unsigned int>(value) > 0xFFFFu)
        return std::string("illegal port value");

    IGameServer* server = 0;
    if (game != 0)
        server = (IGameServer*)game->queryInterface(IID_IGameServer);    

    if (server != 0 && server->getInitComplete())                        
        return std::string("Cannot change sv.serverPort while running.");

    m_serverPort = value;                                
    return getEmptyString();
}

 
 
std::string ServerSettings::setNoVehicles(bool value)
/* RECON: different 33:21365 */ {
    IGameServer* server = 0;
    if (game != 0)
        server = (IGameServer*)game->queryInterface(IID_IGameServer);    

    if (server == 0 || !server->getInitComplete())
    {
        m_noVehicles = value;
        return getEmptyString();
    }

    return std::string("Cannot change sv.noVehicles while running.");
}

 
 
std::string ServerSettings::setNumReservedSlots(int value)
/* RECON: different 33:26467 */ {
    IGameServer* server = 0;
    if (game != 0)
        server = (IGameServer*)game->queryInterface(IID_IGameServer);    

    if (server != 0 && server->getInitComplete())                        
        return std::string("Cannot change sv.numReservedSlots while running.");

    int wanted = value;
    if (value < 0)
        wanted = 0;

    if (wanted > getMaxPlayers() / 4)
        wanted = getMaxPlayers() / 4;                    

    m_numReservedSlots = wanted;                         
    return getEmptyString();
}

}  
}  
