/* RECON: partial */ #line 1 "External/GameSpy/common/linux/gsUtilLinux.c"
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "../gsCommon.h"

gsi_i64 gsiStringToInt64(const char *theNumberStr)
/* RECON: unverified */ {
	return atoll(theNumberStr);
}

void gsiInt64ToString(char theNumberStr[33], gsi_i64 theNumber)
/* RECON: unverified */ {
	// you want to fit the number! 
	// give me a valid string!
	GS_ASSERT(theNumberStr != NULL);
	
	sprintf(theNumberStr, "%lld", theNumber);
}