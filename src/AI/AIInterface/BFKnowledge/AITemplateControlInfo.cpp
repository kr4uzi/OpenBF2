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

 
inline void clampRotation(float& result, float radians)
/* RECON: unverified */ {
    const float lowerBounded = radians < -kPi ? -kPi : radians;
    result = lowerBounded > kPi ? kPi : lowerBounded;
}

inline void setIdentity(Mat4& mat)
/* RECON: unverified */ {
    float* row = mat.m;
    for (int i = 3; i != -1; --i)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
    mat.m[0] = mat.m[5] = mat.m[10] = mat.m[15] = 1.0f;
}

inline void setVector(float* v, float x, float y, float z)
/* RECON: unverified */ {
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

inline Vec3 makeVector(float x, float y, float z) // [CHOSEN, not recovered] invented helper function
/* RECON: unverified */ {
    Vec3 result;
    setVector(&result.x, x, y, z);
    return result;
}

inline void setRow(float* row, float a, float b, float c, float d)
/* RECON: unverified */ {
    row[0] = a;
    row[1] = b;
    row[2] = c;
    row[3] = d;
}

inline void copyMatrix(Mat4& out, const Mat4& in) // [CHOSEN, not recovered] stands for Mat4 copy constructor
/* RECON: unverified */ {
    float* row = out.m;
    for (int i = 3; i != -1; --i)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
    setRow(&out.m[0], in.m[0], in.m[1], in.m[2], in.m[3]);
    setRow(&out.m[4], in.m[4], in.m[5], in.m[6], in.m[7]);
    setRow(&out.m[8], in.m[8], in.m[9], in.m[10], in.m[11]);
    setRow(&out.m[12], in.m[12], in.m[13], in.m[14], in.m[15]);
}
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
      m_cameraRelativeMinRotation(makeVector(-kPi, -kPi, -kPi)),
      m_cameraRelativeMaxRotation(makeVector(kPi, kPi, kPi))
{
    setIdentity(m_cameraBaseTransformation);
    setIdentity(m_unknown100);
    m_initialized = false;
    m_hasCameraRelativeRotationLimits = false;
    setRow(&m_cameraBaseTransformation.m[0], 1.0f, 0.0f, 0.0f, 0.0f);
    setRow(&m_cameraBaseTransformation.m[4], 0.0f, 1.0f, 0.0f, 0.0f);
    setRow(&m_cameraBaseTransformation.m[8], 0.0f, 0.0f, 1.0f, 0.0f);
    setRow(&m_cameraBaseTransformation.m[12], 0.0f, 0.0f, 0.0f, 1.0f);
}

 
AITemplateControlInfo::~AITemplateControlInfo()
/* RECON: different 33:32789 33:52726 33:55921 */ {
}

void AITemplateControlInfo::initFromObject(IAIObject* object) // [CHOSEN, not recovered] place in file chosen for register state
/* RECON: different 33:47191 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())
        return;

    world::IObject* const engineObject = object->getObject();
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        engineObject->queryInterface(world::IID_IPlayerControlObject));
    BF_ASSERT(pco); // [CHOSEN, not recovered] unused frame space, condition guessed
    std::map<int, world::ICameraObject*> cameras;
    world::findCameras(engineObject, pco->getPcoId(), cameras);

    const float kPitchLimit = 1.4835298f;
    if (const_cast<world::IObjectTemplate*>(engineObject->getTemplate())
            ->queryImplementation(world::CID_SoldierTemplate))
    {
        m_cameraRelativeMinRotation.x = -3.1415927f;
        m_cameraRelativeMinRotation.y = -kPitchLimit;
        m_cameraRelativeMinRotation.z = 0.0f;
        m_cameraRelativeMaxRotation.x = 3.1415927f;
        m_cameraRelativeMaxRotation.y = kPitchLimit;
        m_cameraRelativeMaxRotation.z = 0.0f;
        return;
    }

    if (cameras.empty())
    {
        m_cameraRelativeMinRotation.x = *Vars::getFloat("soldier-lookLeftAngle", -40.0f) * kDegToRad;
        m_cameraRelativeMinRotation.y = -kPitchLimit;
        m_cameraRelativeMinRotation.z = 0.0f;
        m_cameraRelativeMaxRotation.x = *Vars::getFloat("soldier-lookRightAngle", 40.0f) * kDegToRad;
        m_cameraRelativeMaxRotation.y = kPitchLimit;
        m_cameraRelativeMaxRotation.z = 0.0f;
        return;
    }

    world::IObject* const camera = static_cast<world::IObject*>(
        static_cast<IBase*>(cameras.begin()->second)->queryInterface(world::IID_IObject));
    BF_ASSERT(camera); // [CHOSEN, not recovered] unused frame space, condition guessed
    if (!m_hasCameraRelativeRotationLimits)
    {
        world::RotationalBundleTemplate* const bundle =
            static_cast<world::RotationalBundleTemplate*>(
                const_cast<world::IObjectTemplate*>(camera->getTemplate())
                    ->queryImplementation(world::CID_RotationalBundleTemplate));
        setVector(&m_cameraRelativeMinRotation.x, bundle->m_minRotation.x, bundle->m_minRotation.y, bundle->m_minRotation.z); // [CHOSEN, not recovered] file helper, original likely assigned Vec3
        setVector(&m_cameraRelativeMaxRotation.x, bundle->m_maxRotation.x, bundle->m_maxRotation.y, bundle->m_maxRotation.z); // [CHOSEN, not recovered] file helper, original likely assigned Vec3
    }

    {
        Mat4 inverse;
        copyMatrix(inverse, engineObject->getAbsoluteTransformation());
        Mat4 source;
        copyMatrix(source, inverse);
        inverse.setInverse(source);
        m_unknown100.mult(inverse, camera->getAbsoluteTransformation());
    }
    {
        Mat4 inverse;
        copyMatrix(inverse, engineObject->getAbsoluteTransformation());
        Mat4 source;
        copyMatrix(source, inverse);
        inverse.setInverse(source);
        m_cameraBaseTransformation.mult(camera->getAbsoluteTransformation(), inverse);
    }
    m_initialized = true;
}

 
static int stub_6(int*) /* RECON: stub 33:55921 */ { int a[40]; a[0] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
IAIObjectPlugIn* AITemplateControlInfo::createPlugIn(IAIObject* object, AITemplate*  )
{
    return checkPointer(new AIObjectControlInfo(object, this));
}

 
unsigned long long AITemplateControlInfo::getDriveControls() { return m_driveControls; }

 
 
unsigned long long AITemplateControlInfo::getAimControls()   { return m_aimControls; }


 
unsigned long long AITemplateControlInfo::getLookControls()  { return m_lookControls; }
void AITemplateControlInfo::setCameraRelativeMinRotationDeg(const Vec3& degrees)
/* RECON: different 33:42489 */ {
    m_hasCameraRelativeRotationLimits = true;
    clampRotation(m_cameraRelativeMinRotation.x, degrees.x * kDegToRad);
    clampRotation(m_cameraRelativeMinRotation.y, degrees.y * kDegToRad);
    clampRotation(m_cameraRelativeMinRotation.z, kDegToRad * degrees.z);
}
void AITemplateControlInfo::setCameraRelativeMaxRotationDeg(const Vec3& degrees)
/* RECON: different 33:48991 */ {
    m_hasCameraRelativeRotationLimits = true;
    clampRotation(m_cameraRelativeMaxRotation.x, degrees.x * kDegToRad);
    clampRotation(m_cameraRelativeMaxRotation.y, degrees.y * kDegToRad);
    clampRotation(m_cameraRelativeMaxRotation.z, kDegToRad * degrees.z);
}

 
 
 
int AITemplateControlInfo::getId()
{
    return 1;
}

}  
}  
}  
