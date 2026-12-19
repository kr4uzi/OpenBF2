/* RECON: partial 33:4342 */ #include "../../../IO/Input/Input.h"
#include "AIObject.h"
#include "IAIObjectPlugIn.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IPlayer.h"
#include "../../../Game/Objects/ISoldier.h"
#include "../../../Game/Objects/Game/Soldier.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace ai {
unsigned int AIObject::getObjectId() const
/* recon:slot_33_54454 */ {
    return m_object->getObjectId();
} /* end:slot_33_54454 */
}
}
}
