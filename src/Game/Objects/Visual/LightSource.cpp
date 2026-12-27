/* RECON: partial 33:2793 */ #line 1 "Game/Objects/Visual/LightSource.cpp"
 
#include <iostream>
#include "LightSource.h"
#include "LightDirectionArithmetic.h"
#include "../ObjectTickArithmetic.h"

#include <cmath>
#include <cstdlib>
#include <string>

#include "LightSourceTemplate.h"
#include "../GameLogicComp/ArmorGLComp.h"
#include "../ObjectLayoutAccess.h"
#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"
#include "../../../Core/ClassManager.h"
#include "../../../Geom/XpLightManager.h"
#include "../../../Platform/MsvcRand.h"   
#include "../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;               

namespace world {

 
 
Frustum* LightSource::getSpotlightFrustum()
{
    if (m_lightDirty)
    {
        if (m_template->getLightTypeEnum() == 3)
        {
            if (m_transformDirty)
            {
                const Mat4& transformation = getAbsoluteTransformation();
                const float farDistance = m_template->getProjectorFar();
                const float nearDistance = m_template->getProjectorNear();
                const float aspect = m_template->getProjectorAspect();
                const float fov = m_template->getProjectorFov();
                m_frustum.setPerspective(fov, aspect, nearDistance, farDistance, transformation);
                m_transformDirty = false;
            }
            else
            {
                const Mat4& transformation = Mat4::getIdentity();
                const float farDistance = m_template->getProjectorFar();
                const float nearDistance = m_template->getProjectorNear();
                const float aspect = m_template->getProjectorAspect();
                const float fov = m_template->getProjectorFov();
                m_frustum.setPerspective(fov, aspect, nearDistance, farDistance, transformation);
            }
        }
        else
        {
            m_frustum.setFarDist(m_attenuationRange2);
            m_frustum.setFov(m_coneAngle2);
        }
        m_lightDirty = false;
    }
    if (m_transformDirty || (m_flags & 0x280000u))
    {
        m_frustum.transform(getAbsoluteTransformation());
        m_transformDirty = false;
    }
    return &m_frustum;
}

 
 
Vec4 LightSource::getProjectorMask()
{
    Vec4 result(1.0f, 1.0f, 1.0f, 1.0f);
    ArmorGLComp* armor = static_cast<ArmorGLComp*>(
        object_detail::LayoutAccess::armorComponent(getRootParent(this)));
    if (armor && m_template->getProjectorApplyMask())
    {
        result.y = armor->m_dword22C < 10.0f ? 1.0f : 0.0f;
        result.z = armor->m_dword230 < 10.0f ? 1.0f : 0.0f;
    }
    else
    {
        result.x = m_template->getProjectorExplicitMask().x;
        result.y = m_template->getProjectorExplicitMask().y;
        result.z = m_template->getProjectorExplicitMask().z;
    }
    return result;
}

namespace {
 
 
 
void reportLightCap(const LightSource& light, int line, const char* text)
/* RECON: unverified */ {
#if !DEDICATED || defined(_WIN32)
     
    Debug message(DEBUGTYPE_6, "Game/Objects/Visual/LightSource.cpp", line);
    const std::string& name = light.getName();
#else
    const std::string& name = light.getName();
    Debug message(DEBUGTYPE_6, "Game/Objects/Visual/LightSource.cpp", line);
#endif
    message << "Light source '" << name << "'" << text;
}

inline void copyLightVector(Vec3& dst, const Vec3& src)
/* RECON: unverified */ {
    const float x = src.x;
    const float y = src.y;
    const float z = src.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}
}  

 
LightSource::LightSource(const LightSourceTemplate* objectTemplate)
    : Object(objectTemplate)
/* RECON: different 33:54333 33:62940 */ {
    m_template = objectTemplate;                                  
    m_direction.x = m_direction.y = m_direction.z = 0.0f;         
    m_absoluteDirection.x = m_absoluteDirection.y = m_absoluteDirection.z = 0.0f;    
    m_color.x = m_color.y = m_color.z = 0.0f;                     
    m_specColor.x = m_specColor.y = m_specColor.z = 0.0f;         
    m_frameCounter = 0;                                           
    m_scale.x = m_scale.y = m_scale.z = 0.0f;                     
    m_enabled = false;                                            
    m_attenuationIntensity = 1.0f;                                
     
    m_lightDirty = true;                                          
    m_lightManager = 0;                                           
    m_transformDirty = true;                                      
    m_absoluteDirectionDirty = true;                              
     
    m_attenuationRange1 = m_attenuationRange2 = 0.0f;
    m_hdrIntensity = m_coneAngle1 = m_coneAngleRads1 = m_coneAngle2 = m_coneAngleRads2 = m_fov = 0.0f;

    updateFlags(0x8000000u, 0);
    setDirection(objectTemplate->getDirection());                 
    setAttenuationRange1(objectTemplate->getAttenuationRange1());  
    setAttenuationRange2(objectTemplate->getAttenuationRange2());  
    setColor(objectTemplate->getColor());                         
    setSpecColor(objectTemplate->getSpecColor());                 
    setHDRIntensity(objectTemplate->getHDRIntensity());           
    setConeAngle1(objectTemplate->getConeAngle1());               
    setConeAngle2(objectTemplate->getConeAngle2());               
    setFov(objectTemplate->getFov());                             
    setScale(objectTemplate->getScale());                         
    m_frustum.setPerspective(1.0f, 1.0f, 0.000099999997f, 1.0f, Mat4::getIdentity());
}

 
 
LightSource::~LightSource()
{
}

void LightSource::init()
{
    Object::init();
    m_lightManager = geom::asLightManager(
        classManager->getSingleton(std::string("LightManager")));
    if (m_lightManager)
    {
        m_lightManager->addLight(this);
        const bool enabled = m_template->getEnabled();            
        m_enabled = !enabled;                                     
        setEnabled(enabled);                                      
    }
}

 
 
 
 
 
void LightSource::destroy(bool force)
{
    if (!isObjectDestroyed())
    {
        if (m_lightManager)
        {
            if (m_enabled)
                m_lightManager->disableLight(this);
            m_lightManager->removeLight(this);
        }
    }
    Object::destroy(force);
}

 
 
bool LightSource::makeScript(io::IStream* stream)
{
    if (!Object::makeScript(stream))
        return false;
    return true;
}

void LightSource::handleMessage(TemplateMessage message, IPlayer*, bool)
/* RECON: different 33:43197 */ {
    const int m = static_cast<int>(message);
    switch (m_template->getAffectingType())
    {
    case 1:
        if (m == 0)
        {
            setEnabled(true);
            m_frameCounter = 0;
        }
        else if (m == 1)
            setEnabled(false);
        break;
    case 2:
        if (m == 4)
            setEnabled(true);
        else if (m == 5)
            setEnabled(false);
        break;
    case 4:
        if (m == 4)
            setEnabled(true);
        else if (m == 5)
            setEnabled(false);
        break;
    default:
        if (m == 18)
            setEnabled(!getEnabled());
        break;
    }
}

 
 
 
 
unsigned int LightSource::getClassID() const { return CID_LightSource; }

 
 
 
 
 
void LightSource::handleFrameUpdate(float)
{
    const LightSourceTemplate* tmpl = m_template;
    const float flicker = tmpl->getFlicker();               
    if (flicker > 0.0f)
    {
         
        const float r = static_cast<float>(bf2crt::rand()) * (1.0f / bf2crt::kRandMax);
#if DEDICATED && !defined(_MSC_VER)
         
        const float first=tmpl->getAttenuationRange1();
        const float second=tmpl->getAttenuationRange2();
        const __typeof__(object_tick_arithmetic::flickerFactor(r,flicker)) factor = object_tick_arithmetic::flickerFactor(r,flicker);
        const __typeof__((((first))*(factor))) firstRange = (((first))*(factor));
        const __typeof__((((second))*(factor))) secondRange = (((second))*(factor));
        m_attenuationRange1=((float)(firstRange));
        m_attenuationRange2=((float)(secondRange));
#else
        m_attenuationRange1 = m_template->getAttenuationRange1() * ((r - 1.0f) * flicker + 1.0f);    
        m_attenuationRange2 = m_template->getAttenuationRange2() * ((r - 1.0f) * flicker + 1.0f);    
#endif
    }
#if DEDICATED && !defined(_MSC_VER)
    object_tick_arithmetic::scaleRanges(m_attenuationRange1,m_attenuationRange2,m_attenuationIntensity);
#else
    const float scaledRange2 = m_attenuationIntensity * m_attenuationRange2;
    m_attenuationRange1 = m_attenuationRange1 * m_attenuationIntensity;
    m_attenuationRange2 = scaledRange2;
#endif
    if (m_template->getAffectingType() == 1 && m_enabled)
    {
        if (++m_frameCounter > 1)                                 
            setEnabled(false);                                    
    }
}

 
float LightSource::getVisualBoundingRadius() const
{
    if ((m_flags & 1u) != 0)
        return 0.0f;
    return getAttenuationRange2();
}

 
 
const Mat4& LightSource::getAbsoluteTransformation() const
{
    if ((m_flags & 0x280000u) != 0)
        const_cast<LightSource*>(this)->m_transformDirty = true;    
    return Object::getAbsoluteTransformation();
}

void LightSource::setAbsoluteTransformation(const Mat4& m)
{
    Object::setAbsoluteTransformation(m);
    m_transformDirty = true;                                      
    m_absoluteDirectionDirty = true;                              
}

void LightSource::setRelativeTransformation(const Mat4& m)
{
    Object::setRelativeTransformation(m);
    m_transformDirty = true;
    m_absoluteDirectionDirty = true;
}

 
 
void LightSource::setDirection(const Vec3& direction)
/* RECON: different 33:57404 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    light_direction_arithmetic::set(m_direction,direction);
#else
    m_direction = direction;                                      
    const __typeof__((m_direction.x)) x = (m_direction.x);
    const __typeof__((m_direction.y)) y = (m_direction.y);
    const __typeof__((m_direction.z)) z = (m_direction.z);
    __typeof__(((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))))) lengthSq = ((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
     
     
#if !DEDICATED || defined(_WIN32)
    lengthSq = (((float)(lengthSq)));
    const __typeof__(fabsf(((lengthSq)-((1.0f))))) unitDistance = fabsf(((lengthSq)-((1.0f))));
#else
    const float unitDistance = std::fabs(((float)((((1.0f))-(lengthSq)))));
#endif
     
     
    if (!(unitDistance < (1.1920929e-07f)))
    {
        if (!(fabsf(lengthSq) < (1.1920929e-07f)))
        {
            const __typeof__((((1.0f))/(sqrtf(lengthSq)))) inv = (((1.0f))/(sqrtf(lengthSq)));
            m_direction.x = ((float)((((m_direction.x))*(inv))));
            m_direction.y = ((float)((((m_direction.y))*(inv))));
            m_direction.z = ((float)((((m_direction.z))*(inv))));
        }
        else
        {
            m_direction.x = m_direction.y = m_direction.z = 0.0f;
        }
    }
#endif
    m_lightDirty = true;                                          
    m_absoluteDirectionDirty = true;                              
}

const Vec3& LightSource::getDirection() const { return m_direction; }

 
 
 
const Vec3& LightSource::getAbsoluteDirection() const
/* RECON: different 33:26831 */ {
    if (m_absoluteDirectionDirty || (m_flags & 0x280000u))
    {
        LightSource* self = const_cast<LightSource*>(this);
        Vec3& dir = self->m_absoluteDirection;
        copyLightVector(dir, m_direction);
        const Mat4& m = getAbsoluteTransformation();
        const float x = m_absoluteDirection.x, y = m_absoluteDirection.y, z = m_absoluteDirection.z;
        const float nx = m.m[0] * x + m.m[4] * y + m.m[8] * z;
        const float ny = m.m[1] * x + m.m[5] * y + m.m[9] * z;
        const float nz = m.m[2] * x + m.m[6] * y + m.m[10] * z;
        dir.x = nx;
        dir.y = ny;
        dir.z = nz;
        const float lengthSq = nx * nx + ny * ny + nz * nz;
        if (!(std::fabs(lengthSq - 1.0f) < 1.1920929e-07f))
        {
            if (std::fabs(lengthSq) < 1.1920929e-07f)
            {
                dir.x = 0.0f;
                dir.y = 0.0f;
                dir.z = 0.0f;
            }
            else
            {
                const float inv = 1.0f / std::sqrt(lengthSq);
                dir.x *= inv;
                dir.y *= inv;
                dir.z *= inv;
            }
        }
        self->m_absoluteDirectionDirty = false;
    }
    return m_absoluteDirection;
}

 
 
void LightSource::setAttenuationRange1(float range)
/* RECON: different 33:55308 */ {
    if (range > 100.0f)
    {
        reportLightCap(*this, 271, " attenuation range 1 exceeds its limit of 100.");
        range = 100.0f;
    }
    m_attenuationRange1 = range;                                  
}

float LightSource::getAttenuationRange1() const { return m_attenuationRange1; }

void LightSource::setAttenuationRange2(float range)
/* RECON: different 33:57734 */ {
    if (range > 100.0f)
    {
        reportLightCap(*this, 288, " attenuation range 2 exceeds its limit of 100.");
        range = 100.0f;
    }
    m_attenuationRange2 = range;                                  
     
    m_lightDirty = true;
}
float LightSource::getAttenuationRange2() const { return m_attenuationRange2; }

void LightSource::setColor(const Vec3& color)         {
    Vec3& dst = m_color;
    const float x = color.x;
    const float y = color.y;
    const float z = color.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}
const Vec3& LightSource::getColor() const             { return m_color; }
void LightSource::setSpecColor(const Vec3& color)     {
    Vec3& dst = m_specColor;
    const float x = color.x;
    const float y = color.y;
    const float z = color.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}
const Vec3& LightSource::getSpecColor() const         { return m_specColor; }
void LightSource::setHDRIntensity(float intensity)    { m_hdrIntensity = intensity; }
float LightSource::getHDRIntensity() const            { return m_hdrIntensity; }

 
void LightSource::setConeAngle1(float degrees)
/* RECON: different 33:11735 */ {
    if (degrees > 180.0f)
    {
#if !DEDICATED || defined(_WIN32)
         
        Debug message(DEBUGTYPE_6, "Game/Objects/Visual/LightSource.cpp", 335);
        const std::string& name = getName();
        message << "Light " << name << " coneAngle1>180, capped to 180.";
#else
        reportLightCap(*this, 335, " inner cone angle exceeds its limit of 180 degrees.");
#endif
        degrees = 180.0f;
    }
    m_coneAngle1 = degrees;                                       
#if !DEDICATED
     
    m_coneAngleRads1 = degrees * 0.01745329238474369f;
#endif
}
float LightSource::getConeAngle1() const     { return m_coneAngle1; }
float LightSource::getConeAngleRads1() const { return m_coneAngleRads1; }     

 
void LightSource::setConeAngle2(float degrees)
/* RECON: different 33:38764 */ {
    if (degrees > 180.0f)
    {
#if !DEDICATED || defined(_WIN32)
         
        Debug message(DEBUGTYPE_6, "Game/Objects/Visual/LightSource.cpp", 360);
        const std::string& name = getName();
        message << "Light " << name << " coneAngle2 >180, capped to 180.";
#else
        reportLightCap(*this, 360, " outer cone angle exceeds its limit of 180 degrees.");
#endif
        degrees = 180.0f;
    }
    m_coneAngle2 = degrees;                                       
     
    m_lightDirty = true;
#if !DEDICATED
     
    m_coneAngleRads2 = degrees * 0.01745329238474369f;
#endif
}
void LightSource::setScale(const Vec3& scale)
/* RECON: different 33:52747 */ {
    m_scale = scale;                                              
    m_lightDirty = true;                                          
}
const Vec3& LightSource::getScale() const { return m_scale; }

 
 
 
 
void LightSource::setAttenuationIntensity(float intensity)
/* RECON: different 33:31922 */ {
    if (0.0f > intensity)      intensity = 0.0f;
    else if (1.0f < intensity) intensity = 1.0f;
    m_attenuationIntensity = intensity;                           
    m_lightDirty = true;                                          
}

float LightSource::getAttenuationIntensity() const { return m_attenuationIntensity; }

float LightSource::getConeAngle2() const     { return m_coneAngle2; }
float LightSource::getConeAngleRads2() const { return m_coneAngleRads2; }     

void LightSource::setFov(float degrees)
/* RECON: different 33:54741 */ {
    if (degrees > 180.0f)
    {
        reportLightCap(*this, 387, " field of view exceeds its limit of 180 degrees.");
        degrees = 180.0f;
    }
    m_fov = degrees;                                              
}
float LightSource::getFov() const { return m_fov; }

 
void LightSource::setEnabled(bool enabled)
{
    if (enabled == m_enabled)
        return;
    if (enabled)
    {
        const LightSourceTemplate* tmpl = m_template;
        if (tmpl->getAffectingType() != 0 || tmpl->getFlicker() > 0.0f)
            updateFlags(0x2000u, 1u);                             
        else
            updateFlags(0u, 1u);
        if (m_lightManager)
            m_lightManager->enableLight(this);
    }
    else
    {
        updateFlags(1u, 0x2000u);
        if (m_lightManager)
            m_lightManager->disableLight(this);
    }
    m_enabled = enabled;                                          
}


bool LightSource::getEnabled() const { return m_enabled; }
void LightSource::setAsSkyLight()
{
    geom::LightManager* manager =
        geom::asLightManager(classManager->getSingleton(std::string("LightManager")));
    if (manager)
        manager->setSkyLight(this);
}

 
void LightSource::copySettings(const LightSource& other)
/* RECON: different 33:58479 */ {
    copyLightVector(m_direction, other.m_direction);
    copyLightVector(m_absoluteDirection, other.m_absoluteDirection);
    m_attenuationRange1    = other.m_attenuationRange1;       
    m_attenuationRange2    = other.m_attenuationRange2;       
    copyLightVector(m_color, other.m_color);
    copyLightVector(m_specColor, other.m_specColor);
    m_hdrIntensity         = other.m_hdrIntensity;            
    m_coneAngle1           = other.m_coneAngle1;              
    m_coneAngleRads1       = other.m_coneAngleRads1;          
    m_coneAngle2           = other.m_coneAngle2;              
    m_coneAngleRads2       = other.m_coneAngleRads2;          
    m_enabled              = other.m_enabled;                 
    m_frameCounter         = other.m_frameCounter;            
    m_fov                  = other.m_fov;                     
    copyLightVector(m_scale, other.m_scale);
    m_attenuationIntensity = other.m_attenuationIntensity;    
    m_frustum              = other.m_frustum;                 
}

}  
}  
}  
/* RECON: missing 33:48005 dice::hfe::Frustum::Frustum */
