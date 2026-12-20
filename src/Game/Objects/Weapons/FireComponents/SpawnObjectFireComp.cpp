/* RECON: partial 33:2387 */ #include <iostream>
#include "SpawnObjectFireComp.h"
#include <sstream>
#include <string>
#include "../../SpawnObjectFireCompTemplate.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {
IObjectComponent* SpawnObjectFireCompTemplate::createComponent()
/* recon:slot_33_38162 */ {
    return new SpawnObjectFireComp(this);
} /* end:slot_33_38162 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
/* RECON_SIMILAR 33:41694 -> 33:32366 dice::hfe::world::ThrownAnimationCompTemplate::makeScript(dice::hfe::io::IStream*) [197/240] */ bool SpawnObjectFireCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:41694 */ /* recon:slot_33_41694 */ {
    std::ostringstream script;
    if (!FireCompTemplate::makeScript(stream))
        return false;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_41694 */
}
}
}
