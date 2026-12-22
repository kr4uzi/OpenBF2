/* RECON: partial 33:135 */ #line 1 "Game/GameServer/ServerInfo.cpp"
 

#include "ServerInfo.h"

#include "../../Core/StringUtil.h"                     
#include "../IGameLogic.h"                              
#include "ServerSettings.h"                             
#include "../../IO/BitStream.h"                         

namespace dice {
namespace hfe {

 
ServerInfoBlock::ServerInfoBlock()
    : gameName("bf2")
/* RECON: different 33:33634 33:59011 */ {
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
    useContentChecking = 0;                           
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
    static ServerInfo s_instance;
    return &s_instance;
}

ServerInfo::ServerInfo()
    : m_dirty(false)
{
}

 
 
ServerInfo::~ServerInfo()
/* RECON: unverified */ {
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
/* RECON: different 33:68275 */ {
    generateDataBlock(full);
    *outData = m_dataBlock.empty() ? 0 : &m_dataBlock[0];
    *outSize = static_cast<unsigned int>(m_dataBlock.size());
}

unsigned char ServerInfo::getRequestResponse() const /* RECON: unverified */ { return m_block.requestResponse; }

 
namespace {
inline void writeBool(io::BitStream& stream, bool value)
/* RECON: unverified */ {
    int bit = value ? 1 : 0;
    stream.writeBits(&bit, 1);
}
inline void writeU16(io::BitStream& stream, unsigned short value)
/* RECON: unverified */ {
    unsigned short v = value;
    stream.writeBits(&v, 16);
}
inline void writeSigned(io::BitStream& stream, int value)
/* RECON: unverified */ {
    if (value < 0)
    {
        int sign = 1;
        stream.writeBits(&sign, 1);
        int magnitude = -value;
        stream.writeBits(&magnitude, 31);
    }
    else
    {
        int sign = 0;
        stream.writeBits(&sign, 1);
        int magnitude = value;
        stream.writeBits(&magnitude, 31);
    }
}
inline void writeString(io::BitStream& stream, const std::string& text)
/* RECON: unverified */ {
    writeU16(stream, (unsigned short)text.size());
    stream.writeBits(text.c_str(), 8 * (unsigned int)text.size());    
}

 
 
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

void ServerInfo::generateDataBlock(bool full)
/* RECON: different 33:17175 */ {
    m_dataBlock.resize(895);                          

     
    m_block.requestResponse = full ? 1 : 0;
    {
        bool enabled = m_block.voipEnabled != 0;
        gameLogic->getVoipServerInfo(enabled, m_block.voipServerAddress, m_block.voipServerPort,
                                     m_block.voipBFClientPort, m_block.voipQuality);    
        m_block.voipEnabled = enabled ? 1 : 0;
    }
    m_block.allowFreeCam           = serverSettings->m_allowFreeCam;              
    m_block.allowExternalViews     = serverSettings->m_allowExternalViews;        
    m_block.allowNoseCam           = serverSettings->m_allowNoseCam;              
    m_block.hitIndicator           = serverSettings->m_hitIndicator;              
    m_block.tkPunishDefault        = serverSettings->m_tkPunishDefault;           
    m_block.gameSpyPort            = (unsigned short)serverSettings->m_gameSpyPort;    
    m_block.gameName.assign(serverSettings->m_serverName);                        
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
    writeString(stream, m_block.gameName);
    setWelcomeMsg(0, serverSettings->m_welcomeMessage);    
    writeU16(stream, (unsigned short)m_block.welcomeMessages.size());
    for (unsigned int i = 0; i < m_block.welcomeMessages.size(); ++i)
        writeString(stream, m_block.welcomeMessages[i]);
    writeBool(stream, m_block.requestResponse != 0);
    writeBool(stream, m_block.voipEnabled != 0);
    writeBool(stream, m_block.allowNoseCam != 0);
    writeBool(stream, m_block.hitIndicator != 0);
    writeBool(stream, m_block.tkPunishDefault != 0);
    writeBool(stream, m_block.allowFreeCam != 0);
    writeBool(stream, m_block.allowExternalViews != 0);
    {
        unsigned int address = m_block.voipServerAddress;
        stream.writeBits(&address, 32);
    }
    writeU16(stream, m_block.voipServerPort);
    writeU16(stream, m_block.voipBFClientPort);
    writeSigned(stream, m_block.voipQuality);
    writeU16(stream, m_block.gameSpyPort);
    writeSigned(stream, m_block.radioSpamInterval);
    writeSigned(stream, m_block.radioMaxSpamFlagCount);
    writeSigned(stream, m_block.radioBlockedDuration);
    writeBool(stream, m_block.useContentChecking != 0);
    writeBool(stream, m_block.votingEnabled != 0);
    writeU16(stream, m_block.numPlayersNeededToStart);
    writeBool(stream, m_block.friendlyFireWithMines != 0);
    writeBool(stream, m_block.teamVoteOnly != 0);
    writeBool(stream, m_block.noVehicles != 0);
    writeBool(stream, m_block.alwaysTrue != 0);
    writeSigned(stream, m_block.roundsPerMap);
    writeSigned(stream, m_block.spawnTime);
    writeSigned(stream, m_block.timeLimit);
    writeSigned(stream, m_block.ticketRatio);
    writeSigned(stream, m_block.teamRatioPercent);
    writeBool(stream, m_block.autoBalanceTeam != 0);
    writeBool(stream, m_block.useGlobalUnlocks != 0);
    writeSigned(stream, m_block.coopBotRatio);
    writeSigned(stream, m_block.coopBotCount);
    writeSigned(stream, m_block.coopBotDifficulty);

     
    const unsigned int bytes = (stream.getBitPosition() + 7) >> 3;    
    m_dataBlock.resize(bytes);                         

     
     
     
     
    m_dirty = false;                                   
}

 
 
 
void ServerInfo::updateFromDataBlock(const unsigned char* data, unsigned int size)
/* RECON: different 33:11453 */ {
    io::BitStream stream(const_cast<unsigned char*>(data), size);
    stream.setReadMode();                             
    stream.setBitSize(8 * size);

    readString(stream, m_block.gameName);

    const unsigned short count = readU16(stream);
    m_block.welcomeMessages.resize(count);
    for (unsigned short i = 0; i < count; ++i)
        readString(stream, m_block.welcomeMessages[i]);

    m_block.requestResponse         = readBool(stream) ? 1 : 0;
    m_block.voipEnabled             = readBool(stream) ? 1 : 0;
    m_block.allowNoseCam            = readBool(stream) ? 1 : 0;
    m_block.hitIndicator            = readBool(stream) ? 1 : 0;
    m_block.tkPunishDefault         = readBool(stream) ? 1 : 0;
    m_block.allowFreeCam            = readBool(stream) ? 1 : 0;
    m_block.allowExternalViews      = readBool(stream) ? 1 : 0;
    m_block.voipServerAddress       = readU32(stream);
    m_block.voipServerPort          = readU16(stream);
    m_block.voipBFClientPort        = readU16(stream);
    m_block.voipQuality             = readSigned(stream);
    m_block.gameSpyPort             = readU16(stream);
    m_block.radioSpamInterval       = readSigned(stream);
    m_block.radioMaxSpamFlagCount   = readSigned(stream);
    m_block.radioBlockedDuration    = readSigned(stream);
    m_block.useContentChecking      = readBool(stream) ? 1 : 0;
    m_block.votingEnabled           = readBool(stream) ? 1 : 0;
    m_block.numPlayersNeededToStart = readU16(stream);
    m_block.friendlyFireWithMines   = readBool(stream) ? 1 : 0;
    m_block.teamVoteOnly            = readBool(stream) ? 1 : 0;
    m_block.noVehicles              = readBool(stream) ? 1 : 0;
    m_block.alwaysTrue              = readBool(stream) ? 1 : 0;
    m_block.roundsPerMap            = readSigned(stream);
    m_block.spawnTime               = readSigned(stream);
    m_block.timeLimit               = readSigned(stream);
    m_block.ticketRatio             = readSigned(stream);
    m_block.teamRatioPercent        = readSigned(stream);
    m_block.autoBalanceTeam         = readBool(stream) ? 1 : 0;
    m_block.useGlobalUnlocks        = readBool(stream) ? 1 : 0;
    m_block.coopBotRatio            = readSigned(stream);
    m_block.coopBotCount            = readSigned(stream);
    m_block.coopBotDifficulty       = readSigned(stream);

    gameLogic->storeVoipServerInfo(m_block.voipEnabled != 0, m_block.voipServerAddress,
                                   m_block.voipServerPort, m_block.voipBFClientPort,
                                   m_block.voipQuality);                     
}

 
ServerInfo* serverInfo = ServerInfo::instance();

}  
}  
