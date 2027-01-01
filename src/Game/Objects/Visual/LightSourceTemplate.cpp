/* RECON: partial 33:2799 */ #line 1 "Game/Objects/Visual/LightSourceTemplate.cpp"
 
 
 
 
 
#include <iostream>
#include "LightSourceTemplate.h"
#include "../../../IO/Stream/IStream.h"
#include <sstream>
#include "LightSource.h"                         

#include <cmath>
#include "../../../Core/ClassManager.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/StringUtil.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;    
                                      
                                      

namespace world {

 
const char* const LightSourceTypeNames[4] = { "Directional", "Point", "Spot", "SpotProjector" };

 
 
 
 
LightSourceTemplate::LightSourceTemplate()
    : m_refCount(1),
      m_isDynamic(0),
      m_castsStaticShadow(0),
      m_castsDynamicShadow(0),
      m_selfShadows(0),
      m_selfLights(1),
      m_supportsPerVertex(1),
      m_supportsPerPixel(0),
      m_supportsGlow(1),
      m_supportsEmitter(1),
      m_affectLightmappedObjects(1),
      m_lightTypeEnum(1),
      m_lightType(),
      m_affectingType(0),
      m_direction(0.0f, 0.0f, 1.0f),
      m_attenuationRange1(4.0f),
      m_attenuationRange2(5.0f),
      m_color(1.0f, 1.0f, 1.0f),
      m_specColor(1.0f, 1.0f, 1.0f),
      m_scale(1.0f, 1.0f, 1.0f),
      m_HDRIntensity(1.0f),
      m_coneAngle1(20.0f),
      m_coneAngle2(22.5f),
      m_fov(8.0f),
      m_flicker(0.0f),
      m_enabled(1),
      m_projectorTexture(),
      m_projectorFov(1.0471976f),
      m_projectorAspect(1.0f),
      m_projectorNear(0.001f),
      m_projectorFar(5.0f),
      m_projectorApplyMask(0),
      m_projectorExplicitMask(1.0f, 1.0f, 1.0f),
      m_projectorGeometry(0),
      m_objectShadows(1),
      m_shadowIntensity(0.85f),
      m_softness(0.0f),
      m_intensity(0.7f),
      m_geometry()
/* RECON: different 33:13640 33:22325 */ {
    updateFlags(2, 0);
}

 
 
 
LightSourceTemplate::~LightSourceTemplate()
{
    if (m_projectorGeometry)
        m_projectorGeometry->release();
}

 
bool LightSourceTemplate::writeBinary(io::IStream*) const { return false; }
bool LightSourceTemplate::readBinary(io::IStream*)        { return false; }

IObject* LightSourceTemplate::createObject() const { return new LightSource(this); }

bool LightSourceTemplate::makeScript(io::IStream* stream)  // [CHOSEN, not recovered] position in file chosen by register state
{
    if (!ObjectTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    out << "ObjectTemplate.lightType " << LightSourceTypeNames[m_lightTypeEnum] << std::endl;
    out << "ObjectTemplate.isDynamic " << m_isDynamic << std::endl;
    out << "ObjectTemplate.castsStaticShadow " << m_castsStaticShadow << std::endl;
    out << "ObjectTemplate.castsDynamicShadow " << m_castsDynamicShadow << std::endl;
    out << "ObjectTemplate.selfLights " << m_selfLights << std::endl;
    out << "ObjectTemplate.selfShadows " << m_selfShadows << std::endl;
    out << "ObjectTemplate.supportsPerVertex " << m_supportsPerVertex << std::endl;
    out << "ObjectTemplate.supportsPerPixel " << m_supportsPerPixel << std::endl;
    out << "ObjectTemplate.supportsGlow " << m_supportsGlow << std::endl;
    out << "ObjectTemplate.supportsEmitter " << m_supportsEmitter << std::endl;
    out << "ObjectTemplate.affectLightmappedObjects " << m_affectLightmappedObjects << std::endl;
    out << "ObjectTemplate.affectingType " << m_affectingType << std::endl;
    out << "ObjectTemplate.attenuationRange1 " << m_attenuationRange1 << std::endl;
    out << "ObjectTemplate.attenuationRange2 " << m_attenuationRange2 << std::endl;
    std::ostream& color = out << "ObjectTemplate.color ";
    color << m_color.x << '/';
    color << m_color.y << '/';
    color << m_color.z << std::endl;
    std::ostream& specColor = out << "ObjectTemplate.speccolor ";
    specColor << m_specColor.x << '/';
    specColor << m_specColor.y << '/';
    specColor << m_specColor.z << std::endl;
    out << "ObjectTemplate.HDRIntensity " << m_HDRIntensity << std::endl;
    out << "ObjectTemplate.coneAngle1 " << m_coneAngle1 << std::endl;
    out << "ObjectTemplate.coneAngle2 " << m_coneAngle2 << std::endl;
    out << "ObjectTemplate.projectorTexture " << m_projectorTexture << std::endl;
    out << "ObjectTemplate.projectorFov " << m_projectorFov << std::endl;
    out << "ObjectTemplate.projectorAspect " << m_projectorAspect << std::endl;
    out << "ObjectTemplate.projectorNear " << m_projectorNear << std::endl;
    out << "ObjectTemplate.projectorFar " << m_projectorFar << std::endl;
    out << "ObjectTemplate.enabled " << m_enabled << std::endl;
    out << "ObjectTemplate.fov " << m_fov << std::endl;
    out << "ObjectTemplate.objectShadows " << m_objectShadows << std::endl;
    out << "ObjectTemplate.shadowIntensity " << m_shadowIntensity << std::endl;
    out << "ObjectTemplate.softness " << m_softness << std::endl;
    out << "ObjectTemplate.intensity " << m_intensity << std::endl;
    out << "ObjectTemplate.flicker " << m_flicker << std::endl;
    std::ostream& scale = out << "ObjectTemplate.scale ";
    scale << m_scale.x << '/';
    scale << m_scale.y << '/';
    scale << m_scale.z << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

 
void LightSourceTemplate::setLightType(const std::string& name)
{
    for (int type = 0; type <= 3; ++type)
    {
        if (compareIgnoreCase(name.c_str(), LightSourceTypeNames[type]) == 0)
        {
            m_lightTypeEnum = type;
            m_lightType = name;

            if (m_projectorGeometry)
            {
                m_projectorGeometry->release();
                m_projectorGeometry = 0;
            }

            if (m_lightTypeEnum == 3)
            {
                m_projectorGeometry = static_cast<geom::ILightGeometry*>(
                    classManager->createInstance(geom::CID_LightGeometry, geom::IID_ILightGeometry, 0));
                if (m_projectorGeometry)
                    m_projectorGeometry->setTexture(m_projectorTexture);
            }
            return;
        }
    }
}

const std::string& LightSourceTemplate::getLightType() const { return m_lightType; }

 
int  LightSourceTemplate::getLightTypeEnum() const           { return m_lightTypeEnum; }
void LightSourceTemplate::setDirection(const Vec3& v)
{
    Vec3& dir = m_direction;
    dir.x = v.x;
    dir.y = v.y;
    dir.z = v.z;
    const float lenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
    if (std::fabs(lenSq - 1.0f) < 0.00000011920929f)
        return;
    if (std::fabs(lenSq) < 0.00000011920929f)
    {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(lenSq);
    dir.x *= inv;
    dir.y *= inv;
    dir.z *= inv;
}

 
const Vec3& LightSourceTemplate::getDirection() const { return m_direction; }

 
void LightSourceTemplate::setScale(const Vec3& v)
{
    Vec3& scale = m_scale;
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    scale.x = x;
    scale.y = y;
    scale.z = z;
}

 
 
 
 
 
 
const Vec3& LightSourceTemplate::getScale() const                { return m_scale; }

void LightSourceTemplate::setAttenuationRange1(float v)
{
    if (v > 100.0f)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Visual/LightSourceTemplate.cpp", 198)
            << "Light " << getName() << " attenuation1 >100, capped to 100.";
        v = 100.0f;
    }
    m_attenuationRange1 = v;
}
float LightSourceTemplate::getAttenuationRange1() const { return m_attenuationRange1; }

 
void LightSourceTemplate::setAttenuationRange2(float v)
{
    if (v > 100.0f)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Visual/LightSourceTemplate.cpp", 215)
            << "Light " << getName() << " attenuation2 >100, capped to 100.";
        v = 100.0f;
    }
    m_attenuationRange2 = v;
}
float LightSourceTemplate::getAttenuationRange2() const { return m_attenuationRange2; }
void LightSourceTemplate::setColor(const Vec3& v)
{
    Vec3& color = m_color;
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    color.x = x;
    color.y = y;
    color.z = z;
}
const Vec3& LightSourceTemplate::getColor() const                { return m_color; }
void LightSourceTemplate::setSpecColor(const Vec3& v)
{
    Vec3& specColor = m_specColor;
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    specColor.x = x;
    specColor.y = y;
    specColor.z = z;
}
const Vec3& LightSourceTemplate::getSpecColor() const            { return m_specColor; }
void LightSourceTemplate::setHDRIntensity(float v)               { m_HDRIntensity = v; }
float LightSourceTemplate::getHDRIntensity() const               { return m_HDRIntensity; }
void LightSourceTemplate::setConeAngle1(float v)
{
    if (v > 180.0f)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Visual/LightSourceTemplate.cpp", 261)
            << "Light " << getName() << " coneAngle1 >180, capped to 180.";
        v = 180.0f;
    }
    m_coneAngle1 = v;
}
float LightSourceTemplate::getConeAngle1() const { return m_coneAngle2; }
void LightSourceTemplate::setConeAngle2(float v)
{
    if (v > 180.0f)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Visual/LightSourceTemplate.cpp", 276)
            << "Light " << getName() << " coneAngle2 >180, capped to 180.";
        v = 180.0f;
    }
    m_coneAngle2 = v;
}
float LightSourceTemplate::getConeAngle2() const { return m_coneAngle2; }
void LightSourceTemplate::setProjectorTexture(const std::string& name)
{
    if (name.length() == 0)
        return;
    if (m_projectorTexture == name)
        return;
    m_projectorTexture = name;
    if (m_projectorGeometry)
        m_projectorGeometry->setTexture(m_projectorTexture);
}
const std::string& LightSourceTemplate::getProjectorTexture() const { return m_projectorTexture; }
void LightSourceTemplate::setProjectorFov(float v)               { m_projectorFov = v; }
float LightSourceTemplate::getProjectorFov() const               { return m_projectorFov; }
void LightSourceTemplate::setProjectorAspect(float v)            { m_projectorAspect = v; }
float LightSourceTemplate::getProjectorAspect() const            { return m_projectorAspect; }
void LightSourceTemplate::setProjectorNear(float v)              { m_projectorNear = v; }
float LightSourceTemplate::getProjectorNear() const              { return m_projectorNear; }
void LightSourceTemplate::setProjectorFar(float v)               { m_projectorFar = v; }
float LightSourceTemplate::getProjectorFar() const               { return m_projectorFar; }

 
 
 
void LightSourceTemplate::setProjectorApplyMask(bool v)          { m_projectorApplyMask = v; }

bool LightSourceTemplate::getProjectorApplyMask() const          { return m_projectorApplyMask; }

 
void LightSourceTemplate::setProjectorExplicitMask(const Vec3& v)
{
    Vec3& mask = m_projectorExplicitMask;
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    mask.x = x;
    mask.y = y;
    mask.z = z;
}
const Vec3& LightSourceTemplate::getProjectorExplicitMask() const{ return m_projectorExplicitMask; }

void LightSourceTemplate::setFov(float v)
{
    if (v > 180.0f)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Visual/LightSourceTemplate.cpp", 366)
            << "Light " << getName() << " fov >180, capped to 180.";
        v = 180.0f;
    }
    m_fov = v;
}
float LightSourceTemplate::getFov() const { return m_fov; }

void LightSourceTemplate::setObjectShadows(bool v)               { m_objectShadows = v; }

 
 
 
bool LightSourceTemplate::getObjectShadows() const               { return m_objectShadows; }

void LightSourceTemplate::setIntensity(float v)                  { m_intensity = v; }
float LightSourceTemplate::getIntensity() const                  { return m_intensity; }

void LightSourceTemplate::setShadowIntensity(float v)            { m_shadowIntensity = v; }
float LightSourceTemplate::getShadowIntensity() const            { return m_shadowIntensity; }

 
void LightSourceTemplate::setSoftness(float v)                   { m_softness = v; }
float LightSourceTemplate::getSoftness() const                   { return m_softness; }
void LightSourceTemplate::addRef()  { ++m_refCount; }
int  LightSourceTemplate::getRef()  { return m_refCount; }
int LightSourceTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}
void* LightSourceTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<LightSourceTemplate*>(this);
    if (iid == IID_IObjectTemplate)
        return const_cast<LightSourceTemplate*>(this);
    return iid == io::IID_IConsoleSaveable ? static_cast<io::IConsoleSaveable*>(const_cast<LightSourceTemplate*>(this)) : 0;
}

 
 
unsigned int LightSourceTemplate::getClassID() const { return CID_LightSourceTemplate; }
void* LightSourceTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_LightSourceTemplate)
        return this;
    return classId == CID_ObjectTemplate ? this : 0;
}

void LightSourceTemplate::setIsDynamic(bool v)                { m_isDynamic = v; }
bool LightSourceTemplate::getIsDynamic() const                { return m_isDynamic; }
void LightSourceTemplate::setCastsStaticShadow(bool v)        { m_castsStaticShadow = v; }
bool LightSourceTemplate::getCastsStaticShadow() const        { return m_castsStaticShadow; }
void LightSourceTemplate::setCastsDynamicShadow(bool v)       { m_castsDynamicShadow = v; }
bool LightSourceTemplate::getCastsDynamicShadow() const       { return m_castsDynamicShadow; }
void LightSourceTemplate::setSelfLights(bool v)               { m_selfLights = v; }
bool LightSourceTemplate::getSelfLights() const               { return m_selfLights; }
void LightSourceTemplate::setSelfShadows(bool v)              { m_selfShadows = v; }
bool LightSourceTemplate::getSelfShadows() const              { return m_selfShadows; }
void LightSourceTemplate::setSupportsPerVertex(bool v)        { m_supportsPerVertex = v; }
bool LightSourceTemplate::getSupportsPerVertex() const        { return m_supportsPerVertex; }
void LightSourceTemplate::setSupportsPerPixel(bool v)         { m_supportsPerPixel = v; }
bool LightSourceTemplate::getSupportsPerPixel() const         { return m_supportsPerPixel; }
void LightSourceTemplate::setSupportsGlow(bool v)             { m_supportsGlow = v; }
bool LightSourceTemplate::getSupportsGlow()                   { return m_supportsGlow; }
void LightSourceTemplate::setSupportsEmitter(bool v)          { m_supportsEmitter = v; }
bool LightSourceTemplate::getSupportsEmitter()                { return m_supportsEmitter; }
void LightSourceTemplate::setAffectLightmappedObjects(bool v) { m_affectLightmappedObjects = v; }
bool LightSourceTemplate::getAffectLightmappedObjects() const { return m_affectLightmappedObjects; }
void LightSourceTemplate::setAffectingType(int v)             { m_affectingType = v; }
int  LightSourceTemplate::getAffectingType() const            { return m_affectingType; }

 
 
void LightSourceTemplate::setFlicker(float v)
/* RECON: different 33:62609 */ {
#if defined(_WIN32)
    float r = (v >= 1.0f) ? 1.0f : v;              
    r = (r >= 0.0f) ? r : 0.0f;                    
#else
    float r = v;
    if (0.0f > v)
        r = 0.0f;
    if (1.0f < r)
        r = 1.0f;
#endif
    m_flicker = r;                                 
}

float LightSourceTemplate::getFlicker() const                    { return m_flicker; }
void LightSourceTemplate::setEnabled(bool v)                     { m_enabled = v; }

bool LightSourceTemplate::getEnabled() const                     { return m_enabled; }

 
geom::ILightGeometry* LightSourceTemplate::getProjectorGeometry() const { return m_projectorGeometry; }

}  
}  
}  
