/* RECON: partial 33:3190 */ #line 1 "Animation/BoneAnimation/BundlePlayer.cpp"

 

#include <iostream>
#include "BundlePlayer.h"

#include "Bundle.h"
#include "Trigger.h"
#include "Skeleton.h"
#include "BoneAnimation.h"
#include "../../Game/Objects/IObject.h"          
#include "../../Game/Objects/IObjectComponent.h"  
#include "../../Game/Utility/Vars.h"             

namespace dice {
namespace anim {

}
}

namespace {
 
inline float clampValue(float value, float minimum, float maximum) // [CHOSEN, not recovered] local clamp from earlier listing comparison
/* RECON: unverified */ { // [CHOSEN, not recovered] start of chosen clamp helper
    if (value < minimum) // [CHOSEN, not recovered] lower limit tested first
        return minimum; // [CHOSEN, not recovered] early return for lower limit
    if (value > maximum) // [CHOSEN, not recovered] upper limit tested second
        return maximum; // [CHOSEN, not recovered] early return for upper limit
    return value; // [CHOSEN, not recovered] pass through value within range
} // [CHOSEN, not recovered] end of chosen clamp helper

float* const anim_offsetBackwardTime = dice::hfe::Vars::getFloat("anim_offsetBackwardTime", 0.5f);
}

namespace dice {
namespace anim {
 

BundlePlayer::BundlePlayer(Bundle& bundle, Trigger& trigger)
    : m_bundle(&bundle)
    , m_trigger(&trigger)
    , m_forceTime(0.0f)
    , m_forceTimeSet(false)
{
    resetTime();
}

 
BundlePlayer::~BundlePlayer()
{
}


 
 

void BundlePlayer::resetTime()
{
    m_time = 0.0f;
    m_timeOffset = 0.0f;
    m_fade = 0.0f;
    m_hasParameter = false;
    m_isPlaying = false;
    m_isPostTrigger = false;
    m_isMovement = false;
    m_blendIndexA = -1;
    m_blendFactor = 1.0f;
    m_weight = 1.0f;
    m_parameterWeight = 1.0f;
    m_fadeWeight = (m_bundle->fadeInTime > 0.0f) ? 0.0f : 1.0f;
    m_blendTransition = 1.0f;
    m_speed = 1.0f;
    m_animIt = m_bundle->m_animations.begin();
    m_eventIt = m_bundle->m_events.begin();
} 


 
 

void BundlePlayer::setBlendAnimations(float blend, int indexA, int indexB)
{
    Bundle* const bundle = m_bundle;
    if (static_cast<int>(bundle->m_animations.size()) <= 1)
        return;

    m_blendFactor = blend;
    if (m_blendIndexA != -1
        && ((blend > 0.7f && m_blendIndexB != indexB)
            || (blend < 0.3f && m_blendIndexA != indexA))
        && bundle->fadeInTime > 0.0f)
        m_blendTransition = 0.0f;

    m_blendIndexA = indexA;
    m_blendIndexB = indexB;
} 


 
 

void BundlePlayer::setParameters(float parameter, float speed)
{
    if (parameter >= 0.0f && m_bundle->isLooping)
    {
        m_hasParameter = true;
        m_parameterWeight = parameter;
    }

    Bundle* const bundle = m_bundle;
    if (bundle->jumpToLastAnimationAtStop)
        m_speed = 1.0f;
    else
        m_speed = speed;

    if (!bundle->isLooping && speed < 0.0f && !m_isPlaying)
        m_time = bundle->length;
} 

 
float BundlePlayer::getSlerpFactor() const
{
    return (m_weight * m_parameterWeight) * m_fadeWeight;
} 


 

void BundlePlayer::setIsPlaying(bool playing)
{
    if (playing && m_isPlaying)
    {
        const Bundle* const bundle = m_bundle;
        if (bundle->abruptPlayback && !bundle->m_hasLoopingAnimation)
            m_time = 0.0f;
    }
    m_isPlaying = playing;
}


 

bool BundlePlayer::isFadingOut() const
{
    if (!m_isPlaying ||
        (!m_bundle->useSpeedAsTime && !m_bundle->isLooping &&
         m_bundle->length - m_bundle->fadeOutTime < m_time))
        return true;
    return false;
} 


 
 

bool BundlePlayer::update(hfe::world::IObject* object, float dt)
{
    for (; m_eventIt != m_bundle->m_events.end(); ++m_eventIt) // [CHOSEN, not recovered] loop form uses member iterator
    {
        const Bundle::EventList::value_type& event = *m_eventIt; // [CHOSEN, not recovered] pair reference for shared event address
        if (event.first > m_time)
            break;
        if (object)
        {
            if (event.second.m_type == 1) // [CHOSEN, not recovered] paired tests for event types
            {
                const int message = event.second.m_id + 54; // [CHOSEN, not recovered] local message before first call
                object->handleMessage(static_cast<hfe::world::TemplateMessage>(message), 0, false); // [CHOSEN, not recovered] cast message at first call
            }
            else if (event.second.m_type == 2) // [CHOSEN, not recovered] paired tests for event types
            {
                const int message = event.second.m_id + 44; // [CHOSEN, not recovered] local message before second call
                object->handleMessage(static_cast<hfe::world::TemplateMessage>(message), 0, false); // [CHOSEN, not recovered] cast message at second call
            }
        }
    }

    if (m_bundle->useSpeedAsTime)
    {
        m_time = clampValue(m_speed, 0.0f, 1.0f) * m_bundle->length; // [CHOSEN, not recovered] local helper for speed clamp
        m_time = clampValue(m_time, 0.0f, m_bundle->length); // [CHOSEN, not recovered] local helper for time clamp
    }
    else
    {
        m_time += dt * m_speed; // [CHOSEN, not recovered] compound assignment for time advance
        if (m_time > m_bundle->length)
        {
            if (m_bundle->isLooping)
            {
                m_time -= m_bundle->length; // [CHOSEN, not recovered] compound assignment for forward wrap
                m_eventIt = m_bundle->m_events.begin();
            }
            else if (m_bundle->playForever)
                m_time = m_bundle->length;
            else
            {
                m_isPlaying = false;
                m_fadeWeight = 0.0f;
                m_fade = 0.0f;
                return false;
            }
        }
        else if (m_time < 0.0f)
        {
            if (m_bundle->isLooping)
                m_time += m_bundle->length; // [CHOSEN, not recovered] compound assignment for backward wrap
            else
            {
                m_time = 0.0f;
                m_isPlaying = false;
                m_fadeWeight = 0.0f;
                m_fade = 0.0f;
                return false;
            }
        }

        if (m_bundle->m_hasLoopingAnimation)
        {
            if (m_isPlaying)
            {
                for (Bundle::AnimationList::const_iterator it = m_animIt; // [CHOSEN, not recovered] const iterator like applyAnimations
                     it != m_bundle->m_animations.end(); ++it) // [CHOSEN, not recovered] prefix increment on local iterator
                {
                    BoneAnimation* const animation = it->second; // [CHOSEN, not recovered] local for repeated animation reads
                    if (!animation->looping) // [CHOSEN, not recovered] skip nonlooping entries with continue
                        continue;
                    const float end = it->first + animation->length; // [CHOSEN, not recovered] local for shared end time
                    if (m_time > end)
                        m_time = it->first + (m_time - end); // [CHOSEN, not recovered] start first in final addition
                }
            }
            else if (m_bundle->abruptPlayback)
            {
                for (Bundle::AnimationList::reverse_iterator it = m_bundle->m_animations.rbegin(); // [CHOSEN, not recovered] reverse iterator declared in loop
                     it != m_bundle->m_animations.rend(); ++it) // [CHOSEN, not recovered] prefix increment on reverse iterator
                {
                    BoneAnimation* const animation = it->second; // [CHOSEN, not recovered] local for repeated animation reads
                    if (animation->looping)
                    {
                        const float end = animation->length + it->first; // [CHOSEN, not recovered] length first in reverse sum
                        const float now = m_time; // [CHOSEN, not recovered] local saves time before jump
                        if (end > now)
                        {
                            m_time = end;
                            m_timeOffset = end - now;
                        }
                        break;
                    }
                }
            }
        }
    }

    bool fadingOut = false; // [CHOSEN, not recovered] local flag combines fade tests
    if (!m_bundle->useSpeedAsTime && !m_bundle->isLooping) // [CHOSEN, not recovered] combined guard for timed fading
    {
        if (m_speed >= 0.0f)
        {
            if (m_time > m_bundle->length - m_bundle->fadeOutTime)
                fadingOut = true; // [CHOSEN, not recovered] flag for forward fade
        }
        else if (m_time < m_bundle->fadeOutTime)
            fadingOut = true; // [CHOSEN, not recovered] flag for backward fade
    }
    else if (!m_isPlaying)
        fadingOut = true; // [CHOSEN, not recovered] flag for stopped player

    if (fadingOut) // [CHOSEN, not recovered] branch on local fade flag
    {
        if (m_fadeWeight > 0.0f && m_bundle->fadeOutTime > 0.0f) // [CHOSEN, not recovered] combined guard for fade decrement
        {
            m_fade = m_fade - dt / m_bundle->fadeOutTime; // [CHOSEN, not recovered] explicit subtraction for fade decrease
            if (!(m_fade <= 0.0f)) // [CHOSEN, not recovered] negated comparison preserves unordered case
            {
                m_fade = m_fade > 1.0f ? 1.0f : m_fade; // [CHOSEN, not recovered] conditional form of upper limit
                m_fadeWeight = m_fade * m_fade;
                return true; // [CHOSEN, not recovered] separate successful fade out return
            }
        }
        m_isPlaying = false;
        m_fadeWeight = 0.0f;
        m_fade = 0.0f;
        return false;
    }

    if (m_bundle->fadeInTime > 0.0f && m_blendTransition < 1.0f) // [CHOSEN, not recovered] combined transition increment guard
    {
        m_blendTransition += dt / m_bundle->fadeInTime; // [CHOSEN, not recovered] compound assignment for transition increase
        m_blendTransition = clampValue(m_blendTransition, 0.0f, 1.0f); // [CHOSEN, not recovered] local helper for transition clamp
    }

    if (m_bundle->fadeInTime > 0.0f && m_fadeWeight < 1.0f) // [CHOSEN, not recovered] combined fade increment guard
    {
        m_fade += dt / m_bundle->fadeInTime; // [CHOSEN, not recovered] compound assignment for fade increase
        m_fade = clampValue(m_fade, 0.0f, 1.0f); // [CHOSEN, not recovered] local helper for fade clamp
        m_fadeWeight = m_fade * m_fade; // [CHOSEN, not recovered] square directly after clamping
    }
    else
    {
        m_fade = 1.0f;
        m_fadeWeight = 1.0f; // [CHOSEN, not recovered] full weight without squaring
    }
    return true;
}


 

void BundlePlayer::applyAnimations(Skeleton* skeleton)
{
    if (getSlerpFactor() <= 0.0f)
        return;

    if (m_blendIndexA >= 0)
    {
        char info[320];
        if (m_blendIndexA < static_cast<int>(m_bundle->m_animations.size())
            && m_blendIndexB >= 0
            && m_blendIndexB < static_cast<int>(m_bundle->m_animations.size()))
        {
            BoneAnimation* const animationA = m_bundle->getAnimation(m_blendIndexA);
            BoneAnimation* const animationB = m_bundle->getAnimation(m_blendIndexB);
            float offset = 0.0f;
            if (!m_bundle->useSpeedAsTime && m_blendIndexB == 1)
                offset = animationA->length * *anim_offsetBackwardTime;
            applyAnimationsOnSkeleton(skeleton, animationA, animationB, m_blendFactor, offset);
        }
    }
    else
    {
        for (Bundle::AnimationList::const_iterator it = m_animIt;
             it != m_bundle->m_animations.end(); ++it)
        {
            float start = it->first;
            if (start > m_time)
                break;

            BoneAnimation* const animation = it->second;
            const float end = start + animation->length;
            if (m_time >= end && !m_bundle->playForever)
            {
                if (m_time > end && !animation->looping)
                    continue;
                start += m_timeOffset;
            }

            Bundle::AnimationList::const_iterator next = it;
            ++next;
            if (next != m_bundle->m_animations.end())
            {
                if (m_time > next->second->m_blendInTime + next->first)
                    continue;
            }

            float weight = 1.0f;
            const float blendIn = animation->m_blendInTime;
            const float elapsed = m_time - start;
            if (blendIn > 0.0f && blendIn > elapsed)
                weight = elapsed / blendIn;
            applyAnimationOnSkeleton(skeleton, animation, start, weight);
        }
    }
}


 
 

bool BundlePlayer::applyAnimationOnSkeleton(Skeleton* skeleton, BoneAnimation* animation,
                                            float start, float weight)
/* RECON: different 33:33934 */ {
    const float factor = getSlerpFactor() * weight;
    if (factor <= 0.0f)
        return true;

    const Bundle* const bundle = m_bundle;
    float time = m_time - start;
    if (bundle->playBackward)
        time = bundle->length - time;
    if (m_forceTimeSet)
        time = animation->length * m_forceTime;
    skeleton->applyAnimation(animation, time, factor, 1.0f);
    return true;
}


 
 

bool BundlePlayer::applyAnimationsOnSkeleton(Skeleton* skeleton, BoneAnimation* animationA,
                                             BoneAnimation* animationB, float blend, float offset)
{
    const float factor = getSlerpFactor();
    if (factor <= 0.001f)
        return true;

    float time = m_time;
    const Bundle* const bundle = m_bundle;
    if (bundle->playBackward)
        time = bundle->length - time;

    skeleton->applyAnimations(animationA, animationB, time, offset + time, blend, factor,
                              m_blendTransition);
    return true;
} 

}  
}  
