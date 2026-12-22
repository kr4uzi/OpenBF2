/* RECON: partial */ #line 1 "Game/ObjectPhaseArithmetic.h"
 
#pragma once
#include "../Platform/X87Compat.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace tick_arithmetic {

 
inline float cameraPhase(float previous, float dt, float impulseSpeed, float speed)
/* RECON: unverified */ { return (((((((dt))*((impulseSpeed))))*((speed))))+((previous))); }
 
inline float spawnDelay(float minimum, float maximum)
/* RECON: unverified */ { return ((float)((((((((maximum))-((minimum))))*((0))))+((minimum))))); }
} } }
#endif
