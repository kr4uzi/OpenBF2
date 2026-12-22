#line 1 "Game/Utility/Misc.cpp"
 
#include "Misc.h"
#include "../../Core/StringUtil.h"

 
 
#if DEDICATED && !defined(_WIN32)
namespace dice { namespace hfe {

 
static std::string cryptPrefix("x9392");

 
std::string getCDKey(std::string) { return ""; }
std::string cryptCDKey(const std::string&) { return ""; }

 
bool isStringCrypted(const std::string& value)
{
    return value.size() > cryptPrefix.size() &&
        value.compare(0, cryptPrefix.size(), cryptPrefix) == 0;
}

 
std::string getRegistryKeyNameFromModName(std::string modName)
{
    const int comparison = compareIgnoreCase(modName, std::string("xpack"));
    if (comparison == 0)
        return "Battlefield 2 Special Forces";
    return "";
}
int getXPackProductID(std::string modName)
{
    const int comparison = compareIgnoreCase(modName, std::string("xpack"));
    if (comparison == 0)
        return 1256;
    return -1;
}

} }
#endif
