/* RECON: partial 33:1935 */ #line 1 "Game/Objects/Fx/Particle.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../Platform/NumericPolicyCheck.h"
#endif

 
 
 
 

#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
#include "../../../Platform/X87Compat.h"  
#endif
#include "../../../Geom/IScaleable.h"
#include "Particle.h"
#include "../../../Core/RandomSample.h"
#include "ParticleTemplate.h"
#include "Emitter.h"                                
#include "../GeometryPartAccess.h"                  
#include "../../IGameLogic.h"                       
#include "../../../Core/ClassManager.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Core/Random.h"                   
#include "../../../Geom/GeometryInstanceData.h"     
#include "../../../Physics/CollisionManager.h"      
#include "../../../Physics/ICollisionMesh.h"        
#include "../../../Physics/IPhysicsNode.h"          
#include "../../../Scene/Object/ObjectManager.h"    
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include <cmath>
#include <map>
#include <string>

namespace dice {
namespace hfe {

extern ClassManager* classManager;                  
#if !DEDICATED
 
 
 
extern IBase* g_geometryTemplateManager;
#endif

namespace world {

int Particle::mNoParticlesDebug = 0;

namespace {

 
 
 
 
 
 
 
float unitRandom()
/* RECON: unverified */ {
     
     
    return static_cast<float>(static_cast<int>(((Rand.getRaw() >> 7) | 1u) + 1u))
         * 0.000000059604645f;
}

RandomSample sampleDistribution(const RandomDistribution& distribution)
/* RECON: unverified */ {
#if !DEDICATED || defined(_MSC_VER)
    const float sign = (distribution.relative && unitRandom() <= 0.5f) ? -1.0f : 1.0f;
#endif
    RandomSample value;
    switch (distribution.distribution)                  
    {
    case CRD_NONE:
        value = distribution.value;
        break;
    case CRD_UNIFORM:                                   
#if DEDICATED
         
        value = (((((((distribution.variation))-((distribution.value))))*((unitRandom()))))+((distribution.value)));
#else
        value = (distribution.variation - distribution.value) * unitRandom() + distribution.value;
#endif
        break;
    case CRD_EXPONENTIAL:                               
#if DEDICATED && !defined(_MSC_VER)
         
        value = (((((float)(log(static_cast<double>(unitRandom()))))))*((-distribution.value)));
#elif DEDICATED
        value = -std::log(static_cast<double>(unitRandom())) * distribution.value;
#else
        value = static_cast<float>(-(std::log(static_cast<double>(unitRandom()))
                                     * distribution.value));
#endif
        break;
    case CRD_NORMAL:                                    
#if DEDICATED
        value = normalSample(Rand, distribution.value, distribution.variation);
#else
        value = Rand.getNormal() * distribution.variation + distribution.value;
#endif
        break;
    default:
        value = 0.0f;
        break;
    }
#if DEDICATED && !defined(_MSC_VER)
     
    if (distribution.relative)
    {
        const float rounded = ((float)(value));
        return (unitRandom() <= 0.5f ? -rounded : rounded);
    }
    return value;
#else
    return value * sign;
#endif
}

 
 
 
 
 
 
 
float evaluateTransparencyGraph(const Vec4& graph, float t)
/* RECON: unverified */ {
    const float t2 = t * t;
    const float t3 = t * t2;
    float value = t3 * graph.x + (t2 * graph.y + t * graph.z) + graph.w;
    if (value >= 1.0f)
        value = 1.0f;
    if (!(value >= 0.0f))                               
        value = 0.0f;
    return value;
}

 
 
 
 
#if defined(_MSC_VER) && defined(_M_IX86)
#define BF2_PARTICLE_GEOMETRY_CALL __thiscall
#else
#define BF2_PARTICLE_GEOMETRY_CALL
#endif

void setGeometryTransformation(void* geometry, const Mat4* transform)
/* RECON: unverified */ {
    typedef void (BF2_PARTICLE_GEOMETRY_CALL* Function)(void*, const Mat4*);
    geometry_part::slot<Function>(geometry, 0x50, 0x50)(geometry, transform);
}

void* getNextGeometry(void* geometry)
/* RECON: unverified */ {
    typedef void* (BF2_PARTICLE_GEOMETRY_CALL* Function)(void*);
    return geometry_part::slot<Function>(geometry, 0xCC, 0xD0)(geometry);
}

#if !DEDICATED
 
 
 
 
 
 
IBase* geometryTemplateManagerGetTemplate(IBase* manager, const std::string& name)
/* RECON: unverified */ {
    typedef IBase* (BF2_PARTICLE_GEOMETRY_CALL* Function)(void*, const std::string&);
    return geometry_part::slot<Function>(manager, 0x18, 0x18)(manager, name);
}

IBase* geometryTemplateCreateInstance(IBase* geometryTemplate)
/* RECON: unverified */ {
    typedef IBase* (BF2_PARTICLE_GEOMETRY_CALL* Function)(void*);
    return geometry_part::slot<Function>(geometryTemplate, 0x24, 0x24)(geometryTemplate);
}

void geometryTemplateSetUsedOnTransparentSurface(IBase* geometryTemplate, bool value)
/* RECON: unverified */ {
     
     
    typedef void (BF2_PARTICLE_GEOMETRY_CALL* Function)(void*, int);
    geometry_part::slot<Function>(geometryTemplate, 0x48, 0x48)(geometryTemplate, value ? 1 : 0);
}

bool geometryTemplateGetUsedOnTransparentSurface(IBase* geometryTemplate)
/* RECON: unverified */ {
    typedef bool (BF2_PARTICLE_GEOMETRY_CALL* Function)(void*);
    return geometry_part::slot<Function>(geometryTemplate, 0x4C, 0x4C)(geometryTemplate);
}
#endif

#undef BF2_PARTICLE_GEOMETRY_CALL

const char* const kParticleFile = "Game/Objects/Fx/Particle.cpp";    
                                                                     
}  

 
 
 
 
 
 
 
Particle::Particle(const ParticleTemplate* objectTemplate)
    : Object(objectTemplate),
      m_refCount(1),                                
      m_scaleable(0),                               
      m_age(0.0f),                                  
      m_frameUpdated(0),                            
      m_lightSource(0),                             
      m_emitterId(0xFFFFFFFFu),                     
      m_geometryPart(-1),                           
      m_assignedGeometryPart(-1),                   
      m_randomizeGeomPart(false)                    
/* RECON: different 33:52390 33:53239 */ {
    ++mNoParticlesDebug;

     
     
     
    std::string unused;

    const RandomSample lifetime = sampleDistribution(objectTemplate->m_timeToLive);
#if DEDICATED
    const bool negativeLifetime = ((lifetime)<((0.0f)));
    m_timeToLive = ((float)(lifetime));  
    if (negativeLifetime)
#else
    m_timeToLive = lifetime;
    if (m_timeToLive < 0.0f)
#endif
    {
         
        Debug(DebugTypeError, kParticleFile, 79, "")
            << "mTimeToLive should be positive for particles";
        m_timeToLive = 0.5f;
    }
#if DEDICATED && !defined(_MSC_VER)
    m_size            = ((float)(sampleDistribution(objectTemplate->m_size)));  
    m_transparency    = ((float)(sampleDistribution(objectTemplate->m_transparency)));  
    m_gravityModifier = ((float)(sampleDistribution(objectTemplate->m_gravityModifier)));  
    m_drag            = ((float)(sampleDistribution(objectTemplate->m_drag)));  
#else
    m_size            = static_cast<float>(sampleDistribution(objectTemplate->m_size));
    m_transparency    = static_cast<float>(sampleDistribution(objectTemplate->m_transparency));
    m_gravityModifier = static_cast<float>(sampleDistribution(objectTemplate->m_gravityModifier));
    m_drag            = static_cast<float>(sampleDistribution(objectTemplate->m_drag));
#endif

     
     
    Object::updateFlags(0x2808u, 0u);
    objectTemplate->setPhysicsNodeComponent(this);                       
    if (objectTemplate->m_hasCollisionPhysics)                           
        Object::updateFlags(0x100u, 0u);                                 
    else
        Object::updateFlags(0u, 0x100u);                                 
    objectTemplate->setResponsePhysicsComponent(this);                   

     
     
    IObjectTemplate* const lightTemplate = objectTemplateManager->getTemplate(
        m_template->getName() + "_lightSource", CID_LightSourceTemplate);
    if (lightTemplate)
    {
         
         
         
        Debug(DebugTypeError, kParticleFile, 103, "") << "mats";
        m_lightSource = lightTemplate->createObject();                   
         
         
        m_lightSource->setAbsoluteTransformation(Object::getVisualAbsoluteTransformation());
        m_lightSource->init();
    }

     
     
    objectManager->postMessage(this, static_cast<TemplateMessage>(29),
                               m_timeToLive + 0.033333335f);            
}

 
 
 
Particle::~Particle()
/* RECON: unverified 33:25140 33:29785 33:45137 */ {
    if (m_lightSource)
        m_lightSource->destroy(true);                                    
    --mNoParticlesDebug;
    const IObjectTemplate* const objectTemplate = m_template;
    objectTemplate->removeResponsePhysicsComponent(this);                
    objectTemplate->removePhysicsNodeComponent(this);                    
}

 
void Particle::addRef() { ++m_refCount; }          
int  Particle::getRef() { return m_refCount; }     

int Particle::release()
{
    int count = m_refCount; --count; m_refCount = count;
    if (count == 0)
        delete this;                                
    return count;
}

 
 
 
void* Particle::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<Particle*>(this);
    if (iid == IID_IParticle)
        return static_cast<IParticle*>(const_cast<Particle*>(this));    
    return 0;
}

 
 
void Particle::init()
/* RECON: different 33:57192 */ {
    const ParticleTemplate* const objectTemplate = static_cast<const ParticleTemplate*>(m_template);
    if (m_geometryPart == -1)
        m_geometryPart = objectTemplate->m_geometryPart;                

#if !DEDICATED
     
    if (g_geometryTemplateManager && !objectTemplate->m_geometry.empty())
    {
         
        ParticleTemplate* const cache = const_cast<ParticleTemplate*>(objectTemplate);
        if (!cache->m_geometryTemplate)                                  
        {
            cache->m_geometryTemplate =
                geometryTemplateManagerGetTemplate(g_geometryTemplateManager, cache->m_geometry);
            if (!cache->m_geometryTemplate)
                return;                             
            if (cache->m_usedOnTransparentSurface)                       
            {
                const bool flag = cache->m_usedOnTransparentSurface;
                if (geometryTemplateGetUsedOnTransparentSurface(cache->m_geometryTemplate) != flag)
                    geometryTemplateSetUsedOnTransparentSurface(cache->m_geometryTemplate, flag);
            }
        }
        IBase* const geometry = geometryTemplateCreateInstance(cache->m_geometryTemplate);
        if (geometry)
        {
             
             
            setComponent(geom::IID_IGeometry, geometry);                 
            geometry->release();
        }
    }
#endif

    if (m_geometry && m_randomizeGeomPart)                               
    {
         
         
         
        RandomDistribution partDistribution;
        partDistribution.distribution = CRD_UNIFORM;
        partDistribution.value = 0.0f;
        partDistribution.variation = 1.0f;
        partDistribution.relative = false;
        const int partCount = geometry_part::count(m_geometry);         
        if (partCount != -1)
        {
             
             
#if DEDICATED && defined(_MSC_VER)
             
             
            const double product = static_cast<double>(sampleDistribution(partDistribution) * partCount);
            const int part = ((int)(std::floor(product)));
#elif DEDICATED
             
             
            const float product = ((float)(((sampleDistribution(partDistribution))*((static_cast<float>(partCount))))));
            const int part = ((int)((std::floor(product))));
#else
            const float sample = sampleDistribution(partDistribution);
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
            const int part = ((int)(std::floor(static_cast<double>(sample)
                                                         * static_cast<double>(partCount))));
#else
            const int part = static_cast<int>(std::floor(static_cast<double>(sample)
                                                         * static_cast<double>(partCount)));
#endif
#endif
            m_geometryPart = part;
            m_assignedGeometryPart = part;
        }
    }

    if (!objectTemplate->m_collisionMesh.empty())                        
    {
        ICollisionManager* const manager = static_cast<ICollisionManager*>(
            classManager->getSingleton(std::string("CollisionManager")));    
        ICollisionMesh* const mesh = manager->getCollisionMeshPart(
            objectTemplate->getCollisionMesh(), objectTemplate->m_collisionPart);    
         
         
         
        mesh->createMaterialMapping(objectTemplate);                     
        if (!setComponent(IID_ICollisionMesh, mesh))
        {
             
            Debug(DebugTypeError, kParticleFile, 184, "")
                << "Couldn't create collision mesh \"" << objectTemplate->m_collisionMesh
                << "\" when creating object of template \"" << objectTemplate->getName();
        }
        mesh->release();
    }

    Object::init();
}

 
void Particle::handleMessage(TemplateMessage message, IPlayer*, bool)
{
    if (message == static_cast<TemplateMessage>(29))
        destroy(true);                              
}

 
 
 
 
 
void Particle::updateGeometry()
/* RECON: different 33:12406 */ {
    if (!m_geometry)
        return;
    int geometryPart = m_geometryPart;              
    const IObjectTemplate* const objectTemplate = m_template;
    if (geometryPart == -1)
    {
        setGeometryTransformation(m_geometry, &getVisualAbsoluteTransformation());
        for (void* next = getNextGeometry(m_geometry); next; next = getNextGeometry(next))
            setGeometryTransformation(next, &getVisualAbsoluteTransformation());
        return;
    }

    if (geometryPart >= geometry_part::count(m_geometry))
    {
         
         
        Debug(DebugTypeError, kParticleFile, 223, "")
            << objectTemplate->getName() << "::geomPart " << geometryPart << " > partCount "
            << static_cast<unsigned int>(geometry_part::count(m_geometry));
        geometryPart = 0;
    }
     
     
    geometry_part::setTransform(m_geometry, &getVisualAbsoluteTransformation(), geometryPart);
    for (unsigned int part = 0;
         part < static_cast<unsigned int>(geometry_part::count(m_geometry)); ++part)
    {
        if (part != static_cast<unsigned int>(geometryPart))
            geometry_part::setTransform(m_geometry, &Mat4::getZero(), static_cast<int>(part));
    }
}

 
void Particle::handleFrameUpdate(float)
{
    m_frameUpdated = 1;
}

 
 
 
void Particle::handleUpdate(float deltaTime, unsigned int)
/* RECON: different 33:65938 */ {
    const ParticleTemplate* const objectTemplate = static_cast<const ParticleTemplate*>(m_template);

    float lifeFraction = 0.0f;                      
    int sample;
    float blend;
    if (m_timeToLive == -1.0f)                      
    {
        sample = 0;
        blend = 0.0f;
    }
    else
    {
        lifeFraction = m_age / m_timeToLive;
        float clamped = lifeFraction;
        if (clamped > 1.0f)                         
            clamped = 1.0f;
        const float scaled = clamped * 100.0f;      
#if (defined(__APPLE__) || defined(BF2_NATIVE_X87))
        sample = ((int)(scaled));          
#else
        sample = static_cast<int>(scaled);          
#endif
        blend = scaled - static_cast<float>(sample);
    }

    IPhysicsNode* const node = static_cast<IPhysicsNode*>(m_physicsNode);    
    if (node)
    {
        const float inverse = 1.0f - blend;
        node->setGravityModifier(                                        
            (blend * objectTemplate->m_gravityModifierOverTime.m_samples[sample + 1]
             + inverse * objectTemplate->m_gravityModifierOverTime.m_samples[sample])
            * m_gravityModifier);
        node->setDrag(                                                   
            (blend * objectTemplate->m_dragOverTime.m_samples[sample + 1]
             + inverse * objectTemplate->m_dragOverTime.m_samples[sample])
            * m_drag);
    }

    if (!(m_flags & 0x02000000u))
    {
        const Vec3& sizeModifier = objectTemplate->m_sizeModifier;        
        if (sizeModifier.x != 0.0f || sizeModifier.y != 0.0f || sizeModifier.z != 0.0f)
        {
            const float size = ((1.0f - blend) * objectTemplate->m_sizeOverTime.m_samples[sample]
                                + blend * objectTemplate->m_sizeOverTime.m_samples[sample + 1])
                               * m_size;
            if (!m_scaleable && m_geometry)
                m_scaleable = static_cast<IBase*>(m_geometry)->queryInterface(geom::IID_IScaleable);
            if (m_scaleable)
            {
                Vec3 scale;
                scale.x = 1.0f;
                scale.y = 1.0f;
                scale.z = 1.0f;
                if (sizeModifier.x > 0.0f)
                    scale.x = size * sizeModifier.x;
                if (sizeModifier.y > 0.0f)
                    scale.y = size * sizeModifier.y;
                if (sizeModifier.z > 0.0f)
                    scale.z = size * sizeModifier.z;
                 
                static_cast<geom::IScaleable*>(m_scaleable)->setScale(scale);
            }
        }

        if (m_geometry)
        {
            const float alpha = evaluateTransparencyGraph(objectTemplate->m_transparencyGraph,
                                                          lifeFraction)
                              * (1.0f - m_transparency);
             
             
            geom::GeometryInstanceData* const instance =
                static_cast<geom::GeometryInstanceData*>(m_geometry);
            instance->m_float28 = alpha;
            instance->setOpacity(alpha * instance->m_float2C);
        }
    }

    if (m_lightSource)                              
        m_lightSource->setAbsoluteTransformation(getVisualAbsoluteTransformation());

    if (m_frameUpdated)
    {
        m_age = deltaTime + m_age;
         
         
         
         
        if (m_age >= m_timeToLive)
            destroy(true);
    }
}

 
 
 
 
 
 
bool Particle::handleCollision(IObject* other, const Vec3&, const Vec3& normal, const Vec3& contact,
                               int firstMaterial, int secondMaterial, CollisionFaceInfo*,
                               CollisionFaceInfo*)
/* RECON: different 33:21619 */ {
    if (m_emitterId != 0xFFFFFFFFu)
    {
        const std::map<unsigned int, IObject*>& objects =
            objectManager->getAllRegisteredObjects();                    
        const std::map<unsigned int, IObject*>::const_iterator found = objects.find(m_emitterId);
        if (found != objects.end())
        {
            IObject* const emitter = found->second;
            if (!other || other->getTemplate()->getClassID() != CID_ParticleTemplate)
            {
                 
                const Vec3& position = getAbsolutePosition();            
                const Vec3 collisionPosition(position.x + contact.x,
                                             position.y + contact.y,
                                             position.z + contact.z);
                const Vec3 offset(normal.x * 0.05f, normal.y * 0.05f,
                                  normal.z * 0.05f);
                const Vec3 soundPosition(collisionPosition.x + offset.x,
                                         collisionPosition.y + offset.y,
                                         collisionPosition.z + offset.z);
                 
                static_cast<Emitter*>(emitter)->playParticleCollisionSound(
                    soundPosition, firstMaterial, secondMaterial);
                m_emitterId = 0xFFFFFFFFu;
            }
        }
    }

    const ParticleTemplate* const objectTemplate = static_cast<const ParticleTemplate*>(m_template);
    if (!objectTemplate->m_collisionEffectName.empty())                   
    {
         
         
        const Mat4& transform = getVisualAbsoluteTransformation();
        const Vec3 direction(transform.m[8], transform.m[9], transform.m[10]);
        const Vec3 effectNormal = normal;
        const IObjectTemplate* const effect = objectTemplate->getCollisionEffectTemplate();
        const Vec3& position = getAbsolutePosition();
        const Vec3 effectPosition(position.x + contact.x,
                                  position.y + contact.y,
                                  position.z + contact.z);
        gameLogic->playCollisionEffect(effectPosition, effect, effectNormal, direction);    
        destroy(true);
    }
    return true;
}

 
void Particle::setEmitter(Emitter* emitter)
{
    m_emitterId = emitter->getObjectId();
}

 
int Particle::getMaterial() const
{
    return m_template->getMaterial();               
}

}  
}  
}  
/* RECON: missing 33:10516 _ZThn48_N4dice3hfe5world16ParticleTemplate11getGeometryEv */
/* RECON: missing 33:11287 _ZThn8_N4dice3hfe5world16ParticleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:12479 dice::hfe::world::ParticleTemplate::addRef */
/* RECON: missing 33:14461 dice::hfe::world::ParticleTemplate::queryInterface */
/* RECON: missing 33:15428 dice::hfe::world::ParticleTemplate::~ParticleTemplate */
/* RECON: missing 33:15573 _ZThn48_N4dice3hfe5world16ParticleTemplate6getRefEv */
/* RECON: missing 33:16232 dice::hfe::world::ParticleTemplate::getCollisionMesh */
/* RECON: missing 33:16408 _ZThn48_N4dice3hfe5world16ParticleTemplate7releaseEv */
/* RECON: missing 33:16698 _ZThn48_N4dice3hfe5world16ParticleTemplate11setGeometryERKSs */
/* RECON: missing 33:21461 dice::hfe::world::ParticleTemplate::setMaterial */
/* RECON: missing 33:21973 dice::hfe::world::ParticleTemplate::getRef */
/* RECON: missing 33:22119 dice::hfe::world::ParticleTemplate::queryImplementation */
/* RECON: missing 33:22268 _ZThn8_N4dice3hfe5world16ParticleTemplate6getRefEv */
/* RECON: missing 33:26041 dice::hfe::world::ParticleTemplate::setGeometryPart */
/* RECON: missing 33:26867 dice::hfe::world::ParticleTemplate::setGeometry */
/* RECON: missing 33:26938 dice::hfe::world::ParticleTemplate::getGeometry */
/* RECON: missing 33:28322 _ZThn8_NK4dice3hfe5world16ParticleTemplate14queryInterfaceEj */
/* RECON: missing 33:28744 _ZThn8_N4dice3hfe5world16ParticleTemplate6addRefEv */
/* RECON: missing 33:35594 dice::hfe::world::ParticleTemplate::~ParticleTemplate */
/* RECON: missing 33:45978 dice::hfe::world::ParticleTemplate::setCollisionPart */
/* RECON: missing 33:48070 dice::hfe::world::ParticleTemplate::release */
/* RECON: missing 33:52598 dice::hfe::world::ParticleTemplate::getClassID */
/* RECON: missing 33:57893 _ZThn8_N4dice3hfe5world16ParticleTemplate7releaseEv */
/* RECON: missing 33:58490 dice::hfe::world::ParticleTemplate::getMaterialVector */
/* RECON: missing 33:60512 _ZThn48_N4dice3hfe5world16ParticleTemplate6addRefEv */
/* RECON: missing 33:60674 _ZThn48_NK4dice3hfe5world16ParticleTemplate14queryInterfaceEj */
