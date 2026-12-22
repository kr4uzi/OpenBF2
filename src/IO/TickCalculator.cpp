/* RECON: partial 33:4514 */ #line 1 "IO/TickCalculator.cpp"
 

#include "TickCalculator.h"

namespace dice {
namespace hfe {

 
TickCalculator::TickCalculator(int maxTicksPerFrame_, float ticksPerSecond)
    : tickLength(1.0f / ticksPerSecond)
    , maxTicksPerFrame(maxTicksPerFrame_)
    , time(0.0)                              
    , prevTickTime(0.0)
    , nextTickTime(0.0)
{
}

 
 
int TickCalculator::compute(double currentTime)
/* RECON: different 33:60290 */ {
    int numTicks = 0;
    double delta = currentTime - time;

    if (delta >= tickLength)  
    {
        while (delta - tickLength >= 0.0             
               && numTicks <= maxTicksPerFrame)      
        {                                            
            delta -= tickLength;                     
            ++numTicks;
        }

        if (numTicks > 0)
        {
            prevTickTime = nextTickTime;             
            time += numTicks * tickLength;           
                                                     
            nextTickTime = time + tickLength;        
        }

        if (numTicks > maxTicksPerFrame)             
        {
            time         = currentTime;              
            numTicks     = maxTicksPerFrame;         
            prevTickTime = currentTime;
            nextTickTime = currentTime;
        }
    }

    return numTicks;
}

}  
}  
