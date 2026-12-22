/* RECON: partial */ #line 1 "Game/Objects/EngineValue.h"
 
#ifndef BF2_GAME_OBJECTS_ENGINEVALUE_H
#define BF2_GAME_OBJECTS_ENGINEVALUE_H
#include "../../Platform/X87Compat.h"
namespace bf2x87 {
 
 
#if DEDICATED
typedef Real EngineValue;
#else
typedef float EngineValue;
#endif
 
static inline Real engineRegister(EngineValue value) /* RECON: unverified */ { return Real(value); }
}
#endif
