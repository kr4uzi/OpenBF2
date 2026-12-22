/* RECON: partial */ #line 1 "Sound/ISoundEvaluator.h"
 


#ifndef SOUND_ISOUNDEVALUATOR_H      
#define SOUND_ISOUNDEVALUATOR_H

namespace dice {
namespace hfe {

class ISound;

class ISoundEvaluator
{
public:
    virtual float getValue(float value, int sample) = 0;      

protected:
    ~ISoundEvaluator() /* RECON: unverified */ {}
};

class ScaleEvaluator : public ISoundEvaluator
{
public:
    ScaleEvaluator() : m_sound(0), m_scale(1.0f) /* RECON: unverified */ {}
    virtual float getValue(float value, int sample);

      ISound* m_sound;
      float   m_scale;
};

 
class FixedVolumeEvaluator : public ISoundEvaluator
{
public:
     
    virtual float getValue(float value, int) { return value; }
};

}  
}  

#endif  
