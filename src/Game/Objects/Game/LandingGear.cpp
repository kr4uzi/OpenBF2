/* RECON: partial 33:2710 */ #include "../../../IO/Input/Input.h"
#include <iostream>
#include "LandingGear.h"
namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
void LandingGear::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* recon:slot_33_50153 */ {
    if (static_cast<int>(message) == 4)
        updateFlags(0x800u, 0u);
    RotationalBundle::handleMessage(message, player, flag);
} /* end:slot_33_50153 */
}
}
}
