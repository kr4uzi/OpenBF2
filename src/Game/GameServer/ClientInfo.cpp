#include <iostream>
#include "ClientInfo.h"

#include "../../Core/Debug.h"
#include "../../IO/BitStream.h"

namespace dice {
namespace hfe {
ClientInfo::ClientInfo()
    : m_playerName("Player")
    , m_clanTag("")
    , m_playerNameHash(0)
    , m_profileId(-1)
    , m_gameSpyAuthString()
    , m_usesVoip(false)
    , m_shouldUpdateNetBuffer(true)

{
}

void ClientInfo::setGameSpyAuth(const std::string& auth)
{
    m_gameSpyAuthString = auth;

    for (std::string::size_type i = m_gameSpyAuthString.find('+', 0); i != std::string::npos;
         i = m_gameSpyAuthString.find('+', i))
        m_gameSpyAuthString.replace(i, 1, "[");
    for (std::string::size_type i = m_gameSpyAuthString.find('/', 0); i != std::string::npos;
         i = m_gameSpyAuthString.find('/', i))
        m_gameSpyAuthString.replace(i, 1, "]");
    for (std::string::size_type i = m_gameSpyAuthString.find('=', 0); i != std::string::npos;
         i = m_gameSpyAuthString.find('=', i))
        m_gameSpyAuthString.replace(i, 1, "_");

    m_shouldUpdateNetBuffer = true;
}

void ClientInfo::setFromDataBlock(const void* data, unsigned int size)
/* recon:slot_33_30676 */ {
    io::BitStream bs(static_cast<unsigned char*>(const_cast<void*>(data)), size);
    bs.setReadMode();
    bs.setBitSize(8 * size);

    bs.readString(m_playerName);
    m_playerNameHash = bs.readUnsigned(32);
    bs.readSigned(m_profileId);
    bs.readString(m_clanTag);
    bs.readString(m_gameSpyAuthString);
    m_usesVoip = bs.readBool();
    BF_ASSERT(bs.getErrorStatus() == io::BSNoError); // BF2_r.exe line 28
} /* end:slot_33_30676 */
/* RECON_SIMILAR 33:51921 -> 33:61642 dice::hfe::MapInfo::getNetBuffer() src/Game/MapInfo.cpp [11/15] */
const unsigned char* ClientInfo::getNetBuffer()
/* recon:slot_33_51921 */ {
    if (m_shouldUpdateNetBuffer)
        updateNetBuffer();
    return &m_netBuffer[0];
} /* end:slot_33_51921 */
/* RECON_SIMILAR 33:40142 -> 33:50990 dice::hfe::DemoAvailableInfo::getNetBufferSize() src/Game/DemoAvailableInfo.cpp [12/16] */
unsigned int ClientInfo::getNetBufferSize()
/* recon:slot_33_40142 */ {
    if (m_shouldUpdateNetBuffer)
        updateNetBuffer();
    return static_cast<unsigned int>(m_netBuffer.size());
} /* end:slot_33_40142 */

void ClientInfo::updateNetBuffer()
/* recon:slot_33_25724 */ {
    m_netBuffer.resize(198, 0);
    io::BitStream bs(&m_netBuffer[0], static_cast<unsigned int>(m_netBuffer.size()));

    bs.writeString(std::string(m_playerName, 0, 64));
    bs.writeUnsigned(m_playerNameHash, 32);
    bs.writeSigned(m_profileId);
    bs.writeString(std::string(m_clanTag, 0, 32));
    bs.writeString(std::string(m_gameSpyAuthString, 0, 92));
    bs.writeBool(m_usesVoip);
    BF_ASSERT(bs.getErrorStatus() == io::BSNoError); // BF2_r.exe line 52
    int bytes = (bs.getBitPosition() + 7) / 8;
    m_netBuffer.resize(bytes, 0);
    m_shouldUpdateNetBuffer = false;
} /* end:slot_33_25724 */
}
}
