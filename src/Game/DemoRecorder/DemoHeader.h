#line 1 "Game/DemoRecorder/DemoHeader.h"
 
 
#ifndef GAME_DEMORECORDER_DEMOHEADER_H
#define GAME_DEMORECORDER_DEMOHEADER_H
#include <string>

namespace dice { namespace hfe {
namespace io { class IStream; }

class DemoHeader
{
public:
    DemoHeader();                                  
    bool readFrom(io::IStream* stream);
    void writeTo(io::IStream* stream) const;       

    int version;                                   
    std::string serverName;                        
    std::string dateTime;                          
    std::string mapName;                           
    bool byte10;                                   
    bool byte11;
};

} }
#endif
