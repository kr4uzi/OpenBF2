/* RECON: partial */ #line 1 "Sound/ISoundObstructionEvaluator.h"
 

#ifndef SOUND_ISOUNDOBSTRUCTIONEVALUATOR_H      
#define SOUND_ISOUNDOBSTRUCTIONEVALUATOR_H

namespace dice {
namespace hfe {

class ISound;
 struct Vec3; 

class ISoundObstructionEvaluator
{
public:
    virtual float evaluate(ISound* sound, const Vec3* position) = 0;     

protected:
    ~ISoundObstructionEvaluator() /* RECON: unverified */ {}
};

}  
}  

#endif  
