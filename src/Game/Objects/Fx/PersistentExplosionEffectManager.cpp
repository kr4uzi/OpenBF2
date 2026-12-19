/* RECON: partial 33:1017 */ #include "../../../IO/Input/Input.h"
#include "PersistentExplosionEffectManager.h"
#include "IExplosionEffect.h"
#include "ExplosionEffectFlashBang.h"
#include "ExplosionEffectTearGas.h"
#include "ExplosionEffectMolotovCocktail.h"
#include "../IObject.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
bool CPersistentExplosionEffectManager::isObjectAffected(const IPlayer*  ) const
/* recon:slot_33_18514 */ {
    return false;
} /* end:slot_33_18514 */
}
}
}
