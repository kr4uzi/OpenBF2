/* RECON: partial 33:1861 */ #line 1 "Game/Objects/Fx/AirDraftEffectBundle.cpp"
#include <iostream>
#include "AirDraftEffectBundle.h"
#include "../../../Math/Plane3.h"

namespace dice { namespace hfe { namespace world {
Vec3 debugMeshMaterialColors[] = {
    Vec3(0.66f, 0.66f, 0.185f),
    Vec3(0.185f, 0.66f, 0.185f),
    Vec3(0.185f, 0.185f, 0.66f),
    Vec3(0.185f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.185f),
    Vec3(0.66f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.66f),
    Vec3(0.185f, 0.185f, 0.185f),
    Vec3(1.0f, 1.0f, 1.0f),
    Vec3(0.0f, 0.0f, 0.0f)
};
} } }

#if !DEDICATED
#include "AirDraftEffectBundleTemplate.h"
#include "EffectBundle.h"
#include "EffectBundleTemplate.h"
#include "../Game/EngineBase.h"
#include "../Game/Rotor.h"
#include "../ObjectLayoutAccess.h"
#include "../../GameLogic/GameLogicCollision.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Physics/MaterialManager.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#include "../../../Scene/Object/ObjectUtil.h"
#include "../../../Sound/BfSound.h"
#include "../../../Sound/ObjectSoundNode.h"
#include "../../../Sound/SoundObjectTemplate.h"
#include <cmath>

namespace dice { namespace hfe {
extern IBfSound* g_bfSound;
namespace world {
extern IBase* materialManager;
extern IBase* heightmapCluster;
 
unsigned int getCurrentFrame();
namespace { typedef object_detail::LayoutAccess L; }

 
 
AirDraftEffectBundle::AirDraftEffectBundle(const AirDraftEffectBundleTemplate* objectTemplate)
    : SimpleObject(objectTemplate), m_engine(0), m_needsEngine(true), m_material(-1),
      m_effectPosition/* RECON: unverified */ {0, 0, 0}, m_currentEffect(0), m_playing(false), m_sound(0),
      m_soundIntensity(0), m_expiryFrame(0)
/* RECON: unverified */ {
    m_effectTransformation = Mat4::getIdentity();
}

 
 
AirDraftEffectBundle::~AirDraftEffectBundle()
/* RECON: unverified */ {
    if (m_sound) m_sound->release();
}

 
void AirDraftEffectBundle::init() /* RECON: unverified */ { SimpleObject::init(); }

 
 
 
void AirDraftEffectBundle::initNetworkableComp() /* RECON: unverified */ {}

 
 
void AirDraftEffectBundle::disableCachedObject()
/* RECON: unverified */ {
    stopEffect();
    if (m_sound)
    {
        m_sound->release();
        m_sound = 0;
    }
    m_currentEffect = 0;
    for (std::map<int, EffectBundle*>::iterator i = m_effects.begin(); i != m_effects.end(); ++i)
        i->second->destroy(true);
    m_effects.clear();
    SimpleObject::disableCachedObject();
}

 
 
void AirDraftEffectBundle::destroy(bool force)
/* RECON: unverified */ {
    if (m_sound)
    {
        m_sound->release();
        m_sound = 0;
    }
    m_currentEffect = 0;
    for (std::map<int, EffectBundle*>::iterator i = m_effects.begin(); i != m_effects.end(); ++i)
        i->second->destroy(true);
    m_effects.clear();
    SimpleObject::destroy(force);
}

 
void AirDraftEffectBundle::handleMessage(TemplateMessage message, IPlayer*, bool recursive)
/* RECON: unverified */ {
    const int messageId = static_cast<int>(message);
    if (!recursive)
    {
        if (messageId == 4) updateFlags(0x1000, 0);
        if (messageId == 5)
        {
            updateFlags(0, 0x1000);
            stopEffect();
        }
    }
}

 
void AirDraftEffectBundle::handleVisualUpdate(float, float)
/* RECON: unverified */ {
    calculateCurrentDistanceAndEffectPosition();
    m_expiryFrame = getCurrentFrame() + 30;
    updateFlags(0x800, 0);
}

 
void AirDraftEffectBundle::handleUpdate(float, unsigned int)
/* RECON: unverified */ {
    if (getCurrentFrame() > m_expiryFrame)
    {
        stopEffect();
        updateFlags(0, 0x800);
    }
}

 
 
void AirDraftEffectBundle::getEngine()
/* RECON: unverified */ {
    IObject* const parent = getParent();
    if (parent && m_needsEngine)
    {
        const AirDraftEffectBundleTemplate* const t =
            static_cast<const AirDraftEffectBundleTemplate*>(L::objectTemplate(this));
        if (L::objectTemplate(parent)->getClassID() == CID_EngineTemplate)
            m_engine = static_cast<EngineBase*>(parent);
        else if (L::objectTemplate(parent)->getClassID() == CID_RotorTemplate)
            m_engine = static_cast<EngineBase*>(static_cast<Rotor*>(parent)->getEngine());
        else if (!t->m_string2C0.empty())
            m_engine = static_cast<EngineBase*>(findEngine(getRootParent(this), t->m_string2C0));
        m_needsEngine = false;
    }
}

 
void AirDraftEffectBundle::stopEffect()
/* RECON: unverified */ {
    if (m_currentEffect) m_currentEffect->handleMessage(static_cast<TemplateMessage>(1), 0, false);
    if (m_sound) m_sound->stop();
    m_playing = false;
    m_soundIntensity = 0;
}

 
 
void AirDraftEffectBundle::setCurrentMaterial(int material, bool recursive)
/* RECON: unverified */ {
    if (material == m_material) return;
    if (m_currentEffect)
    {
        m_playing = false;
        m_currentEffect->handleMessage(static_cast<TemplateMessage>(1), 0, recursive);
        m_currentEffect->updateFlags(1, 0);
        m_currentEffect = 0;
    }
    m_material = material;
    if (material == -1) return;
    const int sourceMaterial = L::objectTemplate(this)->getMaterial();
    EffectBundle* effect = 0;
    std::map<int, EffectBundle*>::iterator i = m_effects.find(m_material);
    if (i != m_effects.end())
    {
        effect = i->second;
        effect->updateFlags(0, 1);
        m_currentEffect = effect;
    }
    else
    {
        const EffectBundleTemplate* const t = static_cast<const EffectBundleTemplate*>(
            static_cast<MaterialManager*>(materialManager)->getEffectTemplate(sourceMaterial, m_material, 0));
        if (t)
        {
            effect = static_cast<EffectBundle*>(t->createObject());
            if (effect)
            {
                m_effects[m_material] = effect;
                 
                if (t->m_dist2E0.value > 0.0f)
                    Debug(DebugTypeError,
                        "C:\\dice\\Projects\\BF2Branches\\Patch_1_50\\Code\\BF2\\Game\\Objects\\Fx\\AirDraftEffectBundle.cpp", 470, "")
                        << "TimeToLive Should be set to -1.f";
                m_currentEffect = effect;
                effect->overRideTimeToLive(true);
                effect->init();
            }
        }
    }
    if (!m_currentEffect) return;
    SoundObjectTemplate* const soundTemplate = static_cast<SoundObjectTemplate*>(
        static_cast<MaterialManager*>(materialManager)->getSoundTemplate(sourceMaterial, m_material, 0));
    if (!soundTemplate) return;
    if (m_sound) m_sound->release();
    m_sound = g_bfSound->createSound(static_cast<ISoundObjectTemplate*>(soundTemplate)->impl(), this);
    if (!m_sound) return;
    m_soundNode.reset(new ObjectSoundNodeFixed(effect));
    m_sound->setParent(m_soundNode.get());
    m_sound->setVolumeEvaluator(0, &m_soundIntensity);
    m_sound->setPitchEvaluator(0, &m_soundIntensity);
}

 
 
void AirDraftEffectBundle::updateEffectProperties(float distance, float engineIntensity)
/* RECON: unverified */ {
    Vec3 speed(0, 0, 0);
    IObject* const root = getRootParent(this);
    if (root && root != this && L::physicsNode(root))
        speed = static_cast<IPhysicsNode*>(L::physicsNode(root))->getTangentSpeed(getAbsolutePosition());
    const float magnitude = std::sqrt(speed.z * speed.z + speed.y * speed.y + speed.x * speed.x);
    m_currentEffect->m_hasSpeed = true;
    m_currentEffect->m_speed = speed;
    EffectProperties* const t = const_cast<AirDraftEffectBundleTemplate*>(
        static_cast<const AirDraftEffectBundleTemplate*>(L::objectTemplate(this)));
    for (unsigned int i = 0; i != 6; ++i)
    {
        float speedFactor = 1, altitudeFactor = 1, engineFactor = 1;
        bool used = false;
        if (t->m_property[i][EA_Speed].x != 0 || t->m_property[i][EA_Speed].y != 0)
        {
            speedFactor = t->updateVar(magnitude, t->getProperty(static_cast<EffectProperty>(i), EA_Speed));
            used = true;
        }
        if (t->m_property[i][EA_Altitude].x != 0 || t->m_property[i][EA_Altitude].y != 0)
        {
            altitudeFactor = t->updateVar(distance, t->getProperty(static_cast<EffectProperty>(i), EA_Altitude));
            used = true;
        }
        if (t->m_property[i][EA_Engine].x != 0 || t->m_property[i][EA_Engine].y != 0)
        {
            engineFactor = t->updateVar(engineIntensity, t->getProperty(static_cast<EffectProperty>(i), EA_Engine));
            used = true;
        }
        const float value = ((t->m_range[i].y - t->m_range[i].x) * engineFactor) * altitudeFactor
            * speedFactor + t->m_range[i].x;
        if (used)
            switch (i)
            {
            case 0: m_currentEffect->setAlphaIntensityForAllEffects(value); break;
            case 1: m_currentEffect->setEmitScaleFactorForAllEffects(value); break;
            case 2: m_currentEffect->setEmitSpeedScaleFactorForAllEffects(value); break;
            case 3: m_currentEffect->setAgeScaleFactorForAllEffects(value); break;
            case 4: m_currentEffect->setStartAgeForAllEffects(value); break;
            case 5:
                 
                m_soundIntensity = value >= 0 ? (value <= 1 ? value : 1) : 0;
                break;
            }
    }
}

 
 
 
 
void AirDraftEffectBundle::calculateCurrentDistanceAndEffectPosition()
/* RECON: unverified */ {
    IObject* const parent = getParent();
    getEngine();
    if (m_engine && !m_engine->m_engineRunning)
    {
        stopEffect();
        return;
    }
    const AirDraftEffectBundleTemplate* const t =
        static_cast<const AirDraftEffectBundleTemplate*>(L::objectTemplate(this));
    ObjectFlagPredicator predicator(0x100u);
    Vec3 hitPoint(0, 0, 0), hitNormal = {0, 0, 0};
    int hitMaterial = -1;
    const float rayLength = t->m_field2C8 + 5.0f;
    const Vec3 down(0, -1, 0);
    const Mat4& transform = getAbsoluteTransformation();
    const Vec3 direction(
        (down.z * transform.m[8] + down.y * transform.m[4] + down.x * transform.m[0]) * rayLength,
        (down.z * transform.m[9] + down.y * transform.m[5] + down.x * transform.m[1]) * rayLength,
        (down.z * transform.m[10] + down.y * transform.m[6] + down.x * transform.m[2]) * rayLength);
    IObject* hitObject = 0;
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitMaterial,
        getAbsolutePosition(), direction, &predicator, false, false, false, true, 0);
    const Vec3& from = getAbsolutePosition();
    const Vec3 to(direction.x + from.x, direction.y + from.y, direction.z + from.z);
    float hitFraction;
    unsigned char terrainMaterial;
    const bool hitTerrain = static_cast<IHeightmapCluster*>(heightmapCluster)->intersectRayInWorldCoords(
        getAbsolutePosition(), to, hitPoint, hitFraction, hitNormal, terrainMaterial, true);
    if (hitObject || hitTerrain)
    {
        const Vec3& position = getAbsolutePosition();
        const float dx = position.x - hitPoint.x, dy = position.y - hitPoint.y, dz = position.z - hitPoint.z;
        const float distance = std::sqrt(dz * dz + dy * dy + dx * dx);
         
        if (distance <= t->m_field2C8)
        {
            setCurrentMaterial(hitObject && hitMaterial != -1 ? hitMaterial : terrainMaterial, false);
            if (m_material == -1) setCurrentMaterial(0, false);
            m_effectPosition = hitPoint;
            if (!parent) return;
            const float engineIntensity = m_engine ? m_engine->getEngineIntensity() : 1.0f;
            if (m_currentEffect)
            {
                if (t->m_byte2D0)
                {
                    const Mat4& rootTransform = getRootParent(this)->getAbsoluteTransformation();
                    const Vec3 forward(-rootTransform.m[8], -rootTransform.m[9], -rootTransform.m[10]);
                    m_effectTransformation = GameLogicCollision::getCollisionEffectTransformation(
                        m_effectPosition, hitNormal, forward);
                    m_currentEffect->setAbsoluteTransformation(m_effectTransformation);
                }
                else
                    m_currentEffect->setAbsolutePosition(m_effectPosition);
                updateEffectProperties(distance, engineIntensity);
                const Plane3 plane = {hitNormal,
                    -(hitPoint.z * hitNormal.z + hitPoint.y * hitNormal.y + hitPoint.x * hitNormal.x)};
                m_currentEffect->setCollisionPlane(plane);
            }
            if (!m_playing)
            {
                if (m_currentEffect) m_currentEffect->handleMessage(static_cast<TemplateMessage>(0), 0, false);
                if (m_sound) m_sound->play();
                m_playing = true;
            }
            return;
        }
    }
    if (m_playing) stopEffect();
}
} } }
#endif
/* RECON: missing 33:10567 dice::hfe::world::EffectProperties::getAgeScaleFactorFromAcceleration */
/* RECON: missing 33:10898 dice::hfe::world::EffectProperties::getEmitSpeedScaleFromAcceleration */
/* RECON: missing 33:11093 std::_Rb_tree::find */
/* RECON: missing 33:11399 std::_Rb_tree::_M_insert */
/* RECON: missing 33:11869 dice::hfe::world::EffectProperties::setProperty */
/* RECON: missing 33:12802 dice::hfe::world::EffectProperties::getSoundIntensityFromRotationalSpeed */
/* RECON: missing 33:12843 dice::hfe::world::EffectProperties::setAlphaIntensityRange */
/* RECON: missing 33:13117 dice::hfe::world::EffectProperties::setAlphaIntensityUsed */
/* RECON: missing 33:13579 dice::hfe::world::EffectProperties::getStartAgeUsed */
/* RECON: missing 33:13999 dice::hfe::world::EffectProperties::getAlphaIntensityFromAltitude */
/* RECON: missing 33:14072 dice::hfe::world::EffectProperties::setAlphaIntensityFromAltitude */
/* RECON: missing 33:14175 dice::hfe::world::EffectProperties::setEmitScaleFactorFromAcceleration */
/* RECON: missing 33:14789 _ZThn356_N4dice3hfe5world28AirDraftEffectBundleTemplateD1Ev */
/* RECON: missing 33:15151 dice::hfe::world::EffectProperties::getProperty */
/* RECON: missing 33:15268 dice::hfe::world::EffectProperties::getAlphaIntensityFromSpeedInDof */
/* RECON: missing 33:16610 dice::hfe::world::EffectProperties::setAlphaIntensityFromAcceleration */
/* RECON: missing 33:17973 dice::hfe::world::EffectProperties::setEmitSpeedScaleRange */
/* RECON: missing 33:18322 dice::hfe::world::EffectProperties::getStartAgeFromAcceleration */
/* RECON: missing 33:18970 dice::hfe::world::EffectProperties::getEmitScaleFactorRange */
/* RECON: missing 33:20057 dice::hfe::world::EffectProperties::getAgeScaleFactorFromEngine */
/* RECON: missing 33:20844 dice::hfe::world::EffectProperties::getEmitSpeedScaleRange */
/* RECON: missing 33:21884 dice::hfe::world::AirDraftEffectBundleTemplate::~AirDraftEffectBundleTemplate */
/* RECON: missing 33:21955 _ZThn8_N4dice3hfe5world28AirDraftEffectBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:24196 dice::hfe::world::EffectProperties::setEmitSpeedScaleUsed */
/* RECON: missing 33:24398 dice::hfe::world::EffectProperties::getAlphaIntensityUsed */
/* RECON: missing 33:24833 dice::hfe::world::EffectProperties::getAlphaIntensityFromEngine */
/* RECON: missing 33:25227 dice::hfe::world::EffectProperties::getStartAgeFromAltitude */
/* RECON: missing 33:25897 std::_Rb_tree::lower_bound */
/* RECON: missing 33:25997 dice::hfe::world::EffectProperties::setSoundIntensityRange */
/* RECON: missing 33:26251 dice::hfe::world::EffectProperties::getEmitSpeedScaleFromEngine */
/* RECON: missing 33:27065 dice::hfe::world::EffectProperties::getStartAgeFromSpeedInDof */
/* RECON: missing 33:27141 dice::hfe::world::EffectProperties::getAlphaIntensityFromRotationalSpeed */
/* RECON: missing 33:27398 dice::hfe::world::EffectProperties::getAgeScaleFactorFromSpeed */
/* RECON: missing 33:29463 dice::hfe::world::EffectProperties::getSoundIntensityFromSpeedInDof */
/* RECON: missing 33:29571 dice::hfe::world::EffectProperties::setEmitSpeedScaleFromEngine */
/* RECON: missing 33:29883 dice::hfe::world::AirDraftEffectBundleTemplate::getClassID */
/* RECON: missing 33:30292 dice::hfe::world::EffectProperties::getEmitScaleFactorFromSpeedInDof */
/* RECON: missing 33:30327 dice::hfe::world::EffectProperties::getSoundIntensityFromSpeed */
/* RECON: missing 33:30791 dice::hfe::world::EffectProperties::setPropertyUsed */
/* RECON: missing 33:30813 dice::hfe::world::EffectProperties::setSoundIntensityUsed */
/* RECON: missing 33:30991 dice::hfe::world::EffectProperties::getStartAgeFromSpeed */
/* RECON: missing 33:31411 std::_Rb_tree::_M_erase */
/* RECON: missing 33:31947 std::_Rb_tree::insert_unique */
/* RECON: missing 33:32480 dice::hfe::world::EffectProperties::getSoundIntensityFromAcceleration */
/* RECON: missing 33:32610 dice::hfe::world::EffectProperties::getPropertyRange */
/* RECON: missing 33:33407 dice::hfe::world::EffectProperties::setAgeScaleFactorFromAltitude */
/* RECON: missing 33:33513 dice::hfe::world::EffectProperties::getSoundIntensityFromEngine */
/* RECON: missing 33:33892 dice::hfe::world::EffectProperties::setStartAgeFromSpeed */
/* RECON: missing 33:35400 dice::hfe::world::EffectProperties::setStartAgeFromSpeedInDof */
/* RECON: missing 33:35711 dice::hfe::world::EffectProperties::setEmitSpeedScaleFromAltitude */
/* RECON: missing 33:36680 dice::hfe::world::EffectProperties::setSoundIntensityFromAcceleration */
/* RECON: missing 33:38827 dice::hfe::world::EffectProperties::setAgeScaleFactorFromRotationalSpeed */
/* RECON: missing 33:38944 dice::hfe::world::EffectProperties::getEmitScaleFactorUsed */
/* RECON: missing 33:39175 dice::hfe::world::EffectProperties::setAlphaIntensityFromRotationalSpeed */
/* RECON: missing 33:40610 dice::hfe::world::EffectProperties::setAlphaIntensityFromEngine */
/* RECON: missing 33:42473 dice::hfe::world::EffectProperties::setEmitSpeedScaleFromSpeedInDof */
/* RECON: missing 33:42720 dice::hfe::world::EffectProperties::getEmitScaleFactorFromRotationalSpeed */
/* RECON: missing 33:43215 dice::hfe::world::EffectProperties::getSoundIntensityUsed */
/* RECON: missing 33:43313 dice::hfe::world::EffectProperties::setStartAgeFromAltitude */
/* RECON: missing 33:43575 dice::hfe::world::EffectProperties::setAgeScaleFactorFromAcceleration */
/* RECON: missing 33:43777 dice::hfe::world::EffectProperties::setAgeScaleFactorRange */
/* RECON: missing 33:43938 dice::hfe::world::EffectProperties::getStartAgeFromRotationalSpeed */
/* RECON: missing 33:44182 dice::hfe::world::AirDraftEffectBundleTemplate::queryImplementation */
/* RECON: missing 33:44455 dice::hfe::world::EffectProperties::setEmitScaleFactorFromSpeed */
/* RECON: missing 33:44618 dice::hfe::world::EffectProperties::setAgeScaleFactorFromSpeed */
/* RECON: missing 33:45819 dice::hfe::world::EffectProperties::getEmitScaleFactorFromEngine */
/* RECON: missing 33:46036 dice::hfe::world::EffectProperties::getAgeScaleFactorFromSpeedInDof */
/* RECON: missing 33:46439 dice::hfe::world::EffectProperties::getEmitScaleFactorFromAltitude */
/* RECON: missing 33:46469 dice::hfe::world::EffectProperties::getAlphaIntensityRange */
/* RECON: missing 33:46491 dice::hfe::world::EffectProperties::getPropertyUsed */
/* RECON: missing 33:47131 std::_Rb_tree::insert_unique */
/* RECON: missing 33:48017 dice::hfe::world::EffectProperties::setEmitSpeedScaleFromRotationalSpeed */
/* RECON: missing 33:49736 dice::hfe::world::EffectProperties::getEmitScaleFactorFromSpeed */
/* RECON: missing 33:50701 dice::hfe::world::EffectProperties::setStartAgeFromEngine */
/* RECON: missing 33:51545 dice::hfe::world::EffectProperties::setAgeScaleFactorFromEngine */
/* RECON: missing 33:51626 dice::hfe::world::EffectProperties::getStartAgeFromEngine */
/* RECON: missing 33:52098 dice::hfe::world::EffectProperties::setEmitSpeedScaleFromSpeed */
/* RECON: missing 33:52228 dice::hfe::world::EffectProperties::setEmitScaleFactorUsed */
/* RECON: missing 33:54140 _ZThn356_N4dice3hfe5world28AirDraftEffectBundleTemplateD0Ev */
/* RECON: missing 33:54871 dice::hfe::world::EffectProperties::getAlphaIntensityFromAcceleration */
/* RECON: missing 33:55014 dice::hfe::world::EffectProperties::setEmitScaleFactorFromAltitude */
/* RECON: missing 33:55125 dice::hfe::world::EffectProperties::setStartAgeFromAcceleration */
/* RECON: missing 33:55958 dice::hfe::world::EffectProperties::setAlphaIntensityFromSpeedInDof */
/* RECON: missing 33:56056 dice::hfe::world::AirDraftEffectBundleTemplate::~AirDraftEffectBundleTemplate */
/* RECON: missing 33:56128 dice::hfe::world::EffectProperties::setEmitSpeedScaleFromAcceleration */
/* RECON: missing 33:56167 dice::hfe::world::EffectProperties::setEmitScaleFactorFromEngine */
/* RECON: missing 33:56413 dice::hfe::world::EffectProperties::setEmitScaleFactorFromSpeedInDof */
/* RECON: missing 33:56803 dice::hfe::world::EffectProperties::getAgeScaleFactorRange */
/* RECON: missing 33:56975 dice::hfe::world::EffectProperties::getEmitSpeedScaleUsed */
/* RECON: missing 33:57615 dice::hfe::world::EffectProperties::setSoundIntensityFromSpeedInDof */
/* RECON: missing 33:58322 dice::hfe::world::EffectProperties::getEmitSpeedScaleFromSpeedInDof */
/* RECON: missing 33:59271 dice::hfe::world::EffectProperties::getAgeScaleFactorUsed */
/* RECON: missing 33:59457 dice::hfe::world::EffectProperties::getAlphaIntensityFromSpeed */
/* RECON: missing 33:59554 dice::hfe::world::EffectProperties::getEmitSpeedScaleFromAltitude */
/* RECON: missing 33:60051 dice::hfe::world::EffectProperties::getSoundIntensityFromAltitude */
/* RECON: missing 33:60144 dice::hfe::world::EffectProperties::setSoundIntensityFromEngine */
/* RECON: missing 33:60687 dice::hfe::world::EffectProperties::setAlphaIntensityFromSpeed */
/* RECON: missing 33:60939 dice::hfe::world::EffectProperties::setPropertyRange */
/* RECON: missing 33:60981 dice::hfe::world::EffectProperties::setStartAgeUsed */
/* RECON: missing 33:61220 _ZThn356_N4dice3hfe5world28AirDraftEffectBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:61679 dice::hfe::world::EffectProperties::getAgeScaleFactorFromAltitude */
/* RECON: missing 33:61962 dice::hfe::world::EffectProperties::setAgeScaleFactorUsed */
/* RECON: missing 33:62556 dice::hfe::world::EffectProperties::setAgeScaleFactorFromSpeedInDof */
/* RECON: missing 33:62863 dice::hfe::world::EffectProperties::getSoundIntensityRange */
/* RECON: missing 33:63122 dice::hfe::world::EffectProperties::setStartAgeRange */
/* RECON: missing 33:63330 dice::hfe::world::EffectProperties::setEmitScaleFactorRange */
/* RECON: missing 33:63408 dice::hfe::world::EffectProperties::setStartAgeFromRotationalSpeed */
/* RECON: missing 33:63596 dice::hfe::world::EffectProperties::getEmitScaleFactorFromAcceleration */
/* RECON: missing 33:64243 dice::hfe::world::EffectProperties::setSoundIntensityFromSpeed */
/* RECON: missing 33:65146 dice::hfe::world::EffectProperties::setSoundIntensityFromAltitude */
/* RECON: missing 33:66034 dice::hfe::world::EffectProperties::getAgeScaleFactorFromRotationalSpeed */
/* RECON: missing 33:66136 dice::hfe::world::EffectProperties::getStartAgeRange */
/* RECON: missing 33:67474 dice::hfe::world::EffectProperties::getEmitSpeedScaleFromSpeed */
/* RECON: missing 33:67894 dice::hfe::world::EffectProperties::setSoundIntensityFromRotationalSpeed */
/* RECON: missing 33:68338 dice::hfe::world::EffectProperties::getEmitSpeedScaleFromRotationalSpeed */
/* RECON: missing 33:68358 dice::hfe::world::EffectProperties::setEmitScaleFactorFromRotationalSpeed */
