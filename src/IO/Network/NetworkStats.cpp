/* RECON: partial 33:4615 */ #include "../Input/Input.h"
#include "NetworkStats.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace io {
void GraphicalNetworkStats::update()
/* recon:slot_33_68350 */ {
    BasicNetworkStats::update();
    updateGraphs();
} /* end:slot_33_68350 */
}
}
}
