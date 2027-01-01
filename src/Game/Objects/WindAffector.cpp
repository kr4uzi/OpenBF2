/* RECON: partial 33:2805 */ #line 1 "Game/Objects/WindAffector.cpp"
 
 
 
 
 
#include <iostream>
#include "WindAffector.h"
#include "WindAffectorTemplate.h"
#include "WindArithmetic.h"

#include <cmath>
#include <limits>
#include <sstream>

#include "../../Core/Ids.h"
#include "../../Core/StringUtil.h"
#include "../../IO/Stream/IStream.h"
#include "../../Scene/Object/WindManager.h"
#include "IObject.h"

namespace dice {
namespace hfe {
namespace world {

const char* WindAffectorTypeNames[4] = {
    "Directional", "Point", "RadialDir", "TurbulenceField"
};

namespace {

enum WindType
{
    WindType_Directional    = 0,
    WindType_Point          = 1,
    WindType_RadialDir      = 2,
    WindType_TurbulenceField = 3
};

inline WindManager* activeWindManager()
/* RECON: unverified */ {
     
     
    return static_cast<WindManager*>(windManager);
}

inline void assign(Vec3& target, const Vec3& source)  // [CHOSEN, not recovered] helper name, stands for Vec3 assignment
/* RECON: unverified */ {
    const float x = source.x;
    const float y = source.y;
    const float z = source.z;
    float* values = &target.x;  // [CHOSEN, not recovered] pointer form chosen for store order
    values[0] = x;
    values[1] = y;
    values[2] = z;
}

inline void rotateDirection(const Mat4& transform, Vec3& direction)  // [CHOSEN, not recovered] helper name and split guessed
/* RECON: unverified */ {
    direction.set(transform.m[0] * direction.x
                + transform.m[4] * direction.y
                + transform.m[8] * direction.z,
                  transform.m[1] * direction.x
                + transform.m[5] * direction.y
                + transform.m[9] * direction.z,
                  transform.m[2] * direction.x
                + transform.m[6] * direction.y
                + transform.m[10] * direction.z);
}

inline float dot(const Vec3& a, const Vec3& b)  // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float lengthSquared(const Vec3& value)  // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    return value.x * value.x + value.y * value.y + value.z * value.z;
}

inline Vec3 difference(const Vec3& a, const Vec3& b)  // [CHOSEN, not recovered] helper name, stands for Vec3 subtraction
/* RECON: unverified */ {
    const float* values = &a.x;  // [CHOSEN, not recovered] pointer form chosen for load order
    return Vec3(values[0] - b.x, values[1] - b.y, values[2] - b.z);
}

inline Vec3 sum(const Vec3& a, const Vec3& b)  // [CHOSEN, not recovered] helper name, stands for Vec3 addition
/* RECON: unverified */ {
    return Vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

inline Vec3 scaled(const Vec3& value, float scale)  // [CHOSEN, not recovered] helper name, stands for Vec3 scaling
/* RECON: unverified */ {
    return Vec3(value.x * scale, value.y * scale, value.z * scale);
}

inline void getVectorTo(Vec3& result, Vec3 from, Vec3 to)  // [CHOSEN, not recovered] helper name guessed, by-value copies proven
/* RECON: unverified */ {
    result.set(to.x - from.x, to.y - from.y, to.z - from.z);
}

inline float distanceSquared(const Vec3& from, const Vec3& to)  // [CHOSEN, not recovered] helper name and split guessed
/* RECON: unverified */ {
    Vec3 delta;
    getVectorTo(delta, from, to);  // [CHOSEN, not recovered] call of an invented helper
    return lengthSquared(delta);  // [CHOSEN, not recovered] call of an invented helper
}

inline void normaliseSafe(Vec3& value)  // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    const float squared = lengthSquared(value);  // [CHOSEN, not recovered] call of an invented helper
    const float epsilon = std::numeric_limits<float>::epsilon();  // [CHOSEN, not recovered] epsilon value is not proven
    if (fabsf(squared - 1.0f) < epsilon)
        return;
    if (fabsf(squared) < epsilon)
    {
        value.set(0.0f, 0.0f, 0.0f);
    }
    else
    {
        const float scale = 1.0f / sqrtf(squared);
        float* values = &value.x;  // [CHOSEN, not recovered] pointer form chosen for store order
        values[0] *= scale;
        values[1] *= scale;
        values[2] *= scale;
    }
}

inline float capAtOne(float value)  // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    return value < 1.0f ? value : 1.0f;
}

}  

 

WindAffector::WindAffector(const WindAffectorTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_object(0)
    , m_active(true)
{
     
}

WindAffector::~WindAffector() /* RECON: different 33:21411 33:26719 33:45499 */ {}

void WindAffector::init(IObject* object)
{
    m_object = object;
    m_remainingBlowTime = m_template->getWindBlowTime();
    if (windManager != 0)
        static_cast<WindManager*>(windManager)->addWindAffector(this);
}
void WindAffector::destroy()
{
    if (windManager != 0)
        static_cast<WindManager*>(windManager)->removeWindAffector(this);
}

void WindAffector::addRef() { ++m_refCount; }

int WindAffector::getRef() { return m_refCount; }

int WindAffector::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}
void* WindAffector::queryInterface(unsigned int iid) const
/* RECON: different 33:36040 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return (WindAffector*)this;
    return iid == IID_IWindAffector ? (WindAffector*)this : 0;
}

unsigned int WindAffector::getInterfaceID() const { return IID_IWindAffector; }

void WindAffector::setObject(IObject* object) { m_object = object; }

IObject* WindAffector::getObject() const { return m_object; }
unsigned int WindAffector::getClassID() const { return CID_WindAffector; }

void WindAffector::update(float deltaTime)
{
    if (m_active && m_remainingBlowTime > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        const float remaining=(((m_remainingBlowTime))-((deltaTime)));
        m_remainingBlowTime=((float)(remaining));
        if ((((0))>=(remaining)))
#else
        m_remainingBlowTime -= deltaTime;
        if (m_remainingBlowTime <= 0.0f)
#endif
        {
            if (windManager != 0)
                static_cast<WindManager*>(windManager)->removeWindAffector(this);
            m_active = false;
        }
    }
}

float WindAffector::getBoundingRadius() const
{
    return m_template->getWindFalloff();
}
Vec3 WindAffector::getAbsoluteWind(const Vec3& position) const
{
    if (!m_active)
        return Vec3(0.0f, 0.0f, 0.0f);

    Vec3 direction( 0.0f, 0.0f, 0.0f );
    float speed;  
    getAbsoluteWindDirectionAndSpeed(position, direction, speed);
    return Vec3(direction.x * speed, direction.y * speed, direction.z * speed);
}

bool WindAffector::getIsActive() const { return m_active; }

void WindAffector::setIsActive(bool active) { m_active = active; }

const Vec3& WindAffector::getAbsolutePosition() const
{
    return m_object->getAbsolutePosition();
}

 
 
 
void WindAffector::getAbsoluteWindDirectionAndSpeed(const Vec3& position,
                                                    Vec3& direction,
                                                    float& speed) const
{
    if (m_active)
    switch (static_cast<unsigned int>(m_template->m_windTypeEnum))
    {
    case WindType_Directional:
    {
        direction.set(m_template->m_windDirection.x,
                      m_template->m_windDirection.y,
                      m_template->m_windDirection.z);
        rotateDirection(m_object->getAbsoluteTransformation(), direction);  // [CHOSEN, not recovered] call of an invented helper

        const float squared = distanceSquared(position, getAbsolutePosition());  // [CHOSEN, not recovered] call of an invented helper
        const float falloff = m_template->m_windFalloff;
        speed = 1.0f - capAtOne(squared / (falloff * falloff));  // [CHOSEN, not recovered] call of an invented helper
        speed *= m_template->m_windSpeed;
        break;
    }

    case WindType_Point:
    {
        assign(direction, difference(position, getAbsolutePosition()));  // [CHOSEN, not recovered] calls of invented helpers
        normaliseSafe(direction);  // [CHOSEN, not recovered] call of an invented helper

        const float squared = distanceSquared(position, getAbsolutePosition());  // [CHOSEN, not recovered] call of an invented helper
        const float falloff = m_template->m_windFalloff;
        speed = 1.0f - capAtOne(squared / (falloff * falloff));  // [CHOSEN, not recovered] call of an invented helper
        speed *= m_template->m_windSpeed;
        break;
    }

    case WindType_RadialDir:
    {
        static float offset = 0.2f;  // [CHOSEN, not recovered] name proven, value 0.2 not

        Vec3 axis(m_template->m_windDirection.x,
                  m_template->m_windDirection.y,
                  m_template->m_windDirection.z);
        rotateDirection(m_object->getAbsoluteTransformation(), axis);  // [CHOSEN, not recovered] call of an invented helper
        assign(direction, difference(position, getAbsolutePosition()));  // [CHOSEN, not recovered] calls of invented helpers

        const float axialDistance = dot(direction, axis);  // [CHOSEN, not recovered] call of an invented helper
        speed = 1.0f - capAtOne(axialDistance / m_template->m_windFalloff);  // [CHOSEN, not recovered] call of an invented helper
        speed *= m_template->m_windSpeed;

        Vec3 radial(difference(direction, scaled(axis, axialDistance)));  // [CHOSEN, not recovered] calls of invented helpers
        const float radialSquared = lengthSquared(radial);  // [CHOSEN, not recovered] call of an invented helper
        const float radialFalloff = m_template->m_windRadialFalloff;
        const float radialFalloffSquared = radialFalloff * radialFalloff;
        if (radialSquared < radialFalloffSquared)
        {
            const float blend = capAtOne(radialSquared / radialFalloffSquared + offset);  // [CHOSEN, not recovered] call of an invented helper
            normaliseSafe(radial);  // [CHOSEN, not recovered] call of an invented helper
            assign(direction, sum(scaled(radial, blend), scaled(axis, 1.0f - blend)));  // [CHOSEN, not recovered] calls of invented helpers
        }
        else
        {
            speed = 0.0f;
        }
        break;
    }
    }
    else
    {
        speed = 0.0f;
    }
}

 

WindAffectorTemplate::WindAffectorTemplate()
    : m_refCount(1)
    , m_windIsDynamic(true)
    , m_windType()
    , m_windDirection(0.0f, -1.0f, 0.0f)
{
     
     
    m_windSpeed = 0.0f;
    m_windFalloff = 10.0f;
    m_windRadialFalloff = 1.0f;
    m_windBlowTime = -1.0f;
    setWindType(std::string("Directional"));
}

 
WindAffectorTemplate::~WindAffectorTemplate() {}

IObjectComponent* WindAffectorTemplate::createComponent()
{
    return new WindAffector(this);
}
void WindAffectorTemplate::objectCreated(IObject*) {}

void WindAffectorTemplate::objectDestroyed(IObject*) {}

bool WindAffectorTemplate::makeScript(io::IStream* stream)  // [CHOSEN, not recovered] position in file chosen by register state
{
    std::ostringstream script;
    script << "ObjectTemplate.windType " << WindAffectorTypeNames[m_windTypeEnum] << std::endl;
    script << "ObjectTemplate.windIsDynamic " << m_windIsDynamic << std::endl;
    std::ostream& direction = script << "ObjectTemplate.windDirection ";
    direction << m_windDirection.x << '/';
    direction << m_windDirection.y << '/';
    direction << m_windDirection.z << std::endl;
    script << "ObjectTemplate.windSpeed " << m_windSpeed << std::endl;
    script << "ObjectTemplate.windBlowTime " << m_windBlowTime << std::endl;
    script << "ObjectTemplate.windFalloff " << m_windFalloff << std::endl;
    script << "ObjectTemplate.windRadialFalloff " << m_windRadialFalloff << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void WindAffectorTemplate::setWindType(const std::string& name)
{
    for (int type = 0; type < 4; ++type)
    {
        if (compareIgnoreCase(name.c_str(), WindAffectorTypeNames[type]) == 0)
        {
            m_windTypeEnum = type;
            m_windType = name;              
            return;
        }
    }
}
const std::string& WindAffectorTemplate::getWindType() const { return m_windType; }

int WindAffectorTemplate::getWindTypeEnum() const { return m_windTypeEnum; }

unsigned int IWindAffectorTemplate::getInterfaceID() { return IID_IWindAffectorTemplate; }
void WindAffectorTemplate::addRef() { ++m_refCount; }
int WindAffectorTemplate::getRef() { return m_refCount; }

int WindAffectorTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* WindAffectorTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:51414 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent
        || iid == IID_IWindAffectorTemplate)
    {
        return static_cast<IWindAffectorTemplate*>(const_cast<WindAffectorTemplate*>(this));
    }
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<WindAffectorTemplate*>(this))
        : 0;
}

unsigned int WindAffectorTemplate::getClassID() const { return CID_WindAffectorTemplate; }
void WindAffectorTemplate::setTemplate(IObjectTemplate*) {}
void* WindAffectorTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}
void WindAffectorTemplate::setWindIsDynamic(bool value) { m_windIsDynamic = value; }

bool WindAffectorTemplate::getWindIsDynamic() const { return m_windIsDynamic; }

void WindAffectorTemplate::setWindDirection(const Vec3& value)
/* RECON: different 33:46142 */ {
    Vec3& direction = m_windDirection;
    direction.x = value.x;
    direction.y = value.y;
    direction.z = value.z;
}
const Vec3& WindAffectorTemplate::getWindDirection() const { return m_windDirection; }
void WindAffectorTemplate::setWindSpeed(float value) { m_windSpeed = value; }
float WindAffectorTemplate::getWindSpeed() const { return m_windSpeed; }
void WindAffectorTemplate::setWindFalloff(float value) { m_windFalloff = value; }
float WindAffectorTemplate::getWindFalloff() const { return m_windFalloff; }
void WindAffectorTemplate::setWindRadialFalloff(float value) { m_windRadialFalloff = value; }
float WindAffectorTemplate::getWindRadialFalloff() const { return m_windRadialFalloff; }
void WindAffectorTemplate::setWindBlowTime(float value) { m_windBlowTime = value; }

float WindAffectorTemplate::getWindBlowTime() const { return m_windBlowTime; }

}  
}  
}  
