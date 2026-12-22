/* RECON: partial 33:2799 */ #line 1 "Game/Objects/Visual/LightSourceTemplate.cpp"
 
 
 
 
 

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
/* RECON: different 33:13640 33:22325 */ {
    m_refCount = 1;                                

    m_isDynamic = 0;
    m_castsStaticShadow = 0;
    m_castsDynamicShadow = 0;
    m_selfShadows = 0;
    m_selfLights = 1;
    m_supportsPerVertex = 1;
    m_supportsPerPixel = 0;
    m_supportsGlow = 1;
    m_supportsEmitter = 1;
    m_affectLightmappedObjects = 1;

    m_lightTypeEnum = 1;                           
    m_affectingType = 0;
    m_direction.x = 0.0f; m_direction.y = 0.0f; m_direction.z = 1.0f;
    m_attenuationRange1 = 4.0f;
    m_attenuationRange2 = 5.0f;
    m_color.x = 1.0f;    m_color.y = 1.0f;    m_color.z = 1.0f;
    m_specColor.x = 1.0f; m_specColor.y = 1.0f; m_specColor.z = 1.0f;
    m_scale.x = 1.0f;    m_scale.y = 1.0f;    m_scale.z = 1.0f;
    m_HDRIntensity = 1.0f;
    m_coneAngle1 = 20.0f;
    m_coneAngle2 = 22.5f;
    m_fov = 8.0f;
    m_flicker = 0.0f;
    m_enabled = 1;
     
    m_projectorFov = 1.0471976f;                   
    m_projectorAspect = 1.0f;
    m_projectorNear = 0.001f;
    m_projectorFar = 5.0f;
    m_projectorApplyMask = 0;
    m_projectorExplicitMask.x = 1.0f; m_projectorExplicitMask.y = 1.0f;
    m_projectorExplicitMask.z = 1.0f;
    m_projectorGeometry = 0;
    m_objectShadows = 1;
    m_shadowIntensity = 0.85f;
    m_softness = 0.0f;
    m_intensity = 0.7f;
     

    updateFlags(2, 0);
}

 
 
 
LightSourceTemplate::~LightSourceTemplate()
{
    if (m_projectorGeometry)
        m_projectorGeometry->release();
}

 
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
/* RECON: different 33:50445 */ {
    LightSourceTemplate* self = const_cast<LightSourceTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplate)
        return static_cast<IObjectTemplate*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int LightSourceTemplate::getClassID() const { return CID_LightSourceTemplate; }

 
bool LightSourceTemplate::writeBinary(io::IStream*) const { return false; }
bool LightSourceTemplate::readBinary(io::IStream*)        { return false; }

 
void* LightSourceTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:38745 */ {
    if (classId == CID_LightSourceTemplate || classId == CID_ObjectTemplate)
        return this;
    return 0;
}

 
IObject* LightSourceTemplate::createObject() const { return new LightSource(this); }

 
 
 
 
 
 
void LightSourceTemplate::setLightType(const std::string& name)
/* RECON: different 33:17551 */ {
    int type = 0;
    for (;;)
    {
        if (compareIgnoreCase(name.c_str(), LightSourceTypeNames[type]) == 0)
            break;
        if (++type > 3)
            return;                                
    }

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
}

const std::string& LightSourceTemplate::getLightType() const { return m_lightType; }
int  LightSourceTemplate::getLightTypeEnum() const           { return m_lightTypeEnum; }

 
void LightSourceTemplate::setIsDynamic(bool v)                { m_isDynamic = v; }
bool LightSourceTemplate::getIsDynamic() const                /* RECON: different 33:11146 */ { return m_isDynamic != 0; }
void LightSourceTemplate::setCastsStaticShadow(bool v)        { m_castsStaticShadow = v; }
bool LightSourceTemplate::getCastsStaticShadow() const        /* RECON: different 33:54799 */ { return m_castsStaticShadow != 0; }
void LightSourceTemplate::setCastsDynamicShadow(bool v)       { m_castsDynamicShadow = v; }
bool LightSourceTemplate::getCastsDynamicShadow() const       /* RECON: different 33:29930 */ { return m_castsDynamicShadow != 0; }
void LightSourceTemplate::setSelfLights(bool v)               { m_selfLights = v; }
bool LightSourceTemplate::getSelfLights() const               /* RECON: different 33:40560 */ { return m_selfLights != 0; }
void LightSourceTemplate::setSelfShadows(bool v)              { m_selfShadows = v; }
bool LightSourceTemplate::getSelfShadows() const              /* RECON: different 33:19131 */ { return m_selfShadows != 0; }
void LightSourceTemplate::setSupportsPerVertex(bool v)        { m_supportsPerVertex = v; }
bool LightSourceTemplate::getSupportsPerVertex() const        /* RECON: different 33:13662 */ { return m_supportsPerVertex != 0; }
void LightSourceTemplate::setSupportsPerPixel(bool v)         { m_supportsPerPixel = v; }
bool LightSourceTemplate::getSupportsPerPixel() const         /* RECON: different 33:29996 */ { return m_supportsPerPixel != 0; }
void LightSourceTemplate::setSupportsGlow(bool v)             { m_supportsGlow = v; }
bool LightSourceTemplate::getSupportsGlow()                   /* RECON: different 33:46776 */ { return m_supportsGlow != 0; }
void LightSourceTemplate::setSupportsEmitter(bool v)          { m_supportsEmitter = v; }
bool LightSourceTemplate::getSupportsEmitter()                /* RECON: different 33:24659 */ { return m_supportsEmitter != 0; }
void LightSourceTemplate::setAffectLightmappedObjects(bool v) { m_affectLightmappedObjects = v; }
bool LightSourceTemplate::getAffectLightmappedObjects() const /* RECON: different 33:39047 */ { return m_affectLightmappedObjects != 0; }
void LightSourceTemplate::setAffectingType(int v)             { m_affectingType = v; }
int  LightSourceTemplate::getAffectingType() const            { return m_affectingType; }

 
 
 
void LightSourceTemplate::setDirection(const Vec3& v)
/* RECON: different 33:41780 */ {
    m_direction = v;
    const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
    float dev = lenSq - 1.0f;
    if (dev < 0.0f) dev = -dev;                    
    if (dev >= 0.00000011920929f)
    {
        float alenSq = lenSq < 0.0f ? -lenSq : lenSq;
        if (alenSq >= 0.00000011920929f)
        {
            const float inv = 1.0f / std::sqrt(lenSq);
            m_direction.x *= inv;
            m_direction.y *= inv;
            m_direction.z *= inv;
        }
        else
        {
            m_direction.x = 0.0f;
            m_direction.y = 0.0f;
            m_direction.z = 0.0f;
        }
    }
}

const Vec3& LightSourceTemplate::getDirection() const { return m_direction; }

 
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

void LightSourceTemplate::setFov(float v)
/* RECON: different 33:51052 */ {
    if (v > 180.0f)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Visual/LightSourceTemplate.cpp", 366)
            << "Light " << getName() << " fov >180, capped to 180.";
        v = 180.0f;
    }
    m_fov = v;
}
float LightSourceTemplate::getFov() const { return m_fov; }

 
void LightSourceTemplate::setColor(const Vec3& v)                /* RECON: different 33:38824 */ { m_color = v; }
const Vec3& LightSourceTemplate::getColor() const                { return m_color; }
void LightSourceTemplate::setSpecColor(const Vec3& v)            /* RECON: different 33:28397 */ { m_specColor = v; }
const Vec3& LightSourceTemplate::getSpecColor() const            { return m_specColor; }
void LightSourceTemplate::setHDRIntensity(float v)               { m_HDRIntensity = v; }
float LightSourceTemplate::getHDRIntensity() const               { return m_HDRIntensity; }

 
 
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
bool LightSourceTemplate::getProjectorApplyMask() const          /* RECON: different 33:50623 */ { return m_projectorApplyMask != 0; }
void LightSourceTemplate::setProjectorExplicitMask(const Vec3& v)/* RECON: different 33:63202 */ { m_projectorExplicitMask = v; }
const Vec3& LightSourceTemplate::getProjectorExplicitMask() const{ return m_projectorExplicitMask; }
void LightSourceTemplate::setObjectShadows(bool v)               { m_objectShadows = v; }
bool LightSourceTemplate::getObjectShadows() const               /* RECON: different 33:21553 */ { return m_objectShadows != 0; }
void LightSourceTemplate::setShadowIntensity(float v)            { m_shadowIntensity = v; }
float LightSourceTemplate::getShadowIntensity() const            { return m_shadowIntensity; }
void LightSourceTemplate::setSoftness(float v)                   { m_softness = v; }
float LightSourceTemplate::getSoftness() const                   { return m_softness; }
void LightSourceTemplate::setIntensity(float v)                  { m_intensity = v; }
float LightSourceTemplate::getIntensity() const                  { return m_intensity; }
const Vec3& LightSourceTemplate::getScale() const                { return m_scale; }
void LightSourceTemplate::setScale(const Vec3& v)                /* RECON: different 33:51926 */ { m_scale = v; }

 
 
void LightSourceTemplate::setFlicker(float v)
/* RECON: different 33:62609 */ {
#if defined(_WIN32)
    float r = (v >= 1.0f) ? 1.0f : v;              
    r = (r >= 0.0f) ? r : 0.0f;                    
#else
    float r = v;
    if (v < 0.0f)                                  
        r = 0.0f;
    else if (v > 1.0f)                             
        r = 1.0f;
#endif
    m_flicker = r;                                 
}

float LightSourceTemplate::getFlicker() const                    { return m_flicker; }
void LightSourceTemplate::setEnabled(bool v)                     { m_enabled = v; }
bool LightSourceTemplate::getEnabled() const                     /* RECON: different 33:67895 */ { return m_enabled != 0; }

geom::ILightGeometry* LightSourceTemplate::getProjectorGeometry() const { return m_projectorGeometry; }

 
bool LightSourceTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:35986 */ {
    if (!ObjectTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    out << "ObjectTemplate.lightType " << LightSourceTypeNames[m_lightTypeEnum] << std::endl;
    out << "ObjectTemplate.isDynamic " << (m_isDynamic != 0) << std::endl;
    out << "ObjectTemplate.castsStaticShadow " << (m_castsStaticShadow != 0) << std::endl;
    out << "ObjectTemplate.castsDynamicShadow " << (m_castsDynamicShadow != 0) << std::endl;
    out << "ObjectTemplate.selfLights " << (m_selfLights != 0) << std::endl;
    out << "ObjectTemplate.selfShadows " << (m_selfShadows != 0) << std::endl;
    out << "ObjectTemplate.supportsPerVertex " << (m_supportsPerVertex != 0) << std::endl;
    out << "ObjectTemplate.supportsPerPixel " << (m_supportsPerPixel != 0) << std::endl;
    out << "ObjectTemplate.supportsGlow " << (m_supportsGlow != 0) << std::endl;
    out << "ObjectTemplate.supportsEmitter " << (m_supportsEmitter != 0) << std::endl;
    out << "ObjectTemplate.affectLightmappedObjects " << (m_affectLightmappedObjects != 0) << std::endl;
    out << "ObjectTemplate.affectingType " << m_affectingType << std::endl;
    out << "ObjectTemplate.attenuationRange1 " << m_attenuationRange1 << std::endl;
    out << "ObjectTemplate.attenuationRange2 " << m_attenuationRange2 << std::endl;
    out << "ObjectTemplate.color " << m_color.x << '/' << m_color.y << '/' << m_color.z << std::endl;
    out << "ObjectTemplate.speccolor " << m_specColor.x << '/' << m_specColor.y << '/' << m_specColor.z << std::endl;
    out << "ObjectTemplate.HDRIntensity " << m_HDRIntensity << std::endl;
    out << "ObjectTemplate.coneAngle1 " << m_coneAngle1 << std::endl;
    out << "ObjectTemplate.coneAngle2 " << m_coneAngle2 << std::endl;
    out << "ObjectTemplate.projectorTexture " << m_projectorTexture << std::endl;
    out << "ObjectTemplate.projectorFov " << m_projectorFov << std::endl;
    out << "ObjectTemplate.projectorAspect " << m_projectorAspect << std::endl;
    out << "ObjectTemplate.projectorNear " << m_projectorNear << std::endl;
    out << "ObjectTemplate.projectorFar " << m_projectorFar << std::endl;
    out << "ObjectTemplate.enabled " << (m_enabled != 0) << std::endl;
    out << "ObjectTemplate.fov " << m_fov << std::endl;
    out << "ObjectTemplate.objectShadows " << (m_objectShadows != 0) << std::endl;
    out << "ObjectTemplate.shadowIntensity " << m_shadowIntensity << std::endl;
    out << "ObjectTemplate.softness " << m_softness << std::endl;
    out << "ObjectTemplate.intensity " << m_intensity << std::endl;
    out << "ObjectTemplate.flicker " << m_flicker << std::endl;
    out << "ObjectTemplate.scale " << m_scale.x << '/' << m_scale.y << '/' << m_scale.z << std::endl;
    const std::string text = out.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.size())) == text.size();
}

}  
}  
}  
