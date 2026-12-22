#line 1 "Scene/Object/FrequencyManager.h"
 
#ifndef SCENE_OBJECT_FREQUENCYMANAGER_H
#define SCENE_OBJECT_FREQUENCYMANAGER_H

#include <vector>

namespace dice { namespace hfe { namespace world {

class FrequencyManager
{
public:
    FrequencyManager();
    void setBaseFrequency(float frequency);
     
     
     
    void getUpdateList(float frameTime, std::vector<std::vector<float> >& out);

private:
    float m_baseFrequency;  
};



} } }
#endif
