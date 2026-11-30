// [TEMP] Link stand-ins for the retail reference menu check: collaborators of the linked node
// code that the replayed cases never reach. Each one stops the check if it is ever called.
#include <cstdio>
#include <cstdlib>
#include "../../BF2/Menu/BfEditNode.h"
#include "../../BF2/Menu/Bf2EditNode.h"
#include "../../BF2/Menu/Bf2ButtonNode.h"
#include "../../BF2/Menu/Bf2ObjectMarkerNode.h"
#include "../../BF2/External/BFMeme/Function.h"
#include "../../BF2/External/BFMeme/Tree.h"
#include "../../BF2/External/BFMeme/System.h"

namespace {
[[noreturn]] void unreached(const char* name)
{
    std::fprintf(stderr, "retail reference menu check: unexpected call to %s\n", name);
    std::abort();
}
}

namespace dice { namespace meme {
TypeDescriptor* BfEditNode::getClassType() { unreached("BfEditNode::getClassType"); }
TypeDescriptor* Bf2EditNode::getClassType() { unreached("Bf2EditNode::getClassType"); }
TypeDescriptor* Bf2ButtonNode::getClassType() { unreached("Bf2ButtonNode::getClassType"); }
TypeDescriptor* Bf2ObjectMarkerNode::getClassType() { unreached("Bf2ObjectMarkerNode::getClassType"); }
bool Bf2ButtonNode::releasePointerForHud() { unreached("Bf2ButtonNode::releasePointerForHud"); }
bool Bf2ObjectMarkerNode::clearShowFlagsForHud() { unreached("Bf2ObjectMarkerNode::clearShowFlagsForHud"); }
TypeDescriptor* Tree::getClassType() { unreached("Tree::getClassType"); }
TypeDescriptor* Function::getClassType() { unreached("Function::getClassType"); }
bool saveNamedObject(System*, Object*&) { unreached("saveNamedObject"); }
} }
