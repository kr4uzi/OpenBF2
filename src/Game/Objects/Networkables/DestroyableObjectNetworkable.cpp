/* RECON: partial 33:2158 */ #include "../../../IO/Input/Input.h"
#include "Game/Objects/Networkables/Networkables.h"
#include "Core/Ids.h"
#include "Game/Objects/IObject.h"
#include "Game/Objects/GameLogicComp/ArmorGLComp.h"
#include "IO/BitStream.h"
#include "Core/Debug.h"

namespace dice { namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
void DestroyableObjectNetworkable::predict(float)
/* recon:slot_33_28725 */ {
} /* end:slot_33_28725 */ } }
