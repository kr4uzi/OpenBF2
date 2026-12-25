/* RECON: partial */ #line 1 "Game/PunkBuster/PbAvailability.h"
 
 
 
 
 
 
 
 
 
 
 
#ifndef GAME_PUNKBUSTER_PBAVAILABILITY_H
#define GAME_PUNKBUSTER_PBAVAILABILITY_H

namespace pb {

#if defined(_WIN32) && !defined(_WIN64)
const bool kClientBuildSupported = true;
#else
const bool kClientBuildSupported = false;
#endif

 
inline bool clientRequest(bool preference, bool buildSupported = kClientBuildSupported)
/* RECON: unverified */ {
    return buildSupported && preference;
}

 
 
const int kPunkBusterServerFilterMask = 128;

 
inline bool serverFilterApplies(int mask, bool buildSupported = kClientBuildSupported)
/* RECON: unverified */ {
    return buildSupported || mask != kPunkBusterServerFilterMask;
}

}  

#endif
