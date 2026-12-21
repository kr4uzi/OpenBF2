/* RECON: partial 33:1999 */ #include <iostream>
#include "Game/Objects/Fx/WheelEffectBundleTemplate.h"
#include "Game/Objects/Fx/WheelEffectBundle.h"
#include <sstream>

namespace dice { namespace hfe { namespace world { void WheelEffectBundleTemplate::templateInitialize()
/* recon:slot_33_47293 */ {
} /* end:slot_33_47293 */ } } }

namespace dice { namespace hfe { namespace world { bool WheelEffectBundleTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:52335 */ /* recon:slot_33_52335 */ {
    if (!SimpleObjectTemplate::makeScript(stream) || !EffectProperties::makeScript(stream))
        return false;
    std::ostringstream out;
    out << "ObjectTemplate.emitDirectionZFromSpeedDof " << (m_emitDirectionZFromSpeedDof != 0) << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_52335 */ } } }
