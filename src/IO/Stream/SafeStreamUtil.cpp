/* RECON: partial 33:4502 */ #line 1 "IO/Stream/SafeStreamUtil.cpp"
 
#include "SafeStreamUtil.h"
#include "IStream.h"
#include <sstream>

namespace dice { namespace hfe { namespace io {

 
bool safeWrite(IStream* stream, bool value) { return stream->write(&value, 1) == 1; }
bool safeWrite(IStream* stream, char value) { return stream->write(&value, 1) == 1; }
bool safeWrite(IStream* stream, short value) { return stream->write(&value, 2) == 2; }
bool safeWrite(IStream* stream, int value) { return stream->write(&value, 4) == 4; }
bool safeWrite(IStream* stream, float value) { return stream->write(&value, 4) == 4; }
bool safeWrite(IStream* stream, double value) { return stream->write(&value, 8) == 8; }
bool safeWrite(IStream* stream, unsigned char value) { return stream->write(&value, 1) == 1; }
bool safeWrite(IStream* stream, unsigned short value) { return stream->write(&value, 2) == 2; }
bool safeWrite(IStream* stream, unsigned int value) { return stream->write(&value, 4) == 4; }
bool safeWrite(IStream* stream, long long value) { return stream->write(&value, 8) == 8; }
bool safeWrite(IStream* stream, unsigned long long value) { return stream->write(&value, 8) == 8; }

 
bool safeRead(IStream* stream, bool& value) { return stream->read(&value, 1) == 1; }
bool safeRead(IStream* stream, char& value) { return stream->read(&value, 1) == 1; }
bool safeRead(IStream* stream, short& value) { return stream->read(&value, 2) == 2; }
bool safeRead(IStream* stream, int& value) { return stream->read(&value, 4) == 4; }
bool safeRead(IStream* stream, float& value) { return stream->read(&value, 4) == 4; }
bool safeRead(IStream* stream, double& value) { return stream->read(&value, 8) == 8; }
bool safeRead(IStream* stream, unsigned char& value) { return stream->read(&value, 1) == 1; }
bool safeRead(IStream* stream, unsigned short& value) { return stream->read(&value, 2) == 2; }
bool safeRead(IStream* stream, unsigned int& value) { return stream->read(&value, 4) == 4; }
bool safeRead(IStream* stream, long long& value) { return stream->read(&value, 8) == 8; }
bool safeRead(IStream* stream, unsigned long long& value) { return stream->read(&value, 8) == 8; }

 
bool safeWrite(IStream* stream, const std::string& value)
/* RECON: different 33:41758 */ {
    const int length = static_cast<int>(value.length());
    return safeWrite(stream, length) && stream->write(value.data(), length) == static_cast<unsigned int>(length);
}

 
bool safeRead(IStream* stream, std::string& value)
/* RECON: different 33:58264 */ {
    int length = 0;
    if (!safeRead(stream, length) || static_cast<unsigned int>(length) >= 1000000)
        return false;
    if (length < 1) {
        value.clear();
        return true;
    }
    value.resize(length);
    return stream->read(&value[0], length) == static_cast<unsigned int>(length);
}

 
bool safeWrite(IStream* stream, const std::wstring& value)
/* RECON: different 33:41778 */ {
    const int length = static_cast<int>(value.length());
    const unsigned int bytes = static_cast<unsigned int>(length) * static_cast<unsigned int>(sizeof(wchar_t));
    return safeWrite(stream, length) &&
        stream->write(value.data(), bytes) == bytes;
}

 
bool safeRead(IStream* stream, std::wstring& value)
/* RECON: different 33:21558 */ {
    int length = 0;
    if (!safeRead(stream, length) || static_cast<unsigned int>(length) >= 500000)
        return false;
    if (length < 1) {
        value.clear();
        return true;
    }
    value.resize(length);
    const unsigned int bytes = static_cast<unsigned int>(length) * static_cast<unsigned int>(sizeof(wchar_t));
    return stream->read(&value[0], bytes) == bytes;
}

 
bool safeWrite(IStream* stream, const std::ostringstream& value)
{
    return safeWrite(stream, value.str());
}

 
bool safeWrite(IStream* stream, const void* bytes, unsigned int size)
{
    return stream->write(bytes, size) == size;
}

bool safeRead(IStream* stream, void* bytes, unsigned int size)
{
    return stream->read(bytes, size) == size;
}
} } }
