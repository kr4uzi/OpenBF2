/* RECON: partial 33:3937 */ #line 1 "Core/StringToArray.cpp"
 
#include "StringUtil.h"
#include <cstdio>

namespace dice { namespace hfe {

 
std::string floatToString(float value)
{
    static char tempBuffer[32];  
    std::sprintf(tempBuffer, "%.12f", static_cast<double>(value));
    return tempBuffer;
}

} }
