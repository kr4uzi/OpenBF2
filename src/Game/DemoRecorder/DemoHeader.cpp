/* RECON: partial 33:1125 */ #line 1 "Game/DemoRecorder/DemoHeader.cpp"
#include <iostream>
#include "DemoHeader.h"
#include "../../IO/Stream/IStream.h"

namespace dice { namespace hfe {

DemoHeader::DemoHeader() : version(0), byte10(false) {}

 
 
bool DemoHeader::readFrom(io::IStream* stream)
/* RECON: different 33:26675 */ {
    stream->read(&version, 4);
    return io::read(stream, serverName) && io::read(stream, dateTime) && io::read(stream, mapName);
}

 
 
namespace io {

bool read(IStream* stream, std::string& out)
/* RECON: different 33:35523 */ {
    int length = 0;
    stream->read(&length, 4);
    if (length <= 0)
    {
        out.clear();
        return true;
    }

    std::vector<char> bytes(static_cast<std::size_t>(length), 0);
    const unsigned int count = stream->read(&bytes[0], static_cast<unsigned int>(length));
    if (count == static_cast<unsigned int>(length))
    {
        out.assign(&bytes[0], count);
        return true;
    }

    out.clear();
    return false;
}

}

void DemoHeader::writeTo(io::IStream* stream) const
/* RECON: different 33:61827 */ {
    int value = version;
    stream->write(&value, 4);
    const std::string* strings[3] = { &serverName, &dateTime, &mapName };
    for (int i = 0; i < 3; ++i) {
        int length = static_cast<int>(strings[i]->size());
        stream->write(&length, 4);
        stream->write(strings[i]->data(), static_cast<unsigned int>(length));
    }
}

} }
static int stub_end(int*) /* RECON: stub 33:1129 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:25411 std::fill_n */
/* RECON: missing 33:57109 std::vector::_M_fill_insert */
/* RECON: missing 33:65558 std::fill */
