/* RECON: partial 33:9522 */ #line 1 "Scene/Object/ModuleWorldObject.cpp"
 
 
#include "../../Core/ConsoleObjectMacro.h"
#include "ObjectManager.h"

namespace dice { namespace hfe { namespace world {
namespace {
const char* const kObjectConsoleTag = "world.object";
void consoleRefreshTerrainSampling() /* RECON: unverified */ { objectManager->refreshTerrainSampling(); }
}

BF2_CONSOLE_OBJECT("Terrain", 2, 0)
 
 
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(refreshTerrainSampling, consoleRefreshTerrainSampling,
                                   objectManager != 0, kObjectConsoleTag)

ConsoleObjectList& objectConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kObjectConsoleTag);
}
} } }
/* RECON: missing 33:18014 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::executeObjectMethod */
/* RECON: missing 33:19920 dice::hfe::world::BinTreeCuller::create */
/* RECON: missing 33:20633 dice::hfe::world::ObjectModule::addRef */
/* RECON: missing 33:21550 dice::hfe::world::ObjectModule::release */
/* RECON: missing 33:24788 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::checkObjectRange */
/* RECON: missing 33:28757 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::getObjectRangeAsString */
/* RECON: missing 33:28904 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:29195 dice::hfe::world::ObjectManager::create */
/* RECON: missing 33:30768 dice::hfe::world::WindManager::create */
/* RECON: missing 33:35080 dice::hfe::world::ObjectModule::queryInterface */
/* RECON: missing 33:37248 dice::hfe::world::ObjectPriorityCalculator::create */
/* RECON: missing 33:42051 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::setArgFromString */
/* RECON: missing 33:42148 dice::hfe::world::Object::create */
/* RECON: missing 33:44986 dice::hfe::world::ObjectModule::getRef */
/* RECON: missing 33:45280 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:47718 dice::hfe::world::QuadTreeCuller::create */
/* RECON: missing 33:49785 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::objectHasRange */
/* RECON: missing 33:58410 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::getObjectRange */
/* RECON: missing 33:62890 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::getReturnValueAsString */
/* RECON: missing 33:64618 dice::hfe::world::_GLOBAL__N__ZN4dice3hfe5world6Object14mObjectManagerE::ConsoleClass27::isObjectActive */
