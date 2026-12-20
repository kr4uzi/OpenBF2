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
/* recon:slot_33_65410 */ {
    m_gameMode = m_levelPath = m_mapName = getEmptyString();
    m_maxNumberOfPlayers = 16;
    m_commanderEnabled   = true;
    m_field18            = false;
    m_netBufferDirty     = true;
} /* end:slot_33_65410 */

int  MapInfo::getMaxNumberOfPlayers() const      /* recon:slot_33_21537 */ { return m_maxNumberOfPlayers; } /* end:slot_33_21537 */

void MapInfo::setMaxNumberOfPlayers(int v)       /* recon:slot_33_28857 */ { m_maxNumberOfPlayers = v; m_netBufferDirty = true; } /* end:slot_33_28857 */

const std::string& MapInfo::getGameMode() const  /* recon:slot_33_44757 */ { return m_gameMode;  } /* end:slot_33_44757 */

void MapInfo::setGameMode(const std::string& v)  /* recon:slot_33_16361 */ { m_gameMode  = v; m_netBufferDirty = true; } /* end:slot_33_16361 */

const std::string& MapInfo::getLevelPath() const /* recon:slot_33_50498 */ { return m_levelPath; } /* end:slot_33_50498 */

void MapInfo::setLevelPath(const std::string& v) /* recon:slot_33_65475 */ { m_levelPath = v; m_netBufferDirty = true; } /* end:slot_33_65475 */

const std::string& MapInfo::getMapName() const   /* recon:slot_33_20920 */ { return m_mapName;   } /* end:slot_33_20920 */

void MapInfo::setMapName(const std::string& v)   /* recon:slot_33_49916 */ { m_mapName   = v; m_netBufferDirty = true; } /* end:slot_33_49916 */

bool MapInfo::getCommanderEnabled() const
/* recon:slot_33_23578 */ {
    return m_commanderEnabled;
} /* end:slot_33_23578 */

void MapInfo::setCommanderEnabled(bool value)
/* recon:slot_33_44482 */ {
    m_commanderEnabled = value;
    m_netBufferDirty = true;
} /* end:slot_33_44482 */

void MapInfo::setFromDataBlock(const void* data, unsigned int size)
/* recon:slot_33_39785 */ {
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
} /* end:slot_33_39785 */
/* RECON_SIMILAR 33:61642 -> 33:59547 dice::hfe::DemoAvailableInfo::getNetBuffer() src/Game/DemoAvailableInfo.cpp [11/15] */
const void* MapInfo::getNetBuffer()
/* recon:slot_33_61642 */ {
    if (m_netBufferDirty)
        updateNetBuffer();
    return &m_netBuffer[0];
} /* end:slot_33_61642 */
/* RECON_SIMILAR 33:28887 -> 33:50990 dice::hfe::DemoAvailableInfo::getNetBufferSize() src/Game/DemoAvailableInfo.cpp [12/16] */
int MapInfo::getNetBufferSize()
/* recon:slot_33_28887 */ {
    if (m_netBufferDirty)
        updateNetBuffer();
    return (int)m_netBuffer.size();
} /* end:slot_33_28887 */

int  MapInfo::getChallengeOrdinal() const        /* recon:slot_33_30844 */ { return m_challengeOrdinal;   } /* end:slot_33_30844 */

void MapInfo::setChallengeOrdinal(int v)         /* recon:slot_33_30792 */ { m_challengeOrdinal = v; } /* end:slot_33_30792 */

void MapInfo::updateNetBuffer()
/* recon:slot_33_26823 */ {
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
} /* end:slot_33_26823 */
}
}
