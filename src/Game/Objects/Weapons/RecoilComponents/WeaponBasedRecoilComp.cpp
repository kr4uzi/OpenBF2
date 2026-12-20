/* RECON: partial 33:2476 */ #include <iostream>
#include "WeaponBasedRecoilComp.h"
#include <sstream>
#include <string>
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {
IObjectComponent* WeaponBasedRecoilCompTemplate::createComponent()
/* recon:slot_33_36039 */ {
    return new WeaponBasedRecoilComp(this);
} /* end:slot_33_36039 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
void WeaponBasedRecoilCompTemplate::setRecoilSpeed(float value)
/* RECON: different 33:15382 */ /* recon:slot_33_15382 */ {
    m_recoilSpeed = value;
    m_recoilSpeedPeriod = value != 0.0f ? 3.1400001f / value : 0.0f;
} /* end:slot_33_15382 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
void WeaponBasedRecoilCompTemplate::setRecoilSpeedGB(float value)
/* recon:slot_33_50493 */ {
    m_recoilSpeedGB = value;
    if (value == 0.0f)
        m_recoilSpeedGBPeriod = 0.0f;
    else
        m_recoilSpeedGBPeriod = 1.57f / value;
} /* end:slot_33_50493 */
}
}
}
namespace dice {
namespace hfe {
namespace world {
/* RECON_SIMILAR 33:14186 -> 33:38248 dice::hfe::world::DeviationCompTemplate::makeScript(dice::hfe::io::IStream*) [184/299] */ bool WeaponBasedRecoilCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:14186 */ /* recon:slot_33_14186 */ {
    std::ostringstream script;
    if (m_recoilSize != 0.0f)
        script << "ObjectTemplate.recoil.recoilSize " << m_recoilSize << std::endl;
    if (m_recoilSpeed != 0.0f)
        script << "ObjectTemplate.recoil.recoilSpeed " << m_recoilSpeed << std::endl;

    if (m_recoilSpeedGBPeriod != 0.0f)
        script << "ObjectTemplate.recoil.recoilSpeedGB " << m_recoilSpeedGB << std::endl;
    if (m_recoilForce != 0.0f)
        script << "ObjectTemplate.recoil.recoilForce " << m_recoilForce << std::endl;
    if (m_cameraRecoilSpeed != 0.0f)
        script << "ObjectTemplate.recoil.cameraRecoilSpeed " << m_cameraRecoilSpeed << std::endl;
    if (m_cameraRecoilSize != 0.0f)
        script << "ObjectTemplate.recoil.cameraRecoilSize " << m_cameraRecoilSize << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_14186 */
}
}
}
