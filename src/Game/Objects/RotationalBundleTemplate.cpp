/* RECON: partial 33:1826 */ #include "../../IO/Input/Input.h"
#include "RotationalBundleTemplate.h"
#include <sstream>
#include "Game/RotationalBundle.h"

namespace dice { namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world { void RotationalBundleTemplate::setAcceleration(const Vec3& acceleration) /* recon:slot_33_38018 */ {
    Math::Vec3& a = m_acceleration;
    float x = acceleration.x;
    float y = acceleration.y;
    float z = acceleration.z;
    a.x = x;
    a.y = y;
    a.z = z;
} /* end:slot_33_38018 */ } } }
