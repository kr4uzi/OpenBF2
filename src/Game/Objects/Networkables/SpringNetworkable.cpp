/* RECON: partial 33:2251 */ #include "../../../IO/Input/Input.h"
#include "Game/Objects/Networkables/Networkables.h"
#include "Core/Ids.h"
#include "Game/Objects/IObject.h"
#include "Game/Objects/ObjectLayoutAccess.h"
#include "Game/Objects/Game/Spring.h"
#include "Physics/IResponsePhysics.h"
#include "Physics/PhysicsSpring.h"
#include "IO/BitStream.h"
#include "Core/Debug.h"

namespace dice { namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
void SpringNetworkable::predict(float)
/* recon:slot_33_11021 */ {
} /* end:slot_33_11021 */ } }
