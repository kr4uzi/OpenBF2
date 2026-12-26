/* RECON: partial 33:3196 */ #line 1 "Animation/BoneAnimation/CameraSpring.cpp"
 
#include <iostream>
#include "CameraSpring.h"
#include "../../Game/Objects/ObjectTickArithmetic.h"
#include "../../Platform/X87Compat.h"
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cfloat>
#include <sstream>
#include "../../IO/Stream/IStream.h"

namespace dice {
namespace anim {

#if !DEDICATED
namespace {
 
void storeSpringVector(hfe::Vec3& destination, const hfe::Vec3& value)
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
}
 
void CameraSpring::setZoomDamping(const hfe::Vec3& value) /* RECON: unverified */ { storeSpringVector(zoomDamping, value); }
 
void CameraSpring::setStiffness(const hfe::Vec3& value) /* RECON: unverified */ { storeSpringVector(stiffness, value); }
 
void CameraSpring::setMove(const hfe::Vec3& value) /* RECON: unverified */ { storeSpringVector(move, value); }
 
void CameraSpring::setHit(const hfe::Vec3& value) /* RECON: unverified */ { storeSpringVector(hit, value); }
 
void CameraSpring::setFire(const hfe::Vec3& value) /* RECON: unverified */ { storeSpringVector(fire, value); }
 
void CameraSpring::setLook(const hfe::Vec2& value)
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float y = (value.y);
    uint32_t x;
    std::memcpy(&x, &value.x, sizeof(x));
    look.y = ((float)(y));
    std::memcpy(&look.x, &x, sizeof(x));
}
#endif

 

CameraSpring::CameraSpring()
/* RECON: different 33:43408 33:67184 */ {
    amplitude.x   = 0.0f; amplitude.y   = 0.0f; amplitude.z   = 0.0f;    
    zoomDamping.x = 0.0f; zoomDamping.y = 0.0f; zoomDamping.z = 0.0f;    
    stiffness.x   = 0.0f; stiffness.y   = 0.0f; stiffness.z   = 0.0f;    
    move.x        = 0.0f; move.y        = 0.0f; move.z        = 0.0f;    
    hit.x         = 0.0f; hit.y         = 0.0f; hit.z         = 0.0f;    
    fire.x        = 0.0f; fire.y        = 0.0f; fire.z        = 0.0f;    
    look.x        = 0.0f; look.y        = 0.0f;                          
}

namespace {
bool springVectorIsZero(const hfe::Vec3& value)
/* RECON: unverified */ {
    const hfe::Vec3& zero = hfe::Vec3::getZero();
    return std::fabs(value.x - zero.x) <= FLT_EPSILON
        && std::fabs(value.y - zero.y) <= FLT_EPSILON
        && std::fabs(value.z - zero.z) <= FLT_EPSILON;
}
}

 
 
void CameraSpring::merge(const CameraSpring* other)
/* RECON: different 33:27581 */ {
    if (!springVectorIsZero(other->amplitude))   amplitude = other->amplitude;
    if (!springVectorIsZero(other->zoomDamping)) zoomDamping = other->zoomDamping;
    if (!springVectorIsZero(other->stiffness))   stiffness = other->stiffness;
    if (!springVectorIsZero(other->move))        move = other->move;
#if DEDICATED && !defined(_MSC_VER)
    if (hfe::world::object_tick_arithmetic::hasLook(other->look.x,other->look.y))
#else
    if (!(std::fabs(other->look.x) + std::fabs(other->look.y) <= FLT_EPSILON))
#endif
        look = other->look;
    if (!springVectorIsZero(other->hit))         hit = other->hit;
    if (!springVectorIsZero(other->fire))        fire = other->fire;
}

 
 
void CameraSpring::makeScript(hfe::io::IStream* stream)
/* RECON: different 33:41505 */ {
    std::ostringstream output;
    output << "animationSystem.cameraSpring.use 1" << std::endl;
    if (!springVectorIsZero(amplitude))
        output << "animationSystem.cameraSpring.amplitude " << amplitude.x << '/' << amplitude.y << '/' << amplitude.z << std::endl;
    if (!springVectorIsZero(zoomDamping))
        output << "animationSystem.cameraSpring.zoomDamping " << zoomDamping.x << '/' << zoomDamping.y << '/' << zoomDamping.z << std::endl;
    if (!springVectorIsZero(stiffness))
        output << "animationSystem.cameraSpring.stiffness " << stiffness.x << '/' << stiffness.y << '/' << stiffness.z << std::endl;
    if (!springVectorIsZero(move))
        output << "animationSystem.cameraSpring.move " << move.x << '/' << move.y << '/' << move.z << std::endl;
#if DEDICATED && !defined(_MSC_VER)
    if (hfe::world::object_tick_arithmetic::hasLook(look.x,look.y))
#else
    if (!(std::fabs(look.x) + std::fabs(look.y) <= FLT_EPSILON))
#endif
        output << "animationSystem.cameraSpring.look " << look.x << '/' << look.y << std::endl;
    if (!springVectorIsZero(hit))
        output << "animationSystem.cameraSpring.hit " << hit.x << '/' << hit.y << '/' << hit.z << std::endl;
    if (!springVectorIsZero(fire))
        output << "animationSystem.cameraSpring.fire " << fire.x << '/' << fire.y << '/' << fire.z << std::endl;
    const std::string text = output.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
}

}  
}  
