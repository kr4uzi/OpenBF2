/* RECON: partial 33:2339 */ #include <iostream>
#include "TargetDeviationComp.h"
#include <sstream>
#include <string>
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {
IObjectComponent* TargetDeviationCompTemplate::createComponent()
/* recon:slot_33_52316 */ {
    return new TargetDeviationComp(this);
} /* end:slot_33_52316 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
bool TargetDeviationCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:28522 */ /* recon:slot_33_28522 */ {
    std::ostringstream script;
    if (m_radius != 0.0f)
        script << "ObjectTemplate.deviation.radius " << m_radius << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_28522 */
}
}
}
