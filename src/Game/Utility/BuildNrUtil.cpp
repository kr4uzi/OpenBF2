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

}
}

namespace {
 
 
 
char buildNr[256] = "";
}

namespace dice {
namespace hfe {

 
 
 
namespace BuildNrUtil {

const char* getBuildNrString()
{
    if (!buildNr[0])
        sprintf(buildNr, "%i.%i.%i-%i.%i", 1, 5, 3153, 802, 0);

    return buildNr;
}

 
 
int getNetVersionNumber()
/* RECON: different 33:35299 */ {
    return 0x150C5100;
}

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

static int stub_3(int*) /* RECON: stub 33:67777 */ { int a[40]; a[0] = 0; a[1] = 0; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; }  
std::string getModName()
{
    std::string modName = settings->stringGet(std::string("GSModDirectory"),
                                              std::string("(unknown)"));

    const std::string::size_type slash = modName.find('/', 0);
    if (slash != std::string::npos)
    {
        modName.erase(0, slash + 1);
        setLowerCase(modName);                       
    }
    return modName;
}

std::string getOS()
{
     
#ifdef _WIN32
    return "win32";
#else
    return "linux";
#endif
}

 
 
 
 
bool isExpansionPack()
{
    std::string modName = getModName();
    if (compareIgnoreCase(modName, std::string("xpack")) == 0)
        return true;
    return false;
}

#if DEDICATED && !defined(_WIN32)
 
bool isCDInTray() { return true; }
#endif

}  
}  
