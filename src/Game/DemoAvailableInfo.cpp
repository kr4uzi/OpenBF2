#line 1 "Game/DemoAvailableInfo.cpp"
 
 
 
#include "DemoAvailableInfo.h"

#include "../Core/StringUtil.h"                
#include "../IO/BitStream.h"

#include <cstring>

namespace dice {
namespace hfe {

namespace {

 
 
void writeAnnouncedString(io::BitStream& stream, const std::string& text)
{
    const unsigned int length = text.size() < 0x100 ? static_cast<unsigned int>(text.size()) : 0x100;
    stream.writeBits(&length, 8);
    for (unsigned int i = 0; i < length; ++i)
    {
        const int character = static_cast<signed char>(text[i]);
        stream.writeBits(&character, 8);
    }
}

 
void readAnnouncedString(io::BitStream& stream, std::string& out)
{
    unsigned int length = 0;
    stream.readBits(&length, 8);
    char buffer[257];
    std::memset(buffer, 0, sizeof(buffer));
    for (unsigned int i = 0; i < length; ++i)
    {
        unsigned int character = 0;
        stream.readBits(&character, 8);
        buffer[i] = static_cast<char>(character);
    }
    out.assign(buffer, std::strlen(buffer));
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
{
    m_url = (m_mapName = getEmptyString());
}

const std::string& DemoAvailableInfo::getUrl() const { return m_url; }                

void DemoAvailableInfo::setUrl(const std::string& url)                                
{
    m_url = url;
    m_dirty = true;
}

const std::string& DemoAvailableInfo::getMapName() const { return m_mapName; }        

void DemoAvailableInfo::setMapName(const std::string& mapName)                        
{
    m_mapName = mapName;
    m_dirty = true;
}

 
void DemoAvailableInfo::setFromDataBlock(const void* data, unsigned int size)
{
    io::BitStream stream(static_cast<unsigned char*>(const_cast<void*>(data)), size);
    stream.setReadMode();
    stream.setBitSize(8 * size);
    readAnnouncedString(stream, m_url);
    readAnnouncedString(stream, m_mapName);
}

const void* DemoAvailableInfo::getNetBuffer()                                         
{
    if (m_dirty)
        updateNetBuffer();
    return m_netBuffer.empty() ? 0 : &m_netBuffer[0];
}

unsigned int DemoAvailableInfo::getNetBufferSize()                                    
{
    if (m_dirty)
        updateNetBuffer();
    return static_cast<unsigned int>(m_netBuffer.size());
}

 
void DemoAvailableInfo::updateNetBuffer()
{
    m_netBuffer.resize(0x16F, 0);
    io::BitStream stream(&m_netBuffer[0], static_cast<unsigned int>(m_netBuffer.size()));
    writeAnnouncedString(stream, m_url);
    writeAnnouncedString(stream, m_mapName);
    m_netBuffer.resize((stream.getBitPosition() + 7) >> 3, 0);
    m_dirty = false;
}

}  
}  
