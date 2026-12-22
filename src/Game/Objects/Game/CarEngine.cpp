/* RECON: partial 33:2636 */ #line 1 "Game/Objects/Game/CarEngine.cpp"
 
 
 
 

#include "CarEngine.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Physics/EngineArithmetic.h"
#include "../../../Physics/ResponseArithmetic.h"

#include <cmath>
#include <cstring>
#include <limits>

#include "../../../Core/IBase.h"
#include "../../../Core/Ids.h"
#include "../../../Game/Utility/Vars.h"
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Math/Mat4.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Scene/Object/ObjectUtil.h"
#include "../EngineTemplate.h"
#include "../IObjectComponent.h"
#include "../IWindAffector.h"
#include "../ObjectLayoutAccess.h"
#include "../Visual/LightSource.h"
#include "../Visual/LightSourceTemplate.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;                               

namespace {
     
     
    const float g_gearRatios[6] = { 0.0f, 4.0f, 2.0f, 1.5f, 1.25f, 1.0f };

     
    float* const g_engineInertia  = hfe::Vars::getFloat("engine-inertia", 0.05f);
    int*   const g_debugEngine    = hfe::Vars::getInt("debug-engine", 0);
    float* const g_engineInertia3 = hfe::Vars::getFloat("engine-inertia3", 0.96f);
    float* const g_engineInertia2 = hfe::Vars::getFloat("engine-inertia2", 0.99f);
    const float g_upshiftSlope = 0.174f;                     

    inline bool signedLowByteIsNegative(int value)
    /* RECON: unverified */ {
         
         
        return (static_cast<unsigned int>(value) & 0x80u) != 0;
    }

    inline float clampFloat(float value, float low, float high)
    /* RECON: unverified */ {
         
         
         
        if (value >= high)
            value = high;
        if (!(value >= low))
            value = low;
        return value;
    }

    inline float dot3(const Vec3& a, const Vec3& b)
    /* RECON: unverified */ {
         
#if !DEDICATED || defined(_WIN32)
        return ((((((a.z)*(b.z)))+(((a.y)*(b.y)))))+(((a.x)*(b.x))));
#else
        return ((((((a.y)*(b.y)))+(((a.x)*(b.x)))))+(((a.z)*(b.z))));
#endif
    }

    inline Vec3 scaled(const Vec3& value, float factor)
    /* RECON: unverified */ {
        Vec3 result( ((float)(((value.x)*(factor)))),
            ((float)(((value.y)*(factor)))),((float)(((value.z)*(factor)))) );
        return result;
    }

    IPlayerControlObject* findParentPlayerControlObject(IObject* object)
    /* RECON: unverified */ {
        while (object)
        {
            if (void* const pco = object->queryInterface(IID_IPlayerControlObject))
                return static_cast<IPlayerControlObject*>(pco);
            object = object->getParent();
        }
        return 0;
    }

    inline void windAffectorSetActive(IObjectComponent* windAffector, bool active)
    /* RECON: unverified */ {
        static_cast<IWindAffector*>(windAffector)->setIsActive(active);
    }
}

 
CarEngine::CarEngine(const EngineTemplate* objectTemplate)
    : EngineBase(objectTemplate)
    , m_gearChange(0), m_gearChangeRatio(0.0f)
{
}

CarEngine::~CarEngine() {}                                                            

void CarEngine::reset()
{
    m_gearChange = 0;
    m_gearChangeRatio = 0.0f;
    EngineBase::reset();
}

 
 
 
void CarEngine::revDownEngine(float targetInput, float dt)
/* RECON: different 33:18303 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    if (!(((((m_input))>((targetInput))) && (((m_input))>((0)))) ||
          ((((targetInput))>((m_input))) && (((m_input))<((0)))))) return;
    float inertia=*g_engineInertia2;
    if (m_byte1DC) m_input=((float)((((m_input))*((0.9f)))));
    if (!signedLowByteIsNegative(m_template->getEngineType()) &&
        !(((std::numeric_limits<float>::epsilon()))>=(fabsf((((m_gearChangeRatio))-((1))))))) {
        const float input=m_input;
        const float exponent=((float)((((dt))/((m_template->m_gearChangeTime)))));
        m_input=((float)((((powf(m_gearChangeRatio,exponent)))*((input)))));  
    }
    if ((((std::fabs(m_rotationInput.z)))<((0.05f)))) inertia=*g_engineInertia3;
    m_input=((float)((((inertia))*((m_input)))));
#else
    if (!((m_input > targetInput && m_input > 0.0f)
       || (targetInput > m_input && m_input < 0.0f)))
        return;

    float inertia = *g_engineInertia2;
    if (m_byte1DC == true)
        m_input *= 0.9f;

    if (!signedLowByteIsNegative(m_template->getEngineType())
        && !(std::fabs(m_gearChangeRatio - 1.0f)
             <= std::numeric_limits<float>::epsilon()))
    {
        m_input *= std::pow(m_gearChangeRatio, dt / m_template->m_gearChangeTime);
    }

    if (std::fabs(m_rotationInput.z) < 0.05f)
        inertia = *g_engineInertia3;
    m_input *= inertia;
#endif
}

 
 
 
void CarEngine::applyBrakes(float throttle, float threshold)
/* RECON: different 33:37695 */ {
    const int requested = throttle < -threshold ? -1 : (throttle > threshold ? 1 : 0);
    const int current = m_input < -threshold ? -1 : (m_input > threshold ? 1 : 0);
    m_byte1DC = requested + current == 0;
}

 
 
 
 
 
void CarEngine::handleUpdate(float dt, unsigned int flags)
/* RECON: different 33:29720 */ {
    
    const bool skipSound = (flags & 4u) != 0;
    if (!skipSound && m_float1F4 > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float remaining=(((m_float1F4))-((dt)));
        m_float1F4=((float)(remaining));
        if (((remaining)<=((0))))
#else
        m_float1F4 -= dt;
        if (m_float1F4 <= 0.0f)
#endif
        {
            m_float1F4 = -1.0f;
            updateFlags(0u, 0x800u);
            return;
        }
    }

    IObject* const root = getRootParent(this);                                   
    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(root));

    if (!m_byte208)
    {
        if ((m_template->getEngineType() & 0x20) != 0 && m_engineRunning)
        {
            const float mappedInput = m_template->m_remoteEngineInput == io::PINone
                                    ? m_rotationInput.z : m_rotationInput.x;
            const bool decrease = m_template->m_decreaseAngleToZero
                               && mappedInput < 0.07f
                               && std::fabs(physicsNode->getPositionalSpeed().y)
                                    < m_template->m_decreaseAngleToZeroVerticalVel;
            const float direction = m_template->m_acceleration.z > 0.0f ? 1.0f : -1.0f;
            float wantedAngle;
            float attackSpeed;
            if (decrease)
            {
                wantedAngle = 0.0f;
                attackSpeed = m_template->m_decreaseAngleToZeroSpeed;
            }
            else
            {
                const float defaultAngle = m_template->getDefaultAngleOfAttack();
                const float maxAngle = m_template->getMaxAngleOfAttack();
                wantedAngle = mapInputToWantedAngle(
                    direction * m_rotationInput.z, maxAngle, defaultAngle);
                attackSpeed = m_template->m_attackSpeed;
            }
#if DEDICATED && !defined(_MSC_VER)
             
            m_currentAngle=attackSpeed>0 ? ((float)(mapWantedAngleToAngle(wantedAngle,dt,m_currentAngle,attackSpeed))) : wantedAngle;
#else
            if (attackSpeed > 0.0f)
                wantedAngle = mapWantedAngleToAngle(wantedAngle, dt, m_currentAngle, attackSpeed);
            m_currentAngle = wantedAngle;
#endif
             
            m_rotationInput.z = m_template->m_acceleration.z > 0.0f ? 1.0f : -1.0f;
        }

         
        if ((m_template->getEngineType() & 0x10) != 0)
            m_rotationInput.z = 1.0f;
    }

    if (!getParent())
        return;

    if (m_byte208)
    {
        m_rotationInput.x = 0.0f;
        m_rotationInput.y = 0.0f;
         
        std::memcpy(&m_rotationInput.z, &m_dword204, sizeof(m_rotationInput.z));
    }

    const float requestedInput = m_rotationInput.z;
    m_rotationInput.z *= m_soundInput;

    if (m_template->m_maxSpeed.x != 0.0f) calculateAndClipAngle(m_template, 0, dt);
    if (m_template->m_maxSpeed.y != 0.0f) calculateAndClipAngle(m_template, 1, dt);
    if (m_template->m_maxSpeed.z != 0.0f) calculateAndClipAngle(m_template, 2, dt);

    const float nextRotationalInput = m_rotationInput.z;
    float xRotationRatio = 0.0f;
    if (m_template->m_maxRotation.x > 0.0f)
        xRotationRatio = m_currentRotation.x / m_template->m_maxRotation.x;
    m_rotationInput.z = requestedInput;

    applyBrakes(requestedInput,
        signedLowByteIsNegative(m_template->getEngineType()) ? 0.04f : 0.1f);

    float nextInput = (nextRotationalInput);
    if (!m_byte208)
    {
        if ((m_template->getEngineType() & 0x20) != 0 && m_template->m_constantRpm)
        {
            nextInput = 1.0f;
        }
        else
        {
            const float averageRpm = m_dword1F0 > 0
#if !DEDICATED || defined(_WIN32)
                ? ((float)(((m_dword1EC)/((m_dword1F0))))) : 0.0f;
#else
                ? ((float)(((m_dword1EC)/(static_cast<float>(m_dword1F0))))) : 0.0f;
#endif
            m_dword1EC = 0.0f;
            m_dword1F0 = 0;

             
            if (signedLowByteIsNegative(m_template->getEngineType()))
            {
                revDownEngine(nextRotationalInput, dt);

                if (std::fabs(m_input) < 0.05f)
                {
                    if (m_gear == 1 && requestedInput < -0.5f)
                        m_gearChange = -1;
                    else if (m_gear == 0 && requestedInput > -0.05f)
                        m_gearChange = 1;
                }

                 
                 
                float wheelInput = ((((std::fabs(averageRpm))-(m_template->m_newCar2MinRpm)))/(((m_template->m_newCar2MaxRpm)-(m_template->m_newCar2MinRpm))));
                if (!(wheelInput > (0.0f)))
                    wheelInput = 0.0f;                               
                nextInput = ((((wheelInput)*(m_soundInput)))+(((std::fabs(m_input))*(((1.0f)-(m_soundInput))))));
                if (m_gear == 0)
                    nextInput = -nextInput;
            }
            else
            {
                revDownEngine(nextRotationalInput, dt);

                 
                 
                 
#if !DEDICATED || defined(_WIN32)
                const float firstRatio = ((float)((getGearRatio(m_gear))));
                const float secondRatio = ((float)((getGearRatio(m_gear))));
                const float numerator = ((float)((((((((getCurrentTorque()))*(secondRatio)))*(firstRatio)))*(*g_engineInertia))));
#else
                float numerator = ((float)((((getCurrentTorque()))*(*g_engineInertia))));
                numerator = ((float)((((getGearRatio(m_gear)))*(numerator))));
                numerator = ((float)((((getGearRatio(m_gear)))*(numerator))));
#endif
                const float baseRatio = ((float)((getGearRatio(1))));
                const float denominator = (((getGearRatio(1)))*(baseRatio));
#if !DEDICATED || defined(_WIN32)
                const float factor = ((((numerator)/(denominator)))*(0.0016666667f));
#else
                const float factor = ((((numerator)/(denominator)))/(600.0f));
#endif
                nextInput = ((m_input)+(((((nextRotationalInput)-(averageRpm)))*(factor))));
#if !DEDICATED || defined(_WIN32)
                nextInput = (clampFloat(((float)(nextInput)), -1.0f, 1.0f));
#else
                if (nextInput < (-1.0f)) nextInput = -1.0f;
                if (nextInput > (1.0f)) nextInput = 1.0f;
#endif
            }
        }
    }

#if DEDICATED && !defined(_WIN32)
    nextInput = (((float)(nextInput)));
#endif

    if (!m_engineRunning)
    {
        if (m_windAffector)
            windAffectorSetActive(m_windAffector, false);
        nextInput = 0.0f;
        if (!m_byte208)
        {
            m_input = 0.0f;
            m_currentAngle = 0.0f;
        }
    }

     
    if (!(nextInput < (1.2f))) nextInput = 1.2f;
    if (nextInput < (-1.0f)) nextInput = -1.0f;
#if DEDICATED && !defined(_WIN32)
    nextInput = (((float)(nextInput)));
#endif
    if (m_template->m_heatIncrement > 0.0f)
    {
        const float heated = ((((m_template->m_heatIncrement)*(fabsf(nextInput))))+(m_heat));
        m_heat = ((float)(heated));
        const float heat = ((heated)-(m_template->m_coolingFactor));
        m_heat = ((float)(heat));
        if (heat >= (1.0f))
        {
            m_engineRunning = false;
            nextInput = 0.0f;
            m_heat = 1.0f;
        }
        else if (heat < (0.0f))
        {
            m_heat = 0.0f;
        }
    }

    if (!m_byte208)
    {
#if DEDICATED && !defined(_WIN32)
        m_float1D4 = xRotationRatio;  
#endif
        m_input = ((float)(nextInput));
#if !DEDICATED || defined(_WIN32)
        m_float1D4 = xRotationRatio;
#endif
    }

     
     
    const int pendingChange = m_gearChange;
    if (m_soundInput < 1.0f || pendingChange != 0 || m_byte1DC == true)
    {
         
         
#if !DEDICATED || defined(_WIN32)
        const float halfStep = ((dt)/(m_template->m_gearChangeTime));
        const float clutchStep = ((halfStep)+(halfStep));
#else
        const float clutchStep = ((((dt)+(dt)))/(m_template->m_gearChangeTime));
#endif
        if (pendingChange != 0 || m_byte1DC == true)
        {
            float clutch = ((m_soundInput)-(clutchStep));
            if (clutch < (0.0f)) clutch = 0.0f;
            m_soundInput = ((float)(clutch));
        }
        else
        {
            float clutch = ((m_soundInput)+(clutchStep));
            if (!(clutch < (1.0f))) clutch = 1.0f;
            if (clutch > (0.95f))
                m_gearChangeRatio = 1.0f;
            m_soundInput = ((float)(clutch));
        }
    }

    if (!m_byte208 && m_byte1DC == true
        && m_soundInput < 0.05f && m_input < 0.1f)
        m_gear = 1;

    if (pendingChange != 0 && m_soundInput <= 0.05f)
    {
#if DEDICATED && !defined(_MSC_VER)
        m_gear=engine_arithmetic::shiftedGear(m_gear,pendingChange);
#else
        m_gear += pendingChange;
#endif
        m_gearChange = 0;
    }

    bool skipDownshift = false;
    if (m_input > m_template->m_gearUp
        && m_gear < m_template->m_numberOfGears
        && m_soundInput > 0.95f)
    {
         
         
        skipDownshift = true;
        IPhysicsNode* const rootPhysicsNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(getRootParent(this)));
        const Mat4& transform = getAbsoluteTransformation();
        const Vec3& forward = *reinterpret_cast<const Vec3*>(transform.m+8);
        bool shift = forward.y < g_upshiftSlope;
        if (!shift)
        {
            const float velocity = dot3(rootPhysicsNode->getPositionalSpeed(), forward);
             
             
            shift = velocity <= (0.0f);
        }
        if (shift)
        {
            m_gearChange = 1;
             
#if !DEDICATED || defined(_WIN32)
            const float current = ((float)((getGearRatio(m_gear))));
            m_gearChangeRatio = ((float)((((getGearRatio(m_gear + 1)))/(current))));
#else
            const float target = ((float)((getGearRatio(m_gear + 1))));
            m_gearChangeRatio = ((float)(((target)/((getGearRatio(m_gear))))));
#endif
        }
    }

    if (!skipDownshift)
    {
         
#if !DEDICATED || defined(_WIN32)
        const float current = ((float)((getGearRatio(m_gear))));
        const float target = (getGearRatio(m_gear - 1));
        const float downProbe = ((target)*(((m_input)/(current))));
#else
        const float targetInput = ((float)((((getGearRatio(m_gear - 1)))*(m_input))));
        const float downProbe = ((targetInput)/((getGearRatio(m_gear))));
#endif
        if (downProbe < (0.55f) && m_gear > 1 && m_soundInput > 0.95f)
        {
            m_gearChange = -1;
#if !DEDICATED || defined(_WIN32)
            const float currentRatio = ((float)((getGearRatio(m_gear))));
            m_gearChangeRatio = ((float)((((getGearRatio(m_gear - 1)))/(currentRatio))));
#else
            const float targetRatio = ((float)((getGearRatio(m_gear - 1))));
            m_gearChangeRatio = ((float)(((targetRatio)/((getGearRatio(m_gear))))));
#endif
        }
    }

    if (!skipSound)
        updateEngineSound();

    if (m_lightSource)
    {
        const LightSourceTemplate* const lightTemplate =
#if DEDICATED && !defined(_MSC_VER)
            static_cast<const LightSourceTemplate*>(object_detail::LayoutAccess::objectTemplate(m_lightSource));
#else
            static_cast<const LightSourceTemplate*>(m_lightSource->getTemplate());
#endif
        if (lightTemplate->getAffectingType() == 2)
            static_cast<LightSource*>(m_lightSource)->setAttenuationIntensity(
                ((float)(((((std::fabs(m_soundRpm))*(0.9f)))+(0.1f)))));  
    }

    m_float1CC = m_float1C8;
    m_float1C8 = 0.0f;
    m_float1D0 = 0.0f;

    if (std::fabs(m_rotationInput.z) > 0.001f || std::fabs(m_input) >= 0.05f)
    {
        if (physicsNode->getIsSleeping() == true)
            physicsNode->setIsAwake();
    }

    IPlayerControlObject* const pco = findParentPlayerControlObject(this);
    if (!pco || !pco->getIsSprinting())
        return;

    IHeightmapCluster* const heights = static_cast<IHeightmapCluster*>(heightmapCluster);
     
    const float waterZ = getAbsolutePosition().z;
    const float waterX = getAbsolutePosition().x;
    const float water = heights->getWaterLevelInWorldCoords(waterX, waterZ);
    const float terrainZ = getAbsolutePosition().z;
    const float terrainX = getAbsolutePosition().x;
#if DEDICATED && !defined(_MSC_VER)
    const float terrain = ((float)(heights->getHeightInWorldCoords(terrainX, terrainZ)));  
#else
    const float terrain = static_cast<float>(heights->getHeightInWorldCoords(terrainX, terrainZ));
#endif
    IObject* const sprintRoot = getRootParent(this);
    IPhysicsNode* const sprintNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(sprintRoot));
    if (!sprintNode || !(terrain > water))
        return;

    const Mat4& transform = getAbsoluteTransformation();
    Vec3 sprintForce( transform.m[8], transform.m[9], transform.m[10] );
    float gearDampen = 0.0f;
    switch (m_gear)
    {
        case 1: gearDampen = m_template->m_sprintGear1Dampen; break;
        case 2: gearDampen = m_template->m_sprintGear2Dampen; break;
        case 3: gearDampen = m_template->m_sprintGear3Dampen; break;
        case 4: gearDampen = m_template->m_sprintGear4Dampen; break;
        case 5: gearDampen = m_template->m_sprintGear5Dampen; break;
        default: break;
    }
     
     
    float sprintScale = gearDampen > 0.0f ? ((12.0f)/(gearDampen)) : (0.0f);
#if !DEDICATED || defined(_WIN32)
    sprintScale = (((float)(sprintScale)));
#endif
    sprintForce = scaled(sprintForce, sprintScale);
    sprintForce = scaled(sprintForce, pco->getSprintFactor());

    if (m_gear == m_template->m_numberOfGears)
    {
#if !DEDICATED || defined(_WIN32)
        const float factor = (((float)(((1.0f)-(clampFloat(m_input,0.0f,1.0f))))));
#else
         
        float input=m_input;
        if (input<0.0f) input=0.0f;
        if (input>1.0f) input=1.0f;
        const float factor = ((1.0f)-(input));
#endif
        sprintForce = scaled(sprintForce,factor);
    }

    float inAirModifier = 1.0f;
    ICollisionMesh* const collisionMesh = static_cast<ICollisionMesh*>(
        object_detail::LayoutAccess::collisionMesh(getRootParent(this)));
    if (collisionMesh && collisionMesh->hasLod(1))
    {
        const LocalBoundingBox* const box = collisionMesh->getBoundingBox(1);
        const Vec3& rootPosition = getRootParent(this)->getAbsolutePosition();
        if (((((box->m_min.y)+(rootPosition.y)))-(1.0f)) > (terrain))
            inAirModifier = m_template->m_dampenSprintRotationalForceInAirMod;
    }

    sprintNode->addPositionalAccelerationToRootParent(sprintForce);
    const Vec3 rotationalForce=scaled(sprintForce,inAirModifier);
    sprintNode->addRotationalAccelerationAtAbsolutePosition(getAbsolutePosition(),rotationalForce);
}

int CarEngine::getGearChange() const   { return m_gearChange; }

 
 
void CarEngine::setGearChange(int change)
/* RECON: different 33:37153 */ {
    m_gearChange = change;
     
#if !DEDICATED || defined(_WIN32)
    const float current = ((float)((getGearRatio(m_gear))));
    m_gearChangeRatio = ((float)((((getGearRatio(m_gear + change)))/(current))));
#else
    const float target = ((float)((getGearRatio(m_gear + change))));
    m_gearChangeRatio = ((float)(((target)/((getGearRatio(m_gear))))));
#endif
}

 
 
float CarEngine::getGearRatio(int gear) const
/* RECON: different 33:19288 */ {
    if (!signedLowByteIsNegative(m_template->getEngineType()))                        
    {
        int i = 1;
        if (gear > 0)
            i = gear >= 6 ? 5 : gear;
        return g_gearRatios[i];
    }
    if (gear != 0)
        return (m_template->getGearRatio(gear));
     
    return (((m_template->getGearRatio(1)))*(1.2f));
}

 
 
float CarEngine::getCurrentTorque() const
/* RECON: different 33:19531 */ {
    if (!signedLowByteIsNegative(m_template->getEngineType()))
        return m_template->m_torque;                                                  
     
    float throttle = m_rotationInput.z;                                                      
    if (m_gear <= 0)
    {
        if (throttle > 0.0f) throttle = 0.0f;
    }
    else
    {
        if (!(throttle > 0.0f)) throttle = 0.0f;
    }
#if !DEDICATED || defined(_WIN32)
     
     
    if (static_cast<float>(m_template->m_newCar2UseClutchedTorque) != 0.0f)
    {
        const float clutch = m_soundInput;
        const float torque = ((m_template->getTorque(m_input)));
        return ((((torque)*(clutch)))*(throttle));
    }
    return (((m_template->getTorque(m_input)))*(throttle));
#else
     
    float factor = throttle;
    if (static_cast<float>(m_template->m_newCar2UseClutchedTorque) != 0.0f)                            
        factor = ((float)(((throttle)*(m_soundInput))));                    
    return (((m_template->getTorque(m_input)))*(factor));
#endif
}

}  
}  
}  
/* RECON: missing 33:37813 dice::hfe::world::EngineBase::getEngineType */
