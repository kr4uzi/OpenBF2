#line 1 "Game/DemoRecorder/DemoHeader.cpp"
 
#include "DemoHeader.h"
#include "../../IO/Stream/IStream.h"

namespace dice { namespace hfe {

DemoHeader::DemoHeader() : version(0), byte10(false) {}

 
 
bool DemoHeader::readFrom(io::IStream* stream)
{
    stream->read(&version, 4);
    return io::read(stream, serverName) && io::read(stream, dateTime) && io::read(stream, mapName);
}

 
 
void DemoHeader::writeTo(io::IStream* stream) const
{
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
