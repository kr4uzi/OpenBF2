// Client console bindings for renderer.listScreenModes and renderer.screenMode.
// The renderer DLL registers additional commands under the same console object.
// The dedicated image registers the same commands with an always-inactive receiver.

#include "../../Core/BuildConfig.h"

#include "../../Core/ConsoleObjectMacro.h"
#include "BF2ClientSeams.h"             // dice::hfe::BF2Render and g_bf2Render (ds:0x9A5580)

#include <string>

namespace dice {
namespace hfe {

namespace {

// Stands in for the original's file-scope list (ELF 0x8B1704C, shared with maplist and sv, whose
// tree halves keep their own tags too). ModuleGame::init must register it - see the accessor below.
const char* const kBF2RenderConsoleTag = "hfe.renderer";

// ConsoleClass607's target, read from the PE executor 0x428CFB: `if (argCount == 0)
// { hasReturnValue = 0; g_bf2Render->+0x24(); }`. The receiver is NOT re-tested there - the
// null case is isObjectActive's (0x428D87, `g_bf2Render != 0`), upstream, exactly as below.
void rendererListScreenModes()
{
#if DEDICATED
    // ELF 0x087B716D loads the vptr at address zero, then calls +0x28. Normal dispatch
    // cannot reach this: isActive() is false. A modern compiler may trap on this null call.
    static_cast<BF2Render*>(0)->listScreenModes();
#else
    ::dice::hfe::g_bf2Render->listScreenModes();                    // +0x24
#endif
}

#if DEDICATED
// ELF 0x087B76C4 / 0x087B76A0 likewise dereference zero (slots +0x2C/+0x30).
// Both are unreachable through the inactive console gate; compilers may emit a trap.
int rendererScreenMode() { return static_cast<BF2Render*>(0)->getDisplayModeIndex(); }
void rendererSetScreenMode(int index) { static_cast<BF2Render*>(0)->setDisplayMode(index); }
#endif

} // namespace

// SetConsoleClassDefaults("renderer", 2, 0) - PE 0x84381D, ELF 0x87B2573.
BF2_CONSOLE_OBJECT("renderer", 2, 0)

// Builds the renderer's mode list when a renderer exists. The original listing
// output is compiled out, so this zero-argument command prints nothing.
#if DEDICATED
// ELF 0x087B7040 / 0x087B73B0: both active predicates return false.
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(listScreenModes, rendererListScreenModes,
                                   false, kBF2RenderConsoleTag)
BF2_CONSOLE_PROPERTY_FN(screenMode, int, false, rendererScreenMode(), rendererSetScreenMode,
                        kBF2RenderConsoleTag)
#else
BF2_CONSOLE_METHOD_0_STATIC_ACTIVE(listScreenModes, rendererListScreenModes,
                                   ::dice::hfe::g_bf2Render != 0, kBF2RenderConsoleTag)

// Gets or selects the renderer's display-mode index. An out-of-range write is fatal;
// 1 is the initial unselected value, not a valid mode to set.
BF2_CONSOLE_PROPERTY(screenMode, int, ::dice::hfe::g_bf2Render, setDisplayMode, getDisplayModeIndex,
                     kBF2RenderConsoleTag)
#endif

// Handed to the console registry by ModuleGame::init / close (Core/ModuleRegistry.cpp) beside the
// other halves of the 0x8B1704C list in both images.
ConsoleObjectList& bf2RenderConsoleObjects()
{
    return consoleBindingList(kBF2RenderConsoleTag);
}

} // namespace hfe
} // namespace dice

// ELF 0x087ACBB7: final defaults of this original TU.
BF2_CONSOLE_OBJECT("maplist", 1, 0)
