/* RECON: partial 33:3264 */ #include <iostream>
#include "Trigger.h"
#include "AnimationSystem.h"
#include "Bundle.h"
#include "ValueHolder.h"
#include "BundlePlayer.h"
#include <sstream>

namespace dice { namespace anim { bool TurnTrigger::update(AnimationSystem& system)
/* recon:slot_33_30896 */ {
    if (isWithinRange(system.m_look.y))
        return Trigger::update(system);
    return true;
} /* end:slot_33_30896 */ } }

namespace dice { namespace anim { bool LookAroundTrigger::update(AnimationSystem& system)
/* recon:slot_33_46253 */ {
    return Trigger::update(system);
} /* end:slot_33_46253 */ } }

namespace dice { namespace anim { void LookAroundTrigger::applyAnimations(AnimationSystem& system)
/* RECON: different 33:21874 */ /* recon:slot_33_21874 */ {
    if (m_bundles.empty())
        return;
    float yaw = system.m_look.x;
    if (yaw < -1.0f)
        yaw = -1.0f;
    else if (yaw > 1.0f)
        yaw = 1.0f;
    float pitch = system.m_look.y;
    if (pitch < -1.0f)
        pitch = -1.0f;
    else if (pitch > 1.0f)
        pitch = 1.0f;
    const float speed = pitch * 0.5f + 0.5f;
    for (std::vector<Bundle*>::iterator it = m_bundles.begin(); it != m_bundles.end(); ++it)
    {
        BundlePlayer* const player = system.playBundle(this, *it, m_prio, -1.0f, speed);
        player->setBlendAnimations(yaw * 0.5f + 0.5f, 0, 1);
    }
} /* end:slot_33_21874 */ } }
