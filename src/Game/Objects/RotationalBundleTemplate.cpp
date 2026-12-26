/* RECON: partial 33:1826 */ #line 1 "Game/Objects/RotationalBundleTemplate.cpp"
 
#include <iostream>
#include "RotationalBundleTemplate.h"
#include "../../Physics/RotationSerializationArithmetic.h"
#include "../../IO/Stream/IStream.h"
#include <sstream>
#include <cmath>
#include "Game/RotationalBundle.h"                  

#include "../../Core/Ids.h"
#include "../../Sound/SoundObjectTemplate.h"
#include "../../Platform/X87Compat.h"
#include <cstdint>
#include <cstring>

namespace dice {
namespace hfe {
namespace world {

#if !DEDICATED
namespace {
void storeRotationVector(Vec3& destination, const Vec3& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float z = (value.z);
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    destination.y = ((float)(y));
    std::memcpy(&destination.x, &x, sizeof(x));
    destination.z = ((float)(z));
}
void storeRegulation(Vec2& destination, const Vec2& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    destination.y = ((float)(y));
    std::memcpy(&destination.x, &x, sizeof(x));
}
}
 
void RotationalBundleTemplate::setMinRotation(const Vec3& value)
/* RECON: unverified */ { storeRotationVector(m_minRotation, value); }
 
void RotationalBundleTemplate::setPivotPosition(const Vec3& value)
/* RECON: unverified */ { storeRotationVector(m_pivotPosition, value); }
 
void RotationalBundleTemplate::setMaxSpeed(const Vec3& value)
/* RECON: unverified */ { storeRotationVector(m_maxSpeed, value); }
 
void RotationalBundleTemplate::setMaxResetSpeed(const Vec3& value)
/* RECON: unverified */ { storeRotationVector(m_maxResetSpeed, value); }
 
void RotationalBundleTemplate::setDeAcceleration(const Vec3& value)
/* RECON: unverified */ { storeRotationVector(m_deAcceleration, value); }
 
void RotationalBundleTemplate::setContinousRotationSpeed(const Vec3& value)
/* RECON: unverified */ { storeRotationVector(m_continousRotationSpeed, value); }
 
void RotationalBundleTemplate::setRegulateYaw(const Vec2& value)
/* RECON: unverified */ { storeRegulation(m_regulateYaw, value); }
 
void RotationalBundleTemplate::setRegulatePitch(const Vec2& value)
/* RECON: unverified */ { storeRegulation(m_regulatePitch, value); }
 
void RotationalBundleTemplate::setRegulateRoll(const Vec2& value)
/* RECON: unverified */ { storeRegulation(m_regulateRoll, value); }
#endif

 
 
RotationalBundleTemplate::RotationalBundleTemplate()
    : m_minRotation(0.0f, 0.0f, 0.0f)
    , m_maxRotation(0.0f, 0.0f, 0.0f)
    , m_pivotPosition(0.0f, 0.0f, 0.0f)
    , m_maxSpeed(0.0f, 0.0f, 0.0f)
    , m_maxResetSpeed(0.0f, 0.0f, 0.0f)
    , m_acceleration(0.0f, 0.0f, 0.0f)
    , m_deAcceleration(0.0f, 0.0f, 0.0f)
    , m_continousRotationSpeed(0.0f, 0.0f, 0.0f)
/* RECON: different 33:16958 33:58730 */ {

     
    m_inputToYaw   = io::PINone;          
    m_inputToPitch = io::PINone;
    m_inputToRoll  = io::PINone;

    m_automaticReset = false;
    m_snapToZeroOnNoInput = false;
    m_useDeAcceleration = false;
    m_restoreRotationOnExit = false;
    m_automaticYawStabilization = false;
    m_automaticPitchStabilization = false;
    m_rememberExcessInput = false;
    m_lesserYawAtSpeedSet = false;
    m_lesserYawAtSpeed = 0.0f;

    m_startAutoRotateOnEnter = false;
    m_debugAutoRotate = false;

    m_regulateYaw.x = 0.0f;   m_regulateYaw.y = 0.0f;
    m_regulatePitch.x = 0.0f; m_regulatePitch.y = 0.0f;
    m_regulateRoll.x = 0.0f;  m_regulateRoll.y = 0.0f;

    m_capMaxSpeed = false;
     
}

 
RotationalBundleTemplate::~RotationalBundleTemplate()
{
}

unsigned int RotationalBundleTemplate::getClassID() const
{
    return CID_RotationalBundleTemplate;
}

 
void RotationalBundleTemplate::templateInitialize()
{
    RotationalBundle::initSoundTemplates(this);
}

 
void* RotationalBundleTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_RotationalBundleTemplate)
        return this;
    return BundleTemplate::queryImplementation(classId);
}

 
 
IObject* RotationalBundleTemplate::createObject() const { return new RotationalBundle(this); }

 
 
namespace {
inline bool isSameVector(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return std::fabs(a.x - b.x) <= 1.1920929e-7f && std::fabs(a.y - b.y) <= 1.1920929e-7f && std::fabs(a.z - b.z) <= 1.1920929e-7f;
}
inline bool isDifferentVector(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    return !isSameVector(a, b);
}
}

bool RotationalBundleTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:63414 */ {
    if (!BundleTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    const float epsilon = 1.1920929e-7f;
    if (isDifferentVector(m_minRotation, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setMinRotation " << m_minRotation.x << '/' << m_minRotation.y << '/' << m_minRotation.z << std::endl;
    if (isDifferentVector(m_maxRotation, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setMaxRotation " << m_maxRotation.x << '/' << m_maxRotation.y << '/' << m_maxRotation.z << std::endl;
    if (isDifferentVector(m_pivotPosition, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setPivotPosition " << m_pivotPosition.x << '/' << m_pivotPosition.y << '/' << m_pivotPosition.z << std::endl;
    if (isDifferentVector(m_maxSpeed, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setMaxSpeed " << m_maxSpeed.x << '/' << m_maxSpeed.y << '/' << m_maxSpeed.z << std::endl;
    if (isDifferentVector(m_maxResetSpeed, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setMaxResetSpeed " << m_maxResetSpeed.x << '/' << m_maxResetSpeed.y << '/' << m_maxResetSpeed.z << std::endl;
    if (isDifferentVector(m_acceleration, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setAcceleration " << m_acceleration.x << '/' << m_acceleration.y << '/' << m_acceleration.z << std::endl;
    if (isDifferentVector(m_deAcceleration, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setDeAcceleration " << m_deAcceleration.x << '/' << m_deAcceleration.y << '/' << m_deAcceleration.z << std::endl;
    if (isDifferentVector(m_continousRotationSpeed, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.setContinousRotationSpeed " << m_continousRotationSpeed.x << '/' << m_continousRotationSpeed.y << '/' << m_continousRotationSpeed.z << std::endl;
    if (m_inputToYaw != io::PINone) out << "ObjectTemplate.setInputToYaw " << m_inputToYaw << std::endl;
    if (m_inputToPitch != io::PINone) out << "ObjectTemplate.setInputToPitch " << m_inputToPitch << std::endl;
    if (m_inputToRoll != io::PINone) out << "ObjectTemplate.setInputToRoll " << m_inputToRoll << std::endl;
    if (m_automaticReset) out << "ObjectTemplate.setAutomaticReset " << m_automaticReset << std::endl;
    if (m_snapToZeroOnNoInput) out << "ObjectTemplate.snapToZeroOnNoInput " << m_snapToZeroOnNoInput << std::endl;
    if (m_useDeAcceleration) out << "ObjectTemplate.setUseDeAcceleration " << m_useDeAcceleration << std::endl;
    if (m_automaticYawStabilization) out << "ObjectTemplate.automaticYawStabilization " << m_automaticYawStabilization << std::endl;
    if (m_automaticPitchStabilization) out << "ObjectTemplate.automaticPitchStabilization " << m_automaticPitchStabilization << std::endl;
    if (std::fabs(m_lesserYawAtSpeed) > epsilon)
        out << "ObjectTemplate.setLesserYawAtSpeed " << m_lesserYawAtSpeed << std::endl;
    if (m_rememberExcessInput) out << "ObjectTemplate.rememberExcessInput " << m_rememberExcessInput << std::endl;
    if (m_startAutoRotateOnEnter) out << "ObjectTemplate.startAutoRotateOnEnter 1" << std::endl;
    if (std::fabs(m_regulateYaw.x) + std::fabs(m_regulateYaw.y) > epsilon)
        out << "ObjectTemplate.regulateYaw " << m_regulateYaw.x << '/' << m_regulateYaw.y << std::endl;
    if (std::fabs(m_regulatePitch.x) + std::fabs(m_regulatePitch.y) > epsilon)
        out << "ObjectTemplate.regulatePitch " << m_regulatePitch.x << '/' << m_regulatePitch.y << std::endl;
    if (std::fabs(m_regulateRoll.x) + std::fabs(m_regulateRoll.y) > epsilon)
        out << "ObjectTemplate.regulateRoll " << m_regulateRoll.x << '/' << m_regulateRoll.y << std::endl;
    if (m_restoreRotationOnExit) out << "ObjectTemplate.restoreRotationOnExit " << m_restoreRotationOnExit << std::endl;
    const std::string text = out.str();
    stream->write(text.c_str(), text.length());
    return true;
}

 
void RotationalBundleTemplate::setInputToYaw(io::PlayerInputMap input) { m_inputToYaw = input; }
 
void RotationalBundleTemplate::setInputToPitch(io::PlayerInputMap input) { m_inputToPitch = input; }
 
void RotationalBundleTemplate::setInputToRoll(io::PlayerInputMap input) { m_inputToRoll = input; }
 
void RotationalBundleTemplate::setAcceleration(const Vec3& acceleration)
/* RECON: different 33:38018 */ {
    const float x = acceleration.x;
    const float y = acceleration.y;
    const float z = acceleration.z;
    Vec3& target = m_acceleration;
    target.x = x;
    target.y = y;
    target.z = z;
}

 
bool RotationalBundleTemplate::getPotentiallyMouseControlled()
{
    if (static_cast<unsigned int>(m_inputToYaw) - 1u < 2u) return true;
    if (static_cast<unsigned int>(m_inputToPitch) - 1u < 2u) return true;
    if (static_cast<unsigned int>(m_inputToRoll) - 1u < 2u) return true;
    if (static_cast<unsigned int>(m_inputToYaw) - 4u < 2u) return true;
    if (static_cast<unsigned int>(m_inputToPitch) - 4u < 2u) return true;
    return static_cast<unsigned int>(m_inputToRoll) - 4u <= 1u;
}

}  
}  
}  
