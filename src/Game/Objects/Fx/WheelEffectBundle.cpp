/* RECON: partial 33:1999 */ #line 1 "Game/Objects/Fx/WheelEffectBundle.cpp"
 
 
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
/* RECON: different 33:61877 33:66289 */ {
    m_matrix = Mat4::getIdentity();
}
 
 
WheelEffectBundle::~WheelEffectBundle() {}
 
void WheelEffectBundle::disableCachedObject()
/* RECON: different 33:34617 */ {
    m_currentEffect = 0;
    for (std::map<int, EffectBundle*>::iterator i = m_effects.begin(); i != m_effects.end(); ++i)
        i->second->destroy(true);
    m_effects.clear();
    SimpleObject::disableCachedObject();
}
 
void WheelEffectBundle::enableCachedObject() { SimpleObject::enableCachedObject(); }

 
 
void WheelEffectBundle::destroy(bool force)
/* RECON: different 33:67599 */ {
    m_currentEffect = 0;
    for (std::map<int, EffectBundle*>::iterator i = m_effects.begin(); i != m_effects.end(); ++i)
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
        const Vec3& offset = m_contactOffset;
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
 
 
 
 
 
void WheelEffectBundle::updateEffectProperties()
/* RECON: different 33:47619 */ {
    Vec3 speed(0, 0, 0);
    float forward = 0;
    float direction = 1;
    IObject* root = getRootParent(this);
    if (root && root != this && L::physicsNode(root))
    {
        speed = static_cast<IPhysicsNode*>(L::physicsNode(root))->getTangentSpeed(getAbsolutePosition());
        const Mat4& transform = root->getAbsoluteTransformation();
#if defined(_WIN32)
        forward = speed.z * transform.m[10] + speed.y * transform.m[9] + speed.x * transform.m[8];
#else
        forward = speed.x * transform.m[8];
        forward = speed.y * transform.m[9] + forward;
        forward = speed.z * transform.m[10] + forward;
#endif
         
         
         
         
         
         
        if (!(forward >= 0)) direction = -1;
    }
    const float magnitude = std::sqrt(speed.z*speed.z + speed.y*speed.y + speed.x*speed.x);
    m_currentEffect->setEmitDirectionScaleFactorForAllEffects(Vec3(1, 1, direction));
    m_currentEffect->m_hasSpeed = true;
    m_currentEffect->m_speed = speed;
    WheelEffectBundleTemplate* t = const_cast<WheelEffectBundleTemplate*>(
        static_cast<const WheelEffectBundleTemplate*>(L::objectTemplate(this)));
    for (unsigned int i = 0; i < 6; ++i)
    {
        float speedFactor = 1, forwardFactor = 1;
        bool used = false;
        if (t->m_property[i][EA_Speed].x != 0 || t->m_property[i][EA_Speed].y != 0)
        {
            speedFactor =
#if DEDICATED && !defined(_MSC_VER)
                ((float)(t->updateVar(magnitude, t->getProperty(static_cast<EffectProperty>(i), EA_Speed))));  
#else
                t->updateVar(magnitude, t->getProperty(static_cast<EffectProperty>(i), EA_Speed));
#endif
            used = true;
        }
        if (t->m_property[i][EA_SpeedInDof].x != 0 || t->m_property[i][EA_SpeedInDof].y != 0)
        {
            if (forward < 0) forward = 0;
            forwardFactor =
#if DEDICATED && !defined(_MSC_VER)
                ((float)(t->updateVar(forward, t->getProperty(static_cast<EffectProperty>(i), EA_SpeedInDof))));  
#else
                t->updateVar(forward, t->getProperty(static_cast<EffectProperty>(i), EA_SpeedInDof));
#endif
            used = true;
        }
#if defined(_WIN32)
        const float value = (t->m_range[i].y - t->m_range[i].x) * forwardFactor * speedFactor + t->m_range[i].x;
#else
        const float value = t->m_range[i].x + forwardFactor * ((t->m_range[i].y - t->m_range[i].x) * speedFactor);
#endif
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
 
 
 
 
 
 
 
void WheelEffectBundle::setCurrentMaterial(int material, const Vec3& contactOffset, bool recursive)
/* RECON: different 33:40317 */ {
    if (recursive) return;
    m_contactOffset = contactOffset;
    if (material == m_material) return;
    if (m_currentEffect)
    {
        m_playing = false;
        m_currentEffect->handleMessage(static_cast<TemplateMessage>(1), 0, false);
        m_currentEffect->updateFlags(1, 0);
        m_currentEffect = 0;
    }
    m_material = material;
    if (material == -1) return;
    const int sourceMaterial = L::objectTemplate(this)->getMaterial();
    std::map<int, EffectBundle*>::iterator i = m_effects.find(m_material);
    if (i != m_effects.end())
    {
        EffectBundle* effect = i->second;
        effect->updateFlags(0, 1);
        m_currentEffect = effect;
    }
    else
    {
        IObjectTemplate* t = static_cast<IObjectTemplate*>(static_cast<MaterialManager*>(materialManager)
            ->getEffectTemplate(sourceMaterial, m_material, 0));
        if (t)
        {
            EffectBundle* effect = static_cast<EffectBundle*>(t->createObject());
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
static int stub_end(int*) /* RECON: stub 33:2006 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:17857 _ZThn8_N4dice3hfe5world25WheelEffectBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:30941 _ZThn356_N4dice3hfe5world25WheelEffectBundleTemplateD0Ev */
/* RECON: missing 33:35718 _ZThn356_N4dice3hfe5world25WheelEffectBundleTemplateD1Ev */
/* RECON: missing 33:40790 dice::hfe::world::WheelEffectBundleTemplate::getEmitDirectionZFromSpeedDof */
/* RECON: missing 33:42098 _ZThn356_N4dice3hfe5world25WheelEffectBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:43957 dice::hfe::world::WheelEffectBundleTemplate::~WheelEffectBundleTemplate */
/* RECON: missing 33:46597 dice::hfe::world::WheelEffectBundleTemplate::queryImplementation */
/* RECON: missing 33:46864 dice::hfe::world::WheelEffectBundleTemplate::getClassID */
/* RECON: missing 33:59976 dice::hfe::world::WheelEffectBundleTemplate::~WheelEffectBundleTemplate */
/* RECON: missing 33:63561 dice::hfe::world::WheelEffectBundleTemplate::setEmitDirectionZFromSpeedDof */
