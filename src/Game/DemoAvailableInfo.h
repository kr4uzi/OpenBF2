#line 1 "Game/DemoAvailableInfo.h"
 
 
 
 

#ifndef GAME_DEMOAVAILABLEINFO_H
#define GAME_DEMOAVAILABLEINFO_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

class DemoAvailableInfo
{
public:
    DemoAvailableInfo();

    void clear();
    const std::string& getUrl() const;
    void setUrl(const std::string& url);
    const std::string& getMapName() const;
    void setMapName(const std::string& mapName);

    void setFromDataBlock(const void* data, unsigned int size);
    const void* getNetBuffer();
    unsigned int getNetBufferSize();

private:
    void updateNetBuffer();

    std::string m_url;
    std::string m_mapName;
    bool m_dirty;
    std::vector<unsigned char> m_netBuffer;
};

}  
}  

#endif  
