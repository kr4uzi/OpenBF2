/* RECON: partial 33:4269 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateControlInfo.cpp"
 
#include <iostream>
#include "AITemplateControlInfo.h"
#include "AdapterEventArithmetic.h"
#include "../../../Platform/X87Compat.h"

#include <map>

#include "AIObjectControlInfo.h"
#include "BFGame.h"                                           
#include "IAIObject.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/ICameraObject.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/RotationalBundleTemplate.h"   
#include "../../../Game/Utility/Vars.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace world {
 
 
void findCameras(IObject* root, int pcoId, std::map<int, ICameraObject*>& out);
}  
}  
}  

namespace dice {
namespace hfe {
namespace ai {

#if !DEDICATED
 
 
float AITemplateControlInfo::getProportionalConstant() const
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float value = (m_proportionalConstant);
    return ((float)(value));
}
 
float AITemplateControlInfo::getDerivativeConstant() const
/* RECON: unverified */ {
#if defined(BF2X87_NATIVE_EXTENDED)
    volatile
#endif
    const float value = (m_derivativeConstant);
    return ((float)(value));
}
#endif

namespace {
const float kDegToRad = 0.017453292f;    
const float kPi       = 3.1415927f;

 
float clampXY(float radians) /* RECON: unverified */ { return radians < -kPi ? -kPi : (radians <= kPi ? radians : kPi); }
float clampZ(float radians)  /* RECON: unverified */ { return radians < -kPi ? -kPi : (radians > kPi ? kPi : radians); }
}  

 
 
AITemplateControlInfo::AITemplateControlInfo()
    : m_throttleSensitivity(0.0f), m_pitchSensitivity(0.0f), m_rollSensitivity(0.0f),
      m_yawSensitivity(0.0f), m_proportionalConstant(-7.0f), m_derivativeConstant(-1.0f),
      m_angleSpeedConstant(1.5f), m_throttleLookAhead(0.0f), m_pitchLookAhead(0.0f),
      m_rollLookAhead(0.0f), m_yawLookAhead(0.0f), m_throttleScale(0.0f), m_pitchScale(0.0f),
      m_rollScale(0.0f), m_yawScale(0.0f), m_lookVerticalSensitivity(0.0f),
      m_lookHorizontalSensitivity(0.0f), m_lookVerticalLookAhead(0.0f),
      m_lookHorizontalLookAhead(0.0f), m_lookVerticalScale(0.0f), m_lookHorizontalScale(0.0f),
      m_maxSpeedBumpinessFallOff(0.002f), m_driveThrottleControl(io::PINone),
      m_driveTurnControl(io::PINone), m_driveControls(0), m_aimVerticalControl(io::PINone),
      m_aimHorizontalControl(io::PINone), m_aimControls(0), m_lookVerticalControl(io::PINone),
      m_lookHorizontalControl(io::PINone), m_lookControls(0), m_cameraRelativeDofRotationOffset(0.0f),
      m_cameraBaseTransformation(Mat4::getIdentity()), m_unknown100(Mat4::getIdentity()),
      m_initialized(false),
      m_hasCameraRelativeRotationLimits(false)
/* RECON: different 33:12370 33:17942 */ {
    m_cameraRelativeMinRotation.x = -kPi;
    m_cameraRelativeMinRotation.y = -kPi;
    m_cameraRelativeMinRotation.z = -kPi;
    m_cameraRelativeMaxRotation.x = kPi;
    m_cameraRelativeMaxRotation.y = kPi;
    m_cameraRelativeMaxRotation.z = kPi;
}

 
AITemplateControlInfo::~AITemplateControlInfo()
/* RECON: different 33:32789 33:52726 33:55921 */ {
}

 
 
IAIObjectPlugIn* AITemplateControlInfo::createPlugIn(IAIObject* object, AITemplate*  )
/* RECON: different 33:47379 */ {
    return checkPointer(new AIObjectControlInfo(object, this));
}

 
int AITemplateControlInfo::getId()
{
    return 1;
}

 
 
void AITemplateControlInfo::initFromObject(IAIObject* object)
/* RECON: different 33:47191 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())      
        return;

    world::IObject* const engineObject = object->getObject();
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        engineObject->queryInterface(world::IID_IPlayerControlObject));
    std::map<int, world::ICameraObject*> cameras;
    world::findCameras(engineObject, pco->getPcoId(), cameras);                      

    const float kPitchLimit = 1.4835298f;                                            
    if (const_cast<world::IObjectTemplate*>(engineObject->getTemplate())
            ->queryImplementation(world::CID_SoldierTemplate))                       
    {
        m_cameraRelativeMinRotation.x = -3.1415927f;
        m_cameraRelativeMinRotation.y = -kPitchLimit;
        m_cameraRelativeMaxRotation.x = 3.1415927f;
        m_cameraRelativeMinRotation.z = 0.0f;
        m_cameraRelativeMaxRotation.y = kPitchLimit;
        m_cameraRelativeMaxRotation.z = 0.0f;
        return;
    }

    if (cameras.empty())
    {
        const float left = *Vars::getFloat("soldier-lookLeftAngle", -40.0f);
        m_cameraRelativeMinRotation.y = -kPitchLimit;
        m_cameraRelativeMinRotation.z = 0.0f;
        m_cameraRelativeMinRotation.x =
            static_cast<float>(static_cast<double>(left) * static_cast<double>(0.017453292f));
        const float right = *Vars::getFloat("soldier-lookRightAngle", 40.0f);
        m_cameraRelativeMaxRotation.y = kPitchLimit;
        m_cameraRelativeMaxRotation.z = 0.0f;
        m_cameraRelativeMaxRotation.x =
            static_cast<float>(static_cast<double>(0.017453292f) * static_cast<double>(right));
        return;
    }

    world::IObject* const camera = static_cast<world::IObject*>(
        static_cast<IBase*>(cameras.begin()->second)->queryInterface(world::IID_IObject));
    if (!m_hasCameraRelativeRotationLimits)
    {
        const world::RotationalBundleTemplate* const bundle =
            static_cast<const world::RotationalBundleTemplate*>(
                const_cast<world::IObjectTemplate*>(camera->getTemplate())
                    ->queryImplementation(world::CID_RotationalBundleTemplate));
        m_cameraRelativeMinRotation = bundle->m_minRotation;
        m_cameraRelativeMaxRotation = bundle->m_maxRotation;
    }

    Mat4 inverse;
    inverse.setInverse(engineObject->getAbsoluteTransformation());                   
    m_unknown100.mult(inverse, camera->getAbsoluteTransformation());
    inverse.setInverse(engineObject->getAbsoluteTransformation());
    m_cameraBaseTransformation.mult(camera->getAbsoluteTransformation(), inverse);
    m_initialized = true;
}


 
unsigned long long AITemplateControlInfo::getDriveControls() { return m_driveControls; }
unsigned long long AITemplateControlInfo::getAimControls()   { return m_aimControls; }
unsigned long long AITemplateControlInfo::getLookControls()  { return m_lookControls; }

 
 
 
void AITemplateControlInfo::setCameraRelativeMinRotationDeg(const Vec3& degrees)
/* RECON: different 33:42489 */ {
    m_hasCameraRelativeRotationLimits = true;
#if DEDICATED && !defined(_MSC_VER)
    m_cameraRelativeMinRotation.x=adapter_event_arithmetic::rotationDegrees(degrees.x);
    m_cameraRelativeMinRotation.y=adapter_event_arithmetic::rotationDegrees(degrees.y);
    m_cameraRelativeMinRotation.z=adapter_event_arithmetic::rotationDegrees(degrees.z);
#else
    m_cameraRelativeMinRotation.x = clampXY(degrees.x * kDegToRad);
    m_cameraRelativeMinRotation.y = clampXY(degrees.y * kDegToRad);
    m_cameraRelativeMinRotation.z = clampZ(kDegToRad * degrees.z);
#endif
}

void AITemplateControlInfo::setCameraRelativeMaxRotationDeg(const Vec3& degrees)
/* RECON: different 33:48991 */ {
    m_hasCameraRelativeRotationLimits = true;
#if DEDICATED && !defined(_MSC_VER)
    m_cameraRelativeMaxRotation.x=adapter_event_arithmetic::rotationDegrees(degrees.x);
    m_cameraRelativeMaxRotation.y=adapter_event_arithmetic::rotationDegrees(degrees.y);
    m_cameraRelativeMaxRotation.z=adapter_event_arithmetic::rotationDegrees(degrees.z);
#else
    m_cameraRelativeMaxRotation.x = clampXY(degrees.x * kDegToRad);
    m_cameraRelativeMaxRotation.y = clampXY(degrees.y * kDegToRad);
    m_cameraRelativeMaxRotation.z = clampZ(kDegToRad * degrees.z);
#endif
}

}  
}  
}  
