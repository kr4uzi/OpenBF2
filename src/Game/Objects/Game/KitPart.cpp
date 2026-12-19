/* RECON: partial 33:1340 */ #include "../../../IO/Input/Input.h"
#include "KitPart.h"
#include "../../../Animation/BoneAnimation/BoneManager.h"
#include "../../../Core/Ids.h"
#include <utility>
namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
const std::string& KitPartTemplate::getBoneName()
/* recon:slot_33_46415 */ {
    return anim::BoneManager::getInstance().getBoneName(m_boneNameIndex);
} /* end:slot_33_46415 */
}
}
}
