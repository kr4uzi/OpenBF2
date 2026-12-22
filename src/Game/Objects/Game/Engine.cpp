/* RECON: partial 33:2648 */ #line 1 "Game/Objects/Game/Engine.cpp"
 
 
 
 

#include "Engine.h"
#include <typeinfo>
#include "../../../Physics/EngineArithmetic.h"
#include "../../../Physics/ResponseArithmetic.h"
#include "../../../Platform/X87Compat.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "../../../Core/Ids.h"
#include "../../../Core/IBase.h"
#include "../../../Game/Utility/Vars.h"                       
#include "../../../Math/LocalBoundingBox.h"
#include "../../../Math/Mat4.h"
#include "../../../Physics/BasicPhysicsSystem.h"              
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/ICollisionMesh.h"
#include "../../../Physics/IPhysicsNode.h"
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

extern IBase* basicPhysicsSystem;                             
extern IBase* heightmapCluster;                               

namespace {
#if DEDICATED && !defined(_MSC_VER)
    float trackRotationRatio(float rotation, float maximum)
    /* RECON: unverified */ {
         
         
        return (((maximum))>((0)))
            ? ((float)((((rotation))/((maximum))))) : 0.0f;
    }
     
     
    float trackTurnLimit(float sum, int count, float speed)
    /* RECON: unverified */ {
        
        const float divisor = static_cast<float>(count > 0 ? count : 1);
        return ((float)((((((sum))/((divisor))))*((speed)))));
    }

     
     
     
    float trackTurn(float ratio, float acceleration, float sum, int count, float input)
    /* RECON: unverified */ {
        
        const float divisor = static_cast<float>(count > 0 ? count : 1);
        const float turn = (((((ratio))*((acceleration))))*((((sum))/((divisor)))));
        return ((float)((((0))>((input))) ? -turn : turn));
    }

    Vec3 addTrackTurn(const Vec3& acceleration, float turn)
    /* RECON: unverified */ {
        
         
        return Vec3(((float)((((acceleration.x))+((0))))),
                ((float)((((turn))+((acceleration.y))))),
                ((float)((((0))+((acceleration.z))))));
    }

    struct TrackTurnResult { float threshold, turn; bool applied; };
    struct TrackTurnFields { float acceleration, sum; int count; };
    struct TrackTurnReload
    {
        const float* acceleration;
        const float* sum;
        const int* count;
        TrackTurnFields operator()() const
        /* RECON: unverified */ {
            TrackTurnFields fields = { *acceleration, *sum, *count };
            return fields;
        }
    };
    template<class Node, class Reload>
    TrackTurnResult applyTrackTurn(float ratio, float sum, int count,
        float speedLimit, float input, Node& node, Reload reload)
    /* RECON: unverified */ {
         
        TrackTurnResult result={trackTurnLimit(sum,count,speedLimit),0.0f,false};
        if ((((result.threshold))>(fabsf((node.getRotationalSpeed().y)))))
        {
            const TrackTurnFields fields=reload();
            result.turn = trackTurn(ratio,fields.acceleration,fields.sum,fields.count,input);
            const Vec3 next = addTrackTurn(node.getRotationalAcceleration(),result.turn);
            node.setRotationalAcceleration(next);
            result.applied = true;
        }
        return result;
    }
#endif
     
     
    int*   const g_debugEngine          = hfe::Vars::getInt("debug-engine", 0);
    int*   const g_showEngine           = hfe::Vars::getInt("show-engine", 0);
    float* const g_forceRegLimit        = hfe::Vars::getFloat("force-reg-limit", 20.0f);
    float* const g_phyGas               = hfe::Vars::getFloat("phy-gas", 1.0f);
    float* const g_phyTurn              = hfe::Vars::getFloat("phy-turn", 0.1f);
    float* const g_feedbackModifier     = hfe::Vars::getFloat("fb-mod", 1.0f);
    float* const g_phyBrakeMod          = hfe::Vars::getFloat("phy-break-mod", 0.95f);
    float* const g_phyHandBrakeRpm      = hfe::Vars::getFloat("phy-hand-break-rpm", 0.1f);
    float* const g_phyHandBrakeAdjust   = hfe::Vars::getFloat("phy-hand-break-adjust", 0.05f);
    int*   const g_phyHandBrakeRelease  = hfe::Vars::getInt("phy-hand-break-release", 10);
    float* const g_phyEngineSlope       = hfe::Vars::getFloat("phy-engine-slope", 1.0f);
    float* const g_phyEngineInertia     = hfe::Vars::getFloat("phy-engine-inertia", 0.05f);
    float* const g_phyTankEngineInertia = hfe::Vars::getFloat("phy-tank-engine-inertia", 0.07f);

    inline float clampFloat(float value, float low, float high)
    /* RECON: unverified */ {
        return value < low ? low : (value > high ? high : value);
    }

    inline float length3(const Vec3& value)
    /* RECON: unverified */ {
        return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
    }

    inline float dot3(const Vec3& a, const Vec3& b)
    /* RECON: unverified */ {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    inline Vec3 scaled(const Vec3& value, float factor)
    /* RECON: unverified */ {
        Vec3 out( value.x * factor, value.y * factor, value.z * factor );
        return out;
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

 
Engine::Engine(const EngineTemplate* objectTemplate)
    : EngineBase(objectTemplate)
    , m_dword210(0.0f), m_dword214(0), m_trackContact(0), m_slope(0.0f)
{
}

Engine::~Engine() {}                                                                  

 
void Engine::reset()
/* RECON: different 33:30795 */ {
    m_dword214 = 0;
    m_dword210 = 0;
    m_trackContact = 0;
    m_slope = 0.0f;
    EngineBase::reset();
}

 
 
 
 
void Engine::handleUpdate(float dt, unsigned int flags)
/* RECON: different 33:56834 */ {
#if DEDICATED && !defined(_MSC_VER)
    using namespace engine_arithmetic;
#endif
    if ((flags & 4u) == 0 && m_float1F4 > 0.0f)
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

    float xRotationRatio = 0.0f;
    const int engineType = m_template->getEngineType();
    if ((engineType & 0x20) != 0 && m_engineRunning)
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
#if DEDICATED && !defined(_MSC_VER)
            const float initial=m_template->getDefaultAngleOfAttack();
            const float maximum=m_template->getMaxAngleOfAttack();
            wantedAngle=((float)(mapInputToWantedAngle(direction*m_rotationInput.z,maximum,initial)));
#else
            wantedAngle = mapInputToWantedAngle(direction * m_rotationInput.z,
                m_template->getMaxAngleOfAttack(), m_template->getDefaultAngleOfAttack());
#endif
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

#if DEDICATED && !defined(_MSC_VER)
    if ((m_template->getEngineType()&0x10)!=0)
#else
    if ((engineType & 0x10) != 0)
#endif
        m_rotationInput.z = 1.0f;

    if (!getParent())
        return;

    if (m_template->m_maxSpeed.x != 0.0f) calculateAndClipAngle(m_template, 0, dt);
    if (m_template->m_maxSpeed.y != 0.0f) calculateAndClipAngle(m_template, 1, dt);
    if (m_template->m_maxSpeed.z != 0.0f) calculateAndClipAngle(m_template, 2, dt);

    const float turnRatio = m_currentRotation.z / m_template->m_maxRotation.z;
     
     
     
     
#if DEDICATED && !defined(_MSC_VER)
    xRotationRatio = trackRotationRatio(m_currentRotation.x,m_template->m_maxRotation.x);
#else
    if (m_template->m_maxRotation.x > 0.0f)
        xRotationRatio = m_currentRotation.x / m_template->m_maxRotation.x;
#endif

    if ((flags & 4u) == 0 && m_soundInput > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float next=(((m_soundInput))-((((dt))/((m_template->m_gearChangeTime)))));
        m_soundInput=((float)(((next)<((0))) ? (0) : next));
#else
        m_soundInput -= dt / m_template->m_gearChangeTime;
        if (m_soundInput < 0.0f)
            m_soundInput = 0.0f;
#endif
    }

#if DEDICATED && !defined(_MSC_VER)
     
    m_byte1DC=braking(m_rotationInput.z,m_input);
    const bool tracked=(m_template->getEngineType()&6)==6;
    float feedback=m_float1C8;
    float nextInput;
    if ((m_template->getEngineType()&0x20)!=0 && m_template->m_constantRpm)
#else
    m_byte1DC = (m_rotationInput.z < -0.1f && m_input > 0.0f)
             || (m_rotationInput.z >  0.1f && m_input < 0.0f);

    const bool tracked = (engineType & 6) == 6;
    float feedback = m_float1C8;
    float nextInput;
    if ((engineType & 0x20) != 0 && m_template->m_constantRpm)
#endif
    {
        nextInput = 1.0f;
    }
    else
    {
        float inertia;
        if (tracked)
        {
#if DEDICATED && !defined(_MSC_VER)
            feedback=((float)((((feedback))*((*g_feedbackModifier)))));
            const float speed=drag_arithmetic::root(moment_arithmetic::squaredXYZ(moment_arithmetic::load(physicsNode->getPositionalSpeed())));
            static float c1=((float)((((0.75f))*((m_template->m_differential)))));
            float factor=(((1))-(((speed)/((c1)))));
            if (((factor)<((0)))) factor=(0);
            if (((factor)>((1)))) factor=(1);
            feedback=((float)(((factor)*((feedback)))));
#else
            feedback *= *g_feedbackModifier;
            const float speed = length3(physicsNode->getPositionalSpeed());
            static float c1 = 0.75f * m_template->m_differential;
            feedback *= clampFloat(1.0f - speed / c1, 0.0f, 1.0f);
#endif
            inertia = *g_phyTankEngineInertia;
        }
        else
        {
            inertia = *g_phyEngineInertia;
        }
#if DEDICATED && !defined(_MSC_VER)
        nextInput=(((m_input))+((((((((turnRatio))-((feedback))))-((((m_input))*((0.5f))))))*((inertia)))));
#else
        nextInput = m_input + inertia * (turnRatio - feedback - m_input * 0.5f);
#endif
    }

#if DEDICATED && !defined(_MSC_VER)
    if (tracked && std::fabs(((float)(nextInput)))>0.01f && (m_trackContact&3u)==3u)
#else
    if (tracked && std::fabs(nextInput) > 0.01f && (m_trackContact & 3u) == 3u)
#endif
    {
#if DEDICATED && !defined(_MSC_VER)
        TrackTurnReload reload = { &m_template->m_trackTurnAcceleration, &m_dword210, &m_dword214 };
        applyTrackTurn(xRotationRatio,m_dword210,m_dword214,m_template->m_trackTurnSpeed,
            ((float)(nextInput)),*physicsNode,reload);
#else
#if !DEDICATED
         
        const float speedFriction = getMeanTrackFriction();
        const float turnSpeed = ((float)(((speedFriction)*((m_template->m_trackTurnSpeed)))));
        const bool canTurn = ((fabsf((physicsNode->getRotationalSpeed().y)))<((turnSpeed)));
#else
        const int contactCount = m_dword214 < 1 ? 1 : m_dword214;
        const float meanFriction = m_dword210 / static_cast<float>(contactCount);
        const bool canTurn = meanFriction * m_template->m_trackTurnSpeed
            > std::fabs(physicsNode->getRotationalSpeed().y);
#endif
        if (canTurn)
        {
#if !DEDICATED
             
             
            const float accelerationFriction = getMeanTrackFriction();
            const float scaledFriction = ((accelerationFriction)*((m_template->m_trackTurnAcceleration)));
            float turnAcceleration = ((float)(((scaledFriction)*((xRotationRatio)))));
            if ((((nextInput))<((0.0f))))
                turnAcceleration = ((float)(-(turnAcceleration)));
            const Vec3& previous = physicsNode->getRotationalAcceleration();
#if defined(BF2X87_NATIVE_EXTENDED)
            volatile
#endif
            const float z = (previous.z);
            const float requestedY = (turnAcceleration);
            const float previousY = (previous.y);
            const float y = ((requestedY)+(previousY));
            Vec3 acceleration;
            std::memcpy(&acceleration.x, &previous.x, sizeof(acceleration.x));
            acceleration.y = ((float)(y));
            acceleration.z = ((float)(z));
#else
            float turnAcceleration = meanFriction * m_template->m_trackTurnAcceleration
                                   * xRotationRatio;
            if (nextInput < 0.0f)
                turnAcceleration = -turnAcceleration;
            Vec3 acceleration = physicsNode->getRotationalAcceleration();
            acceleration.y += turnAcceleration;
#endif
            physicsNode->setRotationalAcceleration(acceleration);
        }
#endif
    }
#if DEDICATED && !defined(_MSC_VER)
    nextInput=(((float)(nextInput)));
#endif
    resetTrackFriction();

    if (!m_engineRunning)
    {
        if (m_windAffector)
            windAffectorSetActive(m_windAffector, false);
        nextInput = 0.0f;
        m_input = 0.0f;
        m_currentAngle = 0.0f;
    }

     
     
     
     
#if DEDICATED && !defined(_MSC_VER)
    if (!((nextInput)<((1.2f)))) nextInput=(1.2f);
    if (((nextInput)<((-1)))) nextInput=(-1);
#else
    nextInput = nextInput < 1.2f ? nextInput : 1.2f;
    if (nextInput < -1.0f)
        nextInput = -1.0f;
#endif
    if (m_template->m_heatIncrement > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        float heat=(((((m_template->m_heatIncrement))*(fabsf(nextInput))))+((m_heat)));
        m_heat=((float)(heat));
        heat=((heat)-((m_template->m_coolingFactor)));
        m_heat=((float)(heat));
        if (((heat)>=((1))))
#else
        m_heat += m_template->m_heatIncrement * std::fabs(nextInput);
        m_heat -= m_template->m_coolingFactor;
        if (m_heat >= 1.0f)
#endif
        {
            m_engineRunning = false;
            nextInput = 0.0f;
            m_heat = 1.0f;
        }
#if DEDICATED && !defined(_MSC_VER)
        else if (((heat)<((0))))
#else
        else if (m_heat < 0.0f)
#endif
        {
            m_heat = 0.0f;
        }
    }
#if DEDICATED && !defined(_MSC_VER)
    if (std::fabs(((float)(nextInput)))<0.01f) nextInput=(0);
    m_input=((float)(nextInput));
#else
    if (std::fabs(nextInput) < 0.01f)
        nextInput = 0.0f;
    m_input = nextInput;
#endif
    m_float1D4 = xRotationRatio;

#if DEDICATED && !defined(_MSC_VER)
    if (((nextInput)>((m_template->m_gearUp))) && m_soundInput==0
#else
    if (m_input > m_template->m_gearUp && m_soundInput == 0.0f
#endif
        && m_gear < m_template->m_numberOfGears)
        ++m_gear;
    if (m_input < m_template->m_gearDown && m_gear > 1)
        --m_gear;

    if ((flags & 4u) == 0)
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
#if DEDICATED && !defined(_MSC_VER)
                ((float)((((((std::fabs(m_soundRpm)))*((0.9f))))+((0.1f))))));
#else
                std::fabs(m_soundRpm) * 0.9f + 0.1f);
#endif
    }

    m_float1CC = m_float1C8;
    m_float1C8 = 0.0f;
    m_float1D0 = 0.0f;
    updatePhysics(dt);

    if (physicsNode->getIsSleeping())
    {
        bool clearUpdate = true;
        IObject* const rootObject = getRootParent(this);
        if (rootObject
            && rootObject->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate)
        {
            IPlayerControlObject* const pco = static_cast<IPlayerControlObject*>(
                rootObject->queryInterface(IID_IPlayerControlObject));
            clearUpdate = !pco->isOccupied();
        }
        if (m_float1F4 > 0.0f)
            clearUpdate = false;
        if (clearUpdate)
            updateFlags(0u, 0x800u);
    }

    if (std::fabs(m_input) >= 0.01f)
    {
        if (physicsNode->getIsSleeping())
            physicsNode->setIsAwake();
        if (m_float1F4 > 0.0f && m_float1F4 < 1.0f)
            m_float1F4 = 1.0f;
    }
}

 
 
 
void Engine::updatePhysics(float dt)
/* RECON: different 33:34123 */ {
#if DEDICATED && !defined(_MSC_VER)
#include "EnginePhysics.inl"
#else
    (void)dt;                                                                   

    IObject* const root = getRootParent(this);
    if ((object_detail::LayoutAccess::flags(root) & 1u) != 0)
        return;

    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(root));
    if (!physicsNode)
        return;

    const int engineType = m_template->getEngineType();
    if ((engineType & 1) != 0)
    {
        const Vec3 enginePosition = getAbsolutePosition();
        const float waterLevel = static_cast<IHeightmapCluster*>(heightmapCluster)
            ->getWaterLevelInWorldCoords(enginePosition.x, enginePosition.z);

        bool skipPropulsion = false;
        if (waterLevel <= enginePosition.y)
        {
            if ((engineType & 8) != 0 && std::fabs(m_input) > 0.02f)
            {
                m_input = 1.0f;
                skipPropulsion = true;
            }
        }
        else if ((engineType & 8) == 0)
        {
            m_input = 0.0f;
            skipPropulsion = true;
        }

        if (!skipPropulsion)
        {
            if ((engineType & 0x20) != 0)
            {
                const Mat4& engineTransform = getAbsoluteTransformation();
                Vec3 forward(
                    engineTransform.m[8], engineTransform.m[9], engineTransform.m[10]
                );
                Vec3 airFlow = physicsNode->getTangentSpeed(enginePosition);
                if (m_template->getPureRotational())
                {
                    const Vec3& positionalSpeed = physicsNode->getPositionalSpeed();
                    const float retainedAirFlow = 1.0f - m_template->m_airFlowAffect;
                    airFlow.x -= positionalSpeed.x * retainedAirFlow;
                    airFlow.y -= positionalSpeed.y * retainedAirFlow;
                    airFlow.z -= positionalSpeed.z * retainedAirFlow;
                }

                float forceScalar = -dot3(forward, airFlow)
                                  * (std::fabs(m_currentAngle) + 1.0f)
                                  / m_template->m_noPropellerEffectAtSpeed;
#if DEDICATED && !defined(_MSC_VER)
                forceScalar=((float)(((((forceIntoEngine(0))*((m_currentAngle))))+((forceScalar)))));
#else
                forceScalar += forceIntoEngine(0.0f) * m_currentAngle;
#endif
#if DEDICATED && !defined(_MSC_VER)
                 
                forward.y=((float)(((getAirDensity(enginePosition.y))*((forward.y)))));
#else
                forward.y *= getAirDensity(enginePosition.y);
#endif

                const Vec3& positionalSpeed = physicsNode->getPositionalSpeed();
                Vec3 horizontalSpeed( positionalSpeed.x, 0.0f, positionalSpeed.z );
                const float perpendicularRatio = clampFloat(
                    length3(horizontalSpeed) / m_template->m_noEffectAtPerpSpeed, 0.0f, 1.0f);
                forceScalar *= 1.0f - perpendicularRatio;

                if (m_input < 0.00000011920929f)
                {
                    forceScalar *= 0.05f;
                    const Mat4& nodeTransform = physicsNode->getAbsoluteTransformation();
                    const Vec3 sideways(
                        nodeTransform.m[4], nodeTransform.m[5], nodeTransform.m[6]
                    );
                    const float sidewaysSpeed = dot3(physicsNode->getPositionalSpeed(), sideways);
                    if (m_template->m_spinWhenNoEngineInAir > 0.00000011920929f
                        && std::fabs(sidewaysSpeed) > 3.0f)
                        forceScalar += m_template->m_spinWhenNoEngineInAir * sidewaysSpeed;
                }

                if (m_template->getPureRotational())
                {
                    Vec3 force = scaled(forward, forceScalar * 0.5f);
                    physicsNode->addAccelerationAtAbsolutePosition(enginePosition, force);
                    force.x = -force.x;
                    force.y = -force.y;
                    force.z = -force.z;
                    const Vec3& centre = physicsNode->getAbsolutePosition();
                    const Vec3 oppositePosition(
                        centre.x * 2.0f - enginePosition.x,
                        centre.y * 2.0f - enginePosition.y,
                        centre.z * 2.0f - enginePosition.z
                    );
                    physicsNode->addAccelerationAtAbsolutePosition(oppositePosition, force);
                }
                else
                {
                    if (forceScalar < *g_forceRegLimit && m_template->m_horizontalDampAngle > 0.0f)
                    {
                        const Vec3& speed3 = physicsNode->getPositionalSpeed();
                        Vec3 horizontal( speed3.x, 0.0f, speed3.z );
                        const float speed = length3(horizontal);
                        if (speed < m_template->m_dampHorizontalVel)
                        {
                            if (speed > 0.01f)
                            {
                                const float inverseSpeed = 1.0f / speed;
                                Vec3 direction = scaled(horizontal, inverseSpeed);
                                float damping = m_template->m_dampHorizontalVelFactor * speed;
                                const float halfLimit = m_template->m_dampHorizontalVel * 0.5f;
                                if (speed > halfLimit)
                                    damping -= (speed - halfLimit)
                                             * (2.0f * m_template->m_dampHorizontalVelFactor);
                                physicsNode->addAccelerationAtAbsolutePosition(
                                    enginePosition, scaled(direction, damping));
                            }

                            const float angleLimit = 0.017453292f
                                                   * m_template->m_horizontalDampAngle;
                            const float up = clampFloat(
                                physicsNode->getAbsoluteTransformation().m[5], 0.0f, 1.0f);
                            const float angle = std::acos(up);
                            if (angle < angleLimit)
                            {
                                const float phase = std::fmod(
                                    angle * (1.5707964f / angleLimit
                                           / m_template->m_horizontalDampAngleFactor),
                                    6.2831855f);
                                const float horizontalFactor = std::sin(phase);
                                forward.x *= horizontalFactor;
                                forward.z *= horizontalFactor;
                            }
                        }
                    }

                    physicsNode->addAccelerationAtAbsolutePosition(
                        enginePosition, scaled(forward, forceScalar));
                    if (m_input > 0.00000011920929f)
                    {
                        const float extra = (m_template->getHorizontalSpeedMagnifier() - 1.0f)
                                          * forceScalar;
                        const Vec3 horizontalForce(
                            forward.x * extra, 0.0f, forward.z * extra
                        );
                        physicsNode->addAccelerationAtRelativePosition(
                            Vec3::getZero(), horizontalForce);
                    }
                }
            }
            else
            {
                const Mat4& engineTransform = getAbsoluteTransformation();
                Vec3 forward(
                    engineTransform.m[8], engineTransform.m[9], engineTransform.m[10]
                );
#if DEDICATED && !defined(_MSC_VER)
                 
                const float density=((float)(getAirDensity(enginePosition.y)));
#else
                const float density = getAirDensity(enginePosition.y);
#endif
                const float relativeInput = m_input
                    - density * dot3(physicsNode->getPositionalSpeed(), forward)
                    / m_template->m_noPropellerEffectAtSpeed;
                const float scalar = std::fabs(m_input) * 0.1f
                                   + std::fabs(relativeInput) * relativeInput;
                feedbackLoop(scaled(forward, scalar), forward);

                const Mat4& updatedTransform = getAbsoluteTransformation();
                forward.x = updatedTransform.m[8];
                forward.y = updatedTransform.m[9];
                forward.z = updatedTransform.m[10];
                 
                 
                const float driveScale = (((getCurrentRatio()))*(scalar));
                Vec3 force(((float)(((forward.x)*(driveScale)))),
                    ((float)(((forward.y)*(driveScale)))),
                    ((float)(((forward.z)*(driveScale)))));
                IPlayerControlObject* const pco = findParentPlayerControlObject(this);
                if (pco && pco->getIsSprinting())
                    force = scaled(force, pco->getSprintFactor());
                physicsNode->addAccelerationAtAbsolutePosition(enginePosition, force);
            }
        }
    }

    if (engineType == 2 || engineType == 9)
    {
        IPlayerControlObject* const pco = findParentPlayerControlObject(this);
        if (pco && pco->getIsSprinting())
        {
            IPhysicsNode* const rootPhysicsNode = static_cast<IPhysicsNode*>(
                object_detail::LayoutAccess::physicsNode(root));
            if (rootPhysicsNode)
            {
                const Mat4& engineTransform = getAbsoluteTransformation();
                Vec3 sprintForce(
                    engineTransform.m[8], engineTransform.m[9], engineTransform.m[10]
                );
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
                const float sprintScale = gearDampen > 0.0f ? 12.0f / gearDampen : 0.0f;
                sprintForce = scaled(sprintForce, sprintScale * pco->getSprintFactor());
                if (m_gear == m_template->m_numberOfGears)
                    sprintForce = scaled(sprintForce, 1.0f - clampFloat(m_input, 0.0f, 1.0f));

                float inAirModifier = 1.0f;
                ICollisionMesh* const collisionMesh = static_cast<ICollisionMesh*>(
                    object_detail::LayoutAccess::collisionMesh(root));
                if (collisionMesh && collisionMesh->hasLod(1))
                {
                    const LocalBoundingBox* const box = collisionMesh->getBoundingBox(1);
                    const Vec3& rootPosition = root->getAbsolutePosition();
                    const float surface = engineType == 2
                        ? static_cast<IHeightmapCluster*>(heightmapCluster)
                            ->getHeightInWorldCoords(rootPosition.x, rootPosition.z)
                        : static_cast<IHeightmapCluster*>(heightmapCluster)
                            ->getWaterLevelInWorldCoords(rootPosition.x, rootPosition.z);
                    if (box->m_min.y + rootPosition.y - 0.25f > surface)
                        inAirModifier = m_template->m_dampenSprintRotationalForceInAirMod;
                }

                rootPhysicsNode->addPositionalAccelerationToRootParent(sprintForce);
                rootPhysicsNode->addRotationalAccelerationAtAbsolutePosition(
                    getAbsolutePosition(), scaled(sprintForce, inAirModifier));
            }
        }
    }
#endif
}

 
LiveScalar Engine::getAirDensity(float height) const
/* RECON: different 33:21538 */ {
#if DEDICATED && !defined(_MSC_VER)
    return engine_arithmetic::airDensity(height,
        (static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getAirDensityZeroAtHeight()));
#else
    const float zeroAt = static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getAirDensityZeroAtHeight();    
    const float ratio = height / zeroAt;
    if (ratio < 0.0f)
        return 1.0f;
    return 1.0f - (ratio <= 1.0f ? ratio : 1.0f);
#endif
}

 
 
 
LiveScalar Engine::forceIntoEngine(float input)
/* RECON: different 33:20663 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    const float argument=((float)((input)));
    const Mat4& t=getAbsoluteTransformation();
    const float sum=(((argument))+((m_input)));
    const float scale=((((fabsf(sum))*(sum)))+((((std::fabs(m_input)))*((0.1f)))));
    Vec3 forward(t.m[8],t.m[9],t.m[10]);
    const Vec3 force(((float)((((t.m[8]))*(scale)))),((float)((((t.m[9]))*(scale)))),((float)((((t.m[10]))*(scale)))));
    const float saved=((float)(scale));
    feedbackLoop(force,forward);
    return (((getCurrentRatio()))*((saved)));
#else
    const Mat4& t = getAbsoluteTransformation();                                      
    const float sum = input + m_input;                                                
    const float v = std::fabs(m_input) * 0.1f + std::fabs(sum) * sum;
    Vec3 forward; forward.x = t.m[8]; forward.y = t.m[9]; forward.z = t.m[10];
    Vec3 force;   force.x = t.m[8] * v; force.y = t.m[9] * v; force.z = t.m[10] * v;
    feedbackLoop(force, forward);
    return ((float)((((getCurrentRatio()))*(v))));       
#endif
}


 
 
float Engine::getCurrentRatio() const
{
    const float numerator = ((float)(((3.5f)*(m_template->m_differential))));
    return ((numerator)/((m_template->getGearRatio(m_gear))));
}
float Engine::getCurrentTorque() const  { return (m_template->getTorque(m_input)); }

#if !DEDICATED
 
 
 
float Engine::getMeanTrackFriction() const
/* RECON: unverified */ {
    const int count = m_dword214 < 1 ? 1 : m_dword214;
    return (((m_dword210))/((count)));
}
#endif

void Engine::debugDraw() {}


void Engine::resetTrackFriction()
{
    m_dword210 = 0;
    m_dword214 = 0;
    m_trackContact = 0;
}

 
 
void Engine::feedbackLoop(Vec3 force, const Vec3& direction)
/* RECON: different 33:29175 */ {
    
     
     
     
#if !DEDICATED || defined(_WIN32)
    const float along = ((float)(((((((direction.z)*(force.z)))+(((direction.y)*(force.y)))))+(((direction.x)*(force.x))))));
#else
    const float along = ((float)(((((((direction.y)*(force.y)))+(((direction.x)*(force.x)))))+(((direction.z)*(force.z))))));
#endif
    const float product = ((float)((((getCurrentRatio()))*(along))));
    float ratio = ((float)(((product)/((getCurrentTorque())))));
    const int type = m_template->getEngineType();                                     
    if ((type & 2) != 0)
    {
        if (ratio > 1.0f)
        {
            const float k = ((1.0f)/(ratio));
            force.x = ((float)(((force.x)*(k))));
            force.y = ((float)(((force.y)*(k))));
            force.z = ((float)(((k)*(force.z))));
            ratio = 1.0f;
        }
        else if (ratio < -1.0f)
        {
            const float k = ((-1.0f)/(ratio));
            force.x = ((float)(((force.x)*(k))));
            force.y = ((float)(((force.y)*(k))));
            force.z = ((float)(((k)*(force.z))));
            ratio = -1.0f;
        }
    }
    if ((m_template->getEngineType() & 4) != 0)
    {
         
         
        const bool replace = !(m_input < 0.0f) ? ratio > m_float1C8 : m_float1C8 > ratio;
        if (replace)
            m_float1C8 = ratio;
    }
    else
    {
        const float n = m_float1D0;                                                   
        float smoothed;
         
        if (!(n < 100.0f))
        {
            smoothed = ((float)(((0.99000001f)*(m_float1C8))));
        }
        else
        {
             
             
            const float next = ((n)+(1.0f));
            m_float1D0 = ((float)(next));
            smoothed = ((float)(((((((((m_float1C8)*(n)))+(ratio)))*(0.99000001f)))/(next))));
        }
        m_float1C8 = smoothed;
        if (std::fabs(m_float1C8) < 0.001f)
            m_float1C8 = 0.0f;
    }
    if ((m_template->getEngineType() & 0x20) != 0)
    {
        float clamped;
#if !DEDICATED || defined(_WIN32)
         
        if (!(m_float1C8 >= -1.25f))
#else
        if (m_float1C8 < -1.25f)
#endif
        {
            clamped = -1.25f;
        }
        else
        {
            clamped = m_float1C8;
            if (clamped > 1.25f)
                clamped = 1.25f;
        }
        m_float1C8 = clamped;
    }
}

 
void Engine::setTrackHasContact(float side)
{
#if DEDICATED && !defined(_MSC_VER)
     
    if (side<0.0f) m_trackContact|=1u;
    else if (side>0.0f) m_trackContact|=2u;
#else
    if (side >= 0.0f)
    {
        if (side > 0.0f)
            m_trackContact |= 2u;
    }
    else
        m_trackContact |= 1u;
#endif
}

 
LiveScalar Engine::getSlope()
/* RECON: different 33:67351 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    using namespace engine_arithmetic;
    const Mat4& t=getAbsoluteTransformation();
    const float old=(m_slope);
    const float next=(((((((t.m[9]))-(old)))*((*g_phyEngineSlope))))+(old));
    m_slope=((float)(next));
    return next;
#else
    const Mat4& t = getAbsoluteTransformation();                                      
    m_slope = m_slope + (t.m[9] - m_slope) * *g_phyEngineSlope;
    return m_slope;
#endif
}

}  
}  
}  
/* RECON: missing 33:20471 dice::hfe::world::EngineBase::setGearChange */
/* RECON: missing 33:32201 dice::hfe::world::EngineBase::getGearRatio */
/* RECON: missing 33:33105 dice::hfe::world::EngineBase::getGearChange */
