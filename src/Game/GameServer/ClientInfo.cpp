#line 1 "Game/GameServer/ClientInfo.cpp"
 

#include "ClientInfo.h"

#include "../../IO/BitStream.h"                   


namespace dice {
namespace hfe {

 
ClientInfo::ClientInfo()
    : m_playerName("Player")
    , m_clanTag()
    , m_playerNameHash(0)
    , m_profileId(-1)
    , m_gameSpyAuthString()
    , m_usesVoip(false)
    , m_shouldUpdateNetBuffer(true)
     
{
}

 
 
 
ClientInfo::~ClientInfo()
{
}

namespace {

 
void readNetString(io::BitStream& stream, std::string& out)
{
    unsigned int len = 0;
    stream.readBits(&len, 16);                    
    if (len)
    {
        std::vector<unsigned char> buf(len);
        stream.readBits(&buf[0], 8 * len);        
        out.assign(reinterpret_cast<const char*>(&buf[0]), len);
    }
    else
    {
        out.resize(0);                            
    }
}


 
 
 
 
inline void writeNetString(io::BitStream& stream, const std::string& text)
{
    int length = static_cast<unsigned short>(text.size());
    stream.writeBits(&length, 16);
    stream.writeBits(text.c_str(), 8 * static_cast<unsigned int>(text.size()));
}
}  

 
 
 
 
void ClientInfo::setFromDataBlock(const void* data, unsigned int size)
{
     
     
    io::BitStream stream(const_cast<unsigned char*>(static_cast<const unsigned char*>(data)), size);
    stream.setReadMode();                         
    stream.setBitSize(8 * size);

    readNetString(stream, m_playerName);          

    unsigned int hash = 0;
    stream.readBits(&hash, 32);
    m_playerNameHash = hash;

     
     
    unsigned int sign = 0;
    stream.readBits(&sign, 1);
    unsigned int magnitude = 0;
    stream.readBits(&magnitude, 31);
    m_profileId = (sign == 1) ? -static_cast<int>(magnitude) : static_cast<int>(magnitude);

    readNetString(stream, m_clanTag);             
    readNetString(stream, m_gameSpyAuthString);   

    unsigned int voip = 0;
    stream.readBits(&voip, 1);
    m_usesVoip = (voip == 1);
}

 
const unsigned char* ClientInfo::getNetBuffer()
{
    if (m_shouldUpdateNetBuffer)
        updateNetBuffer();
    return m_netBuffer.empty() ? 0 : &m_netBuffer[0];
}

unsigned int ClientInfo::getNetBufferSize()
{
    if (m_shouldUpdateNetBuffer)
        updateNetBuffer();
    return static_cast<unsigned int>(m_netBuffer.size());
}

 
 
 
void ClientInfo::updateNetBuffer()
{
    m_netBuffer.resize(198);                                           
    io::BitStream stream(&m_netBuffer[0], static_cast<unsigned int>(m_netBuffer.size()));

    writeNetString(stream, std::string(m_playerName, 0, 64));          

    unsigned int hash = m_playerNameHash;
    stream.writeBits(&hash, 32);

    if (m_profileId < 0)
    {
        int sign = 1;
        stream.writeBits(&sign, 1);
        int magnitude = -m_profileId;
        stream.writeBits(&magnitude, 31);
    }
    else
    {
        int sign = 0;
        stream.writeBits(&sign, 1);
        int magnitude = m_profileId;
        stream.writeBits(&magnitude, 31);
    }

    writeNetString(stream, std::string(m_clanTag, 0, 32));             
    writeNetString(stream, std::string(m_gameSpyAuthString, 0, 92));   

    int voip = m_usesVoip ? 1 : 0;
    stream.writeBits(&voip, 1);

    const unsigned int bytes = (stream.getBitPosition() + 7) >> 3;    
    m_netBuffer.resize(bytes);                                         
    m_shouldUpdateNetBuffer = false;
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

}  
}  
