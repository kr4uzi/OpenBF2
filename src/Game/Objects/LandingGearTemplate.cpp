/* RECON: partial 33:2717 */ #include "../../IO/Input/Input.h"
#include <iostream>
#include "LandingGearTemplate.h"
#include "../../IO/Stream/IStream.h"
#include <sstream>

#include "../../Core/Ids.h"
#include "Game/LandingGear.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
bool LandingGearTemplate::m_forceGearUp = false;

LandingGearTemplate::LandingGearTemplate()
{
    m_gearDownHeight = 30.0f;
    m_gearUpHeight = 20.0f;
    m_gearDownSpeed = 60.0f;
    m_gearUpSpeed = 70.0f;
    m_gearUpDelay = 0.0f;
    m_gearDownDelay = 0.0f;
    m_invertGear = false;
}

inline LandingGearTemplate::~LandingGearTemplate()
{
}

inline unsigned int LandingGearTemplate::getClassID() const
{
    return CID_LandingGearTemplate;
}

inline void* LandingGearTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_LandingGearTemplate)
        return this;
    return RotationalBundleTemplate::queryImplementation(classId);
}

IObject* LandingGearTemplate::createObject() const
/* recon:slot_33_63654 */ {
    return new LandingGear(this);
} /* end:slot_33_63654 */
/* RECON_SIMILAR 33:21451 -> 33:30431 dice::hfe::world::MultiFireArmTargetCompTemplate::makeScript(dice::hfe::io::IStream*) src/Game/Objects/Weapons/TargetComponents/MultiFireArmTargetComp.cpp [233/339] */
bool LandingGearTemplate::makeScript(io::IStream* stream)
/* recon:slot_33_21451 */ {
    std::ostringstream out;
    if (!RotationalBundleTemplate::makeScript(stream)) return false;
    if (m_gearDownHeight != 30.0f) out << "ObjectTemplate.setGearDownHeight " << m_gearDownHeight << std::endl;
    if (m_gearUpHeight != 20.0f) out << "ObjectTemplate.setGearUpHeight " << m_gearUpHeight << std::endl;
    if (m_gearDownSpeed != 60.0f) out << "ObjectTemplate.setGearDownSpeed " << m_gearDownSpeed << std::endl;
    if (m_gearUpSpeed != 70.0f) out << "ObjectTemplate.setGearUpSpeed " << m_gearUpSpeed << std::endl;
    if (m_gearUpDelay != 0.0f) out << "ObjectTemplate.setGearUpDelay " << m_gearUpDelay << std::endl;
    if (m_gearDownDelay != 0.0f) out << "ObjectTemplate.setGearDownDelay " << m_gearDownDelay << std::endl;
    if (m_invertGear) out << "ObjectTemplate.invertGear " << m_invertGear << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
} /* end:slot_33_21451 */
}
}
}
