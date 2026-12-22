/* RECON: partial */ #line 1 "Physics/StateHistoryArithmetic.h"
 
#pragma once
#include "ObjectNetworkArithmetic.h"
#if DEDICATED && !defined(_MSC_VER)
namespace dice { namespace hfe { namespace state_history_arithmetic {

 
inline float interval(float newest,float oldest,unsigned count)
/* RECON: unverified */ { return count ? (((((newest))-((oldest))))/((count))) : (0); }
 
 
inline int health(const float& slot) /* RECON: unverified */ { int value; std::memcpy(&value,&slot,4); return value; }
inline void health(float& slot,int value) /* RECON: unverified */ { std::memcpy(&slot,&value,4); }
 
inline int integer(float value) /* RECON: unverified */ { return ((int)((value))); }
} } }
#endif
