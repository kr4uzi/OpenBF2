/* RECON: partial */ #line 1 "Platform/Utf16.h"
 
#ifndef PLATFORM_UTF16_H
#define PLATFORM_UTF16_H

#include <cstddef>
#include <string>

namespace dice { namespace hfe { namespace platform {

 
 
template<class Stream> bool readUtf16LE(Stream& stream, unsigned short& unit)
/* RECON: unverified */ {
    unsigned char bytes[2];
    if (stream.read(bytes, 2) != 2)
        return false;
    unit = static_cast<unsigned short>(bytes[0] | (static_cast<unsigned int>(bytes[1]) << 8));
    return true;
}

 
 
inline std::wstring utf16ToWide(const unsigned short* units)
/* RECON: unverified */ {
    std::wstring text;
    for (std::size_t i = 0; units[i]; ++i)
    {
        unsigned int value = units[i];
        if (sizeof(wchar_t) > 2 && value >= 0xd800 && value <= 0xdbff
            && units[i + 1] >= 0xdc00 && units[i + 1] <= 0xdfff)
        {
            value = 0x10000 + ((value - 0xd800) << 10) + (units[++i] - 0xdc00);
        }
        text.push_back(static_cast<wchar_t>(value));
    }
    return text;
}

} } }
#endif
