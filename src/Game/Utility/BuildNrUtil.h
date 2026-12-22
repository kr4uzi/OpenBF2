#line 1 "Game/Utility/BuildNrUtil.h"
 
 

#ifndef GAME_UTILITY_BUILDNRUTIL_H      
#define GAME_UTILITY_BUILDNRUTIL_H

#include <string>                       

namespace dice {
namespace hfe {

namespace BuildNrUtil {

 
const char* getBuildNrString();

 
 
 
int getNetVersionNumber();

}  

 
 
std::string getModName();
std::string getServerName();
std::string getOS();
#if DEDICATED && !defined(_WIN32)
bool isCDInTray();
#endif

 
 
 
bool isExpansionPack();

}  
}  

#endif  
