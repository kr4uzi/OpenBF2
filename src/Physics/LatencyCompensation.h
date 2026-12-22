#line 1 "Physics/LatencyCompensation.h"
 
 

#ifndef PHYSICS_LATENCYCOMPENSATION_H      
#define PHYSICS_LATENCYCOMPENSATION_H
#include "LiveScalar.h"

namespace dice {
namespace hfe {
namespace world {

class IPlayer;

class LatencyCompensation
{
public:
    static bool  m_isEnabled;                         
     
    static float getMaxLatency();
    static float getLocalLatency(IPlayer* player);
    static float getLatency(IPlayer* player);
#if DEDICATED && !defined(_MSC_VER)
    static float getLatencyLive(IPlayer* player);
#endif
    static LiveScalar convertLatency(float latency);
};

}  

 
 
extern float rendererInverseFrameTime;    
extern int   rendererFrameCount;          

namespace io {
 
 
extern float inputSampleLatency;
}  

}  
}  

#endif  
