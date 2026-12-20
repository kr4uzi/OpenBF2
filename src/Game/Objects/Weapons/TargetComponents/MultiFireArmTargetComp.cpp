/* RECON: partial 33:2415 */ #include <iostream>
#include "MultiFireArmTargetComp.h"
#include <sstream>
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {
/* RECON_SIMILAR 33:28784 -> 33:60853 dice::hfe::world::DefaultSoundCompTemplate::createComponent() [9/17] */ IObjectComponent* MultiFireArmTargetCompTemplate::createComponent()
/* recon:slot_33_28784 */ {
    return new MultiFireArmTargetComp(this);
} /* end:slot_33_28784 */
}
}
}

namespace dice {
namespace hfe {
namespace world {
/* RECON_SIMILAR 33:30431 -> 33:21451 dice::hfe::world::LandingGearTemplate::makeScript(dice::hfe::io::IStream*) [233/339] */ bool MultiFireArmTargetCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:30431 */ /* recon:slot_33_30431 */ {
    if (!TargetCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    if (m_lockDelay != 0.0f)
        script << "ObjectTemplate.target.lockDelay " << m_lockDelay << std::endl;
    if (m_loseLockDelay != 0.2f)
        script << "ObjectTemplate.target.loseLockDelay " << m_loseLockDelay << std::endl;
    if (m_lockAngle != 0.0f)
        script << "ObjectTemplate.target.lockAngle " << m_lockAngle << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_30431 */
}
}
}
