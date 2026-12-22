#line 1 "Core/BuildConfig.h"
 
 
 
 

#ifndef CORE_BUILDCONFIG_H           
#define CORE_BUILDCONFIG_H

#if !defined(DEDICATED)
#  error "DEDICATED is not defined. Every compile of Code/BF2 must pass /DDEDICATED=1 (bf2_w32ded.exe and every server-side gate) or /DDEDICATED=0 (BF2.exe and the client-side DLL images). See docs/building.md."
#elif (DEDICATED != 0) && (DEDICATED != 1)
#  error "DEDICATED must be 1 (the dedicated server image) or 0 (the client image)."
#endif

 
 
 
 
#if defined(_MSC_VER) && !defined(_M_IX86) && !DEDICATED \
    && !defined(BF2X87_CLIENT_EXACT_EXTENDED) && !defined(BF2_TEST_SOFT_EXTENDED)
#ifndef BF2_NATIVE_X87
#define BF2_NATIVE_X87 1
#endif
#endif

#endif  
