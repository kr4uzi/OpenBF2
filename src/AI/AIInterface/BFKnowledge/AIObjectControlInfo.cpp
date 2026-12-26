/* RECON: partial 33:4263 */ #line 1 "AI/AIInterface/BFKnowledge/AIObjectControlInfo.cpp"
 
 
 
#include <iostream>
#include "AIObjectControlInfo.h"
#include "CameraArithmetic.h"
#include "../../../Platform/X87Compat.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "AITemplateControlInfo.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"    

#include "../../../Core/Ids.h"
#include "../../../Game/Objects/ICameraObject.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Math/Mat4.h"                               
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace ai {

namespace {

#if DEDICATED && !defined(_MSC_VER)
typedef float CameraAngle;
inline CameraAngle foldCameraAngle(CameraAngle angle)
/* RECON: unverified */ {
    return camera_arithmetic::fold(angle);
}
#endif

const float kPi               = 3.1415927f;      
const float kRadiansToDegrees = 57.295776f;      

 
 
 
 
float clampSine(double dot)
/* RECON: unverified */ {
    float sine;
    if (dot < -1.0)
        sine = -1.0f;
    else if (dot > 1.0)
        sine = 1.0f;
    else
        sine = static_cast<float>(dot);
    return std::max(-1.0f, std::min(sine, 1.0f));
}

 
 
double signOf(double value)
/* RECON: unverified */ {
    if (value > 0.0)
        return 1.0;
    if (value < 0.0)
        return -1.0;
    return 0.0;
}

 
 
 
 
int normalise(Vec3& value)
/* RECON: unverified */ {
    const float lengthSquared = static_cast<float>(
        (static_cast<double>(value.x) * value.x + static_cast<double>(value.y) * value.y) +
        static_cast<double>(value.z) * value.z);
    if (std::fabs(static_cast<double>(lengthSquared) - 1.0) < FLT_EPSILON)
        return 0;
    if (std::fabs(lengthSquared) < FLT_EPSILON)
    {
        value.x = 0.0f;
        value.y = 0.0f;
        value.z = 0.0f;
        return -20001;
    }
    const double scale = 1.0 / std::sqrt(static_cast<double>(lengthSquared));
    value.x = static_cast<float>(scale * value.x);
    value.y = static_cast<float>(scale * value.y);
    value.z = static_cast<float>(scale * value.z);
    return 0;
}

 
 
void rotateRow(const Mat4& m, float* v)
/* RECON: unverified */ {
    const double x = v[0];
    const double y = v[1];
    const double z = v[2];
    const double rz = (m.m[10] * z + m.m[2] * x) + m.m[6] * y;
    const double ry = (m.m[9] * z + m.m[1] * x) + m.m[5] * y;
    const double rx = (m.m[8] * z + m.m[4] * y) + x * m.m[0];
    v[0] = static_cast<float>(rx);
    v[1] = static_cast<float>(ry);
    v[2] = static_cast<float>(rz);
}

 
 
void dofRotation(Mat4& rotation, float dofOffset)
/* RECON: unverified */ {
    rotation = Mat4::getIdentity();
    setRotateYDeg(rotation, static_cast<float>(static_cast<double>(kRadiansToDegrees) * dofOffset));
}

}  

IAIObjectControlInfo::IAIObjectControlInfo(IAIObject* object)
    : m_object(object)
/* RECON: different 33:39560 33:62344 */ {
}

IAIObjectControlInfo::~IAIObjectControlInfo()
{
}

AIObjectControlInfo::AIObjectControlInfo(IAIObject* object, AITemplateControlInfo* aiTemplate)
    : IAIObjectControlInfo(object), m_template(aiTemplate)
{
}

AIObjectControlInfo::~AIObjectControlInfo()
{
}

 
int AIObjectControlInfo::getId() const
{
    return AIOFControlInfo;
}

void AIObjectControlInfo::createInformationPlugIn(unsigned int handle, bool real)
/* RECON: different 33:25088 */ {
    static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory)
        ->requestInformationPlugin(handle, getId(), real);                          
}

 
 
void AIObjectControlInfo::init()
/* RECON: different 33:64509 */ {
    m_object->getObject()->queryInterface(world::IID_IPlayerControlObject);
    m_template->initFromObject(m_object);
}

 
void AIObjectControlInfo::update()
{
}

 
unsigned long long AIObjectControlInfo::getDriveControls() const
{
    return m_template->getDriveControls();
}

unsigned long long AIObjectControlInfo::getAimControls() const
{
    return m_template->getAimControls();
}

unsigned long long AIObjectControlInfo::getLookControls() const
{
    return m_template->getLookControls();
}

 
 
io::PlayerInputMap AIObjectControlInfo::getDriveThrottleControl() const  { return m_template->m_driveThrottleControl; }
io::PlayerInputMap AIObjectControlInfo::getDriveTurnControl() const      { return m_template->m_driveTurnControl; }
io::PlayerInputMap AIObjectControlInfo::getAimVerticalControl() const    { return m_template->m_aimVerticalControl; }
io::PlayerInputMap AIObjectControlInfo::getAimHorizontalControl() const  { return m_template->m_aimHorizontalControl; }
io::PlayerInputMap AIObjectControlInfo::getLookVerticalControl() const   { return m_template->m_lookVerticalControl; }
io::PlayerInputMap AIObjectControlInfo::getLookHorizontalControl() const { return m_template->m_lookHorizontalControl; }
io::PlayerInputMap AIObjectControlInfo::getDriveRollControl() const      { return m_template->m_driveRollControl; }
io::PlayerInputMap AIObjectControlInfo::getDrivePitchControl() const     { return m_template->m_drivePitchControl; }
io::PlayerInputMap AIObjectControlInfo::getAimThrottleControl() const    { return m_template->m_aimThrottleControl; }
io::PlayerInputMap AIObjectControlInfo::getAimRollControl() const        { return m_template->m_aimRollControl; }

float AIObjectControlInfo::getThrottleSensitivity() const       { return m_template->m_throttleSensitivity; }
float AIObjectControlInfo::getPitchSensitivity() const          { return m_template->m_pitchSensitivity; }
float AIObjectControlInfo::getRollSensitivity() const           { return m_template->m_rollSensitivity; }
float AIObjectControlInfo::getYawSensitivity() const            { return m_template->m_yawSensitivity; }
float AIObjectControlInfo::getProportionalConstant() const
/* RECON: different 33:17191 */ {
#if !DEDICATED
    return m_template->getProportionalConstant();
#else
    return m_template->m_proportionalConstant;
#endif
}
float AIObjectControlInfo::getDerivativeConstant() const
/* RECON: different 33:53607 */ {
#if !DEDICATED
    return m_template->getDerivativeConstant();
#else
    return m_template->m_derivativeConstant;
#endif
}
float AIObjectControlInfo::getAngleSpeedConstant() const        { return m_template->m_angleSpeedConstant; }
float AIObjectControlInfo::getThrottleLookAhead() const         { return m_template->m_throttleLookAhead; }
float AIObjectControlInfo::getPitchLookAhead() const            { return m_template->m_pitchLookAhead; }
float AIObjectControlInfo::getRollLookAhead() const             { return m_template->m_rollLookAhead; }
float AIObjectControlInfo::getYawLookAhead() const              { return m_template->m_yawLookAhead; }
float AIObjectControlInfo::getThrottleScale() const             { return m_template->m_throttleScale; }
float AIObjectControlInfo::getPitchScale() const                { return m_template->m_pitchScale; }
float AIObjectControlInfo::getRollScale() const                 { return m_template->m_rollScale; }
float AIObjectControlInfo::getYawScale() const                  { return m_template->m_yawScale; }
float AIObjectControlInfo::getLookVerticalSensitivity() const   { return m_template->m_lookVerticalSensitivity; }
float AIObjectControlInfo::getLookHorizontalSensitivity() const { return m_template->m_lookHorizontalSensitivity; }
float AIObjectControlInfo::getLookVerticalLookAhead() const     { return m_template->m_lookVerticalLookAhead; }
float AIObjectControlInfo::getLookHorizontalLookAhead() const   { return m_template->m_lookHorizontalLookAhead; }
float AIObjectControlInfo::getLookVerticalScale() const         { return m_template->m_lookVerticalScale; }
float AIObjectControlInfo::getLookHorizontalScale() const       { return m_template->m_lookHorizontalScale; }
float AIObjectControlInfo::getMaxSpeedBumpinessFallOff() const  { return m_template->m_maxSpeedBumpinessFallOff; }
float AIObjectControlInfo::getMaxClimbAngle() const             { return m_template->m_maxClimbAngle; }
float AIObjectControlInfo::getMaxRollAngle() const              { return m_template->m_maxRollAngle; }

float AIObjectControlInfo::getCameraRelativeDofRotationOffset() const
{
    return m_template->m_cameraRelativeDofRotationOffset;
}

const Vec3& AIObjectControlInfo::getCameraRelativeMinRotation() const
{
    return m_template->m_cameraRelativeMinRotation;
}

const Vec3& AIObjectControlInfo::getCameraRelativeMaxRotation() const
{
    return m_template->m_cameraRelativeMaxRotation;
}

 
 
const Mat4& AIObjectControlInfo::getCameraTransformation() const
/* RECON: different 33:27538 */ {
    world::IPlayerControlObject* const pco = static_cast<world::IPlayerControlObject*>(
        m_object->getObject()->queryInterface(world::IID_IPlayerControlObject));
    world::ICameraObject* const camera = pco->getActiveCamera();
    if (!camera)
        return m_object->getTransformation();
    return static_cast<world::IObject*>(camera->queryInterface(world::IID_IObject))
        ->getAbsoluteTransformation();
}

 
 
void AIObjectControlInfo::getCameraBaseTransformation(Mat4& out) const
{
    const Mat4& transformation = m_object->getTransformation();
    const Mat4& cameraBase = m_template->m_cameraBaseTransformation;
    out.mult(cameraBase, transformation);
}

 
 
 
 
void AIObjectControlInfo::getCameraBaseRight(Vec3& out) const
/* RECON: different 33:18569 */ {
    const float* const t = m_object->getTransformation().m;
    const float* const c = m_template->m_cameraBaseTransformation.m;
    out.x = static_cast<float>((c[8] * static_cast<double>(t[2]) + c[4] * static_cast<double>(t[1])) +
                               c[0] * static_cast<double>(t[0]));
    out.y = static_cast<float>((c[1] * static_cast<double>(t[0]) + c[9] * static_cast<double>(t[2])) +
                               c[5] * static_cast<double>(t[1]));
    out.z = static_cast<float>((c[2] * static_cast<double>(t[0]) + c[10] * static_cast<double>(t[2])) +
                               c[6] * static_cast<double>(t[1]));
}

void AIObjectControlInfo::getCameraBaseUp(Vec3& out) const
/* RECON: different 33:12912 */ {
    const float* const t = m_object->getTransformation().m;
    const float* const c = m_template->m_cameraBaseTransformation.m;
    out.x = static_cast<float>((c[8] * static_cast<double>(t[6]) + c[4] * static_cast<double>(t[5])) +
                               t[4] * static_cast<double>(c[0]));
    out.y = static_cast<float>((c[9] * static_cast<double>(t[6]) + c[1] * static_cast<double>(t[4])) +
                               c[5] * static_cast<double>(t[5]));
    out.z = static_cast<float>((c[10] * static_cast<double>(t[6]) + c[2] * static_cast<double>(t[4])) +
                               c[6] * static_cast<double>(t[5]));
}

void AIObjectControlInfo::getCameraBaseDof(Vec3& out) const
/* RECON: different 33:23499 */ {
    const float* const t = m_object->getTransformation().m;
    const float* const c = m_template->m_cameraBaseTransformation.m;
    out.x = static_cast<float>((c[8] * static_cast<double>(t[10]) + c[4] * static_cast<double>(t[9])) +
                               t[8] * static_cast<double>(c[0]));
    out.y = static_cast<float>((c[9] * static_cast<double>(t[10]) + c[5] * static_cast<double>(t[9])) +
                               c[1] * static_cast<double>(t[8]));
    out.z = static_cast<float>((c[10] * static_cast<double>(t[10]) + c[6] * static_cast<double>(t[9])) +
                               c[2] * static_cast<double>(t[8]));
}

void AIObjectControlInfo::getCameraBasePos(Vec3& out) const
/* RECON: different 33:55382 */ {
    const float* const t = m_object->getTransformation().m;
    const float* const c = m_template->m_cameraBaseTransformation.m;
    out.x = static_cast<float>(((c[4] * static_cast<double>(t[13]) + c[8] * static_cast<double>(t[14])) +
                                t[12] * static_cast<double>(c[0])) + c[12]);
    out.y = static_cast<float>(((c[5] * static_cast<double>(t[13]) + c[1] * static_cast<double>(t[12])) +
                                c[9] * static_cast<double>(t[14])) + c[13]);
    out.z = static_cast<float>(((c[6] * static_cast<double>(t[13]) + c[2] * static_cast<double>(t[12])) +
                                c[10] * static_cast<double>(t[14])) + c[14]);
}

 
 
 
void AIObjectControlInfo::getCameraRelativeRotation(Vec3& out) const
/* RECON: different 33:55441 */ {
    Mat4 base = Mat4::getIdentity();
    Mat4 unused = Mat4::getIdentity();
    unused.mult(m_object->getTransformation(), m_template->m_unknown100);
    getCameraBaseTransformation(base);
    const float* const b = base.m;
    const float* const c = getCameraTransformation().m;

#if DEDICATED && !defined(_MSC_VER)
    const CameraAngle yaw =
#else
    const double yaw =
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine(
        (b[2] * static_cast<double>(c[10]) + b[1] * static_cast<double>(c[9])) +
        b[0] * static_cast<double>(c[8]))));
#if DEDICATED && !defined(_MSC_VER)
    out.x=((float)(yaw));  
#else
    out.x = static_cast<float>(yaw);
#endif
    if ((b[9] * static_cast<double>(c[9]) + b[10] * static_cast<double>(c[10])) +
            b[8] * static_cast<double>(c[8]) < 0.0)
#if DEDICATED && !defined(_MSC_VER)
        out.x = ((float)(foldCameraAngle(yaw)));
#else
        out.x = static_cast<float>(signOf(yaw) * static_cast<double>(kPi) - yaw);
#endif

#if DEDICATED && !defined(_MSC_VER)
    out.y = ((float)(-asinf(static_cast<float>(clampSine(  
        (b[6] * static_cast<double>(c[10]) + b[5] * static_cast<double>(c[9])) +
        b[4] * static_cast<double>(c[8]))))));
#else
    out.y = static_cast<float>(-std::asin(static_cast<double>(clampSine(
        (b[6] * static_cast<double>(c[10]) + b[5] * static_cast<double>(c[9])) +
        b[4] * static_cast<double>(c[8])))));
#endif
    out.z = 0.0f;
}

 

 
 
bool AIObjectControlInfo::validateCameraDirection(const Vec3& direction) const
/* RECON: different 33:25670 */ {
    const Vec3& minRotation = getCameraRelativeMinRotation();
    const Vec3& maxRotation = getCameraRelativeMaxRotation();
    Mat4 base = Mat4::getIdentity();
    getCameraBaseTransformation(base);
    float* const b = base.m;
    const double x = direction.x;
    const double y = direction.y;
    const double z = direction.z;

    if (minRotation.y != 0.0f || maxRotation.y != 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const CameraAngle pitch = -
#else
        const double pitch = -
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine((b[6] * z + b[5] * y) + b[4] * x)));
        if (pitch < minRotation.y || pitch > maxRotation.y)
            return false;
    }

    const float dofOffset = getCameraRelativeDofRotationOffset();
    if (dofOffset > 0.0f)
    {
        Mat4 rotation;
        dofRotation(rotation, dofOffset);
        rotateRow(rotation, &b[8]);
    }

    if (minRotation.x != 0.0f || maxRotation.x != 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const CameraAngle arcsine =
#else
        const double arcsine =
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine((b[0] * x + b[2] * z) + b[1] * y)));
#if DEDICATED && !defined(_MSC_VER)
         
        CameraAngle yaw = arcsine;
#else
        const float stored = static_cast<float>(arcsine);
        double yaw = arcsine;
#endif
        if ((b[10] * z + b[8] * x) + b[9] * y < 0.0)
#if DEDICATED && !defined(_MSC_VER)
            yaw = foldCameraAngle(arcsine);
#else
            yaw = signOf(stored) * static_cast<double>(kPi) - stored;
#endif
        if (yaw < minRotation.x || yaw > maxRotation.x)
            return false;
    }
    return true;
}

 
 
bool AIObjectControlInfo::validateCameraDirectionYaw(const Vec3& direction) const
/* RECON: different 33:16965 */ {
    const Vec3& minRotation = getCameraRelativeMinRotation();
    const Vec3& maxRotation = getCameraRelativeMaxRotation();
    Mat4 base = Mat4::getIdentity();
    getCameraBaseTransformation(base);
    float* const b = base.m;

    const float dofOffset = getCameraRelativeDofRotationOffset();
    if (dofOffset > 0.0f)
    {
        Mat4 rotation;
        dofRotation(rotation, dofOffset);
        const float* const r = rotation.m;
        const double dx = b[8];
        const double dy = b[9];
        const double dz = b[10];
        const double rz = (dy * r[6] + dx * r[2]) + r[10] * dz;
        const double ry = (dx * r[1] + dy * r[5]) + r[9] * dz;
        const double rx = (dy * r[4] + dx * r[0]) + r[8] * dz;
        b[8] = static_cast<float>(rx);
        b[9] = static_cast<float>(ry);
        b[10] = static_cast<float>(rz);
    }

    if (!(minRotation.x != 0.0f || maxRotation.x != 0.0f))
        return true;

    const double x = direction.x;
    const double y = direction.y;
    const double z = direction.z;
#if DEDICATED && !defined(_MSC_VER)
    const CameraAngle arcsine =
#else
    const double arcsine =
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine((b[0] * x + b[2] * z) + b[1] * y)));
#if DEDICATED && !defined(_MSC_VER)
     
    CameraAngle yaw = arcsine;
#else
    const float stored = static_cast<float>(arcsine);
    double yaw = arcsine;
#endif
    if ((b[8] * x + b[9] * y) + b[10] * z < 0.0)
#if DEDICATED && !defined(_MSC_VER)
        yaw = foldCameraAngle(arcsine);
#else
        yaw = signOf(stored) * static_cast<double>(kPi) - stored;
#endif
    if (yaw < minRotation.x)
        return false;
    return !(yaw > maxRotation.x);
}

 
bool AIObjectControlInfo::validateCameraDirectionPitch(const Vec3& direction) const
/* RECON: different 33:10758 */ {
    const Vec3& minRotation = getCameraRelativeMinRotation();
    const Vec3& maxRotation = getCameraRelativeMaxRotation();
    Mat4 base = Mat4::getIdentity();
    getCameraBaseTransformation(base);

    if (!(minRotation.y != 0.0f || maxRotation.y != 0.0f))
        return true;

    const float* const b = base.m;
#if DEDICATED && !defined(_MSC_VER)
    const CameraAngle pitch = -
#else
    const double pitch = -
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine(
        (b[6] * static_cast<double>(direction.z) + b[5] * static_cast<double>(direction.y)) +
        b[4] * static_cast<double>(direction.x))));
    if (pitch < minRotation.y)
        return false;
    return !(pitch > maxRotation.y);
}

 
 
 
 
 
bool AIObjectControlInfo::validateCameraDirectionByPos(const Vec3& position) const
/* RECON: different 33:14302 */ {
    Mat4 transformation = m_object->getTransformation();
    float* const t = transformation.m;
    Vec3 direction;
    direction.x = static_cast<float>(static_cast<double>(position.x) - t[12]);
    direction.y = static_cast<float>(static_cast<double>(position.y) - t[13]);
    direction.z = static_cast<float>(static_cast<double>(position.z) - t[14]);
    if (normalise(direction) != 0)
        return false;

    const Vec3& minRotation = getCameraRelativeMinRotation();
    const Vec3& maxRotation = getCameraRelativeMaxRotation();
    const float dofOffset = getCameraRelativeDofRotationOffset();
    if (dofOffset > 0.0f)
    {
        Mat4 rotation;
        dofRotation(rotation, dofOffset);
        rotateRow(rotation, &t[8]);
        rotateRow(rotation, &t[0]);
    }

    const double x = direction.x;
    const double y = direction.y;
    const double z = direction.z;
    if (minRotation.y != 0.0f || maxRotation.y != 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const CameraAngle pitch = -
#else
        const double pitch = -
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine((t[6] * z + t[5] * y) + t[4] * x)));
        if (pitch < minRotation.y || pitch > maxRotation.y)
            return false;
    }

    if (minRotation.x != 0.0f || maxRotation.x != 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const CameraAngle arcsine =
#else
        const double arcsine =
#endif
#if DEDICATED && !defined(_MSC_VER)
asinf
#else
std::asin
#endif
(static_cast<double>(clampSine((t[2] * z + t[1] * y) + t[0] * x)));
#if DEDICATED && !defined(_MSC_VER)
         
        CameraAngle yaw = arcsine;
#else
        const float stored = static_cast<float>(arcsine);
        double yaw = arcsine;
#endif
        if ((t[10] * z + t[9] * y) + t[8] * x < 0.0)
#if DEDICATED && !defined(_MSC_VER)
            yaw = foldCameraAngle(arcsine);
#else
            yaw = signOf(stored) * static_cast<double>(kPi) - stored;
#endif
        if (yaw < minRotation.x || yaw > maxRotation.x)
            return false;
    }
    return true;
}

}  
}  
}  
