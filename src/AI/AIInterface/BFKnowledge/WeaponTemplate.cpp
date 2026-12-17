/* RECON: partial 33:4402 */ #include "../../../IO/Input/Input.h"
#include "WeaponTemplate.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace ai {
void WeaponTemplate::initActivate(int itemIndex)
/* recon:slot_33_67424 */ {
    switch (itemIndex)
    {
    case 1:  m_weaponActivate = io::PIWeaponSelect1; break;
    case 2:  m_weaponActivate = io::PIWeaponSelect2; break;
    case 3:  m_weaponActivate = io::PIWeaponSelect3; break;
    case 4:  m_weaponActivate = io::PIWeaponSelect4; break;
    case 5:  m_weaponActivate = io::PIWeaponSelect5; break;
    case 6:  m_weaponActivate = io::PIWeaponSelect6; break;
    case 7:  m_weaponActivate = io::PIWeaponSelect7; break;
    case 8:  m_weaponActivate = io::PIWeaponSelect8; break;
    case 9:  m_weaponActivate = io::PIWeaponSelect9; break;
    default: m_weaponActivate = io::PINone; break;
    }
} /* end:slot_33_67424 */
}
}
}
