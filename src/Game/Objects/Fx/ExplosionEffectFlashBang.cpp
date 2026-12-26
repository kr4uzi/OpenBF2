/* RECON: partial 33:999 */ #line 1 "Game/Objects/Fx/ExplosionEffectFlashBang.cpp"
 
#include <iostream>
#include "ExplosionEffectFlashBang.h"
#if defined(BF2_STATIC_PLUGINS) && !defined(_MSC_VER)
 
#include "../../../RendMisc/NativePostProductionSlots.h"
#endif
#include "PersistentExplosionEffectManager.h"
#include "../IPlayer.h"
#include "../ICameraObject.h"
#include "../IObjectTemplate.h"
#include "../Game/PlayerControlObject.h"
#include "../Game/Soldier.h"
#include "../Projectiles/GenericProjectile.h"
#include "../../../Core/Ids.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectPredicator.h"
#if !DEDICATED
#include "../../Main/BF2ClientSeams.h"
#endif
#include <cfloat>
#include <cmath>
#include "../../../Platform/X87Compat.h"

namespace dice { namespace hfe { namespace world {
namespace {
 
 
struct FadeSettings { float minAlpha, maxAlpha, ramp, minHold, maxHold, minHeal, maxHeal; };
struct FadeState { float maxAlpha, curRamp, maxRamp, curHold, maxHold, curHeal, maxHeal; };
FadeSettings billboardSettings = {0.5f, 1.0f, 0.12f, 2.0f, 6.0f, 2.0f, 6.0f};
FadeSettings glowSettings = {0.5f, 1.0f, 0.02f, 1.0f, 5.0f, 1.0f, 5.0f};
FadeSettings blurSettings = {0.96f, 1.0f, 0.02f, 2.0f, 10.0f, 2.0f, 10.0f};
FadeState billboardState = {}, glowState = {}, blurState = {};
float glowAlpha = 0.0f, blurAlpha = 0.0f;
CExplosionEffectFlashBang* owner = 0;  

#if defined(_MSC_VER)
#define FLASH_VCALL __thiscall
#else
#define FLASH_VCALL
#endif

 
 
 
template<class Function> Function postSlot(void* object, unsigned int peOrdinal)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    const unsigned int ordinal = peOrdinal;
#elif defined(BF2_STATIC_PLUGINS)
     
    const unsigned int ordinal = dx9rend::native_post::slot(peOrdinal);
#else
    const unsigned int ordinal = peOrdinal + 1;
#endif
    return ((Function)((*static_cast<void***>(object))[ordinal]));
}
void setGlow(void* post, float value)
/* RECON: unverified */ { postSlot<void (FLASH_VCALL*)(void*, float)>(post, 17)(post, value); }
void setBlur(void* post, float value)
/* RECON: unverified */ { postSlot<void (FLASH_VCALL*)(void*, float)>(post, 18)(post, value); }
void setEnabled(void* post, bool value)
/* RECON: unverified */ { postSlot<void (FLASH_VCALL*)(void*, bool)>(post, 19)(post, value); }
void setCapture(void* post, bool value)
/* RECON: unverified */ { postSlot<void (FLASH_VCALL*)(void*, bool)>(post, 20)(post, value); }

void* postProduction()
/* RECON: unverified */ {
#if DEDICATED
     
     
     
     
    void* const renderer = 0;
    return postSlot<void* (FLASH_VCALL*)(void*)>(renderer, 13)(renderer);
#else
    return g_bf2Render->getPostProductionFrameWork();
#endif
}

 
float clampUnit(float value)
/* RECON: unverified */ {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}
enum FadeStep { FadeChanged, FadeHolding, FadeFinished };
#if !DEDICATED
 
 
float healFraction(float elapsed, float duration)
/* RECON: unverified */ {
    const float value = (((1.0f))-((((elapsed))/((duration)))));
    if (((value)<((0.0f)))) return (0.0f);
    if (((value)>((1.0f)))) return (1.0f);
    return value;
}
#endif
FadeStep updateChannel(FadeState& state, float& alpha, float deltaTime)
/* RECON: unverified */ {
    if (state.curRamp < state.maxRamp) {
        state.curRamp += deltaTime;
        alpha = clampUnit(state.curRamp / state.maxRamp) * state.maxAlpha;
    } else if (state.curHold < state.maxHold) {
        state.curHold += deltaTime;
        return FadeHolding;
    } else if (state.curHeal < state.maxHeal) {
        state.curHeal += deltaTime;
#if !DEDICATED
        alpha = ((float)(((healFraction(state.curHeal, state.maxHeal))*((state.maxAlpha)))));
#else
        alpha = clampUnit(1.0f - state.curHeal / state.maxHeal) * state.maxAlpha;
#endif
    } else {
        return FadeFinished;
    }
    return FadeChanged;
}
bool strengthenChannel(FadeState& state, float alpha, const FadeSettings& settings,
                       float strength, float complement)
/* RECON: unverified */ {
    const float maximum = complement * settings.minAlpha + strength * settings.maxAlpha;
    if (!(maximum > alpha)) return false;
    state.maxAlpha = maximum;
    state.maxRamp = settings.ramp;
    state.curHold = 0.0f;
    state.curHeal = 0.0f;
    state.curRamp = alpha / maximum * settings.ramp;
    state.maxHold = complement * settings.minHold + strength * settings.maxHold;
    state.maxHeal = complement * settings.minHeal + strength * settings.maxHeal;
    return true;
}
void normalise(Vec3& v)
/* RECON: unverified */ {
    const float squared = v.x*v.x + v.y*v.y + v.z*v.z;
    if (std::fabs(squared - 1.0f) < FLT_EPSILON) return;
    if (std::fabs(squared) < FLT_EPSILON) {
        v = Vec3(0.0f, 0.0f, 0.0f);
    } else {
        const float inverse = 1.0f / std::sqrt(squared);
        v.x *= inverse; v.y *= inverse; v.z *= inverse;
    }
}
}  

 
Vec3 zeroVec(0.0f, 0.0f, 0.0f);

CExplosionEffectFlashBang::CExplosionEffectFlashBang(
        const Vec3& position, const IProjectileObject*)
/* RECON: different 33:40250 33:47552 */ {
    m_position = position;
}

 
CExplosionEffectFlashBang::~CExplosionEffectFlashBang()
/* RECON: different 33:12460 33:46793 33:60904 */ {
    if (owner == this) {
        void* const post = postProduction();
        blurAlpha = 0.0f;
        glowAlpha = 0.0f;
        blindingLightDamageAlpha = 0.0f;
        setEnabled(post, false);
        blindingLightDamageShow = false;
        owner = 0;
    }
}

 
void CExplosionEffectFlashBang::handlePersistentEffect(IPlayer*) {}

 
bool CExplosionEffectFlashBang::updateAndCull(float deltaTime)
/* RECON: different 33:45642 */ {
    if (owner != this) return false;
    void* const post = postProduction();
    const FadeStep billboard = updateChannel(billboardState, blindingLightDamageAlpha, deltaTime);
    const FadeStep glow = updateChannel(glowState, glowAlpha, deltaTime);
    if (glow == FadeChanged) setGlow(post, glowAlpha);
    const FadeStep blur = updateChannel(blurState, blurAlpha, deltaTime);
    if (blur == FadeChanged) setBlur(post, blurAlpha);
    return billboard != FadeFinished || glow != FadeFinished || blur != FadeFinished;
}

void CExplosionEffectFlashBang::handleImmediateEffect(
        IPlayer* player, const IProjectileObject* projectileFace)
/* RECON: different 33:52823 */ {
     
     
     
    const GenericProjectile* const projectile = static_cast<const GenericProjectile*>(projectileFace);
    IObject* const vehicle = player->getVehicle();
    if (!vehicle || !player->getIsAlive()) return;
    ICameraObject* camera = 0;
    Mat4 transform = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    if (vehicle->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate)
        camera = static_cast<PlayerControlObject*>(vehicle)->getNonCommanderCamera();
    if (vehicle->getTemplate()->getClassID() == CID_SoldierTemplate)
        camera = static_cast<Soldier*>(vehicle)->getSoldierCamera();
    transform = camera ? camera->getTransformation(0.0f) : vehicle->getAbsoluteTransformation();
    Vec3 direction(m_position.x-transform.m[12], m_position.y-transform.m[13],
                      m_position.z-transform.m[14]);
    Vec3 hitPoint(0,0,0), hitNormal(0,0,0);
    IObject* hitObject = 0;
    int hitPart;
    ObjectFlagPredicator predicator(0x102u);
    const Vec3 ray(-direction.x, -direction.y, -direction.z);
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, m_position,
                                ray, &predicator, true, false, false, true, 0);
    if (hitObject && hitObject != vehicle) return;

     
#if defined(_WIN32)
    const float distanceSquared = direction.z*direction.z + direction.y*direction.y
                               + direction.x*direction.x;
#else
    const float distanceSquared = direction.x*direction.x + direction.y*direction.y
                               + direction.z*direction.z;
#endif
    float radius = projectile->getExplosionRadius();
    if (player->getNightVision()) radius = projectile->getFlashbangRadiusWithNightVision();
    const float radiusSquared = radius * radius;
    if (!(distanceSquared < radiusSquared)) return;
    owner = this;

    billboardSettings.minAlpha = projectile->getFlashbangBillboardMinAlpha();
    billboardSettings.maxAlpha = projectile->getFlashbangBillboardMaxAlpha();
    billboardSettings.ramp = projectile->getFlashbangBillboardMaxRampTime();
    billboardSettings.minHold = projectile->getFlashbangBillboardMinHoldTime();
    billboardSettings.maxHold = projectile->getFlashbangBillboardMaxHoldTime();
    billboardSettings.minHeal = projectile->getFlashbangBillboardMinHealTime();
    billboardSettings.maxHeal = projectile->getFlashbangBillboardMaxHealTime();
    glowSettings.minAlpha = projectile->getFlashbangAdditiveGlowMinAlpha();
    glowSettings.maxAlpha = projectile->getFlashbangAdditiveGlowMaxAlpha();
    glowSettings.ramp = projectile->getFlashbangAdditiveGlowMaxRampTime();
    glowSettings.minHold = projectile->getFlashbangAdditiveGlowMinHoldTime();
    glowSettings.maxHold = projectile->getFlashbangAdditiveGlowMaxHoldTime();
    glowSettings.minHeal = projectile->getFlashbangAdditiveGlowMinHealTime();
    glowSettings.maxHeal = projectile->getFlashbangAdditiveGlowMaxHealTime();
    blurSettings.minAlpha = projectile->getFlashbangMotionBlurMinAlpha();
    blurSettings.maxAlpha = projectile->getFlashbangMotionBlurMaxAlpha();
    blurSettings.ramp = projectile->getFlashbangMotionBlurMaxRampTime();
    blurSettings.minHold = projectile->getFlashbangMotionBlurMinHoldTime();
    blurSettings.maxHold = projectile->getFlashbangMotionBlurMaxHoldTime();
    blurSettings.minHeal = projectile->getFlashbangMotionBlurMinHealTime();
    blurSettings.maxHeal = projectile->getFlashbangMotionBlurMaxHealTime();
    void* const post = postProduction();
    setEnabled(post, true);
    setCapture(post, true);
    blindingLightDamageShow = true;

    const float innerRadius = projectile->getExplosionInnerConeRadius();
    const float innerSquared = projectile->getExplosionInnerConeRadius() * innerRadius;
    float strength = innerSquared < distanceSquared ? 1.0f-distanceSquared/radiusSquared : 1.0f;
    normalise(direction);
#if defined(_WIN32)
    const float dot = transform.m[10]*direction.z + transform.m[9]*direction.y
                    + transform.m[8]*direction.x;
#else
    const float dot = direction.x*transform.m[8] + direction.y*transform.m[9]
                    + direction.z*transform.m[10];
#endif
    if ((dot <= 0.5f && dot >= 0.0f) || (dot <= 0.0f && dot >= -0.5f))
        strength = (dot + 0.5f) * strength;
    else if (dot < -0.5f)
        strength = 0.0f;
    const float complement = 1.0f-strength;
    strengthenChannel(billboardState, blindingLightDamageAlpha, billboardSettings, strength, complement);
    if (strengthenChannel(glowState, glowAlpha, glowSettings, strength, complement))
        setGlow(post, glowAlpha);
    if (strengthenChannel(blurState, blurAlpha, blurSettings, strength, complement))
        setBlur(post, blurAlpha);
}
#undef FLASH_VCALL
} } }
