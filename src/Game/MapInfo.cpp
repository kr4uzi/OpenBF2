#line 1 "Game/MapInfo.cpp"
 
 

#include "MapInfo.h"

#include "../Core/StringUtil.h"      
#include "../IO/BitStream.h"

namespace dice {
namespace hfe {

 
 
MapInfo::MapInfo()
{
    m_maxNumberOfPlayers = 16;           
    m_commanderEnabled   = true;         
    m_challengeOrdinal   = 0;            
    m_netBufferDirty     = true;         
     
     
     
}

 
void MapInfo::clear()
{
    m_gameMode  = getEmptyString();      
    m_levelPath = getEmptyString();
    m_mapName   = getEmptyString();
    m_maxNumberOfPlayers = 16;           
    m_commanderEnabled   = true;         
    m_field18            = false;        
    m_netBufferDirty     = true;         
}

 
 
const std::string& MapInfo::getGameMode() const  { return m_gameMode;  }
const std::string& MapInfo::getLevelPath() const { return m_levelPath; }
const std::string& MapInfo::getMapName() const   { return m_mapName;   }
int  MapInfo::getMaxNumberOfPlayers() const      { return m_maxNumberOfPlayers; }
int  MapInfo::getChallengeOrdinal() const        { return m_challengeOrdinal;   }

void MapInfo::setGameMode(const std::string& v)  { m_gameMode  = v; m_netBufferDirty = true; }
void MapInfo::setLevelPath(const std::string& v) { m_levelPath = v; m_netBufferDirty = true; }
void MapInfo::setMapName(const std::string& v)   { m_mapName   = v; m_netBufferDirty = true; }
void MapInfo::setMaxNumberOfPlayers(int v)       { m_maxNumberOfPlayers = v; m_netBufferDirty = true; }

 
 
void MapInfo::setChallengeOrdinal(int v)         { m_challengeOrdinal = v; }

 
const void* MapInfo::getNetBuffer()
{
    if (m_netBufferDirty)
        updateNetBuffer();
    return m_netBuffer.empty() ? 0 : &m_netBuffer[0];
}

int MapInfo::getNetBufferSize()
{
    if (m_netBufferDirty)
        updateNetBuffer();
    return (int)m_netBuffer.size();      
}

 
void MapInfo::updateNetBuffer()
{
    m_netBuffer.resize(369);                                      

    io::BitStream stream(m_netBuffer.empty() ? 0 : &m_netBuffer[0],
                         (unsigned int)m_netBuffer.size());

     
    {
        std::string s(m_gameMode, 0, 0x20);                       
        unsigned int len = (unsigned int)s.length();
        stream.writeBits(&len, 16);
        stream.writeBits(s.c_str(), 8 * len);
    }
    {
        std::string s(m_levelPath, 0, 0x100);                     
        unsigned int len = (unsigned int)s.length();
        stream.writeBits(&len, 16);
        stream.writeBits(s.c_str(), 8 * len);
    }
    {
        std::string s(m_mapName, 0, 0x40);                        
        unsigned int len = (unsigned int)s.length();
        stream.writeBits(&len, 16);
        stream.writeBits(s.c_str(), 8 * len);
    }

     
    {
        unsigned int sign = (m_maxNumberOfPlayers < 0) ? 1u : 0u;
        unsigned int mag  = (m_maxNumberOfPlayers < 0) ? (unsigned int)(-m_maxNumberOfPlayers)
                                                       : (unsigned int)m_maxNumberOfPlayers;
        stream.writeBits(&sign, 1);
        stream.writeBits(&mag, 31);
    }
    {
        unsigned int b = m_commanderEnabled ? 1u : 0u;    
        stream.writeBits(&b, 1);
    }
     
    {
        unsigned int sign = (m_challengeOrdinal < 0) ? 1u : 0u;
        unsigned int mag  = (m_challengeOrdinal < 0) ? (unsigned int)(-m_challengeOrdinal)
                                                     : (unsigned int)m_challengeOrdinal;
        stream.writeBits(&sign, 1);
        stream.writeBits(&mag, 31);
    }
    {
        unsigned int b = m_field18 ? 1u : 0u;
        stream.writeBits(&b, 1);
    }
    {
        unsigned int b = m_field19 ? 1u : 0u;
        stream.writeBits(&b, 1);
    }

     
     
     
    unsigned int bits = stream.getWriteBitPosition();
    m_netBuffer.resize((bits + 7) >> 3);

    m_netBufferDirty = false;
}

 
void MapInfo::setCommanderEnabled(bool value)
{
    m_netBufferDirty   = true;                                    
    m_commanderEnabled = value;                                   
}

 
bool MapInfo::getCommanderEnabled() const
{
    return m_commanderEnabled;
}

namespace {
 
 
 
inline bool readBool(io::BitStream& stream)
{
    int bit = 0;
    stream.readBits(&bit, 1);
    return bit == 1;
}
inline int readSigned(io::BitStream& stream)                     
{
    int sign = 0;
    stream.readBits(&sign, 1);
    int magnitude = 0;
    stream.readBits(&magnitude, 31);
    return sign == 1 ? -magnitude : magnitude;
}
inline void readString(io::BitStream& stream, std::string& out)   
{
    int length = 0;
    stream.readBits(&length, 16);
    const unsigned short n = static_cast<unsigned short>(length);
    if (n)
    {
        std::vector<unsigned char> buffer(n, 0);
        stream.readBits(&buffer[0], 8u * n);
        out.assign(reinterpret_cast<const char*>(&buffer[0]), n);
    }
    else
        out.resize(0);
}
}  

 
 
void MapInfo::setFromDataBlock(const void* data, unsigned int size)
{
    io::BitStream stream(const_cast<unsigned char*>(static_cast<const unsigned char*>(data)), size);
    stream.setReadMode();
    stream.setBitSize(8 * size);

    readString(stream, m_gameMode);                   
    readString(stream, m_levelPath);                  
    readString(stream, m_mapName);                    
    m_maxNumberOfPlayers = readSigned(stream);        
    m_commanderEnabled   = readBool(stream);          
    m_challengeOrdinal   = readSigned(stream);        
    m_field18            = readBool(stream);          
    m_field19            = readBool(stream);          
}

}  
}  
