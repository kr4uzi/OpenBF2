/* RECON: partial 33:1125 */ #line 1 "Game/DemoRecorder/DemoHeader.cpp"
 
#include "DemoHeader.h"
#include "../../IO/Stream/IStream.h"

namespace dice { namespace hfe {

DemoHeader::DemoHeader() : version(0), byte10(false) {}

 
 
bool DemoHeader::readFrom(io::IStream* stream)
/* RECON: different 33:26675 */ {
    stream->read(&version, 4);
    return io::read(stream, serverName) && io::read(stream, dateTime) && io::read(stream, mapName);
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
/* RECON: missing 33:25411 _ZSt6fill_nIN9__gnu_cxx17__normal_iteratorIPcSt6vectorIcSaIcEEEEjcET_S7_T0_RKT1_ */
/* RECON: missing 33:35523 dice::hfe::io::read */
/* RECON: missing 33:57109 _ZNSt6vectorIcSaIcEE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPcS1_EEjRKc */
/* RECON: missing 33:65558 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPcSt6vectorIcSaIcEEEEcEvT_S7_RKT0_ */
