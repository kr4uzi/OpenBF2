#line 1 "Scene/Object/ModuleWorldObject.cpp"
 
 
#include "../../Core/ConsoleObjectMacro.h"
#include "ObjectManager.h"

namespace dice { namespace hfe { namespace world {
namespace {
const char* const kObjectConsoleTag = "world.object";
void consoleRefreshTerrainSampling() { objectManager->refreshTerrainSampling(); }
}

BF2_CONSOLE_OBJECT("Terrain", 2, 0)
 
 
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(refreshTerrainSampling, consoleRefreshTerrainSampling,
                                   objectManager != 0, kObjectConsoleTag)

ConsoleObjectList& objectConsoleObjects()
{
    return consoleBindingList(kObjectConsoleTag);
}
} } }
