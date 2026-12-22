/* RECON: partial */ #line 1 "Sound/SoundEngine/Ambient.h"
 

 


#ifndef SOUND_SOUNDENGINE_AMBIENT_H
#define SOUND_SOUNDENGINE_AMBIENT_H

#include "../NullSound.h"
#include "../ISoundObstructionEvaluator.h"

namespace dice {
namespace hfe {

class SoundEvaluator;

 
struct AmbientSmoother
{
    const float* target;     
    float        value;      
    float        speed;      
    void update(int steps);
};

class AmbientPlayer : public ISoundObstructionEvaluator
{
public:
    AmbientPlayer();
     
    virtual float evaluate(ISound*, const Vec3*) /* RECON: unverified */ { return m_smoother.value; }
    virtual ~AmbientPlayer();

    void play(ISound* sound, float fadeSeconds);                         
    void stopAll(float fadeSeconds);                                     
                                                                         
                                                                         
    void update();                                                       

private:
     
    void queuePending(ISound* sound, float fadeSeconds);
    void configureFade(ISound* sound, bool fadeIn);
    void crossfadeTo(ISound* sound, float fadeSeconds);
    void stopSlot(ISound** slot);
    void finishFade(ISound* sound);

    ISound*         m_current;               
    ISound*         m_next;                  
    ISound*         m_pending;               
    int             m_fadeStart;             
    int             m_fadeEnd;               
    float           m_pendingFade;           
    float           m_t;                     
    float           m_obstructionTarget;     
    AmbientSmoother m_smoother;              
    SoundEvaluator* m_fadeIn;                
    SoundEvaluator* m_fadeOut;               
};

}  
}  

#endif  
