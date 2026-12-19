/* RECON: partial 33:721 */ #include "../../../IO/Input/Input.h"
#include "GameSpyBackend.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
GameSpyCDKeyAuthenticator* GameSpyBackend::getAuthenticator()
/* recon:slot_33_20271 */ {
    return &m_cdkAuth;
} /* end:slot_33_20271 */
}
}
