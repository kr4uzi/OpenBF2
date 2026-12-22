#line 1 "IO/TickCalculator.h"
 
 
 
 

#ifndef IO_TICKCALCULATOR_H          
#define IO_TICKCALCULATOR_H

namespace dice {
namespace hfe {

class TickCalculator
{
public:
     
     
     
    TickCalculator(int maxTicksPerFrame, float ticksPerSecond);

     
     
     
    int compute(double currentTime);

     
      float  tickLength;           
      int    maxTicksPerFrame;     
      double time;                 
      double prevTickTime;         
      double nextTickTime;         
};

}  
}  

#endif  
