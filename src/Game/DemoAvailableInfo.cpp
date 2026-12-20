#include <iostream>
#include "DemoAvailableInfo.h"

#include "../Core/StringUtil.h"
#include "../Core/Debug.h"
#include "../IO/BitStream.h"

#include <cstring>

namespace dice {
namespace hfe {
namespace {
inline unsigned int shorter(unsigned int a, unsigned int b)
{
    return a < b ? a : b;
}
}

DemoAvailableInfo::DemoAvailableInfo()
    : m_url()
    , m_mapName()
    , m_dirty(true)
    , m_netBuffer()
{
}

void DemoAvailableInfo::clear()
/* recon:slot_33_47493 */ {
    m_url = (m_mapName = getEmptyString());
} /* end:slot_33_47493 */

const std::string& DemoAvailableInfo::getUrl() const /* recon:slot_33_42536 */ { return m_url; } /* end:slot_33_42536 */

void DemoAvailableInfo::setUrl(const std::string& url)
/* recon:slot_33_14480 */ {
    m_url = url;
    m_dirty = true;
} /* end:slot_33_14480 */

const std::string& DemoAvailableInfo::getMapName() const /* recon:slot_33_57665 */ { return m_mapName; } /* end:slot_33_57665 */
/* RECON_SIMILAR 33:52821 -> 33:49916 dice::hfe::MapInfo::setMapName(std::basic_string<char, std::char_traits<char>, std::allocator<char> > const&) src/Game/MapInfo.cpp [12/12] */
void DemoAvailableInfo::setMapName(const std::string& mapName)
/* recon:slot_33_52821 */ {
    m_mapName = mapName;
    m_dirty = true;
} /* end:slot_33_52821 */

void DemoAvailableInfo::setFromDataBlock(const void* data, unsigned int size)
/* recon:slot_33_42716 */ {
    io::BitStream bs(static_cast<unsigned char*>(const_cast<void*>(data)), size);
    bs.setReadMode();
    bs.setBitSize(8 * size);

    char buffer[257];
    const unsigned int urlLen = bs.readUnsigned(8);
    BF_ASSERT(urlLen < 256); // BF2_r.exe line 36
    std::memset(buffer, 0, sizeof(buffer));
    for (unsigned int i = 0; i < urlLen; ++i)
        buffer[i] = static_cast<char>(bs.readUnsigned(8));
    m_url = buffer;

    const unsigned int mapNameLen = bs.readUnsigned(8);
    BF_ASSERT(mapNameLen < 256); // BF2_r.exe line 43
    std::memset(buffer, 0, sizeof(buffer));
    for (unsigned int i = 0; i < mapNameLen; ++i)
        buffer[i] = static_cast<char>(bs.readUnsigned(8));
    m_mapName = buffer;

    BF_ASSERT(bs.getErrorStatus() == io::BSNoError); // BF2_r.exe line 49
} /* end:slot_33_42716 */
/* RECON_SIMILAR 33:59547 -> 33:61642 dice::hfe::MapInfo::getNetBuffer() src/Game/MapInfo.cpp [11/15] */
const void* DemoAvailableInfo::getNetBuffer()
/* recon:slot_33_59547 */ {
    if (m_dirty)
        updateNetBuffer();
    return &m_netBuffer[0];
} /* end:slot_33_59547 */
/* RECON_SIMILAR 33:50990 -> 33:40142 dice::hfe::ClientInfo::getNetBufferSize() src/Game/GameServer/ClientInfo.cpp [12/16] */
unsigned int DemoAvailableInfo::getNetBufferSize()
/* recon:slot_33_50990 */ {
    if (m_dirty)
        updateNetBuffer();
    return static_cast<unsigned int>(m_netBuffer.size());
} /* end:slot_33_50990 */

void DemoAvailableInfo::updateNetBuffer()
/* recon:slot_33_20773 */ {
    m_netBuffer.resize(367, 0);
    io::BitStream bs(&m_netBuffer[0], static_cast<unsigned int>(m_netBuffer.size()));

    const unsigned int urlLen = shorter(m_url.size(), 256);
    bs.writeUnsigned(urlLen, 8);
    for (unsigned int i = 0; i < urlLen; ++i)
        bs.writeUnsigned(m_url[i], 8);

    const unsigned int mapNameLen = shorter(m_mapName.size(), 256);
    bs.writeUnsigned(mapNameLen, 8);
    for (unsigned int i = 0; i < mapNameLen; ++i)
        bs.writeUnsigned(m_mapName[i], 8);

    BF_ASSERT(bs.getErrorStatus() == io::BSNoError); // BF2_r.exe line 79
    int bytes = (bs.getBitPosition() + 7) / 8;
    m_netBuffer.resize(bytes, 0);
    m_dirty = false;
} /* end:slot_33_20773 */
}
}
