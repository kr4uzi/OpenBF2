#line 1 "Game/Main/StatsMonitor.h"
 
#ifndef GAME_MAIN_STATSMONITOR_H
#define GAME_MAIN_STATSMONITOR_H

#include <string>

namespace dice {
namespace hfe {

 
class StatsMonitor
{
};

 
void convertToValidFilename(std::string* filename);
 
 
std::string makeFilename(const char* prefix);
std::string makePerfFilename(const char* prefix);

}  
}  

#endif
