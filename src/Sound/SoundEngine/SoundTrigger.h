/* RECON: partial */ #line 1 "Sound/SoundEngine/SoundTrigger.h"

 
 


#ifndef SOUND_SOUNDENGINE_SOUNDTRIGGER_H
#define SOUND_SOUNDENGINE_SOUNDTRIGGER_H

#include "../../Math/Vec3.h"

#include <vector>

namespace dice {
namespace hfe {

class Sound;
class ISoundTemplate;

class SoundTriggerManager
{
public:
    SoundTriggerManager();
    ~SoundTriggerManager();

    void   addTrigger(ISoundTemplate* t);            
    void   setTrigger(Sound* s);                     
     
    Sound* getTrigger() const /* RECON: unverified */ { return m_current; }
    int    numTriggers() const /* RECON: unverified */ { return (int) m_triggers.size(); }
    void   removeTrigger(ISoundTemplate* t);
    void   removeAll();
    void   sort();                                   
    void   update(const Vec3* listenerPosition);     

       
      std::vector<Sound*> m_triggers;
      Sound* m_current;
      bool   m_changed;                    
};

}  
}  

#endif  
