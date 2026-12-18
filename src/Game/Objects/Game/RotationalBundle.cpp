/* RECON: partial 33:1815 */ #include "../../../IO/Input/Input.h"
#include "RotationalBundle.h"
#include "../../../Sound/SoundObjectTemplate.h"
#include "../RotationalBundleTemplate.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
void RotationalBundle::initSoundTemplates(RotationalBundleTemplate* objectTemplate)
/* recon:slot_33_63131 */ {
    hfe::SoundObjectTemplate* s =
        static_cast<hfe::SoundObjectTemplate*>(objectTemplate->addSoundTemplate("RotationRpm"));
    s->impl()->setIs3dSound(true);
    s->impl()->setLoopCount(0);
    s->impl()->setMinDistance(0.5f);
} /* end:slot_33_63131 */
}
}
}
