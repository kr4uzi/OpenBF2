/* RECON: partial 33:1999 */ #line 1 "Game/Objects/Fx/WheelEffectBundle.cpp"
 
#include <iostream>
#include "WheelEffectBundle.h"
#include "WheelEffectBundleTemplate.h"
#include "EffectBundle.h"
#include "../ObjectLayoutAccess.h"
#include "../../../Physics/IPhysicsNode.h"
#include "../../../Physics/MaterialManager.h"
#if !DEDICATED
#include "../../Main/BF2Engine.h"                    
#include "../../Main/BF2ClientSeams.h"               
#include "../../../RendMisc/IRenderer.h"             
#endif
#include <cmath>

namespace dice { namespace hfe {
#if !DEDICATED
extern BF2Engine* bf2Engine;                         
#endif
namespace world {
extern IBase* materialManager;
namespace { typedef object_detail::LayoutAccess L; }

static const Vec3 debugMeshMaterialColors[10] =
{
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

 
 
unsigned int getCurrentFrame()
{
#if !DEDICATED
    return bf2Engine->bf2Render->getRenderer()->getFrameOrdinal() + 100;
#else
    return 0;
#endif
}

 
 
 
 
WheelEffectBundle::WheelEffectBundle(const WheelEffectBundleTemplate* objectTemplate)
    : SimpleObject(objectTemplate), m_material(-1), m_contactOffset(0, 0, 0),
      m_rotationMatrix(0), m_currentEffect(0), m_playing(false), m_expiryFrame(0)
{
}
 
 
WheelEffectBundle::~WheelEffectBundle() {}
 
void WheelEffectBundle::disableCachedObject()
{
    m_currentEffect = 0;
    std::map<int, EffectBundle*>::iterator i(0);
    for (i = m_effects.begin(); i != m_effects.end(); ++i)
        i->second->destroy(true);
    m_effects.clear();
    SimpleObject::disableCachedObject();
}
 
void WheelEffectBundle::enableCachedObject() { SimpleObject::enableCachedObject(); }

 
 
void WheelEffectBundle::destroy(bool force)
{
    m_currentEffect = 0;
    std::map<int, EffectBundle*>::iterator i(0);
    for (i = m_effects.begin(); i != m_effects.end(); ++i)
        i->second->destroy(true);
    SimpleObject::destroy(force);
}
 
 
void WheelEffectBundle::init() /* RECON: different 33:53660 */ { SimpleObject::init(); }
 
 
 
 
void WheelEffectBundle::handleMessage(TemplateMessage message, IPlayer*, bool recursive)
{
    if (!recursive)
    {
        if (message == 4) updateFlags(0x1000, 0);
        if (message == 5)
        {
            updateFlags(0, 0x1000);
            stopEffect();
        }
    }
}
 
void WheelEffectBundle::handleVisualUpdate(float, float)
{
    updateCurrentState();
    m_expiryFrame = getCurrentFrame() + 30;
    updateFlags(0x800, 0);
}
 
 
 
void WheelEffectBundle::handleUpdate(float, unsigned int)
{
    if (getCurrentFrame() > m_expiryFrame)
    {
        stopEffect();
        updateFlags(0, 0x800);
    }
}
 
 
 
 
 
void WheelEffectBundle::updateEffectProperties()
/* RECON: different 33:47619 */ {
    Vec3 speed;
    float forward = 0;
    float direction = 1;
    IObject* root = getRootParent(this);
    if (root && root != this)
    {
        IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(root)); // [CHOSEN, not recovered] named local for tested pointer
        if (node)
        {
            const Vec3& tangentSpeed =
                static_cast<IPhysicsNode*>(L::physicsNode(root))->getTangentSpeed(getAbsolutePosition());
            speed.set(tangentSpeed.x, tangentSpeed.y, tangentSpeed.z);
            const Mat4& transform = root->getAbsoluteTransformation();
            const Vec3& dof = *reinterpret_cast<const Vec3*>(&transform.m[8]); // [CHOSEN, not recovered] row access form is guessed
            forward = dof.x * speed.x;
            forward = dof.y * speed.y + forward;
            forward = dof.z * speed.z + forward;
         
         
         
         
         
         
            if (!(forward >= 0)) direction = -1;
        }
    }
    const float magnitude = std::sqrt(speed.x*speed.x + speed.y*speed.y + speed.z*speed.z);
    m_currentEffect->setEmitDirectionScaleFactorForAllEffects(Vec3(1, 1, direction));
    EffectBundle* effect = m_currentEffect;
    effect->m_hasSpeed = true;
    effect->m_speed.set(&speed.x); // [CHOSEN, not recovered] pointer set chosen for load order
    WheelEffectBundleTemplate& t = *const_cast<WheelEffectBundleTemplate*>( // [CHOSEN, not recovered] template reached by cast, unproven
        static_cast<const WheelEffectBundleTemplate*>(L::objectTemplate(this)));
    for (unsigned int i = 0; i < 6; ++i)
    {
        float speedFactor = 1, forwardFactor = 1;
        bool used = false;
        EffectProperties& properties = t; // [CHOSEN, not recovered] base reference alias for member access
        const Vec2& speedRange = properties.m_property[i][EA_Speed]; // [CHOSEN, not recovered] reference used for x only
        if (speedRange.x != 0 || properties.m_property[i][EA_Speed].y != 0) // [CHOSEN, not recovered] mixed access form for addresses
        {
            speedFactor = t.updateVar(magnitude,
                t.getProperty(static_cast<EffectProperty>(i), EA_Speed));
            used = true;
        }
        const Vec2& dofRange = properties.m_property[i][EA_SpeedInDof]; // [CHOSEN, not recovered] reference used for x only
        if (dofRange.x != 0 || properties.m_property[i][EA_SpeedInDof].y != 0) // [CHOSEN, not recovered] mixed access form for addresses
        {
            if (forward < 0) forward = 0;
            forwardFactor = t.updateVar(forward,
                t.getProperty(static_cast<EffectProperty>(i), EA_SpeedInDof));
            used = true;
        }
        const Vec2& range = t.m_range[i]; // [CHOSEN, not recovered] reference local for shared address
        const float value = (range.y - range.x) * speedFactor * forwardFactor + range.x;
        if (used)
            switch (i)
            {
            case 0: m_currentEffect->setAlphaIntensityForAllEffects(value); break;
            case 1: m_currentEffect->setEmitScaleFactorForAllEffects(value); break;
            case 2: m_currentEffect->setEmitSpeedScaleFactorForAllEffects(value); break;
            case 3: m_currentEffect->setAgeScaleFactorForAllEffects(value); break;
            case 4: m_currentEffect->setStartAgeForAllEffects(value); break;
            }
    }
}
 
 
 
 
 
 
 
void WheelEffectBundle::updateCurrentState()
{
    if (m_material == -1)
    {
        if (m_playing) stopEffect();
        return;
    }
    if (m_currentEffect)
    {
        if (m_rotationMatrix) m_currentEffect->setAbsoluteTransformation(*m_rotationMatrix);
        const Vec3& position = getAbsolutePosition();
        const Vec3& offset = reinterpret_cast<const Vec3&>(m_contactOffset);
        const Vec3 effectPosition(position.x + offset.x,
            position.y + offset.y, position.z + offset.z);
        m_currentEffect->setAbsolutePosition(effectPosition);
        updateEffectProperties();
    }
    if (!m_playing)
    {
        if (m_currentEffect) m_currentEffect->handleMessage(static_cast<TemplateMessage>(0), 0, false);
        m_playing = true;
    }
}

void WheelEffectBundle::setCurrentMaterial(int material, const Vec3& contactOffset, bool recursive)
{
    if (recursive) return;
    reinterpret_cast<Vec3&>(m_contactOffset).set(contactOffset.x, contactOffset.y, contactOffset.z);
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
    std::map<int, EffectBundle*>::iterator i(0);
    EffectBundle* effect;
    const int sourceMaterial = L::objectTemplate(this)->getMaterial();
    if ((i = m_effects.find(m_material)) != m_effects.end())
    {
        effect = i->second;
        effect->updateFlags(0, 1);
        m_currentEffect = effect;
    }
    else
    {
        IObjectTemplate* t = static_cast<IObjectTemplate*>(static_cast<MaterialManager*>(materialManager)
            ->getEffectTemplate(sourceMaterial, m_material, 0));
        if (t)
        {
            effect = static_cast<EffectBundle*>(t->createObject());
            if (effect)
            {
                m_effects[m_material] = effect;
                m_currentEffect = effect;
                effect->overRideTimeToLive(true);
                effect->init();
            }
        }
    }
}
 
void WheelEffectBundle::setCollisionPlane(const Plane3& plane)
{
    if (m_currentEffect) m_currentEffect->setCollisionPlane(plane);
}

void WheelEffectBundle::stopEffect()
{
    if (m_currentEffect) m_currentEffect->handleMessage(static_cast<TemplateMessage>(1), 0, false);
    m_playing = false;
}

int WheelEffectBundle::getMaterial() const
{
    return L::objectTemplate(this)->getMaterial();
}
 
void WheelEffectBundle::setRotationMatrixPtr(const Mat4* matrix)
{
    m_rotationMatrix = matrix;
}
} } }

/* RECON: second source of this file record */ #include "Game/Objects/Fx/WheelEffectBundleTemplate.cpp"
