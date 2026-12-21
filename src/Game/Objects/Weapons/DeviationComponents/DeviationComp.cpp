/* RECON: partial 33:2316 */ #include <iostream>
#include "Game/Objects/Weapons/DeviationComponents/DeviationCompTemplate.h"
#include <sstream>
#include <string>
#include "IO/Stream/IStream.h"

namespace dice { namespace hfe { namespace world { void DeviationCompTemplate::setFireDev(float max, float add, float sub)
/* recon:slot_33_12801 */ {
    m_fireDevMax   = max;
    m_fireDevAdd   = add;
    m_fireDevSub   = sub;
} /* end:slot_33_12801 */ } } }
/* RECON_SIMILAR 33:38248 -> 33:14186 dice::hfe::world::WeaponBasedRecoilCompTemplate::makeScript(dice::hfe::io::IStream*) src/Game/Objects/Weapons/RecoilComponents/WeaponBasedRecoilComp.cpp [184/299] */
namespace dice { namespace hfe { namespace world { bool DeviationCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:38248 */ /* recon:slot_33_38248 */ {
    std::ostringstream script;
    if (m_fireDevAdd != 0.0f || m_fireDevSub != 0.0f || m_fireDevMax != 0.0f)
    {
        script << "ObjectTemplate.deviation.setFireDev "
               << m_fireDevMax << ' ' << m_fireDevAdd << ' ' << m_fireDevSub << std::endl;
    }
    if (m_minDev != 0.0f)
        script << "ObjectTemplate.deviation.minDev " << m_minDev << std::endl;
    if (m_subProjectileDev != 0.0f)
    {
        script << "ObjectTemplate.deviation.subProjectileDev "
               << m_subProjectileDev << std::endl;
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_38248 */ } } }
