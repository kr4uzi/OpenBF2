#line 1 "Game/EndOfRoundInfo.h"
 
 

#ifndef GAME_ENDOFROUNDINFO_H
#define GAME_ENDOFROUNDINFO_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {

class EndOfRoundInfo
{
public:
    EndOfRoundInfo();

    void clear();
    const std::string& getData() const;
    void setData(const std::string& data);
    int getDelay();
    void setDelay(int delay);

    const void* getNetBuffer();
    unsigned int getNetBufferSize();
    void setFromDataBlock(const void* data, unsigned int size);

private:
    void updateNetBuffer();

    std::string m_data;
    int m_delay;                          
    bool m_dirty;
    std::vector<unsigned char> m_netBuffer;
};

}  
}  

#endif  
