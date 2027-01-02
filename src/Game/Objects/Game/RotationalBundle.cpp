/* RECON: partial 33:1815 */ #line 1 "Game/Objects/Game/RotationalBundle.cpp"
 

#include "RotationalBundle.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Physics/RotationSoundArithmetic.h"
#include "../../../Physics/RotationAxisArithmetic.h"
#include "../../../Physics/RotationLimitArithmetic.h"
#include "../GameLogicComp/IArmorGLComp.h"

#include <cfloat>                                   
#include <cmath>
#include <string>
#include <iostream>

#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"                     
#include "../../../Game/Utility/Vars.h"               
#include "../../../Math/Math.h"                       
#include "../IObjectComponent.h"                      
#include "../ObjectLayoutAccess.h"                    
#include "../../../Physics/IPhysicsNode.h"            
#include "../../../Scene/Object/ObjectUtil.h"         
#include "../../../Sound/NullSound.h"                 
#include "../../../Sound/SoundObjectTemplate.h"       
#include "../RotationalBundleTemplate.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

namespace {
    int*   const g_useOldRotBundle = dice::hfe::Vars::getInt("rot-use-old", 1);
    float* const g_smoothTime      = dice::hfe::Vars::getFloat("rotationalbundle-sound-smooth-time", 0.15f);
    float* const g_maxSpeedMod     = dice::hfe::Vars::getFloat("rotationalbundle-max-speed-mod", 30.0f);

    inline void setVector(dice::hfe::Vec3& v, float x, float y, float z)
    /* RECON: unverified */ {
        v.x = x;
        v.y = y;
        v.z = z;
    }

    inline dice::hfe::Vec3 makeVector(float x, float y, float z) // [CHOSEN, not recovered] invented helper function
    /* RECON: unverified */ {
        dice::hfe::Vec3 v;
        float* const out = &v.x;
        out[0] = x;
        out[1] = y;
        out[2] = z;
        return v;
    }

    inline float clampUnit(float v)
    /* RECON: unverified */ {
        return -1.0f > v ? -1.0f : (v > 1.0f ? 1.0f : v);
    }

    inline void setMatrixIdentity(dice::hfe::Mat4& matrix)
    /* RECON: unverified */ {
        float* row = matrix.m;
        for (int i = 4; i--; row += 4)
        {
            row[0] = 0.0f;
            row[1] = 0.0f;
            row[2] = 0.0f;
            row[3] = 0.0f;
        }
        matrix.m[0] = matrix.m[5] = matrix.m[10] = matrix.m[15] = 1.0f;
    }
}

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
 
 
RotationalBundle::RotationalBundle(const RotationalBundleTemplate* objectTemplate)
    : Bundle(objectTemplate)
    , m_currentRotation(makeVector(0.0f, 0.0f, 0.0f))
    , m_currentRotationalSpeed(makeVector(0.0f, 0.0f, 0.0f))
    , m_rotationInput(makeVector(0.0f, 0.0f, 0.0f))
    , m_excessInput(makeVector(0.0f, 0.0f, 0.0f))
    , m_forwardAxis(makeVector(0.0f, 0.0f, 1.0f))
    , m_restoreRotation(makeVector(0.0f, 0.0f, 0.0f))
    , m_byte188(true)
    , m_byte189(false)
    , m_soundValue(0.0f)
    , m_dword190(0.0f)
    , m_byte194(false)
    , m_autoRotating(false)
    , m_rotatesContinuously(false)
    , m_inputRegulateAmount(0.5f)
    , m_rotationSound(0)
    , m_regulate(makeVector(0.0f, 0.0f, 0.0f))
{
    const Vec3& continuous = objectTemplate->m_continousRotationSpeed;                          
    if (
#if DEDICATED && !defined(_MSC_VER)
        ((rotation_arithmetic::squared(continuous))>((0.000099999997f)))
#else
        continuous.x * continuous.x + continuous.y * continuous.y + continuous.z * continuous.z > 0.000099999997f
#endif
        || objectTemplate->m_startAutoRotateOnEnter)                                            
        m_rotatesContinuously = true;
    if (m_autoRotating || m_rotatesContinuously)
        updateFlags(0x800u, 0);
    updateFlags(8u, 0);
    m_rotationSound = static_cast<ISound*>(objectTemplate->createSoundFromTemplate(std::string("RotationRpm"), this));
    if (m_rotationSound)
    {
        m_rotationSound->setVolumeEvaluator(0, &m_soundValue);                                  
        m_rotationSound->setPitchEvaluator(0, &m_soundValue);                                   
        m_rotationSound->setParent(static_cast<ISoundNode*>(this));                             
    }
}

static int stub_3(int*) /* RECON: stub 33:38829 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_3(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_3(a); } return x+y+z; }  
RotationalBundle::~RotationalBundle()
{
    if (m_rotationSound)
        m_rotationSound->release();
}

 
 
void RotationalBundle::init()
{
    Bundle::init();
    const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
    if (t->m_restoreRotationOnExit)                                                             
    {
        Vec3& restore = m_restoreRotation;
        const Vec3& current = getCurrentRotation();
        const float x = current.x;
        const float y = current.y;
        const float z = current.z;
        restore.x = x;
        restore.y = y;
        restore.z = z;
    }
    const Vec3& c = t->m_continousRotationSpeed;
    if (
#if DEDICATED && !defined(_MSC_VER)
        ((drag_arithmetic::root(rotation_arithmetic::squared(c)))>((1.1920929e-07f))))
#else
        std::sqrt(c.x * c.x + c.y * c.y + c.z * c.z) > 1.1920929e-07f)
#endif
        getRootParent(this)->updateFlags(0x4000000u, 0);                                        
}

 
 
 
void RotationalBundle::enableCachedObject()
{
    Bundle::enableCachedObject();
    applyRotation(m_currentRotation);
}

void RotationalBundle::disableCachedObject()
/* RECON: different 33:45282 */ {
    if (m_rotationSound)
        m_rotationSound->stop();                                                                
    m_currentRotation.set(0.0f, 0.0f, 0.0f);
    m_currentRotationalSpeed.set(0.0f, 0.0f, 0.0f);
    m_rotationInput.set(0.0f, 0.0f, 0.0f);
    m_excessInput.set(0.0f, 0.0f, 0.0f);
    m_forwardAxis.set(0.0f, 0.0f, 1.0f);
    m_byte188 = true;
    m_byte189 = false;
    m_soundValue = 0.0f;
    m_dword190 = 0;
    m_byte194 = false;
    m_inputRegulateAmount = 0.5f;
    SimpleObject::disableCachedObject();
}

 
 
static inline void assignIdentity(Mat4& matrix) // [CHOSEN, not recovered] helper for explicit identity stores
/* RECON: unverified */ { // [CHOSEN, not recovered] body of chosen identity helper
    matrix.m[0]  = 1.0f; matrix.m[1]  = 0.0f; matrix.m[2]  = 0.0f; matrix.m[3]  = 0.0f; // [CHOSEN, not recovered] group first row of stores
    matrix.m[4]  = 0.0f; matrix.m[5]  = 1.0f; matrix.m[6]  = 0.0f; matrix.m[7]  = 0.0f; // [CHOSEN, not recovered] group second row of stores
    matrix.m[8]  = 0.0f; matrix.m[9]  = 0.0f; matrix.m[10] = 1.0f; matrix.m[11] = 0.0f; // [CHOSEN, not recovered] group third row of stores
    matrix.m[12] = 0.0f; matrix.m[13] = 0.0f; matrix.m[14] = 0.0f; matrix.m[15] = 1.0f; // [CHOSEN, not recovered] group last row of stores
} // [CHOSEN, not recovered] end of chosen identity helper

void RotationalBundle::applyRotation(const Vec3& rotation) // [CHOSEN, not recovered] parameter name from existing source
{
    const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template); // [CHOSEN, not recovered] template local name and cast

#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained platform arithmetic split
    if (0.0f >= drag_arithmetic::root(rotation_arithmetic::squared(t->m_pivotPosition))) // [CHOSEN, not recovered] existing helpers for length comparison
#else // [CHOSEN, not recovered] retained alternative length test
    const Vec3& pivot = t->m_pivotPosition; // [CHOSEN, not recovered] alternate path pivot reference
    if (!(std::sqrt(pivot.x * pivot.x + pivot.y * pivot.y + pivot.z * pivot.z) > 0.0)) // [CHOSEN, not recovered] inverted existing alternative condition
#endif // [CHOSEN, not recovered] retained platform arithmetic split
    {
        Mat4 rotated; // [CHOSEN, not recovered] rotation matrix name retained
        setMatrixIdentity(rotated); // [CHOSEN, not recovered] file helper for initialization loop
        Mat4 combined; // [CHOSEN, not recovered] product matrix name retained
        setMatrixIdentity(combined); // [CHOSEN, not recovered] file helper for initialization loop
        assignIdentity(rotated); // [CHOSEN, not recovered] helper for consecutive identity stores
        const float yaw = -rotation.x; // [CHOSEN, not recovered] named angle before call
        const float pitch = -rotation.y; // [CHOSEN, not recovered] named angle before call
        const float roll = -rotation.z; // [CHOSEN, not recovered] named angle before call
        setRotationZXY(rotated, roll, pitch, yaw); // [CHOSEN, not recovered] angle names and separate call
        combined.mult(rotated, *getBundleTransformation()); // [CHOSEN, not recovered] retained local names and statement split
        setRelativeTransformation(combined); // [CHOSEN, not recovered] retained separate setter call
    }
    else // [CHOSEN, not recovered] pivot path as second branch
    {
        Mat4 rotated; // [CHOSEN, not recovered] rotation matrix name retained
        setMatrixIdentity(rotated); // [CHOSEN, not recovered] file helper for initialization loop
        assignIdentity(rotated); // [CHOSEN, not recovered] helper for consecutive identity stores
        const float yaw = -rotation.x; // [CHOSEN, not recovered] named angle before call
        const float pitch = -rotation.y; // [CHOSEN, not recovered] named angle before call
        const float roll = -rotation.z; // [CHOSEN, not recovered] named angle before call
        setRotationZXY(rotated, roll, pitch, yaw); // [CHOSEN, not recovered] angle names and separate call
        const float x = t->m_pivotPosition.x; // [CHOSEN, not recovered] named coordinate before translation stores
        const float y = t->m_pivotPosition.y; // [CHOSEN, not recovered] named coordinate before translation stores
        const float z = t->m_pivotPosition.z; // [CHOSEN, not recovered] named coordinate before translation stores
        rotated.m[12] = x; // [CHOSEN, not recovered] separate translation component store
        rotated.m[13] = y; // [CHOSEN, not recovered] separate translation component store
        rotated.m[14] = z; // [CHOSEN, not recovered] separate translation component store

        Mat4 unpivot; // [CHOSEN, not recovered] translation matrix name retained
        setMatrixIdentity(unpivot); // [CHOSEN, not recovered] file helper for initialization loop
        Mat4 recentred; // [CHOSEN, not recovered] product matrix name retained
        setMatrixIdentity(recentred); // [CHOSEN, not recovered] file helper for initialization loop
        assignIdentity(unpivot); // [CHOSEN, not recovered] helper for consecutive identity stores
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retained platform translation split
        const Vec3& pivot = t->m_pivotPosition; // [CHOSEN, not recovered] reference local before pivot negation
        const Vec3 offset(-pivot.x, -pivot.y, -pivot.z); // [CHOSEN, not recovered] constructor and name for negated pivot
        unpivot.m[12] += offset.x; // [CHOSEN, not recovered] add to identity translation
        unpivot.m[13] += offset.y; // [CHOSEN, not recovered] add to identity translation
        unpivot.m[14] += offset.z; // [CHOSEN, not recovered] add to identity translation
#else // [CHOSEN, not recovered] retained alternative translation
        unpivot.m[12] = -pivot.x; // [CHOSEN, not recovered] retained alternative component store
        unpivot.m[13] = -pivot.y; // [CHOSEN, not recovered] retained alternative component store
        unpivot.m[14] = -pivot.z; // [CHOSEN, not recovered] retained alternative component store
#endif // [CHOSEN, not recovered] retained platform translation split

        recentred.mult(unpivot, rotated); // [CHOSEN, not recovered] retained local names and statement split
        rotated.mult(recentred, *getBundleTransformation()); // [CHOSEN, not recovered] reuse rotation local for final product
        setRelativeTransformation(rotated); // [CHOSEN, not recovered] retained separate setter call
    }
}

 
void RotationalBundle::applyStabilizedRotation()
/* RECON: different 33:15143 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    const RotationalBundleTemplate* t=static_cast<const RotationalBundleTemplate*>(m_template);
    IObject* const root=getRootParent(this);
    float stabilization=0.0f;
    IObject* const parent=object_detail::LayoutAccess::parent(this);
    Vec3 rotation(m_currentRotation.x,m_currentRotation.y,m_currentRotation.z);
    if (t->m_automaticYawStabilization) {
        if (root && parent!=root) {
            const float* const parentZ=parent->getAbsoluteTransformation().m+8;
            const float* const rootZ=root->getAbsoluteTransformation().m+8;
            float zDot=parentZ[0];
            zDot*=rootZ[0];
            zDot+=parentZ[1]*rootZ[1];
            zDot+=parentZ[2]*rootZ[2];
            const float* const parentZ2=parent->getAbsoluteTransformation().m+8;
            const float* const rootX=root->getAbsoluteTransformation().m;
            const float xDot=clampUnit(parentZ2[0]*rootX[0]
                                     + parentZ2[1]*rootX[1]
                                     + parentZ2[2]*rootX[2]);
            stabilization=asinf(clampUnit(xDot))*57.295776f;
            if (0.0f>zDot) stabilization=180.0f-stabilization;
        }
        rotation.x-=stabilization;
    }
    applyRotation(rotation);
#else
    const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
    IObject* const root = getRootParent(this);
    float stabilization = 0.0f;
    Vec3 rotation;
    rotation.x = m_currentRotation.x;
    rotation.y = m_currentRotation.y;
    rotation.z = m_currentRotation.z;

    if (t->m_automaticYawStabilization)                                             
    {
        IObject* const parent = const_cast<IObject*>(getParent());
        if (root && parent != root)
        {
            {
                const Mat4& parentAbs = parent->getAbsoluteTransformation();
                const Mat4& rootAbs   = root->getAbsoluteTransformation();
                const float zDot = rootAbs.m[8]  * parentAbs.m[8]
                                 + rootAbs.m[9]  * parentAbs.m[9]
                                 + rootAbs.m[10] * parentAbs.m[10];
                const Mat4& parentAbs2 = parent->getAbsoluteTransformation();       
                const Mat4& rootAbs2   = root->getAbsoluteTransformation();
                float xDot = rootAbs2.m[0] * parentAbs2.m[8]
                           + rootAbs2.m[1] * parentAbs2.m[9]
                           + rootAbs2.m[2] * parentAbs2.m[10];
                if (xDot < -1.0f)      xDot = -1.0f;
                else if (xDot > 1.0f)  xDot = 1.0f;
                stabilization = std::asin(xDot) * 57.295776f;                       
                if (zDot < 0.0f)
                    stabilization = 180.0f - stabilization;
            }
        }
        rotation.x -= stabilization;
    }
    applyRotation(rotation);
#endif
}

 
 
void RotationalBundle::setState()
{
    const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
    if (t->m_automaticReset)                                                                    
    {
        if (m_currentRotation.x > t->m_maxRotation.x)      m_currentRotation.x = t->m_maxRotation.x;
        else if (t->m_minRotation.x > m_currentRotation.x) m_currentRotation.x = t->m_minRotation.x;
        if (m_currentRotation.y > t->m_maxRotation.y)      m_currentRotation.y = t->m_maxRotation.y;
        else if (t->m_minRotation.y > m_currentRotation.y) m_currentRotation.y = t->m_minRotation.y;
        if (m_currentRotation.z > t->m_maxRotation.z)      m_currentRotation.z = t->m_maxRotation.z;
        else if (t->m_minRotation.z > m_currentRotation.z) m_currentRotation.z = t->m_minRotation.z;
    }
    applyStabilizedRotation();                                                  
}

 
 
 
 
 
void RotationalBundle::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
{
    const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
    const int m = static_cast<int>(message);
    switch (m)
    {
    case 3:
        if (t->m_startAutoRotateOnEnter)
            m_autoRotating = false;                                                             
        m_rotationInput.set(0.0f, 0.0f, 0.0f);
        if (t->m_restoreRotationOnExit)
        {
            setCurrentRotation(m_restoreRotation);                                              
            applyRotation(m_currentRotation);
        }
        updateRotationalSound(false, 0.0f);                                                     
        break;
    case 24:
        updateRotationalSound(false, 0.0f);                                                     
        break;
    case 2:
        if (t->m_startAutoRotateOnEnter)
        {
            m_autoRotating = true;
            m_rotationInput.set(0.0f, 0.0f, 0.0f);
        }
        break;
    }
    Bundle::handleMessage(message, player, flag);
}

 
 
void RotationalBundle::initNetworkableComp()
/* RECON: different 33:20969 */ {
    if (!m_template)
        return;
    if (m_template->getNetworkableInfo().compare("") != 0)
        return;
    setNetworkableComp(this, CID_RotationalBundleNetworkable);
}

 
 
namespace {
    inline float&       axisOf(Vec3& v, int axis)             /* RECON: unverified */ { return (&v.x)[axis]; }
    inline const float& axisOf(const Vec3& v, int axis)       /* RECON: unverified */ { return (&v.x)[axis]; }
    inline float dotRow(const Vec3& v, const float* row)
    /* RECON: unverified */ {
        return v.x * row[0] + v.y * row[1] + v.z * row[2];
    }
}

void RotationalBundle::calculateAndClipAngle(const RotationalBundleTemplate* t, int axis, float dt)
/* RECON: different 33:12245 */ {
#if DEDICATED && !defined(_MSC_VER)
    const rotation_axis_arithmetic::Settings settings={axisOf(t->m_acceleration,axis),axisOf(t->m_deAcceleration,axis),
        axisOf(t->m_continousRotationSpeed,axis),axisOf(t->m_maxSpeed,axis),axisOf(t->m_maxRotation,axis),
        axisOf(t->m_minRotation,axis),t->m_rememberExcessInput,t->m_snapToZeroOnNoInput,t->m_automaticReset,
        t->m_useDeAcceleration,t->m_capMaxSpeed};
    rotation_axis_arithmetic::step(settings,axisOf(m_rotationInput,axis),dt,*g_useOldRotBundle,*g_maxSpeedMod,
        axisOf(m_currentRotation,axis),axisOf(m_currentRotationalSpeed,axis),axisOf(m_excessInput,axis),m_byte189);
#else
    const float accel   = axisOf(t->m_acceleration, axis);               
    const float deAccel = axisOf(t->m_deAcceleration, axis);             
    const float contRot = axisOf(t->m_continousRotationSpeed, axis);     

    if (accel == 0.0f && contRot == 0.0f)
        return;

    float& rot    = axisOf(m_currentRotation, axis);                     
    float& speed  = axisOf(m_currentRotationalSpeed, axis);              
    float& excess = axisOf(m_excessInput, axis);                         

     
    float input;
    if (t->m_rememberExcessInput && excess * axisOf(m_rotationInput, axis) >= 0.0f)    
    {
        excess += axisOf(m_rotationInput, axis);
        if (excess > 40.0f)  excess = 40.0f;
        if (excess < -40.0f) excess = -40.0f;
        input = excess;
        if (input > 1.0f)       input = 1.0f;
        else if (input < -1.0f) input = -1.0f;
        excess -= input;
    }
    else
    {
        input  = axisOf(m_rotationInput, axis);
        excess = 0.0f;
    }

     
    if (t->m_snapToZeroOnNoInput)
    {
        if ((input < 0.05f && rot > 0.0f) || (input > -0.05f && rot < 0.0f))
            rot = 0.0f;
    }

     
    if (*g_useOldRotBundle == 1)
    {
        float target;
        if (t->m_automaticReset)
        {
            if (accel > 0.0f)       target =  input * axisOf(t->m_maxRotation, axis);    
            else if (accel < 0.0f)  target = -input * axisOf(t->m_maxRotation, axis);
            else                    target = 0.0f;
        }
        else
        {
            if (accel > 0.0f)       target =  input * axisOf(t->m_maxSpeed, axis);       
            else if (accel < 0.0f)  target = -input * axisOf(t->m_maxSpeed, axis);
            else                    target = 0.0f;
        }

        if (t->m_capMaxSpeed)                                                        
        {
            const float cap = axisOf(t->m_maxSpeed, axis) * *g_maxSpeedMod;
            if (target > cap)  target = cap;
            if (target < -cap) target = -cap;
        }

        if (t->m_automaticReset)
        {
             
            if (target > rot)
            {
                rot += fabsf(accel) * dt;
                if (rot > target) rot = target;
            }
            else if (rot > target)
            {
                rot -= fabsf(t->m_useDeAcceleration ? deAccel : accel) * dt;
                if (rot < target) rot = target;
            }
        }
        else
        {
             
            if (target > speed)
            {
                speed += fabsf(accel) * dt;
                if (speed > target) speed = target;
            }
            else if (speed > target)
            {
                speed -= fabsf(t->m_useDeAcceleration ? deAccel : accel) * dt;
                if (speed < target) speed = target;
            }
            rot += speed * dt;                        
            rot += contRot * dt;
        }

         
        const float maxRot = axisOf(t->m_maxRotation, axis);
        const float minRot = axisOf(t->m_minRotation, axis);                     
        if (maxRot == 0.0f && minRot == 0.0f)
        {
            if (rot > 180.0f)       rot -= 360.0f;
            else if (rot < -180.0f) rot += 360.0f;
            m_byte189 = false;
            return;
        }
        if (rot > maxRot) { rot = maxRot; return; }          
        if (rot < minRot) { rot = minRot; return; }
        m_byte189 = false;
        return;
    }

     
    bool synthesised = false;
    if (t->m_automaticReset)
    {
         
        if (fabsf(input) <= FLT_EPSILON && fabsf(rot) > FLT_EPSILON)
        {
            input = (rot > 0.0f) ? -1.0f : 1.0f;
            synthesised = true;
        }
    }

    float target;
    if (accel > 0.0f)       target =  input * axisOf(t->m_maxSpeed, axis);
    else if (accel < 0.0f)  target = -input * axisOf(t->m_maxSpeed, axis);
    else                    target = 0.0f;

     
     
    if (target >= 0.0f)
    {
        if (target > speed)
        {
            const bool useDe = t->m_useDeAcceleration && rot < 0.0f;
            speed += fabsf(useDe ? deAccel : accel) * dt;
            if (speed > target) speed = target;
        }
        else if (speed > target)
        {
            speed -= fabsf(t->m_useDeAcceleration ? deAccel : accel) * dt;
            if (speed < target) speed = target;
        }
    }
    else
    {
        if (speed > target)
        {
            const bool useDe = t->m_useDeAcceleration && rot > 0.0f;
            speed -= fabsf(useDe ? deAccel : accel) * dt;
            if (speed < target) speed = target;
        }
        else if (speed < target)
        {
            speed += fabsf(t->m_useDeAcceleration ? deAccel : accel) * dt;
            if (speed > target) speed = target;
        }
    }

     
    if (t->m_automaticReset && synthesised)
    {
        const float newRot = rot + speed * dt + contRot * dt;
        if ((newRot > 0.0f) != (rot >= 0.0f))        
        {
            speed = 0.0f;
            rot   = 0.0f;
        }
        else
        {
            rot = newRot;
        }
    }
    else
    {
        rot += speed * dt;
        rot += contRot * dt;
    }

     
     
    const float maxRot = axisOf(t->m_maxRotation, axis);
    if (fabsf(maxRot) > FLT_EPSILON)
    {
        if (rot > maxRot) rot = maxRot;
        else              m_byte189 = false;
    }
    const float minRot = axisOf(t->m_minRotation, axis);
    if (fabsf(minRot) > FLT_EPSILON)
    {
        if (rot < minRot) rot = minRot;
        else              m_byte189 = false;
        return;
    }
    if (rot > 180.0f)       rot -= 360.0f;
    else if (rot < -180.0f) rot += 360.0f;
    m_byte189 = false;
#endif
}

namespace {
    inline bool isSame(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper and its name chosen
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of the chosen helper
        const float* const p = &a.x; // [CHOSEN, not recovered] reads by pointer chosen by trial
        const float* const q = &b.x; // [CHOSEN, not recovered] reads by pointer chosen by trial
        return 1.1920929e-07f >= fabsf(p[0] - q[0]) // [CHOSEN, not recovered] reads by pointer chosen by trial
            && 1.1920929e-07f >= fabsf(p[1] - q[1]) // [CHOSEN, not recovered] reads by pointer chosen by trial
            && 1.1920929e-07f >= fabsf(p[2] - q[2]); // [CHOSEN, not recovered] reads by pointer chosen by trial
    } // [CHOSEN, not recovered] body of the chosen helper

    inline bool isDifferent(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper and its name chosen
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of the chosen helper
        return !isSame(a, b); // [CHOSEN, not recovered] negated result, listing has the xor
    } // [CHOSEN, not recovered] body of the chosen helper
}

void RotationalBundle::handleUpdate(float deltaTime, unsigned int flags) // [CHOSEN, not recovered] place in file chosen for register state
{
    SimpleObject::handleUpdate(deltaTime, flags);

    if (m_autoRotating && (flags & 4u) != 0)
        return;

    const RotationalBundleTemplate* const t =
        static_cast<const RotationalBundleTemplate*>(m_template);
    if (goToSleep(deltaTime))
        return;

    if (m_autoRotating || t->m_debugAutoRotate)
    {
        m_rotationInput.set(1.0f, 1.0f, 1.0f);
    }

    if (!getParent())
    {
        updateRotationalSound(true, 0.0f);
        return;
    }

    if (m_byte188)
    {
        m_byte188 = false;
        applyRotation(m_currentRotation);
        Vec3& forwardAxis = m_forwardAxis; // [CHOSEN, not recovered] reference local before the call
        const Mat4& transform = getAbsoluteTransformation();
        forwardAxis.set(transform.m[8], transform.m[9], transform.m[10]); // [CHOSEN, not recovered] set form of the axis copy
    }

    if (isSame(t->m_maxSpeed, Vec3(0.0f, 0.0f, 0.0f))) // [CHOSEN, not recovered] chosen helper
        return;

    if (t->m_lesserYawAtSpeedSet)
    {
        IPhysicsNode* const physics = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(getRootParent(this)));
        if (physics)
        {
            const Vec3& speed = physics->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)



            const float speedSq=((float)(rotation_arithmetic::squared(speed)));
            const float firstLimit=t->getLesserYawAtSpeed();
            const float limitSquared=(((t->getLesserYawAtSpeed()))*((firstLimit)));
            if ((((speedSq))>(limitSquared))) {
                const float firstRoot=((float)(drag_arithmetic::root((speedSq))));
                float& yaw=m_currentRotation.x; // [CHOSEN, not recovered] reference local, name guessed
                const float limit=(t->getLesserYawAtSpeed());
                const float secondRoot=drag_arithmetic::root((firstRoot));
                yaw=limit*secondRoot*yaw;
            }
#else
            const float speedSq = speed.x * speed.x + speed.y * speed.y + speed.z * speed.z;


            if (speedSq > t->m_lesserYawAtSpeed * t->m_lesserYawAtSpeed)
                m_rotationInput.x = t->m_lesserYawAtSpeed
                                  * std::sqrt(std::sqrt(speedSq))
                                  * m_rotationInput.x;
#endif
        }
        else
        {
            Debug(DebugTypeError, "Game/Objects/Base/RotationalBundle.cpp", 540).getStream()
                << "Object with LesserYawAtSpeed set needs root with physicsNode!";
        }
    }

    m_byte189 = true;
    const Vec3 before(m_currentRotation.x, m_currentRotation.y, m_currentRotation.z); // [CHOSEN, not recovered] constructor form of the copy

    if (axisOf(t->m_maxSpeed, 0) != 0.0f) calculateAndClipAngle(t, 0, deltaTime); // [CHOSEN, not recovered] read by axis chosen by trial
    if (axisOf(t->m_maxSpeed, 1) != 0.0f) calculateAndClipAngle(t, 1, deltaTime); // [CHOSEN, not recovered] read by axis chosen by trial
    if (axisOf(t->m_maxSpeed, 2) != 0.0f) calculateAndClipAngle(t, 2, deltaTime); // [CHOSEN, not recovered] read by axis chosen by trial

    if (t->m_automaticYawStabilization)
    {
        applyStabilizedRotation();
    }
    else if (isDifferent(m_currentRotation, before)) // [CHOSEN, not recovered] chosen helper
    {
        applyRotation(m_currentRotation);
    }

    Vec3& forwardAxis = m_forwardAxis; // [CHOSEN, not recovered] reference local before the call
    const Mat4& transform = getAbsoluteTransformation();
    forwardAxis.set(transform.m[8], transform.m[9], transform.m[10]); // [CHOSEN, not recovered] set form of the axis copy

    updateRotationalSound(true, 0.0f);
}

 
 
namespace { // [CHOSEN, not recovered] unnamed namespace and content invented
    inline IObjectComponent* findArmorComponent(IObject* node) // [CHOSEN, not recovered] invented helper, inlined parent walk
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of invented armor helper
        while (node) // [CHOSEN, not recovered] body of invented armor helper
        { // [CHOSEN, not recovered] body of invented armor helper
            IObjectComponent* armor = object_detail::LayoutAccess::armorComponent(node); // [CHOSEN, not recovered] body of invented armor helper
            if (armor) // [CHOSEN, not recovered] body of invented armor helper
                return armor; // [CHOSEN, not recovered] body of invented armor helper
            node = node->getParent(); // [CHOSEN, not recovered] body of invented armor helper
        } // [CHOSEN, not recovered] body of invented armor helper
        return 0; // [CHOSEN, not recovered] body of invented armor helper
    } // [CHOSEN, not recovered] body of invented armor helper

    const float g_silentLevel = 0.0f; // [CHOSEN, not recovered] named constant and its name

    inline int largestAxis(const float* v) // [CHOSEN, not recovered] invented helper, name and parameter
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of invented axis helper
        if (v[0] > v[1] && v[0] > v[2]) // [CHOSEN, not recovered] body of invented axis helper
            return 0; // [CHOSEN, not recovered] body of invented axis helper
        return v[1] > v[2] ? 1 : 2; // [CHOSEN, not recovered] body of invented axis helper
    } // [CHOSEN, not recovered] body of invented axis helper

    inline float clampTo(float value, float low, float high) // [CHOSEN, not recovered] invented helper, name and parameters
    /* RECON: unverified */ { // [CHOSEN, not recovered] body of invented clamp helper
        return low > value ? low : (value > high ? high : value); // [CHOSEN, not recovered] body of invented clamp helper
    } // [CHOSEN, not recovered] body of invented clamp helper
}

void RotationalBundle::updateRotationalSound(bool fromSpeed, float level)
/* RECON: different 33:64325 */ {
    if (!m_rotationSound || m_template->getClassID() == CID_LandingGearTemplate)
        return;
    const float& silentLevel = g_silentLevel; // [CHOSEN, not recovered] reference keeps constant in memory
    if (fromSpeed || level != silentLevel) // [CHOSEN, not recovered] constant read from memory, name
    {
        IObjectComponent* armor = findArmorComponent(this); // [CHOSEN, not recovered] invented helper, local name
        if (armor && static_cast<IArmorGLComp*>(armor)->isDestroyed())
            return;
    }
    float target = 0.0f;
    if (fromSpeed)
    {
        if (!m_byte189)
        {
            const RotationalBundleTemplate* t = static_cast<const RotationalBundleTemplate*>(m_template);
#if DEDICATED && !defined(_MSC_VER)
            float speed[3]; // [CHOSEN, not recovered] array local and its name
            speed[0] = fabsf(m_currentRotationalSpeed.x) + fabsf(t->m_continousRotationSpeed.x); // [CHOSEN, not recovered] element store and operand order
            speed[1] = fabsf(m_currentRotationalSpeed.y) + fabsf(t->m_continousRotationSpeed.y); // [CHOSEN, not recovered] element store and operand order
            speed[2] = fabsf(m_currentRotationalSpeed.z) + fabsf(t->m_continousRotationSpeed.z); // [CHOSEN, not recovered] element store and operand order
            const int axis = largestAxis(speed); // [CHOSEN, not recovered] invented helper, local name
            const float range = fabsf(axisOf(t->m_maxSpeed, axis)) + fabsf(axisOf(t->m_continousRotationSpeed, axis)); // [CHOSEN, not recovered] file helper for indexed read
            target = range > 0.0f ? speed[axis] / (range * 3.0f) : 0.0f; // [CHOSEN, not recovered] conditional expression form
#else
            const float a[3] = {
                std::fabs(t->m_continousRotationSpeed.x) + std::fabs(m_currentRotationalSpeed.x),
                std::fabs(t->m_continousRotationSpeed.y) + std::fabs(m_currentRotationalSpeed.y),
                std::fabs(t->m_continousRotationSpeed.z) + std::fabs(m_currentRotationalSpeed.z) };
            int axis;
            if (a[0] > a[1] && a[0] > a[2]) axis = 0;
            else                            axis = (a[1] <= a[2]) ? 2 : 1;
            const float* maxSpeed   = &t->m_maxSpeed.x;
            const float* continuous = &t->m_continousRotationSpeed.x;
            const float range = std::fabs(maxSpeed[axis]) + std::fabs(continuous[axis]);
            if (range > 0.0f)
                target = a[axis] / (range * 3.0f);
#endif
        }
    }
    else
    {
        target = std::fabs(level);
        if (level == 0.0f)
        {
            m_soundValue = 0.0f;
            m_dword190 = 0.0f;
        }
    }
    if (!m_byte194)                                                                   
    {
        if (target > 0.000099999997f)
        {
            m_rotationSound->play();                                                  
            m_byte194 = true;
            m_soundValue = 0.000099999997f;
        }
    }
    if (m_byte194)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float v = clampTo(smooth_in_out(m_soundValue, target, &m_dword190, // [CHOSEN, not recovered] invented clamp helper, local name
                                              *g_smoothTime, 0.033333335f), 0.0f, 1.0f); // [CHOSEN, not recovered] limits passed to clamp helper
        m_soundValue = v; // [CHOSEN, not recovered] form and constant guessed, not exact
        if (v <= 0.000049999999f) // [CHOSEN, not recovered] form and constant guessed, not exact
#else
        float v = smooth_in_out(m_soundValue, target, reinterpret_cast<float*>(&m_dword190),
                                *g_smoothTime, 0.033333335f);
        if (v < 0.0f) v = 0.0f; else if (v > 1.0f) v = 1.0f;
        m_soundValue = v;
        if (v <= 0.000049999999f)
#endif
        {
            m_rotationSound->stop();                                                  
            m_byte194 = false;
            m_soundValue = 0.0f;
            m_dword190 = 0.0f;
        }
    }
}

 
void RotationalBundle::setCurrentRotation(const Vec3& rotation)
{
    Vec3& dst = m_currentRotation;
    const float x = rotation.x;
    const float y = rotation.y;
    const float z = rotation.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}
const Vec3& RotationalBundle::getCurrentRotation() const               { return m_currentRotation; }
void RotationalBundle::setCurrentRotationalSpeed(const Vec3& speed)
{
    Vec3& dst = m_currentRotationalSpeed;
    const float x = speed.x;
    const float y = speed.y;
    const float z = speed.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}
const Vec3& RotationalBundle::getCurrentRotationalSpeed() const        { return m_currentRotationalSpeed; }
const Mat4& RotationalBundle::getTransform()                           { return getAbsoluteTransformation(); }    
const Vec3* RotationalBundle::getVelocity()                      { return 0; }

 
void RotationalBundle::initSoundTemplates(RotationalBundleTemplate* objectTemplate)
{
    hfe::SoundObjectTemplate* s =
        static_cast<hfe::SoundObjectTemplate*>(objectTemplate->addSoundTemplate("RotationRpm"));
    s->impl()->setIs3dSound(true);
    s->impl()->setLoopCount(0);
    s->impl()->setMinDistance(0.5f);
}


 
 
 
inline IPlayerControlObject* findRotationalInputController(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

inline float readMappedInput(const io::PlayerInput& in, io::PlayerInputMap index)
/* RECON: unverified */ {
    const int i = static_cast<int>(index);
    return i <= 63 && in.isMapped(i) ? in.inputs[i] : 0.0f;
}

inline float rotationalInputSign(float value)
/* RECON: unverified */ {
    return value > 0.0f ? 1.0f : (value < 0.0f ? -1.0f : 0.0f);
}

 
 
bool RotationalBundle::goToSleep(float deltaTime)
/* RECON: different 33:21877 */ {
    if (m_rotatesContinuously)                                       
        return false;

    IPlayerControlObject* pco = findRotationalInputController(this);
    if (pco && pco->isOccupied())                                    
        return false;

    const RotationalBundleTemplate* const t =
        static_cast<const RotationalBundleTemplate*>(m_template);

    bool idle = false;
    if (!m_rotatesContinuously)
        idle = !m_autoRotating;                                      

    if (idle
        && std::fabs(m_rotationInput.x) <= 1.1920929e-07f
        && std::fabs(m_rotationInput.y) <= 1.1920929e-07f
        && std::fabs(m_rotationInput.z) <= 1.1920929e-07f)
    {
        Vec3 coast;
        coast.x = std::fabs(m_currentRotationalSpeed.x) + std::fabs(t->m_continousRotationSpeed.x);
        coast.y = std::fabs(m_currentRotationalSpeed.y) + std::fabs(t->m_continousRotationSpeed.y);
        coast.z = std::fabs(m_currentRotationalSpeed.z) + std::fabs(t->m_continousRotationSpeed.z);
        if (coast.x * coast.x + coast.y * coast.y + coast.z * coast.z >= 0.0000000099999991f)
        {
            m_inputRegulateAmount = 0.5f;
            return false;
        }
        m_inputRegulateAmount -= deltaTime;                      
        if (m_inputRegulateAmount <= 0.0f)
        {
            m_inputRegulateAmount = 0.0f;
            if ((getFlags() & 0x800u) != 0)
            {
                updateFlags(0, 0x800u);                          
                return true;
            }
        }
        return false;
    }

     
     
    m_inputRegulateAmount = 0.5f;
    if ((getFlags() & 0x800u) == 0
        && t->getClassID() != CID_CameraTemplate
        && t->getClassID() != CID_EngineTemplate)
        updateFlags(0x800u, 0);
    return false;
}

void RotationalBundle::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                         float dt, unsigned int flags)
{

    if (player && m_inputOwner == player)
    {
        io::PlayerInput& victim = const_cast<io::PlayerInput&>(input);
        for (unsigned int i = 0; i <= 63; ++i)
            victim.inputs[i] = 0.0f;
        m_rotationInput.set(0.0f, 0.0f, 0.0f);
        return;
    }

    IPlayerControlObject* pco = findRotationalInputController(this);
    IObject* pcoObject = static_cast<IObject*>(pco->queryInterface(IID_IObject));

    const RotationalBundleTemplate* t =
        static_cast<const RotationalBundleTemplate*>(getTemplate());


    const bool pcoIsRoot = (pcoObject && !pcoObject->getParent());
    if (pcoIsRoot)
    {
        updateRegulate(m_regulate, dt);
    }
    else
    {
        m_regulate.set(0.0f, 0.0f, 0.0f);
    }


    const float yaw = readMappedInput(input, t->getInputToYaw());
    const float pitch = readMappedInput(input, t->getInputToPitch());
    const float roll = readMappedInput(input, t->getInputToRoll());
    m_rotationInput.set(yaw, pitch, roll);

    if (
#if DEDICATED && !defined(_MSC_VER)
        (pcoObject && !pcoObject->getParent())
#else
        pcoIsRoot
#endif
        || !(flags & 4u))
    {
        for (int k = 0; k < 3; ++k)
        {
            if (axisOf(m_rotationInput, k) == 0.0f ||
                (rotationalInputSign(axisOf(m_rotationInput, k)) == rotationalInputSign(axisOf(m_regulate, k)) &&
                 fabsf(axisOf(m_rotationInput, k)) < fabsf(axisOf(m_regulate, k))))
            {
                axisOf(m_rotationInput, k) = axisOf(m_regulate, k);
            }
        }
    }


    if (!(getFlags() & 0x800u))
    {
#if DEDICATED && !defined(_MSC_VER)

        if (t->getClassID()!=CID_CameraTemplate && t->getClassID()!=CID_EngineTemplate)
#else
        const unsigned int cid = t->getClassID();
        if (cid != CID_CameraTemplate && cid != CID_EngineTemplate)
#endif
        {
            updateFlags(2048u, 0u);
            m_inputRegulateAmount = 0.5f;
        }
    }
}

 
 
 
 
void RotationalBundle::updateRegulate(Vec3& out, float deltaTime) const
{
    out.x = 0.0f;
    out.y = 0.0f;
    out.z = 0.0f;

    IPhysicsNode* const physics = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(getRootParent(this)));           
    if (!physics)
        return;

    const RotationalBundleTemplate* const t =
        static_cast<const RotationalBundleTemplate*>(getTemplate());              
    if (t->m_regulateYaw.x == 0.0f &&
        t->m_regulatePitch.x == 0.0f &&
        t->m_regulateRoll.x == 0.0f)
        return;

    const Vec3 scale(t->m_regulateYaw.x, t->m_regulatePitch.x,
                     t->m_regulateRoll.x);
    const Vec3 perSecond(t->m_regulateYaw.y, t->m_regulatePitch.y,
                         t->m_regulateRoll.y);

    Mat4 relative;
    setMatrixIdentity(relative);

    const Mat4& rootInverse = getRootParent(this)->getInvAbsoluteTransformation();
    const Mat4& absolute = getAbsoluteTransformation();
    relative.mult(absolute, rootInverse);

    const Vec3& rotationalSpeed = physics->getRotationalSpeed();                  
    const Vec3 local(
        relative.m[0] * rotationalSpeed.x + relative.m[4] * rotationalSpeed.y + relative.m[8] * rotationalSpeed.z,
        relative.m[1] * rotationalSpeed.x + relative.m[5] * rotationalSpeed.y + relative.m[9] * rotationalSpeed.z,
        relative.m[2] * rotationalSpeed.x + relative.m[6] * rotationalSpeed.y + relative.m[10] * rotationalSpeed.z);
    const float inverseDt = 1.0f / deltaTime;
    const Vec3 acceleration(local.x * inverseDt, local.y * inverseDt,
                            local.z * inverseDt);

    const Mat4& rootTransform = getRootParent(this)->getAbsoluteTransformation();

     
    const Vec3 speed(dotRow(local, rootTransform.m + 4),
                     dotRow(local, rootTransform.m),
                     dotRow(local, rootTransform.m + 8));

    const Vec3 accel(dotRow(acceleration, rootTransform.m + 4),
                     dotRow(acceleration, rootTransform.m),
                     dotRow(acceleration, rootTransform.m + 8));

    float* const axis = &out.x;
    for (int i = 0; i < 3; ++i)
    {
        const float value = axisOf(scale, i) *
            (axisOf(speed, i) + axisOf(perSecond, i) * axisOf(accel, i));
        axis[i] = value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
    }
}

 
 
 
 
 
namespace {
    inline IPlayerControlObject* findPlayerControlObject(IObject* node)
    /* RECON: unverified */ {
        while (node)
        {
            IPlayerControlObject* pco = static_cast<IPlayerControlObject*>(
                node->queryInterface(IID_IPlayerControlObject));
            if (pco)
                return pco;
            node = object_detail::LayoutAccess::parent(node);
        }
        return 0;
    }

    inline void setMappedInput(io::PlayerInput& input, io::PlayerInputMap index, float value)
    /* RECON: unverified */ {
        if (static_cast<unsigned int>(index) >= 64u)
        {
            Debug(DEBUGTYPE_6, "IO/Input/Input.h", 191)
                << "1 setInput out of range: " << index << ". Max is: " << 64UL; // [CHOSEN, not recovered] return removed after this, behaviour unconfirmed
        }

        const int i = static_cast<int>(index);
        if (i > 63)
            return;
        if ((input.mappingFlags >> i) & 1)
            input.inputs[i] = value;
    }
}

void RotationalBundle::preHandlePlayerInput(io::PlayerInput& input, float dt) const
/* RECON: different 33:39506 */ {
    IPlayerControlObject* const pco =
        findPlayerControlObject(const_cast<RotationalBundle*>(this));
    IObject* const pcoObject = static_cast<IObject*>(pco->queryInterface(IID_IObject));
    if (!object_detail::LayoutAccess::parent(pcoObject))
        return;

    static Vec3 regulateYPR;
    updateRegulate(regulateYPR, dt);
    if (0.0f >= regulateYPR.x * regulateYPR.x
              + regulateYPR.y * regulateYPR.y
              + regulateYPR.z * regulateYPR.z)
        return;
    const RotationalBundleTemplate* const t =
        static_cast<const RotationalBundleTemplate*>(m_template);
    const io::PlayerInputMap axes[] = {t->getInputToYaw(), t->getInputToPitch(), t->getInputToRoll()};
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (axes[i] == io::PINone)
            continue;
        if (axisOf(regulateYPR, i) == 0.0f)
            continue;

        const float current = readMappedInput(input, axes[i]);
        if (current != 0.0f
            && !((current > 0.0f ? 1.0f : (current < 0.0f ? -1.0f : 0.0f))
                 == (axisOf(regulateYPR, i) > 0.0f ? 1.0f : (axisOf(regulateYPR, i) < 0.0f ? -1.0f : 0.0f))
                 && std::fabs(current) < std::fabs(axisOf(regulateYPR, i))))
            continue;

        setMappedInput(input, axes[i], axisOf(regulateYPR, i));
    }
}

float RotationalBundleTemplate::getLesserYawAtSpeed() const { return m_lesserYawAtSpeed; } // [CHOSEN, not recovered] out of line proven, place in this file chosen

}  
}  
}  

static int stub_end(int*) /* RECON: stub 33:1825 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
