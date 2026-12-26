/* RECON: partial 33:1884 */ #line 1 "Game/Objects/Fx/EffectProperties.cpp"
 
 
 
 
 
 
 

#include "EffectProperties.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace world {

 
const char* const EffectPropertyNames[6] =
    { "AlphaIntensity", "EmitScaleFactor", "EmitSpeedScale", "AgeScaleFactor", "StartAge",
      "SoundIntensity" };
const char* const EffectAffectorNames[6] =
    { "Speed", "RotationalSpeed", "Acceleration", "Altitude", "Engine", "SpeedInDof" };

 
 
 
EffectProperties::EffectProperties()
/* RECON: different 33:46405 33:66073 */ {
    for (unsigned int p = 0; p < 6; ++p)
    {
        for (unsigned int a = 0; a < 6; ++a)
        {
            m_property[p][a].x = 0.0f;
            m_property[p][a].y = 0.0f;
        }
        m_used[p] = 0;
    }
    m_range[EP_AlphaIntensity].x = 1.0f;
    m_range[EP_AlphaIntensity].y = 1.0f;
    m_range[EP_AgeScaleFactor].x = 1.0f;
    m_range[EP_AgeScaleFactor].y = 1.0f;
    m_range[EP_EmitScaleFactor].x = 1.0f;
    m_range[EP_EmitScaleFactor].y = 1.0f;
    m_range[EP_EmitSpeedScale].x = 1.0f;
    m_range[EP_EmitSpeedScale].y = 1.0f;
    m_range[EP_StartAge].x = 0.0f;
    m_range[EP_StartAge].y = 0.0f;
    m_range[EP_SoundIntensity].x = 1.0f;
    m_range[EP_SoundIntensity].y = 1.0f;
}

EffectProperties::~EffectProperties()
{
}

 
 
bool EffectProperties::effectPropertiesUsed() const
/* RECON: different 33:48349 */ {
    for (unsigned int property = 0; property < 6; ++property)
        for (unsigned int affector = 0; affector < 6; ++affector)
            if (m_property[property][affector].x != 0.0f ||
                m_property[property][affector].y != 0.0f)
                return true;
    return false;
}

 
 
 
static inline float clampRange(float value, float low, float high)
/* RECON: unverified */ {
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

EffectPropertyScalar EffectProperties::updateVar(float value, const Vec2& range)
{
#if DEDICATED && !defined(_MSC_VER)
     
    
    const float v = value, low = range.x, high = range.y;
    if (high > low)
    {
        if (v >= high)
            return 1.0f;
        if (low > v)
            return 0.0f;
        return clampRange((v - low) / (high - low), 0.0f, 1.0f);
    }
    if (v >= low)
        return 0.0f;
    if (high > v)
        return 1.0f;
    return 1.0f - clampRange((v - high) / (low - high), 0.0f, 1.0f);
#else
    if (range.y > range.x)
    {
        if (value >= range.y)
            return 1.0f;
        if (range.x > value)
            return 0.0f;
        const float t = (value - range.x) / (range.y - range.x);
        if (t < 0.0f)
            return 0.0f;
        if (t > 1.0f)
            return 1.0f;
        return t;
    }
    if (value >= range.x)
        return 0.0f;
    if (range.y > value)
        return 1.0f;
    const float t = (value - range.y) / (range.x - range.y);
    float clamped = 0.0f;
    if (t >= 0.0f)
        clamped = (t <= 1.0f) ? t : 1.0f;
    return 1.0f - clamped;
#endif
}

 
const char* EffectProperties::getEffectPropertyName(EffectProperty p) { return EffectPropertyNames[p]; }
const char* EffectProperties::getEffectAffectorName(EffectAffector a) { return EffectAffectorNames[a]; }

 
void EffectProperties::setPropertyRange(EffectProperty p, Vec2 v)        /* RECON: different 33:60939 */ { m_range[p] = v; }
Vec2 EffectProperties::getPropertyRange(EffectProperty p) const          /* RECON: different 33:32610 */ { return m_range[p]; }
void EffectProperties::setPropertyUsed(EffectProperty p, bool used)      { m_used[p] = used; }
bool EffectProperties::getPropertyUsed(EffectProperty p) const           /* RECON: different 33:46491 */ { return m_used[p] != 0; }
void EffectProperties::setProperty(EffectProperty p, EffectAffector a, Vec2 v) /* RECON: different 33:11869 */ { m_property[p][a] = v; }
Vec2 EffectProperties::getProperty(EffectProperty p, EffectAffector a) const   /* RECON: different 33:15151 */ { return m_property[p][a]; }

 
#define BF2_EP_WRAPPERS(Name, Prop)                                                               \
    void EffectProperties::set##Name##Range(Vec2 v)  { setPropertyRange(Prop, v); }               \
    Vec2 EffectProperties::get##Name##Range() const  { return getPropertyRange(Prop); }           \
    void EffectProperties::set##Name##Used(bool v)   { setPropertyUsed(Prop, v); }                \
    bool EffectProperties::get##Name##Used() const   { return getPropertyUsed(Prop); }            \
    void EffectProperties::set##Name##FromSpeed(Vec2 v)           { setProperty(Prop, EA_Speed, v); }            \
    Vec2 EffectProperties::get##Name##FromSpeed() const           { return getProperty(Prop, EA_Speed); }        \
    void EffectProperties::set##Name##FromRotationalSpeed(Vec2 v) { setProperty(Prop, EA_RotationalSpeed, v); }  \
    Vec2 EffectProperties::get##Name##FromRotationalSpeed() const { return getProperty(Prop, EA_RotationalSpeed); } \
    void EffectProperties::set##Name##FromAcceleration(Vec2 v)    { setProperty(Prop, EA_Acceleration, v); }     \
    Vec2 EffectProperties::get##Name##FromAcceleration() const    { return getProperty(Prop, EA_Acceleration); } \
    void EffectProperties::set##Name##FromAltitude(Vec2 v)        { setProperty(Prop, EA_Altitude, v); }         \
    Vec2 EffectProperties::get##Name##FromAltitude() const        { return getProperty(Prop, EA_Altitude); }     \
    void EffectProperties::set##Name##FromEngine(Vec2 v)          { setProperty(Prop, EA_Engine, v); }           \
    Vec2 EffectProperties::get##Name##FromEngine() const          { return getProperty(Prop, EA_Engine); }       \
    void EffectProperties::set##Name##FromSpeedInDof(Vec2 v)      { setProperty(Prop, EA_SpeedInDof, v); }       \
    Vec2 EffectProperties::get##Name##FromSpeedInDof() const      { return getProperty(Prop, EA_SpeedInDof); }

BF2_EP_WRAPPERS(AlphaIntensity,  EP_AlphaIntensity)
BF2_EP_WRAPPERS(EmitScaleFactor, EP_EmitScaleFactor)
BF2_EP_WRAPPERS(EmitSpeedScale,  EP_EmitSpeedScale)
BF2_EP_WRAPPERS(AgeScaleFactor,  EP_AgeScaleFactor)
BF2_EP_WRAPPERS(StartAge,        EP_StartAge)
BF2_EP_WRAPPERS(SoundIntensity,  EP_SoundIntensity)

#undef BF2_EP_WRAPPERS

 
 
bool EffectProperties::makeScript(io::IStream* stream)
/* RECON: different 33:10567 33:10898 33:11997 and 82 more */ {
    std::ostringstream out;
    bool enabled = effectPropertiesUsed();
    if (!enabled)
        enabled = effectPropertiesForceUsed();
    if (enabled)
    {
        out << "rem begin Auto-generated effectProperties-part." << std::endl;
        for (unsigned int property = 0; property < 6; ++property)
        {
            out << "ObjectTemplate." << EffectPropertyNames[property] << "Range "
                << m_range[property].x << '/' << m_range[property].y << std::endl;
            out << "ObjectTemplate." << EffectPropertyNames[property] << "Used "
                << (m_used[property] != 0) << std::endl;
            for (unsigned int affector = 0; affector < 6; ++affector)
            {
                const Vec2& value = m_property[property][affector];
                if (value.x != 0.0f || value.y != 0.0f)
                    out << "ObjectTemplate." << EffectPropertyNames[property] << "From"
                        << EffectAffectorNames[affector] << ' ' << value.x << '/' << value.y << std::endl;
            }
        }
        out << "rem end Auto-generated effectProperties-part." << std::endl;
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
bool EffectProperties::effectPropertiesForceUsed() const
{
    for (unsigned int property = 0; property < 6; ++property)
        if (m_used[property])
            return true;
    return false;
}

}  
}  
}  
