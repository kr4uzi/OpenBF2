#line 1 "Sound/WheelSound.h"
 


#ifndef SOUND_WHEELSOUND_H      
#define SOUND_WHEELSOUND_H

namespace dice {
namespace hfe {

class ISound;
class ObjectSoundNodeFixed;
namespace world { class SpringTemplate; class Spring; }

class WheelSound
{
public:
    WheelSound(const world::SpringTemplate* springTemplate, world::Spring* spring);
    ~WheelSound();

    void update(float);
    static void initTemplates(world::SpringTemplate* springTemplate, unsigned int);

private:
      ISound*              m_sound;
      world::Spring*       m_spring;
      ObjectSoundNodeFixed* m_node;
      float                m_value;
};

}  
}  

#endif  
