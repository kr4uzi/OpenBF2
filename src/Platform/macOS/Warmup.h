#line 1 "Platform/macOS/Warmup.h"
 
 
 
 
 
 
 
 
 
 
 
#pragma once
#include <string>

namespace bf2warmup {


#ifndef ENUMDEF_ExitCode
#define ENUMDEF_ExitCode
enum ExitCode {
    ExitOk = 0,             
    ExitStartFailed = 2,    
    ExitTimeout = 3,        
    ExitBuildFailures = 4,  
};
#endif


 
void configure(const std::string& level);
bool active();
const std::string& level();
 
void profile(const std::string& name);
 
void levelLoaded();
 
void localPlayerJoined();
 
void worldFrame();
 
 
bool wantsJoinGame();
 
void effectStarted();
void effectFinished(bool ok);
 
void menuEventDropped(int type);
 
void startResult(bool ok);
 
 
 
void tick();

}  
