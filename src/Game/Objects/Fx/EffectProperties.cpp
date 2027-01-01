/* RECON: partial 33:1884 */ #line 1 "Game/Objects/Fx/EffectProperties.cpp"
 
 
 
 
 
 
 
#include <iostream>
#include "EffectProperties.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>

namespace dice {
namespace hfe {
namespace world {

 
const char* EffectPropertyNames[6] =
    { "AlphaIntensity", "EmitScaleFactor", "EmitSpeedScale", "AgeScaleFactor", "StartAge",
      "SoundIntensity" };
const char* EffectAffectorNames[6] =
    { "Speed", "RotationalSpeed", "Acceleration", "Altitude", "Engine", "SpeedInDof" };

 
 
 
EffectProperties::EffectProperties()
/* RECON: different 33:46405 33:66073 */ {
    for (unsigned int p = 0; p < 6; ++p)
    {
        for (unsigned int a = 0; a < 6; ++a)
        {
            Vec2 (&row)[6] = m_property[p];
            row[a].x = 0.0f;
            row[a].y = 0.0f;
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

bool EffectProperties::makeScript(io::IStream* stream) // [CHOSEN, not recovered] place in file, for register state
{
    std::ostringstream out;
    bool enabled = effectPropertiesUsed();
    if (!enabled)
        enabled = effectPropertiesForceUsed();
    if (enabled)
    {
        out << "rem begin Auto-generated effectProperties-part." << std::endl;
        for (unsigned int property = 0; property < 6; ++property)
        {
            std::ostream& rangeLine = out << "ObjectTemplate." << EffectPropertyNames[property] << "Range ";
            const Vec2& range = m_range[property];
            rangeLine << range.x << '/';
            rangeLine << range.y << std::endl;
            out << "ObjectTemplate." << EffectPropertyNames[property] << "Used " << m_used[property] << std::endl;
            for (unsigned int affector = 0; affector < 6; ++affector)
            {
                const Vec2& value = m_property[property][affector];
                if (value.x != 0.0f || value.y != 0.0f)
                {
                    std::ostream& line = out << "ObjectTemplate." << EffectPropertyNames[property] << "From"
                                             << EffectAffectorNames[affector] << " ";
                    line << value.x << '/';
                    line << value.y << std::endl;
                }
            }
        }
        out << "rem end Auto-generated effectProperties-part." << std::endl;
    }
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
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

 
void EffectProperties::setPropertyRange(EffectProperty p, Vec2 v)        /* RECON: different 33:60939 */ { m_range[p] = v; }
Vec2 EffectProperties::getPropertyRange(EffectProperty p) const          { return m_range[p]; }

 
void EffectProperties::setPropertyUsed(EffectProperty p, bool used)      { m_used[p] = used; }
bool EffectProperties::getPropertyUsed(EffectProperty p) const           /* RECON: different 33:46491 */ { return m_used[p] != 0; }
void EffectProperties::setProperty(EffectProperty p, EffectAffector a, Vec2 v)
/* RECON: different 33:11869 */ {
    Vec2& dst = m_property[p][a];
    dst = v;
}
Vec2 EffectProperties::getProperty(EffectProperty p, EffectAffector a) const   { return m_property[p][a]; }
const char* EffectProperties::getEffectPropertyName(EffectProperty p) { return EffectPropertyNames[p]; }
const char* EffectProperties::getEffectAffectorName(EffectAffector a) { return EffectAffectorNames[a]; }

 
#define BF2_EP_WRAPPERS(Name, Prop)                                                               \
    Vec2 EffectProperties::get##Name##Range() const  { return getPropertyRange(Prop); }           \
    void EffectProperties::set##Name##Used(bool v)   { setPropertyUsed(Prop, v); }                \
    bool EffectProperties::get##Name##Used() const   { return getPropertyUsed(Prop); }            \
    Vec2 EffectProperties::get##Name##FromSpeed() const           { return getProperty(Prop, EA_Speed); }        \
    Vec2 EffectProperties::get##Name##FromRotationalSpeed() const { return getProperty(Prop, EA_RotationalSpeed); } \
    void EffectProperties::set##Name##FromAcceleration(Vec2 v)    { const float vx = v.x; const float vy = v.y; setProperty(Prop, EA_Acceleration, Vec2(vx, vy)); } \
    Vec2 EffectProperties::get##Name##FromAcceleration() const    { return getProperty(Prop, EA_Acceleration); } \
    Vec2 EffectProperties::get##Name##FromAltitude() const        { return getProperty(Prop, EA_Altitude); }     \
    void EffectProperties::set##Name##FromEngine(Vec2 v)          { const float vx = v.x; const float vy = v.y; setProperty(Prop, EA_Engine, Vec2(vx, vy)); } \
    Vec2 EffectProperties::get##Name##FromEngine() const          { return getProperty(Prop, EA_Engine); }       \
    void EffectProperties::set##Name##FromSpeedInDof(Vec2 v)      { const float vx = v.x; const float vy = v.y; setProperty(Prop, EA_SpeedInDof, Vec2(vx, vy)); } \
    Vec2 EffectProperties::get##Name##FromSpeedInDof() const      { return getProperty(Prop, EA_SpeedInDof); }

BF2_EP_WRAPPERS(AlphaIntensity,  EP_AlphaIntensity)
BF2_EP_WRAPPERS(EmitScaleFactor, EP_EmitScaleFactor)
BF2_EP_WRAPPERS(EmitSpeedScale,  EP_EmitSpeedScale)
BF2_EP_WRAPPERS(AgeScaleFactor,  EP_AgeScaleFactor)
BF2_EP_WRAPPERS(StartAge,        EP_StartAge)
BF2_EP_WRAPPERS(SoundIntensity,  EP_SoundIntensity)

void EffectProperties::setAlphaIntensityFromAltitude(Vec2 v)
{
    const float vx = v.x;
    const float vy = v.y;
    setProperty(EP_AlphaIntensity, EA_Altitude, Vec2(vx, vy));
}
void EffectProperties::setAlphaIntensityRange(Vec2 v) /* RECON: different 33:12843 */ { setPropertyRange(EP_AlphaIntensity, v); }
void EffectProperties::setAlphaIntensityFromSpeed(Vec2 v) { setProperty(EP_AlphaIntensity, EA_Speed, Vec2(v.x, v.y)); }
static int stub_16(int*) /* RECON: stub 33:59457 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_16(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_16(a); } return x+y+z; } void EffectProperties::setAlphaIntensityFromRotationalSpeed(Vec2 v)
{
    const float vx = v.x;
    const float vy = v.y;
    setProperty(EP_AlphaIntensity, EA_RotationalSpeed, Vec2(vx, vy));
}
void EffectProperties::setEmitScaleFactorRange(Vec2 v) { setPropertyRange(EP_EmitScaleFactor, Vec2(v.x, v.y)); }
static int stub_18(int*) /* RECON: stub 33:38944 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_18(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_18(a); } return x+y+z; } void EffectProperties::setEmitScaleFactorFromSpeed(Vec2 v) { setProperty(EP_EmitScaleFactor, EA_Speed, Vec2(v.x, v.y)); }

void EffectProperties::setEmitScaleFactorFromRotationalSpeed(Vec2 v) { setProperty(EP_EmitScaleFactor, EA_RotationalSpeed, Vec2(v.x, v.y)); }
void EffectProperties::setEmitScaleFactorFromAltitude(Vec2 v) { setProperty(EP_EmitScaleFactor, EA_Altitude, Vec2(v.x, v.y)); }
void EffectProperties::setEmitSpeedScaleRange(Vec2 v) { setPropertyRange(EP_EmitSpeedScale, Vec2(v.x, v.y)); }
void EffectProperties::setEmitSpeedScaleFromSpeed(Vec2 v) /* RECON: different 33:52098 */ { setProperty(EP_EmitSpeedScale, EA_Speed, Vec2(v.x, v.y)); }
static int stub_23(int*) /* RECON: stub 33:67474 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_23(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_23(a); } return x+y+z; } void EffectProperties::setEmitSpeedScaleFromRotationalSpeed(Vec2 v)
{
    const float vx = v.x;
    const float vy = v.y;
    setProperty(EP_EmitSpeedScale, EA_RotationalSpeed, Vec2(vx, vy));
}
void EffectProperties::setEmitSpeedScaleFromAltitude(Vec2 v) { setProperty(EP_EmitSpeedScale, EA_Altitude, Vec2(v.x, v.y)); }

void EffectProperties::setAgeScaleFactorRange(Vec2 v) { setPropertyRange(EP_AgeScaleFactor, Vec2(v.x, v.y)); }
void EffectProperties::setAgeScaleFactorFromSpeed(Vec2 v) /* RECON: different 33:44618 */ { setProperty(EP_AgeScaleFactor, EA_Speed, Vec2(v.x, v.y)); }
static int stub_27(int*) /* RECON: stub 33:27398 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_27(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_27(a); } return x+y+z; } void EffectProperties::setAgeScaleFactorFromRotationalSpeed(Vec2 v)
{
    const float vx = v.x;
    const float vy = v.y;
    setProperty(EP_AgeScaleFactor, EA_RotationalSpeed, Vec2(vx, vy));
}
void EffectProperties::setAgeScaleFactorFromAltitude(Vec2 v) { setProperty(EP_AgeScaleFactor, EA_Altitude, Vec2(v.x, v.y)); }
void EffectProperties::setStartAgeRange(Vec2 v) { setPropertyRange(EP_StartAge, Vec2(v.x, v.y)); }
void EffectProperties::setStartAgeFromSpeed(Vec2 v) /* RECON: different 33:33892 */ { setProperty(EP_StartAge, EA_Speed, Vec2(v.x, v.y)); }
static int stub_31(int*) /* RECON: stub 33:30991 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_31(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_31(a); } return x+y+z; }
void EffectProperties::setStartAgeFromRotationalSpeed(Vec2 v) { setProperty(EP_StartAge, EA_RotationalSpeed, Vec2(v.x, v.y)); }
void EffectProperties::setStartAgeFromAltitude(Vec2 v)
{
    const float vx = v.x;
    const float vy = v.y;
    setProperty(EP_StartAge, EA_Altitude, Vec2(vx, vy));
}
void EffectProperties::setSoundIntensityRange(Vec2 v) { setPropertyRange(EP_SoundIntensity, Vec2(v.x, v.y)); }
void EffectProperties::setSoundIntensityFromSpeed(Vec2 v) /* RECON: different 33:64243 */ { setProperty(EP_SoundIntensity, EA_Speed, Vec2(v.x, v.y)); }
static int stub_35(int*) /* RECON: stub 33:30327 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_35(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_35(a); } return x+y+z; } void EffectProperties::setSoundIntensityFromRotationalSpeed(Vec2 v) { setProperty(EP_SoundIntensity, EA_RotationalSpeed, Vec2(v.x, v.y)); }
void EffectProperties::setSoundIntensityFromAltitude(Vec2 v) { setProperty(EP_SoundIntensity, EA_Altitude, Vec2(v.x, v.y)); }

#undef BF2_EP_WRAPPERS

 
 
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
