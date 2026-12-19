/* RECON: partial 33:732 */ #include "../../../IO/Input/Input.h"
#include "MatchMakingServer.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
GameSpyCDKeyAuthenticator* MatchMakingServer::getAuthenticator() const
/* recon:slot_33_56148 */ {
    return m_server->authenticator;
} /* end:slot_33_56148 */
}
}
