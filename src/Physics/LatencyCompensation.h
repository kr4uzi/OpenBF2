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
    static bf2x87::Real getLatencyLive(IPlayer* player);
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
