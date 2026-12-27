/* RECON: partial 33:1904 */ #line 1 "Game/Objects/Fx/GroundEffectBundle.cpp"
 
 
#include <iostream>
#include "GroundEffectBundle.h"
#include "EffectMotionArithmetic.h"
#include "../Game/AreaDistanceArithmetic.h"
#include "../TemplateLeaves.h"                          
#include "../ObjectLayoutAccess.h"
#include "../../IGameLogic.h"                           
#include "../../../Physics/HeightmapCluster.h"          
#include "../../../Physics/MaterialManager.h"           
#include "../../../Scene/Object/ObjectManager.h"        
#include "../../../Scene/Object/ObjectPredicator.h"     
#include <cmath>

namespace dice { namespace hfe {
extern IGameLogic* gameLogic;                           
namespace world {
extern IBase* materialManager;                          
extern IBase* heightmapCluster;                         
namespace { typedef object_detail::LayoutAccess L; }

 
GroundEffectBundle::GroundEffectBundle(const GroundEffectBundleTemplate* objectTemplate)
    : SimpleObject(objectTemplate)
{
}

 
GroundEffectBundle::~GroundEffectBundle() {}

 
void GroundEffectBundle::init()
/* RECON: different 33:65884 */ {
    struct InitCallGuard
    {
        ~InitCallGuard() {}
    };

    InitCallGuard guard;
    SimpleObject::init();
}

 
 
void GroundEffectBundle::handleMessage(TemplateMessage message, IPlayer*, bool recursive)
{
    if (!recursive && message == 0)
        calculateCurrentDistanceAndEffectPosition();
}

 
 
 
 
 
 
void GroundEffectBundle::calculateCurrentDistanceAndEffectPosition()
/* RECON: different 33:31154 */ {
    const GroundEffectBundleTemplate* const objectTemplate =
        static_cast<const GroundEffectBundleTemplate*>(L::objectTemplate(this));    
    ObjectFlagPredicator predicator(0x100u);
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitMaterial = -1;
    const float distance =
#if DEDICATED && !defined(_MSC_VER)
        effect_motion_arithmetic::load(objectTemplate->m_maxTriggerDistance);  
#else
        objectTemplate->m_maxTriggerDistance;           
#endif

    const Vec3 down( 0.0f, -1.0f, 0.0f );
    const Mat4& transform = getVisualAbsoluteTransformation();              
    Vec3 direction;
#if DEDICATED && !defined(_MSC_VER)
    direction=effect_motion_arithmetic::downDirection(transform,distance);
#else
    direction.x = (transform.m[8] * down.z + transform.m[0] * down.x + transform.m[4] * down.y) * distance;
    direction.y = (transform.m[1] * down.x + transform.m[5] * down.y + transform.m[9] * down.z) * distance;
    direction.z = (transform.m[2] * down.x + transform.m[6] * down.y + transform.m[10] * down.z) * distance;
#endif

    IObject* hitObject = 0;
     
    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitMaterial,
                                 getAbsolutePosition(), direction, &predicator,
                                 false, false, false, true, 0);
    if (!hitObject)
    {
        const Vec3& from = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 to(((float)((((direction.x))+((from.x))))),
                       ((float)((((direction.y))+((from.y))))),
                       ((float)((((direction.z))+((from.z))))));
#else
        const Vec3 to( direction.x + from.x, direction.y + from.y, direction.z + from.z );
#endif
        float hitFraction;
        unsigned char terrainMaterial;
        if (!static_cast<IHeightmapCluster*>(heightmapCluster)->intersectRayInWorldCoords(
                getAbsolutePosition(), to, hitPoint, hitFraction, hitNormal, terrainMaterial,
                true))
            return;
        hitMaterial = terrainMaterial;       
    }

    const Vec3& position = getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    if (!((area_distance_arithmetic::distance(hitPoint,position))<=((objectTemplate->m_maxTriggerDistance)))) return;
#else
    const float dx = position.x - hitPoint.x;
    const float dy = position.y - hitPoint.y;
    const float dz = position.z - hitPoint.z;
     
    if (!(std::sqrt(dx * dx + dy * dy + dz * dz) <= objectTemplate->m_maxTriggerDistance))
        return;
#endif

     
     
     
     
     
     
    IObjectTemplate* const effectTemplate = static_cast<IObjectTemplate*>(
        static_cast<MaterialManager*>(materialManager)->getEffectTemplate(
            static_cast<unsigned int>(L::objectTemplate(this)->getMaterial()),
            static_cast<unsigned int>(hitMaterial), 0));
    if (!effectTemplate)
        return;

    const Mat4& visual = getVisualAbsoluteTransformation();
    const Vec3 forward( visual.m[8], visual.m[9], visual.m[10] );
    gameLogic->playCollisionEffect(hitPoint, effectTemplate, hitNormal, forward);    
}
} } }
/* RECON: missing 33:11542 dice::hfe::world::GroundEffectBundleTemplate::getClassID */
/* RECON: missing 33:19662 dice::hfe::world::GroundEffectBundleTemplate::queryImplementation */
/* RECON: missing 33:46045 _ZThn8_N4dice3hfe5world26GroundEffectBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:56285 dice::hfe::world::GroundEffectBundleTemplate::~GroundEffectBundleTemplate */
/* RECON: missing 33:61008 dice::hfe::world::GroundEffectBundleTemplate::~GroundEffectBundleTemplate */
