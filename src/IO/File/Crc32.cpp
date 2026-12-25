/* RECON: partial 33:4489 */ #line 1 "IO/File/Crc32.cpp"
 
 
#if !defined(_WIN32)
#include "Crc32.h"
#include "File.h"
#include "../../Core/System.h"

namespace dice { namespace hfe { namespace io {

unsigned int* Crc32::m_crc32Table = 0;

 
Crc32::~Crc32()
{
    if (m_crc32Table)
    {
        delete[] m_crc32Table;
        m_crc32Table = 0;
    }
}

 
bool Crc32::calcFileCheckSum(const std::string& name, unsigned int* checksum,
                            unsigned short offset, unsigned short size)
/* RECON: different 33:62117 */ {
    g_system->getExactTime();
    File file;
    if (!file.open(name, static_cast<FileMode>(2), static_cast<FileAccess>(0), 0))
        return false;
    if (!m_crc32Table)
        initCrc32();
    int remaining = size;
    if (size == 0)
        remaining = file.getSize();
    unsigned int value = 0xFFFFFFFFu;
    file.seek(static_cast<SeekOrigin>(0), offset);
    unsigned char byte;
    while (file.read(byte) && remaining-- > 0)
        value = (value << 8) ^ m_crc32Table[byte ^ (value >> 24)];
    *checksum = ~value;
    file.close();
    return true;
}

 
void Crc32::crc32(unsigned int* checksum, unsigned char* data, int size)
/* RECON: different 33:29617 */ {
    if (!m_crc32Table)
        initCrc32();
    unsigned int value = 0xFFFFFFFFu;
    while (size > 0)
    {
        const unsigned char byte = *data;
        --size;
        ++data;
        value = (value << 8) ^ m_crc32Table[byte ^ (value >> 24)];
    }
    *checksum = ~value;
}

 
void Crc32::initCrc32()
/* RECON: different 33:44531 */ {
    if (!m_crc32Table)
        m_crc32Table = new unsigned int[256];
    for (int i = 0; i < 256; ++i)
    {
        unsigned int value = static_cast<unsigned int>(i) << 24;
        for (int bit = 8; bit > 0; --bit)
        {
            const bool highBit = static_cast<int>(value) < 0;
            value *= 2;
            if (highBit)
                value ^= 0x04C11DB7u;
        }
        m_crc32Table[i] = value;
    }
}

} } }
#endif
