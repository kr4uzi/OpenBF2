/* RECON: partial 33:2466 */ #include <iostream>
#include "SoldierBasedRecoilComp.h"
#include <sstream>
#include <string>
#include "../../../../IO/Stream/IStream.h"

namespace dice { namespace hfe { namespace world { IObjectComponent* SoldierBasedRecoilCompTemplate::createComponent()
/* recon:slot_33_18260 */ {
    return new SoldierBasedRecoilComp(this);
} /* end:slot_33_18260 */ } } }

namespace dice { namespace hfe { namespace world { bool SoldierBasedRecoilCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:55544 */ /* recon:slot_33_55544 */ {
    std::ostringstream script;
    if (m_hasRecoilForce)
    {
        script << "ObjectTemplate.recoil.hasRecoilForce 1" << std::endl;
        if (!m_goBackOnRecoil)
            script << "ObjectTemplate.recoil.goBackOnRecoil 0" << std::endl;
        if (m_recoilForceUp.distribution != CRD_NONE || m_recoilForceUp.value != 1.0f)
            script << "ObjectTemplate.recoil.recoilForceUp " << m_recoilForceUp << std::endl;
        if (m_recoilForceLeftRight.distribution != CRD_NONE
            || m_recoilForceLeftRight.value != 0.0f)
        {
            script << "ObjectTemplate.recoil.recoilForceLeftRight "
                   << m_recoilForceLeftRight << std::endl;
        }
        if (m_zoomModifier != 1.0f)
            script << "ObjectTemplate.recoil.zoomModifier " << m_zoomModifier << std::endl;
        if (m_recoilGraphFrameCount != 8)
        {
            script << "ObjectTemplate.recoil.recoilGraphFrameCount "
                   << m_recoilGraphFrameCount << std::endl;
        }
        if (m_recoilGraphExponent != 2.0f)
        {
            script << "ObjectTemplate.recoil.recoilGraphExponent "
                   << m_recoilGraphExponent << std::endl;
        }
        if (m_recoilGraphTotalMovement != 2.0f)
        {
            script << "ObjectTemplate.recoil.recoilGraphTotalMovement "
                   << m_recoilGraphTotalMovement << std::endl;
        }
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_55544 */ } } }
