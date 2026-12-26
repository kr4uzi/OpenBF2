/* RECON: partial 33:1890 */ #line 1 "Game/Objects/Fx/Emitter.cpp"
 
 
 
 
 
 

#include "Emitter.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Core/RandomSample.h"
#include "EffectBundle.h"                                    
                                                             
#include "../TemplateLeaves.h"                               
#include "../ObjectTemplate.h"                               
#include "../ObjectLayoutAccess.h"                           
#include "../../../Core/Ids.h"                               
#include "../../../Core/Random.h"                            
#include "../../../Core/OverTimeDistribution.h"
#include "../../../Core/System.h"                            
#include "../../../Physics/MaterialManager.h"                
#include "../../../Sound/NullSound.h"                        
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#if !DEDICATED
#include "Particle.h"                                        
#include "../GeometryPartAccess.h"                           
#include "../IPlayer.h"
#include "../ICameraObject.h"
#include "../../../Core/Debug.h"
#include "../../../Math/Mat4.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../Main/BF2Engine.h"                            
#include "../../Main/BF2ClientSeams.h"                       
#include "../../../RendMisc/IRenderer.h"                     
#include <cstddef>
#endif
#include <cfloat>
#include <cmath>
#include <cstring>

namespace dice {
namespace hfe {
#if !DEDICATED
extern BF2Engine* bf2Engine;                                 
#endif
namespace world {

 
void clipParams(float& value, float& variation)
/* RECON: different 33:54092 */ {
    if (value < 0.0f)
        value = 0.0f;
    variation = std::fabs(variation);
    if (value > variation)
    {
        const float oldVariation = variation;
        variation = value;
        value = oldVariation;
    }
}

 
void EmitterTemplate::setIntensity(ContRandDist distribution, float value, float variation, bool)
{
    clipParams(value, variation);
    RandomDistribution& intensity = m_intensity;
    intensity.distribution = distribution;
    intensity.value = value;
    intensity.variation = variation;
    intensity.relative = false;
}

 
void EmitterTemplate::setDelay(ContRandDist distribution, float value, float variation, bool)
{
    clipParams(value, variation);
    RandomDistribution& delay = m_delay;
    delay.distribution = distribution;
    delay.value = value;
    delay.variation = variation;
    delay.relative = false;
}

 
void EmitterTemplate::setTimeToLive(ContRandDist distribution, float value, float variation, bool)
/* RECON: different 33:12576 */ {
    clipParams(value, variation);
    m_timeToLive.distribution = distribution;
    m_timeToLive.value = value;
    m_timeToLive.relative = false;
    m_timeToLive.variation = variation;
}

 
void EmitterTemplate::setRelativePositionInDof(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:13451 */ {
    m_relativePosition[0].distribution = distribution;
    m_relativePosition[0].value = value;
    m_relativePosition[0].variation = variation;
    m_relativePosition[0].relative = relative;
}

 
void EmitterTemplate::setRelativePositionInUp(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:28511 */ {
    m_relativePosition[1].distribution = distribution;
    m_relativePosition[1].value = value;
    m_relativePosition[1].variation = variation;
    m_relativePosition[1].relative = relative;
}

 
void EmitterTemplate::setRelativePositionInRight(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:40701 */ {
    m_relativePosition[2].distribution = distribution;
    m_relativePosition[2].value = value;
    m_relativePosition[2].variation = variation;
    m_relativePosition[2].relative = relative;
}

 
void EmitterTemplate::setPositionalSpeedInDof(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:61020 */ {
    m_positionalSpeed[0].distribution = distribution;
    m_positionalSpeed[0].value = value;
    m_positionalSpeed[0].variation = variation;
    m_positionalSpeed[0].relative = relative;
}

 
void EmitterTemplate::setPositionalSpeedInUp(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:19337 */ {
    m_positionalSpeed[1].distribution = distribution;
    m_positionalSpeed[1].value = value;
    m_positionalSpeed[1].variation = variation;
    m_positionalSpeed[1].relative = relative;
}

 
void EmitterTemplate::setPositionalSpeedInRight(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:55894 */ {
    m_positionalSpeed[2].distribution = distribution;
    m_positionalSpeed[2].value = value;
    m_positionalSpeed[2].variation = variation;
    m_positionalSpeed[2].relative = relative;
}

 
void EmitterTemplate::setRotationalSpeedInDof(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:39926 */ {
    m_rotationalSpeed[0].distribution = distribution;
    m_rotationalSpeed[0].value = value;
    m_rotationalSpeed[0].variation = variation;
    m_rotationalSpeed[0].relative = relative;
}

 
void EmitterTemplate::setRotationalSpeedInUp(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:19059 */ {
    m_rotationalSpeed[1].distribution = distribution;
    m_rotationalSpeed[1].value = value;
    m_rotationalSpeed[1].variation = variation;
    m_rotationalSpeed[1].relative = relative;
}

 
void EmitterTemplate::setRotationalSpeedInRight(ContRandDist distribution, float value,
                                            float variation, bool relative)
/* RECON: different 33:33590 */ {
    m_rotationalSpeed[2].distribution = distribution;
    m_rotationalSpeed[2].value = value;
    m_rotationalSpeed[2].variation = variation;
    m_rotationalSpeed[2].relative = relative;
}

 
void EmitterTemplate::setIntensityOverTime(int index, float value)
/* RECON: different 33:14323 */ {
    value = std::fabs(value);
    if (static_cast<unsigned int>(index) < 102)
    {
        m_intensityOverTime.m_samples[index] = value;
        m_intensityOverTime.m_authored[index >> 5] |= 1u << (index & 31);
        m_intensityOverTime.generateDistribution();
    }
}

 
void EmitterTemplate::clearIntensityOverTime(int first, int last)
/* RECON: different 33:11452 */ {
    if (first > last || first < 0 || last > 101)
        return;
    for (int index = first; index <= last; ++index)
    {
        std::memcpy(&m_intensityOverTime.m_samples[index], &m_intensityOverTime.m_field00,
                    sizeof(float));
        m_intensityOverTime.m_authored[index >> 5] &= ~(1u << (index & 31));
        m_intensityOverTime.generateDistribution();
    }
}

extern IBase* materialManager;                               
#if !DEDICATED
extern IBase* heightmapCluster;                              
#endif

 
 
unsigned int getCurrentFrame();

 
 
bool Emitter::mDebugNoOldParticles = false;

namespace {
typedef object_detail::LayoutAccess L;

 
 
 
float unitDraw(Random& random)
/* RECON: unverified */ {
    return static_cast<float>((static_cast<int>(random.getRaw() | 0x80u) >> 7) + 1) * 0.000000059604645f;
}

RandomSample sampleDistribution(const RandomDistribution& distribution, Random& random)
/* RECON: unverified */ {
#if !DEDICATED
    const float sign = (distribution.relative && unitDraw(random) <= 0.5f) ? -1.0f : 1.0f;
#endif
    RandomSample result;
    switch (distribution.distribution)
    {
    case CRD_NONE:        result = distribution.value; break;
    case CRD_UNIFORM:     result = distribution.value + (distribution.variation - distribution.value) * unitDraw(random); break;
    case CRD_EXPONENTIAL:
#if DEDICATED
        result = -distribution.value * std::log(unitDraw(random));
#else
         
        result = static_cast<float>(-static_cast<double>(distribution.value)
            * std::log(static_cast<double>(unitDraw(random))));
#endif
        break;
    case CRD_NORMAL:      result = normalSample(random, distribution.value, distribution.variation); break;
    default:              result = 0.0f; break;
    }
#if DEDICATED
     
    if (distribution.relative)
    {
        const float rounded = ((float)(result));
        return (unitDraw(random) <= 0.5f ? -rounded : rounded);
    }
    return result;
#else
    return result * sign;
#endif
}

#if !DEDICATED
 
 
 
 
 
 
void rotateAboutLine(Mat4& m, float degrees, const Vec3& axis)
/* RECON: unverified */ {
    if (std::fabs(degrees) > FLT_EPSILON)
    {
        Mat4 rotation = Mat4::getIdentity();
        setRotateAboutLine(rotation, degrees, axis);
        const Mat4 previous = m;
        m.rotMult(previous, rotation);
    }
}

 
 
 
 
 
float emitterSpeed(Emitter* emitter, IPhysicsNode* rootPhysics)
/* RECON: unverified */ {
    if (!rootPhysics)
        return 0.0f;
    const Mat4& visual = emitter->getVisualAbsoluteTransformation();
    const Vec3& tangent = rootPhysics->getTangentSpeed(*reinterpret_cast<const Vec3*>(&visual.m[12]));
    return std::sqrt(tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z);
}

 
 
 
 
unsigned int currentFrameOrdinal()
/* RECON: unverified */ {
    return bf2Engine->getBF2Render()->getRenderer()->getFrameOrdinal();
}

 
 
 
 
 
 
void intensityCurvePosition(float t, int& index, float& fraction)
/* RECON: unverified */ {
    if (t > 1.0f)
        t = 1.0f;
    const float scaled = t * 100.0f;
    index = static_cast<int>(scaled);
    fraction = scaled - static_cast<float>(index);
}

 
 
void geometrySetByteFlag(void* geometry, unsigned int peSlot, unsigned int elfSlot, bool value)
/* RECON: unverified */ {
#if defined(_MSC_VER) && defined(_M_IX86)
    typedef void (__thiscall* Function)(void*, unsigned int);
#else
    typedef void (*Function)(void*, unsigned int);
#endif
    geometry_part::slot<Function>(geometry, peSlot, elfSlot)(geometry, value ? 1u : 0u);
}

 
 
void presetParticleGeometryPart(Particle* particle, const EmitterTemplate* objectTemplate)
/* RECON: unverified */ {
    if (objectTemplate->m_randomizeGeomPart)
        particle->m_randomizeGeomPart = true;
    else if (objectTemplate->m_geometryPartId != -1)
    {
        particle->m_geometryPart = objectTemplate->m_geometryPartId;
        particle->m_assignedGeometryPart = objectTemplate->m_geometryPartId;
    }
}
#endif  
}  

 
 
 
 
 
 
Emitter::Emitter(const EmitterTemplate* objectTemplate)
    : SimpleObject(objectTemplate),
      m_particleTemplate(0),
      m_unknown13C(-1.0f),
      m_age(0.0f),
      m_nextEmitTime(0.0f),
      m_lastPosition(0.0f, 0.0f, 0.0f),
      m_visibleFrame(0),
      m_lodDistance(300.0f),
      m_hasFrameUpdate(false),
      m_startTime(-1.0f)
{
    updateFlags(1, 0);
    if (ObjectTemplate::getIsPreCaching())
        objectTemplate->preCache();
#if !DEDICATED && defined(_MSC_VER) && defined(_M_IX86)
     
     
     
    

#endif
}

 
 
 
Emitter::~Emitter()
{
}

 
 
 
void Emitter::init()
{
    SimpleObject::init();
    const EmitterTemplate* const t = static_cast<const EmitterTemplate*>(getTemplate());
    if (t->m_startAtCreation && !getParent())
        handleMessage(static_cast<TemplateMessage>(0), 0, false);
    m_lodDistance = t->m_lodDistance;
}

 
 
 
 
float Emitter::calcInvItensity(const EmitterTemplate* objectTemplate, float speed) const
/* RECON: different 33:14141 */ {
#if DEDICATED
    
     
     
    const float speedFactor = (((FLT_EPSILON))>((objectTemplate->m_intensityAtSpeed)))
        ? 1.0f : ((float)((((speed))/((objectTemplate->m_intensityAtSpeed)))));
    float t = (((m_age))/((m_timeToLive)));
    if (((t)>((1.0f)))) t = (1.0f);
    const float scaled = ((t)*((100.0f)));
    const int index = ((int)((((float)(scaled)))));
    const float fraction = ((float)(((scaled)-((index)))));
    const float sampled = sampleDistribution(objectTemplate->m_intensity, Rand);
    const float curve = (((((((1.0f))-((fraction))))*((objectTemplate->m_intensityOverTime.m_samples[index]))))+((((fraction))*((objectTemplate->m_intensityOverTime.m_samples[index + 1])))));
    const float product = ((((sampled)*(curve)))*((speedFactor)));
    const double finiteArgument = ((double)(product));
    float intensity = ((float)(product));
    if (!finite(finiteArgument)) intensity = 100.0f;
    if ((((FLT_EPSILON))>(fabsf((intensity))))) return 100.0f;
    return ((float)(fabsf((((1.0f))/((intensity))))));
#else
    const float speedFactor = objectTemplate->m_intensityAtSpeed < FLT_EPSILON
                            ? 1.0f : speed / objectTemplate->m_intensityAtSpeed;
    float t = m_age / m_timeToLive;
    if (t > 1.0f)
        t = 1.0f;
    const float scaled = t * 100.0f;
    const int index = static_cast<int>(scaled);
    const float fraction = scaled - static_cast<float>(index);
    const float curve = (1.0f - fraction) * objectTemplate->m_intensityOverTime.m_samples[index]
                      + fraction * objectTemplate->m_intensityOverTime.m_samples[index + 1];
    const double product = static_cast<double>(sampleDistribution(objectTemplate->m_intensity, Rand))
                         * curve * speedFactor;
    float intensity = static_cast<float>(product);
    if (!finite(product))
        intensity = 100.0f;
    if (std::fabs(intensity) < FLT_EPSILON)
        return 100.0f;
    return std::fabs(1.0f / intensity);
#endif
}

 
 
 
 
 
void Emitter::handleVisualUpdate(float  , float distance)
{
    if (IObject* const child = getChild())
        child->updateGeometry();
#if DEDICATED
    (void)distance;
    m_visibleFrame = 0;
#else
    m_visibleFrame = getCurrentFrame();
    if (distance > m_lodDistance)
        m_visibleFrame = 0;
#endif
}

 
void Emitter::handleFrameUpdate(float  )
{
    m_hasFrameUpdate = true;
}

 
 
 
void Emitter::handleUpdate(float deltaTime, unsigned int flags)
{
#if !DEDICATED
    if (flags & 4)
        return;
    if (g_effectsDisabled)                           
        return;
    if (mDebugNoOldParticles)                        
        return;
    if (!m_particleTemplate)
        return;
    const EmitterTemplate* const t = static_cast<const EmitterTemplate*>(getTemplate());
    IObject* const root = getRootParent(this);
    if (!root)
        return;
    IPhysicsNode* const rootPhysics = static_cast<IPhysicsNode*>(L::physicsNode(root));    

     
     
    if (!t->m_looping && m_startTime > 0.0f &&
        m_timeToLive < g_system->getExactTime() - m_startTime)
    {
        handleMessage(static_cast<TemplateMessage>(1), 0, false);
        return;
    }

     
     
     
    if (m_delay > 0.0f)
    {
        m_delay = m_delay - deltaTime;
        if (!(m_delay < 0.0f))
            return;
        deltaTime = m_delay + deltaTime;
        m_delay = 0.0f;
    }

     
     
    if (m_hasFrameUpdate)
        m_age = deltaTime + m_age;
    const bool windowOver = (m_age >= m_timeToLive) ? true : (m_timeToLive == 0.0f);
    if (windowOver)
    {
        if (!t->m_looping)
        {
            handleMessage(static_cast<TemplateMessage>(1), 0, false);
            return;
        }
        m_delay = static_cast<float>(sampleDistribution(t->m_delay, Rand));
        m_timeToLive = static_cast<float>(sampleDistribution(t->m_timeToLive, Rand));
        if (m_timeToLive < 0.01f)                    
            m_timeToLive = 0.01f;
        m_age = 0.0f;
        m_nextEmitTime = calcInvItensity(t, emitterSpeed(this, rootPhysics));
    }

     
     
    bool culled = false;
    if (m_particleTemplate && (m_visibleFrame == 0 || m_visibleFrame < currentFrameOrdinal()))
        culled = true;
    bool firstPerson = false;
    bool hidden = false;
    if (IPlayerControlObject* const owner = findOwningPlayerControlObject(this))
    {
         
        if (owner->getOccupingPlayer() && owner->getOccupingPlayer()->hasFirstPersonView())
        {
            firstPerson = true;
            hidden = t->m_showInThirdPerson && !t->m_showInFirstPerson;      
        }
        else
        {
            firstPerson = false;
            hidden = !t->m_showInThirdPerson && t->m_showInFirstPerson;
        }
    }
    if (hidden || culled)
    {
         
         
        if (t->m_looping && m_nextEmitTime + 1.5f < m_age)
            while (m_age > m_nextEmitTime)
                m_nextEmitTime = calcInvItensity(t, emitterSpeed(this, rootPhysics)) + m_nextEmitTime;
        return;
    }

     
    Vec3 position( 0.0f, 0.0f, 0.0f );            
    Vec3 speed( 0.0f, 0.0f, 0.0f );               
    IObject* object = 0;                             
    Mat4 transform = Mat4::getIdentity();            
    {
         
        int index = 0;
        float fraction = 0.0f;
        intensityCurvePosition(m_age / m_timeToLive, index, fraction);
        (void)index;
        (void)fraction;
    }
    transform = getVisualAbsoluteTransformation();                      
    const Mat4& visual = getVisualAbsoluteTransformation();             
    const Vec3 currentPosition( visual.m[12], visual.m[13], visual.m[14] );    
    const Vec3 travel( currentPosition.x - m_lastPosition.x,
                          currentPosition.y - m_lastPosition.y,
                          currentPosition.z - m_lastPosition.z );
    float emitOffset = 0.0f;                         
    const float inverseDeltaTime = 1.0f / deltaTime;   
    if (m_age >= m_nextEmitTime)
    {
         
         
        RandomDistribution selector;
        selector.distribution = CRD_UNIFORM;
        selector.value = 0.0f;
        selector.variation = 1.0f;
        do
        {
             
             
            const float speedDof = sampleDistribution(t->m_positionalSpeed[0], Rand);    
            speed.x = transform.m[8] * speedDof;
            speed.y = transform.m[9] * speedDof;
            speed.z = transform.m[10] * speedDof;
            const float speedUp = sampleDistribution(t->m_positionalSpeed[1], Rand);     
            speed.x = transform.m[4] * speedUp + speed.x;
            speed.y = transform.m[5] * speedUp + speed.y;
            speed.z = transform.m[6] * speedUp + speed.z;
            const float speedRight = sampleDistribution(t->m_positionalSpeed[2], Rand);  
            speed.x = transform.m[0] * speedRight + speed.x;
            speed.y = transform.m[1] * speedRight + speed.y;
            speed.z = transform.m[2] * speedRight + speed.z;

             
             
            const float along = emitOffset * inverseDeltaTime;
            position.setScaledSum(m_lastPosition, travel, along);
            const float relativeDof = sampleDistribution(t->m_relativePosition[0], Rand);     
            position.x = transform.m[8] * relativeDof + position.x;
            position.y = transform.m[9] * relativeDof + position.y;
            position.z = transform.m[10] * relativeDof + position.z;
            const float relativeUp = sampleDistribution(t->m_relativePosition[1], Rand);      
            position.x = transform.m[4] * relativeUp + position.x;
            position.y = transform.m[5] * relativeUp + position.y;
            position.z = transform.m[6] * relativeUp + position.z;
            const float relativeRight = sampleDistribution(t->m_relativePosition[2], Rand);   
            position.x = transform.m[0] * relativeRight + position.x;
            position.y = transform.m[1] * relativeRight + position.y;
            position.z = transform.m[2] * relativeRight + position.z;
            position.x = speed.x * emitOffset + position.x;
            position.y = speed.y * emitOffset + position.y;
            position.z = speed.z * emitOffset + position.z;

             
             
            const float zRotation = sampleDistribution(t->m_zRotation, Rand);
            const float snapped = static_cast<float>(static_cast<int>(zRotation / t->m_zRotationSnap))
                                * t->m_zRotationSnap;
            const float angle = sampleDistribution(t->m_startRotation, Rand) + snapped;
            if (!t->m_addChild)                                                               
            {
                if (angle != 0.0f)           
                    rotateAboutLine(transform, angle, *reinterpret_cast<const Vec3*>(&transform.m[8]));
                if (t->m_moveToWaterSurface)                                                  
                {
                    transform.m[4] = 0.0f;
                    transform.m[5] = 1.0f;
                    transform.m[6] = 0.0f;
                     
                    reinterpret_cast<Vec3*>(&transform.m[0])->makeOrthonormalBasis(
                        *reinterpret_cast<Vec3*>(&transform.m[4]), *reinterpret_cast<Vec3*>(&transform.m[8]));
                     
                     
                    position.y = static_cast<IHeightmapCluster*>(heightmapCluster)
                                     ->getWaterLevelInWorldCoords(getAbsolutePosition()) + 0.2f;
                }
            }
            transform.m[12] = position.x;
            transform.m[13] = position.y;
            transform.m[14] = position.z;

             
             
            if (t->m_numAlternateTemplates)                                                   
            {
                const float draw = sampleDistribution(selector, Rand)
                                 * static_cast<float>(t->m_numAlternateTemplates + 1);
                const int choice = static_cast<int>(std::floor(draw));
                if (choice < t->m_numAlternateTemplates)
                {
                    if (t->m_alternateTemplateCache[choice])                                  
                        object = t->m_alternateTemplateCache[choice]->createObject();
                     
                }
                else
                    object = m_particleTemplate->createObject();
            }
            else
                object = m_particleTemplate->createObject();

            if (object)
            {
                object->setAbsoluteTransformation(transform);                                 
                if (object->getTemplate()->getClassID() == CID_ParticleTemplate)               
                    presetParticleGeometryPart(static_cast<Particle*>(object), t);
                object->init();                                                               
                object->updateGeometry();                                                     
                if (void* const geometry = L::geometry(object))                               
                {
                     
                     
                    bool fovOverride = false;
                    if (getParent() && getParent()->getTemplate()->getClassID() == CID_EffectBundleTemplate)
                        fovOverride = static_cast<EffectBundle*>(getParent())->m_fovOverride;
                    geometrySetByteFlag(geometry, 0xD4, 0xD8, firstPerson);
                    geometrySetByteFlag(geometry, 0xDC, 0xE0, fovOverride);
                }
                if (t->m_addChild)
                {
                    addChild(object);                                                         
                     
                    if (!object->getParent())
                        Debug(DebugTypeError, "Game/Objects/Fx/Emitter.cpp", 446, "")
                            << "Emitter add child on non composite object";
                    Mat4 relative = object->getRelativeTransformation();                      
                    rotateAboutLine(relative, angle, *reinterpret_cast<const Vec3*>(&relative.m[8]));
                    object->setRelativeTransformation(relative);                              
                }
                if (object->getTemplate()->getClassID() == CID_ParticleTemplate)               
                    static_cast<Particle*>(object)->setEmitter(this);
                IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(object));    
                if (!t->m_noPhysics && node)                                                  
                {
                    const Vec3 noAcceleration( 0.0f, 0.0f, 0.0f );
                    node->setPositionalAcceleration(noAcceleration);                          
                    const Vec3 noRotationalAcceleration( 0.0f, 0.0f, 0.0f );
                    node->setRotationalAcceleration(noRotationalAcceleration);                
                     
                    position.x -= currentPosition.x;
                    position.y -= currentPosition.y;
                    position.z -= currentPosition.z;
                    if (t->m_addEmitterSpeed && rootPhysics)                                  
                    {
                        const float scale = t->m_emitterSpeedScale;                           
                        const Vec3& tangent = rootPhysics->getTangentSpeed(node->getAbsolutePosition());
                        speed.x = tangent.x * scale + speed.x;
                        speed.y = tangent.y * scale + speed.y;
                        speed.z = tangent.z * scale + speed.z;
                        node->setPositionalAcceleration(rootPhysics->getPositionalAcceleration());
                    }
                    node->setPositionalSpeed(speed);                                          
                     
                     
                    if (!(object->getFlags() & 0x02000000u))
                    {
                         
                         
                        const float spinRight = sampleDistribution(t->m_rotationalSpeed[2], Rand);
                        const float spinUp = sampleDistribution(t->m_rotationalSpeed[1], Rand);
                        const float spinDof = sampleDistribution(t->m_rotationalSpeed[0], Rand);
                        Vec3 spin( spinDof, spinUp, spinRight );
                        if (t->m_addEmitterSpeed && rootPhysics)
                        {
                            const float scale = t->m_emitterSpeedScale;
                            const Vec3& rootSpin = rootPhysics->getRotationalSpeed();
                            spin.x = rootSpin.x * scale + spin.x;
                            spin.y = rootSpin.y * scale + spin.y;
                            spin.z = rootSpin.z * scale + spin.z;
                            node->setRotationalAcceleration(rootPhysics->getRotationalAcceleration());
                        }
                        node->setRotationalSpeed(spin);                                       
                    }
                }
                 
                const unsigned int classId = object->getTemplate()->getClassID();           
                if (classId != CID_SpriteParticleTemplate && classId != CID_ParticleTemplate)
                    object->handleMessage(static_cast<TemplateMessage>(0), 0, false);
            }

             
            const float interval = calcInvItensity(t, emitterSpeed(this, rootPhysics));
            emitOffset = emitOffset + interval;
            m_nextEmitTime = interval + m_nextEmitTime;
        }
        while (m_age >= m_nextEmitTime);
    }
    m_lastPosition = currentPosition;
#else
    (void)deltaTime;
    (void)flags;
#endif
}

 
 
void Emitter::handleMessage(TemplateMessage message, IPlayer*  , bool  )
/* RECON: different 33:49650 */ {
    const EmitterTemplate* const t = static_cast<const EmitterTemplate*>(getTemplate());
    if (static_cast<int>(message) == 0)
    {
         
         
        if (t->m_startProbability < 1.0f)
        {
            RandomDistribution roll;
            roll.distribution = CRD_UNIFORM;
            roll.value = 0.0f;
            roll.variation = 1.0f;
            if (sampleDistribution(roll, Rand) >= t->m_startProbability)
                return;
        }
         
        if (m_age == 0.0f)
        {
            if (getParent() && getParent()->getTemplate()->getClassID() == CID_EffectBundleTemplate)
                static_cast<EffectBundle*>(getParent())->addNumEmittersPlaying();
            if (!m_particleTemplate)
                m_particleTemplate = objectTemplateManager->getTemplate(t->m_template);       
             
             
            if (t->m_numAlternateTemplates > 0 && !t->m_alternateTemplateCache[0])
            {
                EmitterTemplate* const cache = const_cast<EmitterTemplate*>(t);
                int filled = 0;
                for (int i = 0; i < 5; ++i)
                    if (!cache->m_alternateTemplateCache[filled])
                    {
                        cache->m_alternateTemplateCache[filled] =
                            objectTemplateManager->getTemplate(t->m_alternateTemplates[i]);
                        if (cache->m_alternateTemplateCache[filled])
                            ++filled;
                    }
            }
            if (m_particleTemplate)
                updateFlags(0x3800, 1);      
        }
#if DEDICATED && !defined(_MSC_VER)
        m_delay = ((float)(sampleDistribution(t->m_delay, Rand)));  
        m_timeToLive = ((float)(sampleDistribution(t->m_timeToLive, Rand)));  
#else
        m_delay = static_cast<float>(sampleDistribution(t->m_delay, Rand));
        m_timeToLive = static_cast<float>(sampleDistribution(t->m_timeToLive, Rand));
#endif
        m_startTime = static_cast<float>(g_system->getExactTime());
        m_age = 0.0f;
        m_nextEmitTime = 0.0f;
        m_lastPosition = getAbsolutePosition();
#if !DEDICATED
         
         
         
         
         
         
        if (playerManager->getLocalHumanPlayer() &&
            playerManager->getLocalHumanPlayer()->getCamera())
        {
            const Mat4& camera = playerManager->getLocalHumanPlayer()->getCamera()->getTransformation(0.0f);
            const float lodDistance = m_lodDistance;
            const float dx = m_lastPosition.x - camera.m[12];
            const float dy = m_lastPosition.y - camera.m[13];
            const float dz = m_lastPosition.z - camera.m[14];
            if (dx * dx + dz * dz + dy * dy < lodDistance * lodDistance)
                m_visibleFrame = getCurrentFrame();
            else
                m_visibleFrame = 0;
        }
#endif
    }
    else if (static_cast<int>(message) == 1)
    {
        updateFlags(1, 0x3800);
        m_hasFrameUpdate = false;
        m_age = 0.0f;
         
        if (getParent()->getTemplate()->getClassID() == CID_EffectBundleTemplate)
            static_cast<EffectBundle*>(getParent())->decNumEmittersPlaying();
        if (t->m_looping)
        {
#if DEDICATED && !defined(_MSC_VER)
            m_timeToLive = ((float)(sampleDistribution(t->m_timeToLive, Rand)));  
#else
            m_timeToLive = static_cast<float>(sampleDistribution(t->m_timeToLive, Rand));
#endif
            m_nextEmitTime = 0.0f;
            return;
        }
        if (!getParent())
            destroy(true);                   
    }
}

 
 
 
 
 
void Emitter::playParticleCollisionSound(const Vec3& position, int material, int otherMaterial)
/* RECON: different 33:55262 */ {
    ISound* const sound = static_cast<ISound*>(static_cast<MaterialManager*>(materialManager)->getSound(
        static_cast<unsigned int>(material), static_cast<unsigned int>(otherMaterial), 0, true));
    if (sound)
    {
        sound->setSoundFlags(1);
        sound->playAt(position, 1);
    }
}

}  
}  
}  
/* RECON: missing 33:15423 dice::hfe::operator<< */
/* RECON: missing 33:33187 dice::hfe::world::EmitterTemplate::queryImplementation */
/* RECON: missing 33:39471 _ZThn8_N4dice3hfe5world15EmitterTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:44362 dice::hfe::world::EmitterTemplate::getClassID */
/* RECON: missing 33:51554 dice::hfe::world::EmitterTemplate::~EmitterTemplate */
/* RECON: missing 33:54320 dice::hfe::world::EmitterTemplate::~EmitterTemplate */
/* RECON: missing 33:68282 dice::hfe::OverTimeDistribution::generateDistribution */
