#line 1 "Game/MatchMaking/OnlineProvider.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#ifndef GAME_MATCHMAKING_ONLINEPROVIDER_H
#define GAME_MATCHMAKING_ONLINEPROVIDER_H

#include <string>

namespace dice {
namespace hfe {
namespace onlineProvider {

 
 
 
bool loadConfigFile(const std::string& path, std::string& error);

 
 
bool loadConfigText(const std::string& text, const std::string& path, std::string& error);

 
int labelCount();
const char* label(int index);                    

 
int labelOf(const std::string& name);

 
bool hasRedirect();

 
 
 
 
std::string redirectLookup(const std::string& name, std::string* source = 0);

 
 
std::string describe();

 
 
 
std::string commandLineArguments();

 
 
 
void prepareGameSpySdk();

}  
}  
}  

#endif
