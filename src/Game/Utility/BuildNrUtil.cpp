/* RECON: partial 33:1094 */ #line 1 "Game/Utility/BuildNrUtil.cpp"
 
#include "BuildNrUtil.h"

#include <cstdio>
#include <string>

#include "../../Core/StringUtil.h"        
#include "../../Core/SettingsRepostitory.h"   
#include "../../Core/SystemInfo.h"
#include "../GameServer/ServerSettings.h"

namespace dice {
namespace hfe {

namespace {
 
 
 
char buildNr[32];
}

 
 
 
namespace BuildNrUtil {

const char* getBuildNrString()
/* RECON: different 33:26605 */ {
    if (!buildNr[0])
        sprintf(buildNr, "%i.%i.%i-%i.%i", 1, 5, 3153, 802, 0);

    return buildNr;
}

 
 
int getNetVersionNumber()
/* RECON: different 33:35299 */ {
    return 0x150C5100;
}

}  

 
 
 
std::string getModName()
/* RECON: different 33:22018 */ {
    std::string modName = settings->stringGet(std::string("GSModDirectory"),
                                              std::string("(unknown)"));

    const std::string::size_type slash = modName.find('/', 0);
    if (slash != std::string::npos)
    {
        std::string::size_type n = slash + 1;
        if (n >= modName.length())                   
            n = modName.length();

        modName.replace(0, n, modName.c_str(), 0);   
        setLowerCase(modName);                       
    }
    return modName;
}

 
std::string getServerName()
/* RECON: different 33:67777 */ {
    std::string name = serverSettings->m_serverName;
    if (name.empty()) {
        name = "BF2 server on ";
        name += systemInfo()->getComputerName();
    }
    return name;
}

std::string getOS()
/* RECON: different 33:14924 */ {
     
#ifdef _WIN32
    return "win32";
#else
    return "linux-64";
#endif
}

 
 
 
 
bool isExpansionPack()
/* RECON: different 33:26247 */ {
    return compareIgnoreCase(getModName(), std::string("xpack")) == 0;
}

#if DEDICATED && !defined(_WIN32)
 
bool isCDInTray() { return true; }
#endif

}  
}  
