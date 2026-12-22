#line 1 "Math/Math.h"
 

#ifndef MATH_MATH_H      
#define MATH_MATH_H
#include "SmoothingArithmetic.h"

namespace dice {
namespace hfe {

 
bool initMath();
void closeMath();
#if !DEDICATED
 
int signedModulo(int value, int divisor);
#endif

namespace world { class PlayerControlObject; class GroundContactSound; }

 
 
class PController
{
public:
    PController();
    PController(const float* target, float rate);
    void init(const float* target, float rate);
    void update(int steps);

private:
    friend class world::PlayerControlObject;
    friend class world::GroundContactSound;
    const float* m_target;  
    float m_value;         
    float m_rate;          
};

 
 
 
SmoothingResult smooth_in_out(float current, float target, float* velocity, float smoothTime, float dt);

}  
}  

#endif  
