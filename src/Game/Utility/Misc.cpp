/* RECON: partial 33:1096 */ #line 1 "Game/Utility/Misc.cpp"
 
#include "Misc.h"
#include "../../Core/StringUtil.h"

 
 
#if DEDICATED && !defined(_WIN32)
namespace dice { namespace hfe {

 
static std::string cryptPrefix("x9392");

 
std::string getCDKey(std::string) { return ""; }
std::string cryptCDKey(const std::string&) /* RECON: different 33:26433 */ { return ""; }

 
static bool isStringCrypted(const std::string& value)
/* RECON: different 33:1100 */ {
    return value.size() > cryptPrefix.size() &&
        value.compare(0, cryptPrefix.size(), cryptPrefix) == 0;
}

 
std::string getRegistryKeyNameFromModName(std::string modName)
/* RECON: different 33:43731 */ {
    const int comparison = compareIgnoreCase(modName, std::string("xpack"));
    if (comparison == 0)
        return "Battlefield 2 Special Forces";
    return "";
}
int getXPackProductID(std::string modName)
/* RECON: different 33:33152 */ {
    const int comparison = compareIgnoreCase(modName, std::string("xpack"));
    if (comparison == 0)
        return 1256;
    return -1;
}

} }
#endif
/* RECON: missing 33:26247 dice::hfe::isExpansionPack */
