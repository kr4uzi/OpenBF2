#line 1 "Sound/BfSound/MusicPlayer.h"
 

#ifndef SOUND_BFSOUND_MUSICPLAYER_H            
#define SOUND_BFSOUND_MUSICPLAYER_H

#include "../../Core/BuildConfig.h"
#include "../../Game/IEventListener.h"

namespace dice {
namespace hfe {

 
 
 
class MusicPlayer : public IEventListener
{
public:
    MusicPlayer();
     
     
    ~MusicPlayer();
     
    void setState(int mode, const char* levelPath);
     
    virtual void handleEvent(EventCategory category, unsigned int id, EventNode* node, void* data);

private:
     
    void startMenuMusic();
    void startMapMusic(const char* levelPath);
    void invalidEvent(int mode);
      int m_state;                          
};

}  
}  

#endif  
