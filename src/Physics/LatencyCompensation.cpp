/* RECON: partial 33:3355 */ #line 1 "Physics/LatencyCompensation.cpp"
 
#include <iostream>
#include "LatencyCompensation.h"
#include "../Game/Objects/IPlayer.h"
#include "../Game/Utility/Vars.h"

namespace {
int*   const g_phyLatencyCompensationUseClientWindow = dice::hfe::Vars::getInt("phy-latencyComp-useClientWindow", 1);
int*   const g_phyLatencyCompensationUseInput = dice::hfe::Vars::getInt("phy-latencyComp-useInput", 1);
int*   const g_phyLatencyCompensationUseRenderAhead = dice::hfe::Vars::getInt("phy-latencyComp-useRenderAhead", 0);
float* const g_phyLatencyCompensationMaxRenderAheadTime =
    dice::hfe::Vars::getFloat("phy-latencyComp-maxRenderAheadTime", 0.033333335f);
float* const g_phyLatencyCompensationPingFactor = dice::hfe::Vars::getFloat("phy-latencyComp-pingFactor", 0.5f);
float* const g_phyLatencyCompensationDefault = dice::hfe::Vars::getFloat("phy-latencyComp-default", 0.05f);
float* const g_phyLatencyCompensationMax = dice::hfe::Vars::getFloat("phy-latencyComp-max", 0.3f);
float* const g_phyLatencyCompensationDebug = dice::hfe::Vars::getFloat("phy-latencyComp-debug", -1.0f);
}

namespace dice {
namespace hfe {

 
 
 
 
float rendererInverseFrameTime = 0.0f;    
int   rendererFrameCount = 0;             

namespace world {

 
bool LatencyCompensation::m_isEnabled = true;

float LatencyCompensation::getMaxLatency()
{
    return *g_phyLatencyCompensationMax;
}

 
 
 
float LatencyCompensation::getLocalLatency(IPlayer* player)
/* RECON: different 33:29737 */ {
    if (!player || player->getIsRemote())                
        return 0.0f;

    float latency = 0.0f;
    if (*g_phyLatencyCompensationUseInput)
        latency += io::inputSampleLatency;               

    if (!*g_phyLatencyCompensationUseRenderAhead)
        return latency;

    float renderAhead =
        static_cast<float>(rendererFrameCount) * rendererInverseFrameTime;
    if (renderAhead > *g_phyLatencyCompensationMaxRenderAheadTime)
        renderAhead = *g_phyLatencyCompensationMaxRenderAheadTime;
    return latency + renderAhead;
}

 
 
 
LiveScalar LatencyCompensation::convertLatency(float latency)
/* RECON: different 33:39683 */ {
    if (!m_isEnabled)
        return 0.0f;

#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__((((latency))+((*g_phyLatencyCompensationDefault)))) result = (((latency))+((*g_phyLatencyCompensationDefault)));
    return ((result)>((*g_phyLatencyCompensationMax))) ? (*g_phyLatencyCompensationMax) : result;
#else
    latency += *g_phyLatencyCompensationDefault;
    if (latency > *g_phyLatencyCompensationMax)
        return *g_phyLatencyCompensationMax;
    return latency;
#endif
}

 
 
 
#if DEDICATED && !defined(_MSC_VER)
float LatencyCompensation::getLatencyLive(IPlayer* player)
/* RECON: unverified */ {
     
    
    float latency=(*g_phyLatencyCompensationDebug);
    if ((((0))>=(latency))) {
        if (!m_isEnabled || !player) return (0);
        if (player->getIsRemote()) {
            latency=(((((static_cast<uint32_t>(player->getPing())))*((*g_phyLatencyCompensationPingFactor))))*((0.001f)));
            if (*g_phyLatencyCompensationUseClientWindow) {
                const float saved=((float)(latency));
                const uint32_t interpolation=player->getInterpolationTime();
                latency=(((saved))+((((interpolation))*((0.001f)))));
            } else latency=((latency)+((*g_phyLatencyCompensationDefault)));
        } else latency=(getLocalLatency(player));
    }
    return ((latency)>((*g_phyLatencyCompensationMax))) ? (*g_phyLatencyCompensationMax) : latency;
}
#endif
float LatencyCompensation::getLatency(IPlayer* player)
/* RECON: different 33:40442 */ {
#if DEDICATED && !defined(_MSC_VER)
    return ((float)(getLatencyLive(player)));
#else
    float latency = *g_phyLatencyCompensationDebug;
    if (latency <= 0.0f)
    {
        latency = 0.0f;
        if (!m_isEnabled || !player)
            return latency;

        if (player->getIsRemote())
        {
            latency = static_cast<float>(player->getPing()) * *g_phyLatencyCompensationPingFactor * 0.001f;
            if (*g_phyLatencyCompensationUseClientWindow)
                latency += static_cast<float>(player->getInterpolationTime()) * 0.001f;
            else
                latency += *g_phyLatencyCompensationDefault;
        }
        else
        {
            latency = getLocalLatency(player);                     
        }
    }

    if (latency > *g_phyLatencyCompensationMax)
        return *g_phyLatencyCompensationMax;
    return latency;
#endif
}

}  
}  
}  
