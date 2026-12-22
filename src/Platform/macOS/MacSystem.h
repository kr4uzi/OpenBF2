#line 1 "Platform/macOS/MacSystem.h"
 
 
 

#ifndef PLATFORM_MACOS_MACSYSTEM_H
#define PLATFORM_MACOS_MACSYSTEM_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {
namespace macos {

 
 
 
std::vector<std::string> splitCommandLine(const std::string& commandLine);

 
 
 
 
bool relaunchExecutable(const std::string& commandLine);

 
 
int relaunchedProcessId();

#if defined(__APPLE__)
 
 
 
 
 
 
void handOverActivation(int processId);
#endif

 
 
void showMessageBox(const char* text, const char* caption);

}  
}  
}  

#endif  
