/* RECON: partial 33:135 */ #line 1 "Game/GameServer/ServerInfo.cpp"
 

#include "ServerInfo.h"

#include <iostream>

#include "../../Core/StringUtil.h"                     
#include "../IGameLogic.h"                              
#include "ServerSettings.h"                             
#include "../../IO/BitStream.h"                         

namespace dice {
namespace hfe {

 
ServerInfoBlock::ServerInfoBlock()
    : gameName("bf2")
{
    requestResponse = 0;
    voipEnabled = 0;
    allowNoseCam = 0;
    hitIndicator = 0;
    tkPunishDefault = 1;
    allowFreeCam = 0;
    allowExternalViews = 0;
    voipServerAddress = 0;
    voipServerPort = 0;
    voipBFClientPort = 0;
    voipQuality = 0;
    radioSpamInterval = 6;
    radioMaxSpamFlagCount = 6;
    radioBlockedDuration = 30;
    gameSpyPort = 0;
    votingEnabled = 0;
    numPlayersNeededToStart = 0;
    friendlyFireWithMines = 0;
    teamVoteOnly = 1;
    noVehicles = 0;
    alwaysTrue = 0;
    roundsPerMap = 0;
    spawnTime = 0;
    timeLimit = 0;
    ticketRatio = 0;
    teamRatioPercent = 0;
    autoBalanceTeam = 1;
    useGlobalUnlocks = 1;
    coopBotRatio = 50;
    coopBotCount = 16;
    coopBotDifficulty = 50;
    welcomeMessages.push_back(std::string("Welcome to yet another BF2 server"));
}

 
ServerInfo* ServerInfo::instance()
/* RECON: different 33:16556 */ {
    static ServerInfo obj;
    return &obj;
}

ServerInfo::ServerInfo()
    : m_dirty(false)
{
}

 
 
ServerInfo::~ServerInfo()
{
}

const std::string& ServerInfo::getWelcomeMsg(int index) const
{
    if (static_cast<unsigned int>(index) >= m_block.welcomeMessages.size())
        return getEmptyString();
    return m_block.welcomeMessages[index];
}

 
 
void ServerInfo::setWelcomeMsg(int index, const std::string& message)
/* RECON: different 33:65470 */ {
    if (static_cast<unsigned int>(index) > 2)
        return;
    const unsigned int count = static_cast<unsigned int>(index) + 1;
    if (count >= m_block.welcomeMessages.size())
        m_block.welcomeMessages.insert(m_block.welcomeMessages.end(),
                                       count - m_block.welcomeMessages.size(), std::string());
    else
        m_block.welcomeMessages.erase(m_block.welcomeMessages.begin() + count,
                                      m_block.welcomeMessages.end());
    m_block.welcomeMessages[index] = std::string(message, 0, 0x100);
    internalSetDirty();
}

const std::string& ServerInfo::getGameName() const { return m_block.gameName; }

 
void ServerInfo::setGameName(const std::string& name)
{
    m_block.gameName = std::string(name, 0, 32);
    internalSetDirty();
}

 
bool ServerInfo::isDirty() const        { return m_dirty; }
void ServerInfo::setDirty(bool dirty)   { m_dirty = dirty; }
void ServerInfo::internalSetDirty()     { m_dirty = true; }

 
void ServerInfo::getDataBlock(const void** outData, unsigned int* outSize, bool full)
{
    generateDataBlock(full);
    *outData = &m_dataBlock[0];
    *outSize = static_cast<unsigned int>(m_dataBlock.size());
}

unsigned char ServerInfo::getRequestResponse() { return m_block.requestResponse; }

 
namespace {
inline bool readBool(io::BitStream& stream)
/* RECON: unverified */ {
    int bit = 0;
    stream.readBits(&bit, 1);
    return bit == 1;
}
inline unsigned short readU16(io::BitStream& stream)
/* RECON: unverified */ {
    int value = 0;
    stream.readBits(&value, 16);
    return static_cast<unsigned short>(value);
}
inline unsigned int readU32(io::BitStream& stream)
/* RECON: unverified */ {
    int value = 0;
    stream.readBits(&value, 32);
    return static_cast<unsigned int>(value);
}
inline int readSigned(io::BitStream& stream)                     
/* RECON: unverified */ {
    int sign = 0;
    stream.readBits(&sign, 1);
    int magnitude = 0;
    stream.readBits(&magnitude, 31);
    return sign == 1 ? -magnitude : magnitude;
}
 
 
 
inline void readString(io::BitStream& stream, std::string& out)
/* RECON: unverified */ {
    const unsigned short length = readU16(stream);
    if (length)
    {
        std::vector<unsigned char> buffer(length, 0);
        stream.readBits(&buffer[0], 8u * length);
        out.assign(reinterpret_cast<const char*>(&buffer[0]), length);
    }
    else
        out.resize(0);
}
}  

void ServerInfo::generateDataBlock(bool full)  // [CHOSEN, not recovered] clearing of m_dirty left out
{
    m_dataBlock.resize(895);                          

     
    m_block.requestResponse = full;
    gameLogic->getVoipServerInfo(m_block.voipEnabled, m_block.voipServerAddress,
                                 m_block.voipServerPort, m_block.voipBFClientPort,
                                 m_block.voipQuality);
    m_block.allowFreeCam           = serverSettings->m_allowFreeCam;              
    m_block.allowExternalViews     = serverSettings->m_allowExternalViews;        
    m_block.allowNoseCam           = serverSettings->m_allowNoseCam;              
    m_block.hitIndicator           = serverSettings->m_hitIndicator;              
    m_block.tkPunishDefault        = serverSettings->m_tkPunishDefault;           
    m_block.gameSpyPort            = serverSettings->getGameSpyPort();
    m_block.gameName               = serverSettings->m_configFile;
    m_block.radioSpamInterval      = serverSettings->m_radioSpamInterval;         
    m_block.radioMaxSpamFlagCount  = serverSettings->m_radioMaxSpamFlagCount;     
    m_block.radioBlockedDuration   = serverSettings->m_radioBlockedDuration;      
    m_block.votingEnabled          = serverSettings->m_votingEnabled;             
    m_block.numPlayersNeededToStart = (unsigned short)serverSettings->getNumPlayersNeededToStart();
    m_block.friendlyFireWithMines  = serverSettings->m_friendlyFireWithMines;     
    m_block.teamVoteOnly           = serverSettings->m_teamVoteOnly;              
    m_block.noVehicles             = serverSettings->getNoVehicles();             
    m_block.alwaysTrue             = 1;
    m_block.roundsPerMap           = serverSettings->m_roundsPerMap;              
    m_block.spawnTime              = (int)serverSettings->getSpawnTime();         
    m_block.timeLimit              = serverSettings->m_timeLimit;                 
    m_block.ticketRatio            = serverSettings->getTicketRatio();
    m_block.teamRatioPercent       = (int)serverSettings->getTeamRatioPercent();  
    m_block.autoBalanceTeam        = serverSettings->m_autoBalanceTeam;           
    m_block.useGlobalUnlocks       = serverSettings->getUseGlobalUnlocks();
    m_block.coopBotRatio           = (int)serverSettings->getCoopBotRatio();      
    m_block.coopBotCount           = serverSettings->getCoopBotCount();
    m_block.coopBotDifficulty      = (int)serverSettings->getCoopBotDifficulty();    

     
    io::BitStream stream(&m_dataBlock[0], (unsigned int)m_dataBlock.size());
    char text[320];  // [CHOSEN, not recovered] unused buffer for stack size
    stream.writeString(m_block.gameName);
    setWelcomeMsg(0, serverSettings->m_welcomeMessage);    
    stream.writeUnsigned(static_cast<unsigned short>(m_block.welcomeMessages.size()), 16);
    for (unsigned short i = 0; i < static_cast<unsigned short>(m_block.welcomeMessages.size()); ++i)
        stream.writeString(m_block.welcomeMessages[i]);
    stream.writeBool(m_block.requestResponse != 0);
    stream.writeBool(m_block.voipEnabled);
    stream.writeBool(m_block.allowNoseCam != 0);
    stream.writeBool(m_block.hitIndicator != 0);
    stream.writeBool(m_block.tkPunishDefault != 0);
    stream.writeBool(m_block.allowFreeCam != 0);
    stream.writeBool(m_block.allowExternalViews != 0);
    stream.writeUnsigned(m_block.voipServerAddress, 32);
    stream.writeUnsigned(m_block.voipServerPort, 16);
    stream.writeUnsigned(m_block.voipBFClientPort, 16);
    stream.writeSigned(m_block.voipQuality);
    stream.writeUnsigned(m_block.gameSpyPort, 16);
    stream.writeSigned(m_block.radioSpamInterval);
    stream.writeSigned(m_block.radioMaxSpamFlagCount);
    stream.writeSigned(m_block.radioBlockedDuration);
    stream.writeBool(m_block.useContentChecking != 0);
    stream.writeBool(m_block.votingEnabled != 0);
    stream.writeUnsigned(m_block.numPlayersNeededToStart, 16);
    stream.writeBool(m_block.friendlyFireWithMines != 0);
    stream.writeBool(m_block.teamVoteOnly != 0);
    stream.writeBool(m_block.noVehicles != 0);
    stream.writeBool(m_block.alwaysTrue != 0);
    stream.writeSigned(m_block.roundsPerMap);
    stream.writeSigned(m_block.spawnTime);
    stream.writeSigned(m_block.timeLimit);
    stream.writeSigned(m_block.ticketRatio);
    stream.writeSigned(m_block.teamRatioPercent);
    stream.writeBool(m_block.autoBalanceTeam != 0);
    stream.writeBool(m_block.useGlobalUnlocks != 0);
    stream.writeSigned(m_block.coopBotRatio);
    stream.writeSigned(m_block.coopBotCount);
    stream.writeSigned(m_block.coopBotDifficulty);

     
    const unsigned int bytes = (stream.getBitPosition() + 7) / 8;
    m_dataBlock.resize(bytes);
}

 
 
 
void ServerInfo::updateFromDataBlock(const unsigned char* data, unsigned int size)
{
    {
        char text[320];  // [CHOSEN, not recovered] unused buffer for stack size
    }
    io::BitStream stream(const_cast<unsigned char*>(data), size);
    stream.setReadMode();                             
    stream.setBitSize(8 * size);

    stream.readString(m_block.gameName);

    unsigned short count;
    stream.readShort(count);
    m_block.welcomeMessages.resize(count);
    for (unsigned short i = 0; i < count; ++i)
        stream.readString(m_block.welcomeMessages[i]);

    m_block.requestResponse         = stream.readBool();
    m_block.voipEnabled             = stream.readBool();
    m_block.allowNoseCam            = stream.readBool();
    m_block.hitIndicator            = stream.readBool();
    m_block.tkPunishDefault         = stream.readBool();
    m_block.allowFreeCam            = stream.readBool();
    m_block.allowExternalViews      = stream.readBool();
    m_block.voipServerAddress       = stream.readUnsigned(32);
    stream.readShort(m_block.voipServerPort);
    stream.readShort(m_block.voipBFClientPort);
    stream.readSigned(m_block.voipQuality);
    stream.readShort(m_block.gameSpyPort);
    stream.readSigned(m_block.radioSpamInterval);
    stream.readSigned(m_block.radioMaxSpamFlagCount);
    stream.readSigned(m_block.radioBlockedDuration);
    m_block.useContentChecking      = stream.readBool();
    m_block.votingEnabled           = stream.readBool();
    stream.readShort(m_block.numPlayersNeededToStart);
    m_block.friendlyFireWithMines   = stream.readBool();
    m_block.teamVoteOnly            = stream.readBool();
    m_block.noVehicles              = stream.readBool();
    m_block.alwaysTrue              = stream.readBool();
    stream.readSigned(m_block.roundsPerMap);
    stream.readSigned(m_block.spawnTime);
    stream.readSigned(m_block.timeLimit);
    stream.readSigned(m_block.ticketRatio);
    stream.readSigned(m_block.teamRatioPercent);
    m_block.autoBalanceTeam         = stream.readBool();
    m_block.useGlobalUnlocks        = stream.readBool();
    stream.readSigned(m_block.coopBotRatio);
    stream.readSigned(m_block.coopBotCount);
    stream.readSigned(m_block.coopBotDifficulty);

    {
        char text[240];  // [CHOSEN, not recovered] unused buffer for stack size
    }
    gameLogic->storeVoipServerInfo(m_block.voipEnabled, m_block.voipServerAddress,
                                   m_block.voipServerPort, m_block.voipBFClientPort,
                                   m_block.voipQuality);                     
}

 
ServerInfo* serverInfo = ServerInfo::instance();

}  
}  
