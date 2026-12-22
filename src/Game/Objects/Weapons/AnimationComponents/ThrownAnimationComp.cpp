/* RECON: partial 33:2451 */ #include "../../../../IO/Input/Input.h"
#include <iostream>
#include "ThrownAnimationComp.h"

#include <sstream>
#include <string>

#include "../../../../Animation/BoneAnimation/AnimationSystem.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace io {
static PlayerInputMap playerInputAxes[] = {
    PIYaw, PIPitch, PIRoll, PIThrottle,
    PIMouseLookX, PIMouseLookY, PICameraX, PICameraY, PINone
};
}
namespace world {
ThrownAnimationComp::ThrownAnimationComp(ThrownAnimationCompTemplate* objectTemplate)
    : AnimationComp(objectTemplate)
    , m_thrownRefCount(1)
    , m_throwStarted(false)
    , m_thrownTemplate(objectTemplate)
{
}

ThrownAnimationComp::~ThrownAnimationComp()
{
}

void ThrownAnimationComp::updateOnFiring(FireState state)
/* recon:slot_33_62152 */ {
    if (!m_activeAnimationSystem)
        return;

    if (static_cast<int>(state) == 2)
    {
        if (!m_throwStarted)
            m_activeAnimationSystem->setTriggerOnceMessage(16);
        m_throwStarted = true;
    }

    if (m_throwStarted)
        m_activeAnimationSystem->clearTriggerMessage(8);
    else
        m_activeAnimationSystem->setTriggerMessage(8);
} /* end:slot_33_62152 */

void ThrownAnimationComp::postFire(WeaponFireEvent& event)
/* recon:slot_33_59812 */ {
    if (!m_activeAnimationSystem)
        return;

    if (event.fireStrength < 0.05f)
        m_activeAnimationSystem->setTriggerOnceMessage(4u);
    else
        m_activeAnimationSystem->setTriggerOnceMessage(1u);
} /* end:slot_33_59812 */

void ThrownAnimationComp::reload(ReloadState state)
/* recon:slot_33_50380 */ {
    if (m_activeAnimationSystem && static_cast<int>(state) != 0)
    {
        m_activeAnimationSystem->disable(false);
        m_activeAnimationSystem->setTriggerOnceMessage(2);
        m_throwStarted = false;
    }
} /* end:slot_33_50380 */

void ThrownAnimationComp::enable()
/* recon:slot_33_15593 */ {
    m_throwStarted = false;
} /* end:slot_33_15593 */

void ThrownAnimationComp::disable()
/* recon:slot_33_13416 */ {
    if (m_activeAnimationSystem)
        m_activeAnimationSystem->disable(false);
    m_activeAnimationSystem = 0;
} /* end:slot_33_13416 */

bool ThrownAnimationComp::getSignalDelayShiftStarted() const
/* recon:slot_33_30267 */ {
    return false;
} /* end:slot_33_30267 */

ThrownAnimationCompTemplate::ThrownAnimationCompTemplate()
    : AnimationCompTemplate()
    , m_refCount(1)
{
}
/* RECON_SIMILAR 33:53015 -> 33:29278 dice::hfe::world::ToggleCameraCompTemplate::createComponent() [9/17] */
IObjectComponent* ThrownAnimationCompTemplate::createComponent()
/* recon:slot_33_53015 */ {
    return new ThrownAnimationComp(this);
} /* end:slot_33_53015 */
/* RECON_SIMILAR 33:32366 -> 33:42803 dice::hfe::world::SimpleDeviationCompTemplate::makeScript(dice::hfe::io::IStream*) [208/233] */
bool ThrownAnimationCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:32366 */ /* recon:slot_33_32366 */ {
    if (!AnimationCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
} /* end:slot_33_32366 */
}
}
}
