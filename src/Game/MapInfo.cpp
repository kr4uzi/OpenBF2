/* RECON: partial 33:119 */ #line 1 "Game/MapInfo.cpp"
#include <iostream>
#include "MapInfo.h"

#include "../Core/StringUtil.h"
#include "../Core/Debug.h"
#include "../IO/BitStream.h"

namespace dice {
namespace hfe {
MapInfo::MapInfo()
    : m_maxNumberOfPlayers(16), m_commanderEnabled(true), m_challengeOrdinal(0), m_netBufferDirty(true)
{
}

void MapInfo::clear()
{
    m_gameMode = m_levelPath = m_mapName = getEmptyString();
    m_maxNumberOfPlayers = 16;
    m_commanderEnabled   = true;
    m_field18            = false;
    m_netBufferDirty     = true;
} 

int  MapInfo::getMaxNumberOfPlayers() const      /* RECON: unverified */ { return m_maxNumberOfPlayers; } 

void MapInfo::setMaxNumberOfPlayers(int v)       { m_maxNumberOfPlayers = v; m_netBufferDirty = true; } 

const std::string& MapInfo::getGameMode() const  { return m_gameMode;  } 

void MapInfo::setGameMode(const std::string& v)  { m_gameMode  = v; m_netBufferDirty = true; } 

const std::string& MapInfo::getLevelPath() const { return m_levelPath; } 

void MapInfo::setLevelPath(const std::string& v) { m_levelPath = v; m_netBufferDirty = true; } 

const std::string& MapInfo::getMapName() const   { return m_mapName;   } 

void MapInfo::setMapName(const std::string& v)   { m_mapName   = v; m_netBufferDirty = true; } 

bool MapInfo::getCommanderEnabled() const
{
    return m_commanderEnabled;
} 

void MapInfo::setCommanderEnabled(bool value)
{
    m_commanderEnabled = value;
    m_netBufferDirty = true;
} 

void MapInfo::setFromDataBlock(const void* data, unsigned int size)
{
    io::BitStream bs(static_cast<unsigned char*>(const_cast<void*>(data)), size);
    bs.setReadMode();
    bs.setBitSize(8 * size);

    bs.readString(m_gameMode);
    bs.readString(m_levelPath);
    bs.readString(m_mapName);
    bs.readSigned(m_maxNumberOfPlayers);
    m_commanderEnabled = bs.readBool();
    bs.readSigned(m_challengeOrdinal);
    m_field18 = bs.readBool();
    m_field19 = bs.readBool();
    BF_ASSERT(bs.getErrorStatus() == io::BSNoError); // BF2_r.exe line 55
} 
/* RECON_SIMILAR 33:61642 -> 33:59547 dice::hfe::DemoAvailableInfo::getNetBuffer() src/Game/DemoAvailableInfo.cpp [11/15] */
const void* MapInfo::getNetBuffer()
{
    if (m_netBufferDirty)
        updateNetBuffer();
    return &m_netBuffer[0];
} 
/* RECON_SIMILAR 33:28887 -> 33:50990 dice::hfe::DemoAvailableInfo::getNetBufferSize() src/Game/DemoAvailableInfo.cpp [12/16] */
int MapInfo::getNetBufferSize()
{
    if (m_netBufferDirty)
        updateNetBuffer();
    return (int)m_netBuffer.size();
} 

int  MapInfo::getChallengeOrdinal() const        { return m_challengeOrdinal;   } 

void MapInfo::setChallengeOrdinal(int v)         { m_challengeOrdinal = v; } 

void MapInfo::updateNetBuffer()
{
    m_netBuffer.resize(369, 0);
    io::BitStream bs(&m_netBuffer[0], static_cast<unsigned int>(m_netBuffer.size()));

    bs.writeString(std::string(m_gameMode, 0, 32));
    bs.writeString(std::string(m_levelPath, 0, 256));
    bs.writeString(std::string(m_mapName, 0, 64));
    bs.writeSigned(m_maxNumberOfPlayers);
    bs.writeBool(m_commanderEnabled);
    bs.writeSigned(m_challengeOrdinal);
    bs.writeBool(m_field18);
    bs.writeBool(m_field19);
    BF_ASSERT(bs.getErrorStatus() == io::BSNoError); // BF2_r.exe line 89
    int bytes = (bs.getBitPosition() + 7) / 8;
    m_netBuffer.resize(bytes, 0);
    m_netBufferDirty = false;
} 
}
}
