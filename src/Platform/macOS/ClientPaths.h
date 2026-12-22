#line 1 "Platform/macOS/ClientPaths.h"
 
#ifndef PLATFORM_MACOS_CLIENTPATHS_H
#define PLATFORM_MACOS_CLIENTPATHS_H

#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
#include <string>

namespace dice { namespace hfe { namespace macos {

 
 
 
 
const std::string& clientDataDirectory();

 
 
 
 
int acquireClientInstanceLock();

} } }
#endif
#endif
