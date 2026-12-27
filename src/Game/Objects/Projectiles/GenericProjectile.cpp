/* RECON: partial 33:2485 */ #line 1 "Game/Objects/Projectiles/GenericProjectile.cpp"
 
 
 
 
 
#include <iostream>
#include "GenericProjectile.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Platform/FloatPrecision.h"
#include "../GeometryPartAccess.h"    
#include "../../../Geom/IScaleable.h"
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
 
#include "../../../Geom/NativeGeometrySlots.h"
#endif

#include <cfloat>                                    
#include <cfenv>
#include <cmath>
#include <cstring>

#include "GenericProjectileTemplate.h"
#include "ProjectileFrame.h"
#include "GrenadeTrace.h"
#include "../../GameEvents/MissileInitEvent.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"                        
#include "../../SingletonServer.h"
#include "../ObjectLayoutAccess.h"
#include "../IObjectTemplate.h"
#include "../ICameraObject.h"
#include "../IPlayer.h"                               
#include "../IWeaponObject.h"
#include "../Networkables/Networkables.h"
#include "../../../AI/AIInterface/BFKnowledge/BFCollisionHandler.h"
#include "../../../AI/AIDLL/AI/Main/CommonSingletonServer.h"    
#include "../../../Core/Ids.h"
#include "../../../Core/Debug.h"                      
#include "../../../Core/Random.h"                     
#include "../../../Core/System.h"                     
#include "../../../Core/WeakPtr.h"                    
#include "../../../Geom/IGeometryTemplate.h"
#include "../../../IO/Console/IConsoleSaveable.h"     
#include "../../../IO/Network/INetworkable.h"
#include "../../../Physics/IPhysicsNode.h"            
#include "../../../Core/StringUtil.h"                 
#include "../../../Physics/PointPhysicsNode.h"        
#include "../../../Physics/MaterialManager.h"         
#include "../../../Physics/Material.h"                
#include "../Fx/EffectBundleTemplate.h"               
#include "../../../Physics/PhysicsUtil.h"             
#include "../../../Scene/Object/ObjectManager.h"      
#include "../../../Core/RandomSample.h"
#include "../../../Scene/Object/ObjectUtil.h"         
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../Fx/FxTrace.h"                   

namespace dice {
namespace hfe {
extern int g_debugMissiles;           
namespace world {

extern IBase* materialManager;       

namespace {

float unitRandom(Random& random)
/* RECON: unverified */ {
    const unsigned int raw = ((random.getRaw() >> 7) | 1u) + 1u;
    return static_cast<float>(static_cast<int>(raw)) * 0.000000059604645f;
}

 
 
RandomSample sampleRandomDistribution(const RandomDistribution& distribution)
/* RECON: unverified */ {
#if !DEDICATED || defined(_MSC_VER)
     
    const double sign = distribution.relative && unitRandom(Rand) <= 0.5f ? -1.0 : 1.0;
#endif
    RandomSample sample;
    switch (distribution.distribution)
    {
    case CRD_NONE:
        sample = distribution.value;
        break;
    case CRD_UNIFORM:
#if DEDICATED
         
        sample = (((((((distribution.variation))-((distribution.value))))*((unitRandom(Rand)))))+((distribution.value)));
#else
        sample = distribution.value
            + (distribution.variation - distribution.value) * unitRandom(Rand);
#endif
        break;
    case CRD_EXPONENTIAL:
#if DEDICATED && defined(_MSC_VER)
        sample = -distribution.value * std::log(static_cast<double>(unitRandom(Rand)));
#elif DEDICATED
         
        sample = (((-distribution.value))*((logf(unitRandom(Rand)))));  
#else
         
        sample = static_cast<float>(-static_cast<double>(distribution.value)
            * std::log(static_cast<double>(unitRandom(Rand))));
#endif
        break;
    case CRD_NORMAL:
        sample = normalSample(Rand, distribution.value, distribution.variation);
        break;
    default:
        sample = 0.0f;
        break;
    }

#if !DEDICATED || defined(_MSC_VER)
    sample *= sign;
#else
    if (distribution.relative)
    {
         
        const float rounded = ((float)(sample));
        sample = unitRandom(Rand) <= 0.5f ? -rounded : rounded;
    }
#endif
    return sample;
}

 
 
IObjectTemplate* getGeometryTemplate(IBase* geometry)
/* RECON: unverified */ {
#if defined(_MSC_VER)
     
     
    enum { GetTemplateIndex = 0x38 / 4 };
    typedef IObjectTemplate* (__thiscall *GetTemplateFn)(void*);
    void** const vtable = *reinterpret_cast<void***>(geometry);
    GetTemplateFn const getTemplate = ((GetTemplateFn)(vtable[GetTemplateIndex]));
    return getTemplate(geometry);
#else
     
    return static_cast<IObjectTemplate*>(geometry_part::getTemplate(geometry));
#endif
}

IPlayerControlObject* findPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* const pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

 
 
 
 
IPhysicsNode* objectPhysicsNode(IObject* object)
/* RECON: unverified */ {
    return static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object));
}

 
void normaliseVec3(Vec3& v)
/* RECON: unverified */ {
    const float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (fabsf(lengthSq - 1.0f) < FLT_EPSILON)
        return;
    if (fabsf(lengthSq) < FLT_EPSILON)
    {
        v.x = 0.0f; v.y = 0.0f; v.z = 0.0f;
        return;
    }
    const float inverse = 1.0f / sqrtf(lengthSq);
    v.x *= inverse; v.y *= inverse; v.z *= inverse;
}

#if DEDICATED && !defined(_MSC_VER)
 
 
bool projectileTracerBasis(Vec3& direction, Vec3& right, Vec3& up)
/* RECON: unverified */ {
    const __typeof__(projectile_frame::load(direction)) v = projectile_frame::load(direction);
    const __typeof__(((((((v.y)*(v.y)))+(((v.x)*(v.x)))))+(((v.z)*(v.z))))) squared = ((((((v.y)*(v.y)))+(((v.x)*(v.x)))))+(((v.z)*(v.z))));
    if (!((squared)>((0.025f))))
        return false;
    projectile_frame::normalise(direction,squared,false);
    if (std::fabs(direction.x) < 0.000099999997f && std::fabs(direction.z) < 0.000099999997f)
    {
        right=Vec3(1,0,0);
        if (direction.y > 0.0f)
        {
            direction=Vec3(0,1,0);
            up=Vec3(0,0,-1);
        }
        else
        {
            direction=Vec3(0,-1,0);
            up=Vec3(0,0,1);
        }
    }
    else
    {
        const __typeof__(projectile_frame::load(direction)) d = projectile_frame::load(direction);
        const __typeof__(projectile_frame::cross(projectile_frame::load(Vec3(0,1,0)),d)) r = projectile_frame::cross(projectile_frame::load(Vec3(0,1,0)),d);
        right = projectile_frame::stored(r);
        up = projectile_frame::stored(projectile_frame::cross(d,r));
    }
    return true;
}

 
 
bool projectileAcceleration(const Vec3& input, const Vec3& forward, float maximum,
                            float force, Vec3& acceleration)
/* RECON: unverified */ {
    const __typeof__(projectile_frame::load(input)) v = projectile_frame::load(input);
    const __typeof__(((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z))))) squared = ((((((v.x)*(v.x)))+(((v.y)*(v.y)))))+(((v.z)*(v.z))));
    __typeof__(sqrtf(squared)) speed = sqrtf(squared);
    if (((speed)!=(speed)))
        speed = (std::sqrt(((float)(squared))));
    Vec3 direction = input;
    projectile_frame::normalise(direction,squared,true,&speed);
    const __typeof__(projectile_frame::load(direction)) d = projectile_frame::load(direction);
    const __typeof__(projectile_frame::load(forward)) f = projectile_frame::load(forward);
    const __typeof__(((speed)*(((((((d.x)*(f.x)))+(((d.y)*(f.y)))))+(((d.z)*(f.z))))))) along = ((speed)*(((((((d.x)*(f.x)))+(((d.y)*(f.y)))))+(((d.z)*(f.z))))));
    if (!(((maximum))>=(along)))
        return false;
    __typeof__(projectile_frame::load(forward)) scaled = f;
    scaled.x = ((f.x)*((force)));
    scaled.y = ((f.y)*((force)));
    scaled.z = ((f.z)*((force)));
    acceleration = projectile_frame::stored(scaled);
    return true;
}
#endif

}  

 
 
 
GenericProjectile::GenericProjectile(const GenericProjectileTemplate* objectTemplate)
    : Bundle(objectTemplate)
/* RECON: different 33:36486 33:57408 */ {
    typedef object_detail::LayoutAccess L;

    m_refCount = 1;                                   
    m_template = objectTemplate;                      
     
     
    m_team = 0;                                       
    m_isActive = false;                               
    m_byte181 = false;                                
    m_dword198 = -1;                                  
    m_vec19C.x = 0.0f; m_vec19C.y = 0.0f; m_vec19C.z = 0.0f;
    m_startPos.x = 0.0f; m_startPos.y = 0.0f; m_startPos.z = 0.0f;
    m_dword1B4 = 0;
    m_dword1B8 = 0;
    m_dword1BC = 0;
    m_damage = objectTemplate->m_projectileDamage;            
    m_dword1C4 = 0;                                   
    m_tick1C8 = -1000;                                
    m_vector1CC.x = 0.0f; m_vector1CC.y = 0.0f; m_vector1CC.z = 0.0f;
    m_vec1D8.x = 0.0f; m_vec1D8.y = 0.0f; m_vec1D8.z = 0.0f;
    m_targetObjectWeak = 0;                           
    m_projectileCamera = 0;                           
    m_dword1EC = -1;                                  
    m_associatedTracerWeak = 0;                       
    m_localPredictedWeak = 0;                         
    m_interpolationProxyWeak = 0;                     
    m_byte1FC = false;
    m_byte1FD = false;
    m_dword200 = 0;
    m_countHit = false;
    m_localPredict = false;
    m_byte206 = true;
    m_byte20C = false;
    m_vec210.x = 0.0f; m_vec210.y = 0.0f; m_vec210.z = 0.0f;
    m_trailEffectObject = 0;
    m_geometrySwap224 = 0;
    m_geometrySwap228 = 0;
    m_vec22C.x = 0.0f; m_vec22C.y = 0.0f; m_vec22C.z = 0.0f;

    m_collisionComp = 0;                              
    m_detonationComp = 0;
    m_seekComp = 0;
    m_followComp = 0;
    m_ricochetComp = 0;
    m_penetrateComp = 0;
    m_soundComp = 0;

     
    GenericProjectileTemplate* tpl = const_cast<GenericProjectileTemplate*>(m_template);
    if (!tpl->m_field198)
        tpl->m_field198 = static_cast<MaterialManager*>(materialManager)
                              ->getMaterialPtr(static_cast<unsigned int>(tpl->m_material));

     
    const int physicsType = tpl->m_physicsType;
    if (physicsType == 3 || physicsType == 4)
    {
        PointPhysicsNode* const node = static_cast<PointPhysicsNode*>(L::physicsNode(this));
        if (node)
        {
            int lod = tpl->m_otherCollisionLod;
            if (lod == -1)
                lod = 2;
            node->setOtherCollisionLod(lod);
        }
    }
}

 
 
 
 
namespace {
void dropWeakBlock(void* block)
/* RECON: unverified */ {
    if (!block)
        return;
    int* refCount = static_cast<int*>(block);
    if ((*refCount)-- == 1)
        ::operator delete(block);
}

void assignProjectileWeakBlock(void*& destination,
                               const WeakPtr<IProjectileObject>& incoming)
/* RECON: unverified */ {
    WeakPtr<IProjectileObject>::Ctrl* block = incoming.m_ctrl;
    if (block)
        ++block->refCount;
    dropWeakBlock(destination);
    destination = block;
}

void assignObjectWeakBlock(void*& destination, IObject* object)
/* RECON: unverified */ {
    WeakPtr<IObject> incoming = object ? object->getWeakPtr() : WeakPtr<IObject>();
    WeakPtr<IObject>::Ctrl* block = incoming.m_ctrl;
    if (block)
        ++block->refCount;
    dropWeakBlock(destination);
    destination = block;
}

 
IBase* createTracerGeometry(IObjectTemplate* erasedTemplate)
/* RECON: unverified */ {
    return static_cast<IBase*>(
        reinterpret_cast<geom::IGeometryTemplate*>(erasedTemplate)->createInstance());
}
}  

GenericProjectile::~GenericProjectile()
/* RECON: different 33:13171 33:29819 33:56613 */ {
    dropWeakBlock(m_interpolationProxyWeak);
    dropWeakBlock(m_localPredictedWeak);
    dropWeakBlock(m_associatedTracerWeak);
    dropWeakBlock(m_targetObjectWeak);
     
     
}

void GenericProjectile::init()
/* RECON: different 33:58141 */ {
    typedef object_detail::LayoutAccess L;

    Bundle::init();
    updateFlags(0, 0xC00);
    updateFlagsRecursive(0, 0xC00);
    if (getNetworkable())
        m_byte181 = true;
    updateGeometry();
    const_cast<GenericProjectileTemplate*>(m_template)->getTracerTemplate();       
    const_cast<GenericProjectileTemplate*>(m_template)->getWaterTracerTemplate();  
    initComponents();
    determineExplosionType();

    if (m_template->m_useProjectileCamera)                        
    {
        IObject* child = const_cast<IObject*>(getChild());
        if (child)
        {
            do
            {
                if (L::objectTemplate(child)->getClassID() == CID_CameraTemplate)
                {
                    m_projectileCamera = static_cast<ICameraObject*>(
                        child->queryInterface(world::IID_ICameraObject));
                    break;
                }
                child = L::sibling(child);
            } while (child);
        }
    }
}
void GenericProjectile::disableCachedObject()
{
    resetProjectile(false);
    SimpleObject::disableCachedObject();

     
    if (!m_template->m_field210 && m_template->m_string208.length())
        const_cast<GenericProjectileTemplate*>(m_template)->m_field210 =
            world::objectTemplateManager->getTemplate(m_template->m_string208);
    if (!m_template->m_field214 && m_template->m_string20C.length())
        const_cast<GenericProjectileTemplate*>(m_template)->m_field214 =
            world::objectTemplateManager->getTemplate(m_template->m_string20C);

     
     
    if (hasTracer())
        setComponent(geom::IID_IGeometry, 0);

    m_collisionComp = 0;
    m_detonationComp = 0;
    m_seekComp = 0;
    m_followComp = 0;
    m_ricochetComp = 0;
    m_penetrateComp = 0;
    m_soundComp = 0;
}
void GenericProjectile::enableCachedObject()
{
    m_localPredict = false;
    Bundle::enableCachedObject();
    initComponents();
}

 
void GenericProjectile::initComponents()
{
    m_collisionComp = static_cast<IProjectileCollisionComp*>(
        queryComponent(IID_IProjectileCollisionComp, IID_IProjectileCollisionComp));
    m_detonationComp = static_cast<IProjectileDetonationComp*>(
        queryComponent(IID_IProjectileDetonationComp, IID_IProjectileDetonationComp));
    m_seekComp = static_cast<IProjectileSeekComp*>(
        queryComponent(IID_IProjectileSeekComp, IID_IProjectileSeekComp));
    m_followComp = static_cast<IProjectileFollowComp*>(
        queryComponent(IID_IProjectileFollowComp, IID_IProjectileFollowComp));
    m_ricochetComp = static_cast<IProjectileRicochetComp*>(
        queryComponent(IID_IProjectileRicochetComp, IID_IProjectileRicochetComp));
    m_penetrateComp = static_cast<IProjectilePenetrateComp*>(
        queryComponent(IID_IProjectilePenetrateComp, IID_IProjectilePenetrateComp));
    m_soundComp = static_cast<IProjectileSoundComp*>(
        queryComponent(IID_IProjectileSoundComp, IID_IProjectileSoundComp));
    if (m_soundComp)
        m_soundComp->initSoundComp(m_template);
}

 
 
 
void GenericProjectile::destroy(bool force)
/* RECON: different 33:63466 */ {
    typedef object_detail::LayoutAccess L;

    if (grenade_trace::selected(this))
    {
        grenade_trace::log(this, "destroy", "force=%d", force ? 1 : 0);
        grenade_trace::retire(this);
    }
    resetProjectile(!force);
    if (m_geometrySwap224 && static_cast<void*>(m_geometrySwap224) != L::geometry(this))
    {
        m_geometrySwap224->release();
        m_geometrySwap224 = 0;
    }
    if (m_geometrySwap228 && static_cast<void*>(m_geometrySwap228) != L::geometry(this))
    {
        m_geometrySwap228->release();
        m_geometrySwap228 = 0;
    }
    SimpleObject::destroy(force);
}

 
 
 
void GenericProjectile::resetProjectile(bool a2)
/* RECON: different 33:37225 */ {
    if (m_localPredictedWeak)
    {
        IObject* const target =
            static_cast<WeakPtr<IObject>::Ctrl*>(m_localPredictedWeak)->target;
        if (target)
            objectManager->destroyObject(target);
    }
    if (m_interpolationProxyWeak)
    {
        IObject* const target =
            static_cast<WeakPtr<IObject>::Ctrl*>(m_interpolationProxyWeak)->target;
        if (target)
            objectManager->destroyObject(target);
    }

    if (!m_isActive)
        return;

    m_byte181 = true;
    m_tick1C8 = -1000;
    m_isActive = false;
    m_byte1FC = false;
    m_dword1C4 = 0;

    dropWeakBlock(m_targetObjectWeak);
    m_targetObjectWeak = 0;

     
     
    if (m_collisionComp)
        m_collisionComp->resetProjectile(a2);
    if (m_soundComp)
        m_soundComp->reset();

    if (m_template->m_addToProjectileList)
        gameLogic->removeProjectile(this);

     
    if (ai::CommonSingletonServer::m_iBFCollisionHandler)
        static_cast<ai::IBFCollisionHandler*>(ai::CommonSingletonServer::m_iBFCollisionHandler)
            ->handleProjectileTimeout(static_cast<IProjectileObject*>(this), this);

    destroyTrailEffect();

    IObject* const launcherWeapon = getLauncherWeapon();
    if (launcherWeapon)
    {
        IWeaponObject* const weapon = static_cast<IWeaponObject*>(
            launcherWeapon->queryInterface(IID_IWeaponObject));
        if (weapon)
            weapon->projectileWasReset(this);
    }

    disableProjectileCamera();

    IProjectileObject* const tracerFace = m_associatedTracerWeak
        ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
        : 0;
    if (tracerFace)
    {
         
         
         
        GenericProjectile* const tracer = static_cast<GenericProjectile*>(tracerFace);
        tracer->resetProjectile(false);
         
        IProjectileObject* const currentTracer = m_associatedTracerWeak
            ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
            : 0;
        game->destroyObject(static_cast<IObject*>(static_cast<GenericProjectile*>(currentTracer)));
        dropWeakBlock(m_associatedTracerWeak);
        m_associatedTracerWeak = 0;
    }

    if (m_template->m_byte1FA && SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->removeItem(2, this);

    m_byte206 = true;
    stopEffects();
}

 
void GenericProjectile::initNetworkableComp()
/* RECON: different 33:11325 */ {
    if (m_localPredict)
        return;
    if (!m_template)
        return;
    if (m_template->getNetworkableInfo().compare(""))
        setNetworkableComp(this, CID_GenericProjectileNetworkable);
}

 
 
void  GenericProjectile::addRef() { ++m_refCount; }

 
 
 
 
int   GenericProjectile::getRef() { return m_refCount; }

 
int   GenericProjectile::release()
{
        int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;
    return r;
}

 
 
 
 
 
void* GenericProjectile::queryInterface(unsigned int iid) const
{
    void* result = const_cast<IObject*>(static_cast<const IObject*>(this));
    if (iid == IID_IBase)
        return result;
    if (iid == world::IID_IObject)
        return result;
    if (iid == io::IID_IConsoleSaveable)
        return const_cast<io::IConsoleSaveable*>(static_cast<const io::IConsoleSaveable*>(this));
    if (iid == world::IID_IProjectileObject)
        return const_cast<IProjectileObject*>(static_cast<const IProjectileObject*>(this));
    return 0;
}

 
 
 
void GenericProjectile::handleUpdate(float dt, unsigned int flags)
/* RECON: different 33:18564 */ {
    if ((flags & 4u) || m_byte181)
        return;

    float timeUntilCanDetonate = 0.0f;
    if (m_detonationComp)
        timeUntilCanDetonate = m_detonationComp->getTimeUntilCanDetonate();

    if (getDetonateAfterProjectileStopped() && m_byte20C
        && timeUntilCanDetonate <= 0.0f)
    {
        const Vec3& position = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
         
         
        const __typeof__((((position.x))-((m_vec210.x)))) dx = (((position.x))-((m_vec210.x)));
        const __typeof__((((position.y))-((m_vec210.y)))) dy = (((position.y))-((m_vec210.y)));
        const __typeof__((((position.z))-((m_vec210.z)))) dz = (((position.z))-((m_vec210.z)));
        const float distanceSquared = ((float)(((((((dx)*(dx)))+(((dy)*(dy)))))+(((dz)*(dz))))));
        const bool stopped = (((((getDetonateAfterProjectileStoppedMinSpeed()))*((dt))))>((distanceSquared)));
#else
        const float dx = position.x - m_vec210.x;
        const float dy = position.y - m_vec210.y;
        const float dz = position.z - m_vec210.z;
        const float distanceSquared = dx * dx + dy * dy + dz * dz;
        const bool stopped = getDetonateAfterProjectileStoppedMinSpeed() * dt > distanceSquared;
#endif
        if (stopped && !getDetonate())
        {
            updateFlags(0, 0x800u);
            m_byte20C = false;
            detonate(false);
        }
    }

    m_vec210 = getAbsolutePosition();
    if (m_trailEffectObject)
        m_trailEffectObject->setAbsolutePosition(getAbsolutePosition());

    if (gameLogic->isServer() || m_template->getNetworkableInfo().empty())
    {
        IObject* target = 0;
        int seekTickOffset = 0;

         
         
         
         
         
         
        if (m_seekComp)
        {
            m_seekComp->updateComponent(dt, flags);
            target = m_seekComp->getTargetObject();
            seekTickOffset = m_seekComp->getTrackingDelayTick();
        }

         
         
         
         
        if (m_followComp)
        {
            m_followComp->setDelayTick(
                static_cast<unsigned int>(m_dword1BC) + static_cast<unsigned int>(seekTickOffset));
            m_followComp->setTargetObject(target);
            m_followComp->updateComponent(dt, flags);
        }

        if (m_collisionComp)
            m_collisionComp->updateComponent(dt, flags);

         
         
        if (static_cast<unsigned int>(m_dword1BC) + static_cast<unsigned int>(m_template->m_armingDelayTicks)
            <= WorldPref::getTickCount())
        {
            if (m_detonationComp)
            {
                m_detonationComp->setTargetObject(target);
                m_detonationComp->updateComponent(dt, flags);
            }
        }
        (void)seekTickOffset;
    }

    if (m_localPredict && m_collisionComp)
        m_collisionComp->updateComponent(dt, flags);

    IProjectileObject* const tracerFace = m_associatedTracerWeak
        ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
        : 0;
    if (tracerFace)
    {
         
         
         
         
         
         
        IObject* const tracerObject = static_cast<IObject*>(tracerFace->queryInterface(IID_IObject));
        IPhysicsNode* const tracerNode = objectPhysicsNode(tracerObject);
        IPhysicsNode* const ourNode = objectPhysicsNode(this);

        const Vec3& here = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
         
        const __typeof__((((m_startPos.x))-((here.x)))) dx = (((m_startPos.x))-((here.x)));
        const __typeof__((((m_startPos.y))-((here.y)))) dy = (((m_startPos.y))-((here.y)));
        const __typeof__((((m_startPos.z))-((here.z)))) dz = (((m_startPos.z))-((here.z)));
        const __typeof__(((((((dx)*(dx)))+(((dy)*(dy)))))+(((dz)*(dz))))) distanceSquared = ((((((dx)*(dx)))+(((dy)*(dy)))))+(((dz)*(dz))));
        float travelled = ((float)(sqrtf(distanceSquared)));
        if (isnan(travelled)) travelled = std::sqrt(((float)(distanceSquared)));
#else
        const float travelled = sqrtf(
            (m_startPos.x - here.x) * (m_startPos.x - here.x) +
            (m_startPos.y - here.y) * (m_startPos.y - here.y) +
            (m_startPos.z - here.z) * (m_startPos.z - here.z));
#endif

        const std::string special("AAV_TYPE95guns_Projectile");
        if (compareIgnoreCase(object_detail::LayoutAccess::objectTemplate(this)->getName(), special) != 0)
        {
             
            if (ourNode)
                m_vec22C = ourNode->getPositionalSpeed();
            if (tracerNode)
                tracerNode->setPositionalSpeed(m_vec22C);
        }
        else if (travelled > m_template->m_tracerConvergeDistance)
        {
             
            tracerObject->setAbsolutePosition(getAbsolutePosition());
            if (ourNode && tracerNode)
                tracerNode->setPositionalSpeed(ourNode->getPositionalSpeed());
        }
        else
        {
             
             
             
            static const bool converge = false;
            if (converge && tracerNode)
            {
                 
                float blend = travelled / m_template->m_tracerConvergeDistance;
                if (blend < 0.0f)
                    blend = 0.0f;
                else if (blend > 1.0f)
                    blend = 1.0f;
                const float remaining = 1.0f - blend;

                const Vec3& tracerPos = tracerObject->getAbsolutePosition();
                const Vec3& ourPos = getAbsolutePosition();
                Vec3 target;
                target.x = ourPos.x + remaining * (tracerPos.x - m_startPos.x);
                target.y = ourPos.y + remaining * (tracerPos.y - m_startPos.y);
                target.z = ourPos.z + remaining * (tracerPos.z - m_startPos.z);
                tracerObject->setAbsolutePosition(target);
            }
        }

         
         
         
        if (tracerNode)
        {
            Vec3 direction = tracerNode->getPositionalSpeed();
            Vec3 right;
            Vec3 up;
#if DEDICATED && !defined(_MSC_VER)
            const bool hasBasis = projectileTracerBasis(direction,right,up);
#else
            const float speedSquared = direction.y * direction.y + direction.x * direction.x
                                     + direction.z * direction.z;
            const bool hasBasis = speedSquared > 0.025f;
#endif
            if (hasBasis)
            {
#if !DEDICATED || defined(_MSC_VER)
                normaliseVec3(direction);

                if (fabsf(direction.x) < 0.000099999997f && fabsf(direction.z) < 0.000099999997f)
                {
                    right.x = 1.0f; right.y = 0.0f; right.z = 0.0f;
                    up.x = 0.0f;    up.y = 0.0f;
                    direction.x = 0.0f;
                    direction.z = 0.0f;
                    if (direction.y <= 0.0f)
                    {
                        direction.y = -1.0f;
                        up.z = 1.0f;
                    }
                    else
                    {
                        direction.y = 1.0f;
                        up.z = -1.0f;
                    }
                }
                else
                {
                    right.x = direction.z;
                    right.y = 0.0f;
                    right.z = -direction.x;
                    up.x = direction.y * right.z - direction.z * right.y;
                    up.y = direction.z * right.x - direction.x * right.z;
                    up.z = direction.x * right.y - direction.y * right.x;
                }
#endif
                const Mat4& current = tracerObject->getAbsoluteTransformation();
                Mat4 frame = Mat4::getIdentity();
                frame.m[0] = right.x;     frame.m[1] = right.y;     frame.m[2] = right.z;
                frame.m[4] = up.x;        frame.m[5] = up.y;        frame.m[6] = up.z;
                frame.m[8] = direction.x; frame.m[9] = direction.y; frame.m[10] = direction.z;
                frame.m[12] = current.m[12];
                frame.m[13] = current.m[13];
                frame.m[14] = current.m[14];
                tracerObject->setAbsoluteTransformation(frame);
            }
        }
    }

     
     
     
     
     
    if (m_template->m_field1EC > 0.0f)
    {
        IPhysicsNode* const node = objectPhysicsNode(this);
         
         
        {
            const Mat4& transform = getAbsoluteTransformation();
            Vec3 forward;
            forward.x = transform.m[8];
            forward.y = transform.m[9];
            forward.z = transform.m[10];

            Vec3 velocity = node->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
            Vec3 acceleration;
            if (projectileAcceleration(velocity,forward,m_template->m_field1F0,m_template->m_field1EC,acceleration))
                node->setPositionalAcceleration(acceleration);
#else
            const float speed = sqrtf(velocity.x * velocity.x +
                                      velocity.y * velocity.y +
                                      velocity.z * velocity.z);
            normaliseVec3(velocity);

            const float along = speed * (velocity.x * forward.x +
                                         velocity.y * forward.y +
                                         velocity.z * forward.z);
            if (m_template->m_field1F0 >= along)
            {
                Vec3 acceleration;
                acceleration.x = forward.x * m_template->m_field1EC;
                acceleration.y = forward.y * m_template->m_field1EC;
                acceleration.z = forward.z * m_template->m_field1EC;
                node->setPositionalAcceleration(acceleration);
            }
#endif
        }
    }
}

 
 
 
void GenericProjectile::handleMessage(TemplateMessage message, IPlayer* player, bool flag)
/* RECON: different 33:64911 */ {
    typedef object_detail::LayoutAccess L;

    switch (static_cast<int>(message))
    {
    case 0:
        if (!m_byte181)
            startStartEffect();
        return;

    case 24:
    case 29:
        if (getLocalPredict())
        {
            if (getLocalPredict() && m_byte206)
                handleMessage(static_cast<TemplateMessage>(32), player, flag);
            return;
        }

         
         
        if (!m_byte181 && (gameLogic->isServer() || !getNetworkable()))
        {
            IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(this));
            if (node)
            {
                const Vec3 speed = node->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
                 
                 
                const float squared = (((((((speed.x))*((speed.x))))+((((speed.y))*((speed.y))))))+((((speed.z))*((speed.z)))));
                float magnitude = sqrtf(squared);
                if (((magnitude)!=(magnitude))) magnitude = (std::sqrt(((float)(squared))));
                const bool moving = ((magnitude)>((1)));
#else
                const float speedMagnitude = static_cast<float>(std::sqrt(
                    speed.x * speed.x + speed.y * speed.y + speed.z * speed.z));
                const bool moving = speedMagnitude > 1.0f;
#endif
                if (moving
                    && m_tick1C8 + 10 < static_cast<int>(WorldPref::getTickCount()))
                {
                    m_dword1C4 = 0;
                    const float* const transform = getAbsoluteTransformation().m;
                    m_vector1CC.x = -transform[8];
                    m_vector1CC.y = -transform[9];
                    m_vector1CC.z = -transform[10];
                    dropWeakBlock(m_targetObjectWeak);
                    m_targetObjectWeak = 0;
                    m_vec1D8 = getAbsolutePosition();
                }
            }
        }

        if (!m_template->m_hasOnTimeEffect || m_byte181)
            handleMessage(static_cast<TemplateMessage>(32), player, flag);
        else
            handleMessage(static_cast<TemplateMessage>(31), player, flag);
        return;

    case 31:
        if (!m_byte181)
        {
            if (getDetonateAfterProjectileStopped())
            {
                m_byte20C = true;
                updateFlags(0x800u, 0);
            }
            else
            {
                detonate(false);
            }
        }
        return;

    case 32:
        if (!m_byte1FC)
        {
             
            if (!gameLogic->isServer() && getNetworkable())
                hideProjectile();
            else
                game->destroyObject(this);
        }
        return;

    default:
        return;
    }
}

 
 
 
 
bool GenericProjectile::handleCollision(IObject* other,
                                        const Vec3& vecA,
                                        const Vec3& vecB,
                                        const Vec3& vecC,
                                        int intA,
                                        int materialId,
                                        CollisionFaceInfo* faceA,
                                        CollisionFaceInfo* faceB)
/* RECON: different 33:64596 */ {
    if (m_byte181)
        return true;

    if (m_byte1FC)
    {
        objectManager->postMessage(this, static_cast<TemplateMessage>(32), 0.0f);
        return false;
    }

    IProjectileObject* const tracerFace = m_associatedTracerWeak
        ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
        : 0;
    if (tracerFace)
    {
        GenericProjectile* const tracer = static_cast<GenericProjectile*>(tracerFace);
        tracer->resetProjectile(false);
         
        IProjectileObject* const currentTracer = m_associatedTracerWeak
            ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
            : 0;
        game->destroyObject(static_cast<IObject*>(static_cast<GenericProjectile*>(currentTracer)));
        dropWeakBlock(m_associatedTracerWeak);
        m_associatedTracerWeak = 0;
    }

     
     
    Material* const collisionMaterial =
        static_cast<MaterialManager*>(materialManager)->getMaterialPtr(
            static_cast<unsigned int>(materialId));
    if (getUnderWater() == 0.0f
        || collisionMaterial->getHasWaterPhysics())
    {
        m_dword1C4 = materialId;
    }

     
     
#if defined(_WIN32) && defined(_M_IX86)
    const auto collisionLoad = [](float value) {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        if ((bits & 0x7fffffffU) - 0x7f800001U < 0x003fffffU) {
            feraiseexcept(FE_INVALID);
            bits |= 0x00400000U;
            std::memcpy(&value, &bits, sizeof(value));
        }
        return value;
    };
    const float collisionZ = collisionLoad(vecB.z);
    const float collisionY = collisionLoad(vecB.y);
    const float collisionX = vecB.x;
    m_vector1CC.y = collisionY;
    m_vector1CC.x = collisionX;
    m_vector1CC.z = collisionZ;
#else
    std::memmove(&m_vector1CC, &vecB, sizeof(m_vector1CC));
#endif
    m_tick1C8 = static_cast<int>(WorldPref::getTickCount());
    const Vec3& absolutePosition = getAbsolutePosition();
    m_vec1D8.x = absolutePosition.x + vecC.x;
    m_vec1D8.y = absolutePosition.y + vecC.y;
    m_vec1D8.z = absolutePosition.z + vecC.z;
    assignObjectWeakBlock(m_targetObjectWeak, other);

    if (grenade_trace::selected(this))
    {
        grenade_trace::log(this, "collision",
            "other=%u material=%d recorded_material=%d int_a=%d "
            "a=(%.9g,%.9g,%.9g) b=(%.9g,%.9g,%.9g) c=(%.9g,%.9g,%.9g) "
            "impact=(%.9g,%.9g,%.9g)",
            other ? other->getObjectId() : 0u, materialId, m_dword1C4, intA,
            vecA.x, vecA.y, vecA.z, vecB.x, vecB.y, vecB.z, vecC.x, vecC.y, vecC.z,
            m_vec1D8.x, m_vec1D8.y, m_vec1D8.z);
    }

     
    if (g_debugMissiles && m_seekComp)
    {
        if (m_seekComp->getTargetObject())
        {
            m_seekComp->getTargetObject()->getAbsolutePosition();
        }
    }

    if (!m_collisionComp)
        return false;

    if (!getLocalPredict() || (!m_followComp && !m_seekComp))
    {
        return m_collisionComp->handleCollision(
            other, vecA, vecB, vecC, intA, materialId, m_template->m_material,
            faceA, faceB);
    }
    return false;
}

 
 
void GenericProjectile::detonate(bool forced)
/* RECON: different 33:57700 */ {
     
    BF2_FX_TRACE("projectile detonate: %s forced=%d networked=%d server=%d tracer=%d",
                 m_template->getName().c_str(), forced ? 1 : 0,
                 m_template->getNetworkableInfo().empty() ? 0 : 1,
                 gameLogic->isServer() ? 1 : 0, m_byte1FC ? 1 : 0);
    if (!forced && !m_template->getNetworkableInfo().empty() && !gameLogic->isServer())
        return;

    if (m_byte1FC)
    {
        objectManager->postMessage(this, static_cast<TemplateMessage>(32), 0.5f);
        return;
    }

    destroyTrailEffect();

    const int currentTick = static_cast<int>(WorldPref::getTickCount());
    BF2_FX_TRACE("projectile arming: %s activated=%d delayTicks=%d now=%d armed=%d detonationComp=%d",
                 m_template->getName().c_str(), m_dword1BC, m_template->m_armingDelayTicks,
                 currentTick, m_dword1BC + m_template->m_armingDelayTicks <= currentTick ? 1 : 0,
                 m_detonationComp ? 1 : 0);
    if (m_dword1BC + m_template->m_armingDelayTicks <= currentTick)
    {
         
        const Vec3& position = getAbsolutePosition();
        BF2_FX_TRACE("projectile impact arm: %s taken=%d pos=(%.1f %.1f %.1f)",
                     m_template->getName().c_str(),
                     ((!gameLogic->isServer() && getNetworkable())
                      || m_tick1C8 > static_cast<int>(WorldPref::getTickCount()) + 1) ? 1 : 0,
                     position.x, position.y, position.z);
        if ((!gameLogic->isServer() && getNetworkable())
            || m_tick1C8 > static_cast<int>(WorldPref::getTickCount()) + 1)
        {
             
             
             
             
             
             
            const Mat4& transform = getAbsoluteTransformation();
            Vec3 forward;
            forward.x = transform.m[8];
            forward.y = transform.m[9];
            forward.z = transform.m[10];

            gameLogic->doImpact(getMaterial(), m_dword1C4,
                                static_cast<MaterialCollisionType>(getDefaultCollisionType(0)),
                                position, m_vector1CC, forward,
                                this, 0, 0, 0, Vec3::getZero(), false);
        }
        else if (m_tick1C8 != -1000)
        {
            setAbsolutePosition(m_vec1D8);
        }

        if (m_detonationComp)
        {
             
             
            IObject* const target = m_targetObjectWeak
                ? static_cast<WeakPtr<IObject>::Ctrl*>(m_targetObjectWeak)->target
                : 0;
            m_detonationComp->detonate(target, m_dword1C4, position,
                                       static_cast<unsigned int>(m_tick1C8),
                                       m_vector1CC, 0);
        }
    }
    else if (!m_followComp)
    {
        return;
    }

    if (grenade_trace::selected(this))
    {
        grenade_trace::log(this, "detonate", "forced=%d cached_position=(%.9g,%.9g,%.9g)",
            forced ? 1 : 0, m_absoluteTransformation.m[12],
            m_absoluteTransformation.m[13], m_absoluteTransformation.m[14]);
    }
    hideProjectile();
    const float destroyDelay = getNetworkable() && gameLogic->isServer() ? 0.5f : 0.0f;
    objectManager->postMessage(this, static_cast<TemplateMessage>(32), destroyDelay);

     
    if (ai::CommonSingletonServer::m_iBFCollisionHandler)
        static_cast<ai::IBFCollisionHandler*>(ai::CommonSingletonServer::m_iBFCollisionHandler)
            ->handleProjectileTimeout(static_cast<IProjectileObject*>(this), this);
}

 
 
void GenericProjectile::hideProjectile()
/* RECON: different 33:16478 */ {
    typedef object_detail::LayoutAccess L;

    m_byte181 = true;
    updateFlags(0, 0x1502u);
    updateFlagsRecursive(0, 0x1402u);
    disablePhysics(this, false);

    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(this));
    if (node)
    {
        node->setPositionalSpeed(Vec3::getZero());
        node->setPositionalAcceleration(Vec3::getZero());
    }

    IProjectileObject* const tracerFace = m_associatedTracerWeak
        ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
        : 0;
    if (tracerFace)
    {
        GenericProjectile* const tracer = static_cast<GenericProjectile*>(tracerFace);
        tracer->resetProjectile(false);
         
        IProjectileObject* const currentTracer = m_associatedTracerWeak
            ? static_cast<WeakPtr<IProjectileObject>::Ctrl*>(m_associatedTracerWeak)->target
            : 0;
        game->destroyObject(static_cast<IObject*>(static_cast<GenericProjectile*>(currentTracer)));
        dropWeakBlock(m_associatedTracerWeak);
        m_associatedTracerWeak = 0;
    }

    stopEffects();
}

 
 
 
 
 
void GenericProjectile::activate()
/* RECON: different 33:43746 */ {
    typedef object_detail::LayoutAccess L;

    if (m_isActive)
        return;

    m_isActive = true;
    setObjectInDestroyList(false);
    m_playedImpactEffectAtTick = 0;               

    unsigned int setFlags = 0;
    unsigned int clearFlags = 0;
    if (((!gameLogic->isServer() && getNetworkable()) || getLocalPredict())
        && (m_followComp || m_seekComp))
    {
        clearFlags |= 0x100u;
    }
    else
    {
        setFlags |= 0x100u;
    }

    m_exactLaunchTime = static_cast<float>(g_system->getExactTime());
    m_worldLaunchTime = static_cast<float>(WorldPref::getWorldTime());
    m_byte181 = false;

    if (m_detonationComp)
        m_detonationComp->activate();

    m_dword1BC = WorldPref::getTickCount();
    m_tick1C8 = -1000;
    m_dword1C4 = 0;
    m_damage = m_template->m_projectileDamage;
    m_vector1CC.x = 0.0f;
    m_vector1CC.y = 0.0f;
    m_vector1CC.z = 1.0f;

    dropWeakBlock(m_targetObjectWeak);
    m_targetObjectWeak = 0;
    m_vec1D8.x = 0.0f;
    m_vec1D8.y = 0.0f;
    m_vec1D8.z = 0.0f;
    m_dword200 = 0;
    m_countHit = false;
    m_byte20C = false;

    if (m_template->m_invisible)
    {
        clearFlags |= 0x1402u;
    }
    else
    {
        setFlags |= 0x402u;
        if (L::geometry(this))
            setFlags |= 0x1000u;
    }

    resetPhysics(this, false);
    if (isPhysicsDisabled(this))
        reenablePhysics(this, false);

    if (m_soundComp)
        m_soundComp->activate();
    if (m_seekComp)
        m_seekComp->activate();
    if (m_followComp)
        m_followComp->activate();

    const float startDelay = m_template->m_field1D4;
    if (startDelay <= 0.0f)
        startStartEffect();
    else
        objectManager->postMessage(this, static_cast<TemplateMessage>(0), startDelay);

#if DEDICATED && !defined(_MSC_VER)
    float timeToLive = ((float)(sampleRandomDistribution(m_template->m_timeToLive)));
#else
    float timeToLive = static_cast<float>(sampleRandomDistribution(m_template->m_timeToLive));
#endif
    if (getLocalPredict())
        timeToLive = 1.0f;
    objectManager->postMessage(this, static_cast<TemplateMessage>(29), timeToLive);

    if (m_template->m_tracerScaler > 0.0f)
    {
        IBase* const geometry = static_cast<IBase*>(L::geometry(this));
        if (geometry)
        {
            geom::IScaleable* const scaleable = static_cast<geom::IScaleable*>(
                geometry->queryInterface(geom::IID_IScaleable));
            if (scaleable)
            {
                Vec3 scale;
                scale.x = m_template->m_tracerSizeModifier;
                scale.y = m_template->m_tracerSizeModifier;
                scale.z = m_template->m_minTracerScaler * m_template->m_tracerSizeModifier;
                 
                scaleable->setScale(scale);
            }
            setFlags |= 0x800u;
        }
    }

    if ((m_collisionComp && m_collisionComp->hasUpdate())
        || (m_detonationComp && m_detonationComp->hasUpdate())
        || (m_seekComp && m_seekComp->hasUpdate())
        || (m_followComp && m_followComp->hasUpdate()))
    {
        setFlags |= 0x800u;
    }

    ++m_dword1B8;
    if (m_template->m_addToProjectileList)
        gameLogic->addProjectile(this);

    if (m_collisionComp)
        m_collisionComp->activate();

     
     
    IObjectTemplate* const trailTemplate = getUnderWater() > 0.0f
        ? m_template->m_field210
        : m_template->m_field214;
    if (trailTemplate)
    {
         
         
         
         
         
        const EffectBundleTemplate* const effectTemplate =
            static_cast<const EffectBundleTemplate*>(trailTemplate);
        if (sampleRandomDistribution(effectTemplate->m_dist2E0) != -1.0f)
            m_trailEffectObject = trailTemplate->createObject();
    }

    playTrailEffect();
     
     
    ::dice::hfe::world::updateFlagsRecursive(this, setFlags, clearFlags);
}

 
static int stub_31(int*) /* RECON: stub 33:37225 */ { int a[40]; stub_31(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_31(a); } return x+y+z; }  
void GenericProjectile::startStartEffect()
{
    for (IObject* child = const_cast<IObject*>(getChild()); child;
         child = child->getSibling())
    {
        child->handleMessage(static_cast<TemplateMessage>(68), 0, false);
        child->handleMessage(static_cast<TemplateMessage>(0), 0, false);
    }
}

 
void GenericProjectile::stopEffects()
{
    for (IObject* child = const_cast<IObject*>(getChild()); child;
         child = child->getSibling())
    {
        child->handleMessage(static_cast<TemplateMessage>(1), 0, false);
        child->handleMessage(static_cast<TemplateMessage>(69), 0, false);
    }
}

 
static int stub_33(int*) /* RECON: stub 33:29916 */ { int a[40]; a[0] = 0; a[1] = 0; stub_33(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_33(a); } return x+y+z; }  
void GenericProjectile::destroyTrailEffect()
{
    if (m_trailEffectObject)
    {
        m_trailEffectObject->handleMessage(static_cast<TemplateMessage>(1), 0, false);
        m_trailEffectObject->destroy(true);
        m_trailEffectObject = 0;
    }
}

 
 
 
void GenericProjectile::playTrailEffect()
/* RECON: different 33:29916 */ {
    if (!m_trailEffectObject)
        return;

    updateFlags(2048, 0);
    updateFlagsRecursive(2048, 0);

    Mat4 basis = getAbsoluteTransformation();

     
     
     
     
     
    basis.m[4] = 0.0f;
    basis.m[5] = 1.0f;
    basis.m[6] = 0.0f;

    Vec3 row1;
    row1.x = basis.m[4]; row1.y = basis.m[5]; row1.z = basis.m[6];
    Vec3 row2;
    row2.x = basis.m[8]; row2.y = basis.m[9]; row2.z = basis.m[10];

    Vec3 row0;
#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__(projectile_frame::cross(projectile_frame::load(row1),
                                                projectile_frame::load(row2))) right = projectile_frame::cross(projectile_frame::load(row1),
                                                projectile_frame::load(row2));
    row0 = projectile_frame::stored(right);
    projectile_frame::normalise(row0, projectile_frame::lengthZYX(right), false);
    const __typeof__(projectile_frame::cross(projectile_frame::load(row0),
                                                  projectile_frame::load(row1))) forward = projectile_frame::cross(projectile_frame::load(row0),
                                                  projectile_frame::load(row1));
    row2 = projectile_frame::stored(forward);
    const float squared = forward.y * forward.y
                        + forward.x * forward.x
                        + forward.z * forward.z;
    projectile_frame::normalise(row2, squared, true);
#else
    row0.x = row1.y * row2.z - row1.z * row2.y;
    row0.y = row1.z * row2.x - row1.x * row2.z;
    row0.z = row1.x * row2.y - row1.y * row2.x;
    normaliseVec3(row0);

    row2.x = row0.y * row1.z - row0.z * row1.y;
    row2.y = row0.z * row1.x - row1.z * row0.x;
    row2.z = row1.y * row0.x - row1.x * row0.y;
    normaliseVec3(row2);
#endif

    basis.m[0] = row0.x; basis.m[1] = row0.y; basis.m[2] = row0.z;
    basis.m[8] = row2.x; basis.m[9] = row2.y; basis.m[10] = row2.z;

    m_trailEffectObject->setAbsoluteTransformation(basis);
    m_trailEffectObject->init();
    m_trailEffectObject->handleMessage(static_cast<TemplateMessage>(0), 0, false);
}

 
 
void GenericProjectile::updateTracer()
/* RECON: different 33:15980 */ {
    typedef object_detail::LayoutAccess L;

    if (m_template->m_tracerScaler <= 0.0f)
        return;

    IBase* const geometry = static_cast<IBase*>(L::geometry(this));
    if (!geometry)
        return;
    if (getGeometryTemplate(geometry) != m_template->m_tracerTemplate)
        return;

    geom::IScaleable* const scaleable = static_cast<geom::IScaleable*>(
        geometry->queryInterface(geom::IID_IScaleable));
    if (!scaleable || !L::physicsNode(this))
        return;

    Vec3 scale;
    scale.x = m_template->m_tracerSizeModifier;
    scale.y = m_template->m_tracerSizeModifier;
#if DEDICATED && !defined(_MSC_VER)
     
    scale.z = ((float)((((((((m_template->m_maxTracerScaler))+((m_template->m_minTracerScaler))))*((0.5f))))*((m_template->m_tracerSizeModifier)))));
#else
    scale.z = ((m_template->m_maxTracerScaler + m_template->m_minTracerScaler) * 0.5f)
        * m_template->m_tracerSizeModifier;
#endif
     
    scaleable->setScale(scale);
}

 
 
void GenericProjectile::determineExplosionType()
/* RECON: different 33:60893 */ {
    const char* const name = m_template->getName().c_str();
    int type;
    if (std::strstr(name, "teargas"))
        type = 3;
    else if (std::strstr(name, "flashbang"))
        type = 1;
    else
        type = 2 * (std::strstr(name, "molotovcocktail") != 0);
    m_explosionType = type;                           
}

 
 
 
void GenericProjectile::handleVisualUpdate(float deltaTime, float interpolation)
{
    updateTracer();                                           
    SimpleObject::handleVisualUpdate(deltaTime, interpolation);
}

 
 
 
void GenericProjectile::initOnLaunch()
/* RECON: different 33:18138 */ {
    Vec3 pos = getAbsolutePosition();
    m_startPos = pos;
    if (m_player.get() && gameLogic->isServer() && getNetworkable())
    {
        sendMissileInitEvent();
        postInit();
    }
    updateTracer();
}

 
void GenericProjectile::setPlayer(IPlayer* player)
/* RECON: different 33:65738 */ {
    m_player = player ? player->getWeakPtr() : WeakPtr<IPlayer>();
}

 
 
IPlayer* GenericProjectile::getPlayer() const
{
    return m_player.get();
}

 
void GenericProjectile::setLauncherWeapon(IObject* weapon)
/* RECON: different 33:54998 */ {
    m_launcherWeapon = weapon ? weapon->getWeakPtr() : WeakPtr<IObject>();
}

 
 
 
 
IObject* GenericProjectile::getLauncherWeapon() const
{
    return m_launcherWeapon.get();
}

 
 
void GenericProjectile::setLauncherVehicle(IObject* vehicle)
{
    if (vehicle)
        m_launcherVehicle = vehicle->getWeakPtr();
    else
        m_launcherWeapon = WeakPtr<IObject>();
}

 
 
 
IObject* GenericProjectile::getLauncherVehicle() const
{
    return m_launcherVehicle.get();
}

 
void GenericProjectile::sendMissileInitEvent()
/* RECON: different 33:57840 */ {
    IObject* const launcherWeapon = getLauncherWeapon();
    if (!launcherWeapon)
        return;

    IPlayer* const player = getPlayer();
    if (!player)
        return;

    IObject* const launcherVehicle = getLauncherVehicle();
    if (!launcherVehicle)
        return;

    IPlayerControlObject* const vehiclePco = findPlayerControlObject(launcherVehicle);
    if (!vehiclePco)
        return;

    bool useDefaultVehicle = false;
    if (vehiclePco->isChildSoldierActive()
        || launcherVehicle == player->getDefaultVehicle())
    {
        useDefaultVehicle = true;
    }

    if (vehiclePco->isChildSoldierActive())
    {
        IPlayerControlObject* const occupyingPco =
            findPlayerControlObject(vehiclePco->getOccupingObject());
         
        occupyingPco->getWeapons();
    }
    else
    {
        vehiclePco->getWeapons();
    }

    IWeaponObject* const weapon = static_cast<IWeaponObject*>(
        launcherWeapon->queryInterface(IID_IWeaponObject));
     
    const int weaponIndex = weapon->getNetworkSafeItemIndex();
    if (weaponIndex == -1)
        return;

    io::INetworkable* const networkable = getNetworkable();
    MissileInitEvent* const event = new MissileInitEvent(
        networkable->m_networkableId, player->getId(), weaponIndex, useDefaultVehicle);
    game->sendGameEventToAllConnected(event);
}

void GenericProjectile::postInit()
/* RECON: different 33:65236 */ {
    if (m_player.get() && m_template->m_useProjectileCamera)
        useProjectileCamera();

    if (!m_template->m_byte1FA)
        return;
    if (!SingletonServer::m_iNametagManager)
        return;
    SingletonServer::m_iNametagManager->addTouchItem(static_cast<IObject*>(this));
}

 
 
void GenericProjectile::useProjectileCamera()
/* RECON: different 33:55688 */ {
    if (!getPlayer())
        return;

    IObject* const launcherVehicle = getLauncherVehicle();
    if (launcherVehicle && findPlayerControlObject(launcherVehicle))
        enableProjectileCamera();
}

void GenericProjectile::enableProjectileCamera()
/* RECON: different 33:23146 */ {
    if (!m_projectileCamera)
        return;

    IObject* const launcherWeapon = getLauncherWeapon();
    if (!launcherWeapon)
        return;

    IPlayerControlObject* const pco = findPlayerControlObject(launcherWeapon);
    if (!pco || !pco->getActiveCamera())
        return;

    m_dword1EC = pco->getActiveCamera()->getCameraId();
    pco->addExternalCamera(m_projectileCamera);
    pco->setActiveCamera(m_projectileCamera->getCameraId());
}

 
 
void GenericProjectile::disableProjectileCamera()
/* RECON: different 33:10808 */ {
    if (!m_projectileCamera)
        return;

    IObject* const launcherWeapon = getLauncherWeapon();
    if (launcherWeapon)
    {
        IPlayerControlObject* const pco = findPlayerControlObject(launcherWeapon);
        if (pco)
        {
            if (pco->getActiveCamera() == m_projectileCamera)
                pco->setActiveCamera(m_dword1EC);
            pco->removeExternalCamera(m_projectileCamera);
        }
    }
    m_dword1EC = -1;
}

bool GenericProjectile::isInProjectileCamera()
/* RECON: different 33:21183 */ {
    IPlayerControlObject* pco = 0;
    if (getLauncherWeapon())
        pco = findPlayerControlObject(getLauncherWeapon());

    return pco && m_projectileCamera
        && pco->getActiveCamera() == m_projectileCamera;
}

 
 
float GenericProjectile::getMaxTargetDistance() const
{
    return m_seekComp ? m_seekComp->getMaxTargetDistance() : 0.0f;
}

float GenericProjectile::getMaxTargetAngle() const
{
    return m_seekComp ? m_seekComp->getMaxTargetAngle() : 0.0f;
}

 
 
 
 
const Mat4& GenericProjectile::getTransform()
{
    return getAbsoluteTransformation();
}

const Vec3* GenericProjectile::getVelocity()
{
    typedef object_detail::LayoutAccess L;
    PointPhysicsNode* const node = static_cast<PointPhysicsNode*>(L::physicsNode(this));
    if (node)
        return &node->getPositionalSpeed();
    return 0;
}
static int stub_55(int*) /* RECON: stub 33:39343 */ { int a[40]; a[0] = 0; a[1] = 0; stub_55(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_55(a); } return x+y+z; }
int GenericProjectile::getTracerInterval() const
{
    return m_template->getTracerInterval();
}

bool GenericProjectile::hasTracer() const
{
    return m_template->m_tracerTemplate != 0;
}

bool GenericProjectile::getIsTracer() const
{
    return m_template->m_tracerScaler > 0.0f;
}

float GenericProjectile::getVisualBoundingRadius() const
{
    if (getIsTracer() && m_isActive)
        return m_template->m_maxTracerScaler;
    return Object::getVisualBoundingRadius();
}

void GenericProjectile::turnIntoTracer(bool tracer)
/* RECON: different 33:51891 */ {
    IObjectTemplate* const tracerTemplate = m_template->getTracerTemplate();
    if (tracerTemplate)
    {
        IBase* const geometry = createTracerGeometry(tracerTemplate);
        if (geometry)
        {
            setComponent(geom::IID_IGeometry, geometry);
            updateFlags(0x1802u, 0);
            geometry->release();
        }
    }
    m_byte1FC = tracer;
}

 
 
 
 
void GenericProjectile::setAssociatedTracer(IProjectileObject* tracer)
/* RECON: different 33:21906 */ {
    WeakPtr<IProjectileObject> weak = tracer->getWeakPtr();
    assignProjectileWeakBlock(m_associatedTracerWeak, weak);
    updateFlags(0x800u, 0);
    updateFlagsRecursive(0x800u, 0);
}

void GenericProjectile::setTargetObject(IObject* target)
{
    if (m_seekComp)
        m_seekComp->setTargetObject(target, true);
}

IObject* GenericProjectile::getTargetObject()
{
    return m_seekComp ? m_seekComp->getTargetObject() : 0;
}

bool GenericProjectile::getDamageMandownSoldiers() const
{
    return reinterpret_cast<const bool&>(m_template->m_damageMandownSoldiers);
}

void GenericProjectile::setUnderWater(float depth)
{
    typedef object_detail::LayoutAccess L;
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(this));
    if (node)
        node->setUnderWater(depth);
}

float GenericProjectile::getUnderWater()
{
    typedef object_detail::LayoutAccess L;
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(this));
    return node ? node->getUnderWater() : 0.0f;
}

float GenericProjectile::getHealEffect(Vec3& effect) const
{
    return m_collisionComp ? m_collisionComp->getHealEffect(effect) : 0.0f;
}

bool GenericProjectile::getPlayMaterialEffectAtSurface() const
{
    return m_detonationComp
        ? m_detonationComp->getPlayMaterialEffectAtSurface()
        : false;
}

bool GenericProjectile::hasExplosion() const
{
    return m_detonationComp ? m_detonationComp->hasExplosion() : false;
}

int GenericProjectile::getExplosionMaterial() const
{
    return m_detonationComp ? m_detonationComp->getExplosionMaterial() : 0;
}

float GenericProjectile::getExplosionRadius() const
{
    return m_detonationComp ? m_detonationComp->getExplosionRadius() : 0.0f;
}

float GenericProjectile::getExplosionInnerConeRadius() const
{
    return m_detonationComp ? m_detonationComp->getExplosionInnerConeRadius() : 0.0f;
}

float GenericProjectile::getFlashbangRadiusWithNightVision() const
{
    return m_detonationComp ? m_detonationComp->getFlashbangRadiusWithNightVision() : 0.0f;
}

float GenericProjectile::getFlashbangBillboardMinAlpha() const
/* RECON: different 33:47421 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangBillboardMinAlpha() : 0.0f;
}

namespace {

// Mirrors the detonation component layout as the original binary sees it:
// the getter sits 32 slots into the vtable.
struct DetonationCompSlotView
{
    virtual void slot00() = 0;
    virtual void slot01() = 0;
    virtual void slot02() = 0;
    virtual void slot03() = 0;
    virtual void slot04() = 0;
    virtual void slot05() = 0;
    virtual void slot06() = 0;
    virtual void slot07() = 0;
    virtual void slot08() = 0;
    virtual void slot09() = 0;
    virtual void slot10() = 0;
    virtual void slot11() = 0;
    virtual void slot12() = 0;
    virtual void slot13() = 0;
    virtual void slot14() = 0;
    virtual void slot15() = 0;
    virtual void slot16() = 0;
    virtual void slot17() = 0;
    virtual void slot18() = 0;
    virtual void slot19() = 0;
    virtual void slot20() = 0;
    virtual void slot21() = 0;
    virtual void slot22() = 0;
    virtual void slot23() = 0;
    virtual void slot24() = 0;
    virtual void slot25() = 0;
    virtual void slot26() = 0;
    virtual void slot27() = 0;
    virtual void slot28() = 0;
    virtual void slot29() = 0;
    virtual void slot30() = 0;
    virtual void slot31() = 0;
    virtual float getFlashbangBillboardMaxAlpha() const = 0;
};

}

float GenericProjectile::getFlashbangBillboardMaxAlpha() const
{
    if (!m_detonationComp)
        return 1.0f;
    const DetonationCompSlotView* view =
        reinterpret_cast<const DetonationCompSlotView*>(m_detonationComp);
    return view->getFlashbangBillboardMaxAlpha();
}

float GenericProjectile::getFlashbangBillboardMaxRampTime() const
/* RECON: different 33:22880 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangBillboardMaxRampTime() : 0.0f;
}

static float s_flashbangDefaultTime = 0.0f;

float GenericProjectile::getFlashbangBillboardMinHoldTime() const
/* RECON: different 33:64214 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangBillboardMinHoldTime() : s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangBillboardMaxHoldTime() const
/* RECON: different 33:39255 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangBillboardMaxHoldTime() : 0.0f;
}

float GenericProjectile::getFlashbangBillboardMinHealTime() const
/* RECON: different 33:13208 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangBillboardMinHealTime() : 0.0f;
}

float GenericProjectile::getFlashbangBillboardMaxHealTime() const
/* RECON: different 33:19760 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangBillboardMaxHealTime() : 0.0f;
}

float GenericProjectile::getFlashbangAdditiveGlowMinAlpha() const
/* RECON: different 33:57565 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangAdditiveGlowMinAlpha() : 0.0f;
}

float GenericProjectile::getFlashbangAdditiveGlowMaxAlpha() const
/* RECON: different 33:27784 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangAdditiveGlowMaxAlpha() : 1.0f;
}

float GenericProjectile::getFlashbangAdditiveGlowMaxRampTime() const
/* RECON: different 33:28737 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangAdditiveGlowMaxRampTime() : 0.0f;
}

float GenericProjectile::getFlashbangAdditiveGlowMinHoldTime() const
/* RECON: different 33:24696 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangAdditiveGlowMinHoldTime() : 1.0f;
}

float GenericProjectile::getFlashbangAdditiveGlowMaxHoldTime() const
/* RECON: different 33:27126 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangAdditiveGlowMaxHoldTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangAdditiveGlowMinHealTime() const
/* RECON: different 33:56831 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangAdditiveGlowMinHealTime() : 1.0f;
}

float GenericProjectile::getFlashbangAdditiveGlowMaxHealTime() const
/* RECON: different 33:16587 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangAdditiveGlowMaxHealTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangMotionBlurMinAlpha() const
/* RECON: different 33:32779 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangMotionBlurMinAlpha() : 0.0f;
}

float GenericProjectile::getFlashbangMotionBlurMaxAlpha() const
/* RECON: different 33:54837 */ {
    return m_detonationComp ? m_detonationComp->getFlashbangMotionBlurMaxAlpha() : 1.0f;
}

float GenericProjectile::getFlashbangMotionBlurMaxRampTime() const
/* RECON: different 33:44470 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangMotionBlurMaxRampTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangMotionBlurMinHoldTime() const
/* RECON: different 33:51267 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangMotionBlurMinHoldTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangMotionBlurMaxHoldTime() const
/* RECON: different 33:31085 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangMotionBlurMaxHoldTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangMotionBlurMinHealTime() const
/* RECON: different 33:21186 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangMotionBlurMinHealTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getFlashbangMotionBlurMaxHealTime() const
/* RECON: different 33:20023 */ {
    if (m_detonationComp)
        return m_detonationComp->getFlashbangMotionBlurMaxHealTime();
    return s_flashbangDefaultTime;
}

float GenericProjectile::getExplosionSoldierLineOfSight() const
{
    return m_detonationComp ? m_detonationComp->getExplosionSoldierLineOfSight() : 0.0f;
}

float GenericProjectile::getExplosionSoldierLineOfSightTimer() const
{
    return m_detonationComp ? m_detonationComp->getExplosionSoldierLineOfSightTimer() : 0.0f;
}
float GenericProjectile::getExplosionSoldierLineOfSightHealRate() const
{
    return m_detonationComp ? m_detonationComp->getExplosionSoldierLineOfSightHealRate() : 0.0f;
}
float GenericProjectile::getExplosionLineOfSightMinimumDamage() const
{
    return m_detonationComp ? m_detonationComp->getExplosionLineOfSightMinimumDamage() : 0.0f;
}

 
float GenericProjectile::getExplosionConeAngle() const
{
    return m_detonationComp ? m_detonationComp->getExplosionConeAngle() : 0.0f;
}

 
 
 
float GenericProjectile::getExplosionYMod() const
{
    return m_detonationComp ? m_detonationComp->getExplosionYMod() : 0.0f;
}

 
 
float GenericProjectile::getExplosionForce() const
{
    return m_detonationComp ? m_detonationComp->getExplosionForce() : 0.0f;
}

float GenericProjectile::getExplosionDamage() const
{
    return m_detonationComp ? m_detonationComp->getExplosionDamage() : 0.0f;
}

int GenericProjectile::getExplosionType() const
{
    return m_explosionType;
}

bool GenericProjectile::hasCollisionEffect() const
{
    return m_collisionComp ? m_collisionComp->hasCollisionEffect() : false;
}

 
 
int GenericProjectile::getDefaultCollisionType(int type) const
{
    return m_collisionComp ? m_collisionComp->getDefaultCollisionType(type) : 0;
}

bool GenericProjectile::getDetonate() const
{
    if (m_detonationComp)
        return m_detonationComp->getDetonate();
    return false;
}

 
 
 
 
 
 
 
IPlayer* projectileOwner(void* projectile)
/* RECON: unverified */ {
    GenericProjectile* self =
        static_cast<GenericProjectile*>(static_cast<IProjectileObject*>(projectile));
    return self->getPlayer();
}

 
 
float projectileTimeToLive(void* projectile)
/* RECON: unverified */ {
    GenericProjectile* self =
        static_cast<GenericProjectile*>(static_cast<IProjectileObject*>(projectile));
    return self->getTimeToLive();
}
static int stub_108(int*) /* RECON: stub 33:34230 */ { int a[40]; a[0] = 0; stub_108(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_108(a); } return x+y+z; }
void GenericProjectile::setDetonate(bool detonate)
{
    if (m_detonationComp)
        m_detonationComp->setDetonate(detonate);
}

void GenericProjectile::stick(IObject* host, const Mat4& transform)
{
    if (m_collisionComp)
        m_collisionComp->stick(host, transform);
}

 
void GenericProjectile::stickAbsolute(const Mat4& transform)
{
    if (m_collisionComp)
        m_collisionComp->stickAbsolute(transform);
}

IObject* GenericProjectile::getStickOnParent() const
{
    return m_collisionComp ? m_collisionComp->getHostObject() : 0;
}

 
 
const Mat4& GenericProjectile::getStickTransformation() const
{
    if (m_collisionComp)
        return m_collisionComp->getStickTransformation();

    Debug(DEBUGTYPE_6,
          "Game/Objects/Projectiles/GenericProjectile.cpp", 1933, "")
        << "Default impl";
    return Mat4::getIdentity();
}

void GenericProjectile::setLocalPredictedProjectile(IObject* projectile)
/* RECON: different 33:24461 */ {
    if (!projectile)
    {
        dropWeakBlock(m_localPredictedWeak);          
        m_localPredictedWeak = 0;
        return;
    }

     
    if (m_localPredictedWeak
        && static_cast<WeakPtr<IObject>::Ctrl*>(m_localPredictedWeak)->target)
    {
        objectManager->destroyObject(
            m_localPredictedWeak
                ? static_cast<WeakPtr<IObject>::Ctrl*>(m_localPredictedWeak)->target
                : 0);
    }

     
     
    WeakPtr<IObject> incoming = projectile->getWeakPtr();
    if (incoming.m_ctrl)
        ++incoming.m_ctrl->refCount;
    dropWeakBlock(m_localPredictedWeak);
    m_localPredictedWeak = incoming.m_ctrl;
     

    static_cast<GenericProjectile*>(projectile)->m_byte206 = false;    

    stopEffects();
    updateFlags(0, 0x100u);
    updateFlags(0, 2u);
}

 
IObject* GenericProjectile::getLocalPredictedProjectile() const
{
    if (!m_localPredictedWeak)
        return 0;
    return static_cast<WeakPtr<IObject>::Ctrl*>(m_localPredictedWeak)->target;
}

 
 
float GenericProjectile::getWaterVelocityDecreaseMod() const
{
    return m_template->m_field204;
}

 
bool GenericProjectile::getIsActive() const { return m_isActive; }

void GenericProjectile::setAssistPlayers(std::list<WeakPtr<IPlayer> > players)
{
    m_assistPlayers = players;
}

 
std::list<WeakPtr<IPlayer> >* GenericProjectile::getAssistPlayers()
{
    return &m_assistPlayers;
}

 
 
void GenericProjectile::setTeam(int team)   { m_team = team; }

 
 
int  GenericProjectile::getTeam()           { return m_team; }

 
void GenericProjectile::setStartPos(Vec3 startPos)
/* RECON: different 33:27435 */ {
    m_startPos = startPos;
}

Vec3 GenericProjectile::getStartPos()
/* RECON: different 33:37071 */ {
    Vec3 pos = m_startPos;
    return pos;
}

 
 
 
void GenericProjectile::setLastCountedHitAtTick(unsigned int tick)
{
    m_dword200 = static_cast<int>(tick);
}

 
 
unsigned int GenericProjectile::getLastCountedHitAtTick()
{
    return static_cast<unsigned int>(m_dword200);
}

 
 
void GenericProjectile::setCountHit(bool countHit)
{
    m_countHit = countHit;
}

bool GenericProjectile::getCountHit()
{
    return m_countHit;
}

 
 
void GenericProjectile::setLocalPredict(bool localPredict)
{
    m_localPredict = localPredict;
}

bool GenericProjectile::getLocalPredict() const
{
    return m_localPredict;
}

 
 
 
 
 
 
 
unsigned int GenericProjectile::getPlayedImpactEffectAtTick() const
{
    return m_playedImpactEffectAtTick;
}

void GenericProjectile::setPlayedImpactEffectAtTick(unsigned int tick)
{
    m_playedImpactEffectAtTick = tick;
}

 
 
bool GenericProjectile::canTK()
{
    if (m_template->m_timeToRemoveTK == -1.0f)
        return true;
#if DEDICATED && !defined(_MSC_VER)
     
     
    return (((m_template->m_timeToRemoveTK))>((((WorldPref::getWorldTime()))-((m_worldLaunchTime)))));
#elif DEDICATED
     
    return (((m_template->m_timeToRemoveTK))>((((WorldPref::getWorldTime()))-((m_worldLaunchTime)))));
#elif !DEDICATED && defined(_MSC_VER) && defined(_M_IX86)
     
    return bf2fp24::greaterAfterSub(m_template->m_timeToRemoveTK,
        WorldPref::getWorldTime(),m_worldLaunchTime);
#else
     
    return (((m_template->m_timeToRemoveTK))>((bf2fp24::subRegister(WorldPref::getWorldTime(),m_worldLaunchTime))));
#endif
}

 
 
 
float GenericProjectile::getDamage(Vec3 point)
/* RECON: different 33:32046 */ {
    const float damage = m_damage;                                        

    if (m_template->getMinDamage() >= damage)
        return m_template->getMinDamage();

    if (m_damage > m_template->getMinDamage() && m_template->m_distToStartLoseDamage > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float dx = m_startPos.x - point.x;
        const float dy = m_startPos.y - point.y;
        const float dz = m_startPos.z - point.z;
        float distance = sqrtf(dz * dz + (dy * dy + dx * dx));
#else
        const float dx = point.x - m_startPos.x;
        const float dy = point.y - m_startPos.y;
        const float dz = point.z - m_startPos.z;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz);
#endif

        if (getUnderWater() > 0.0f)                                       
            distance = distance * 100.0f;                                 

        if (distance > m_template->m_distToStartLoseDamage)
        {
            if (distance > m_template->m_distToMinDamage)
                return m_template->getMinDamage();
            {
#if DEDICATED && !defined(_MSC_VER)
                 
                 
                 
                const __typeof__((((damage))-((m_template->getMinDamage())))) drop = (((damage))-((m_template->getMinDamage())));
                const __typeof__((m_template->m_distToStartLoseDamage)) start = (m_template->m_distToStartLoseDamage);
                const __typeof__((((m_template->m_distToMinDamage))-(start))) span = (((m_template->m_distToMinDamage))-(start));
                const __typeof__((((distance))-(start))) travelled = (((distance))-(start));
                return ((float)((((damage))-(((((drop)/(span)))*(travelled))))));
#else
                return damage
                     - (damage - m_template->getMinDamage())
                       / (m_template->m_distToMinDamage - m_template->m_distToStartLoseDamage)
                       * (distance - m_template->m_distToStartLoseDamage);
#endif
            }
        }
    }
    return damage;
}

 
 
 
#if DEDICATED && !defined(_MSC_VER)
float GenericProjectile::getTimeToLiveExtended()
/* RECON: unverified */ {
     
     
     
    const float total=((float)(((sampleRandomDistribution(m_template->m_timeToLive))+((m_worldLaunchTime)))));
    return (((total))-((static_cast<float>(WorldPref::getWorldTime()))));
}
#endif
float GenericProjectile::getTimeToLive()
/* RECON: different 33:39343 */ {
#if DEDICATED && !defined(_MSC_VER)
    return ((float)(getTimeToLiveExtended()));
#elif DEDICATED
     
    const float total = ((float)(((sampleRandomDistribution(m_template->m_timeToLive))+((m_worldLaunchTime)))));
     
     
    return ((float)((((total))-((WorldPref::getWorldTime())))));
#else
     
     
    const float total = sampleRandomDistribution(m_template->m_timeToLive) + m_worldLaunchTime;
    return bf2fp24::sub(total, WorldPref::getWorldTime());
#endif
}

 
 
 
bool GenericProjectile::ricochet(const Vec3& impactOffset, const Vec3& incomingVelocity,
                                 const Vec3& surfaceNormal, float retainedFraction)
/* RECON: different 33:13764 */ {
    bool bounced = false;

    if (m_ricochetComp)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float sampledLifetime = ((float)(sampleRandomDistribution(m_template->m_timeToLive)));  
#else
        const float sampledLifetime = static_cast<float>(sampleRandomDistribution(m_template->m_timeToLive));
#endif

        bounced = m_ricochetComp->ricochet(
            impactOffset, incomingVelocity, surfaceNormal, retainedFraction,
            m_template->m_projectileDamage, sampledLifetime,
            m_exactLaunchTime, m_startPos, m_damage);
        if (bounced)
            return true;
    }

    if (m_collisionComp && m_collisionComp->getIsBouncing())      
        return true;

    handleMessage(static_cast<TemplateMessage>(31), 0, false);
    return bounced;
}

 
 
 
 
 
 
 
void GenericProjectile::reduceVelocityUnderwater()
/* RECON: different 33:65172 */ {
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(this));
    if (!node)
        return;

    const Vec3& speed = node->getPositionalSpeed();                   
    const float mod = m_template->m_field204;                         
    const Vec3 reduced( speed.x * mod, speed.y * mod, speed.z * mod );
    node->setPositionalSpeed(reduced);                                
}

 
 
 
 
 
bool GenericProjectile::penetrate(IObject* target, const Vec3& offset,
                                  int materialA, int materialB, float retainedFraction)
/* RECON: different 33:21743 */ {
    typedef object_detail::LayoutAccess L;

    bool penetrated = false;

    if (m_penetrateComp)
    {
#if DEDICATED && !defined(_MSC_VER)
        const float sampledLifetime = ((float)(sampleRandomDistribution(m_template->m_timeToLive)));  
#else
        const float sampledLifetime = static_cast<float>(sampleRandomDistribution(m_template->m_timeToLive));
#endif

        penetrated = m_penetrateComp->penetrate(
            target, offset, materialA, materialB, retainedFraction,
            m_template->m_projectileDamage, sampledLifetime,
            m_exactLaunchTime, m_startPos, m_damage);
    }

     
    if (penetrated && static_cast<MaterialManager*>(materialManager)
            ->getMaterialPtr(static_cast<unsigned int>(materialB))->getHasWaterPhysics())
    {
        const Vec3& position = getAbsolutePosition();                      
        const Vec3 exitPoint( offset.x + position.x,
                                 offset.y + position.y,
                                 offset.z + position.z );
        setAbsolutePosition(exitPoint);                                    
    }

     

    if (!penetrated)
    {
        handleMessage(static_cast<TemplateMessage>(31), 0, false);
        return false;
    }

     
    if (static_cast<MaterialManager*>(materialManager)
            ->getMaterialPtr(static_cast<unsigned int>(materialB))->getHasWaterPhysics() != 1)
        return true;

    destroyTrailEffect();

    float verticalSpeed = 0.0f;
    if (IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(this)))
        verticalSpeed = node->getPositionalSpeed().y;                      

     
     
    IObjectTemplate* trailTemplate = 0;
    if (verticalSpeed < 0.0f && !m_template->m_string20C.empty())
        trailTemplate = m_template->m_field214;
    else if (!m_template->m_string208.empty())
        trailTemplate = m_template->m_field210;

    if (trailTemplate)
        m_trailEffectObject = trailTemplate->createObject();               

    playTrailEffect();

     
    if (m_template->m_tracerTemplate && m_template->m_waterTracerTemplate)
    {
        IBase* swapTo = 0;
        if (verticalSpeed < 0.0f
            && !m_template->m_waterTracerTemplateName.empty()
            && m_geometrySwap228 != L::geometry(this))
        {
            swapTo = m_geometrySwap228;
            m_geometrySwap224 = 0;
        }
        else if (!m_template->m_tracerTemplateName.empty()
                 && m_geometrySwap224 != L::geometry(this))
        {
            swapTo = m_geometrySwap224;
            m_geometrySwap228 = 0;
        }

        if (swapTo)
        {
            setComponent(geom::IID_IGeometry, swapTo);                     
            updateFlags(6146u, 0);                                         
        }
    }

    if (0.0f > verticalSpeed)
        reduceVelocityUnderwater();
    return true;
}

 
 
 
 
 
 
bool GenericProjectile::isCreatedByLocalPlayer() const
/* RECON: different 33:39692 */ {
    bool result = false;
    if (!m_player.get())
        return result;
    if (m_player.get() == playerManager->getLocalHumanPlayer())
        result = true;
    return result;
}

 
float GenericProjectile::getProjectileDamage() const
{
    return m_template->m_projectileDamage;                        
}

bool GenericProjectile::getDetonateAfterProjectileStopped() const
{
    return reinterpret_cast<const bool&>(m_template->m_detonateAfterProjectileStopped);
}

 
float GenericProjectile::getDetonateAfterProjectileStoppedMinSpeed() const
{
    return m_template->m_detonateAfterProjectileStoppedMinSpeed;
}

 
float GenericProjectile::getMinDetonationSpeed() const
{
    return 0.0f;
}

}  
}  
}  
