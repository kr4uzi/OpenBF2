/* RECON: partial 33:1904 */ #line 1 "Game/Objects/Fx/GroundEffectBundle.cpp"
 
 
#include <iostream> // [CHOSEN, not recovered] original include list unknown
#include "GroundEffectBundle.h" // [CHOSEN, not recovered] original include list unknown
#include "EffectMotionArithmetic.h" // [CHOSEN, not recovered] original include list unknown
#include "../Game/AreaDistanceArithmetic.h" // [CHOSEN, not recovered] original include list unknown
#include "../TemplateLeaves.h" // [CHOSEN, not recovered] original include list unknown
#include "../ObjectLayoutAccess.h" // [CHOSEN, not recovered] original include list unknown
#include "../../IGameLogic.h" // [CHOSEN, not recovered] original include list unknown
#include "../../../Physics/HeightmapCluster.h" // [CHOSEN, not recovered] original include list unknown
#include "../../../Physics/MaterialManager.h" // [CHOSEN, not recovered] original include list unknown
#include "../../../Scene/Object/ObjectManager.h" // [CHOSEN, not recovered] original include list unknown
#include <cmath> // [CHOSEN, not recovered] original include list unknown

namespace dice { namespace hfe {
extern IGameLogic* gameLogic; // [CHOSEN, not recovered] global symbol known, declaration retained
namespace world {
extern IBase* materialManager; // [CHOSEN, not recovered] global symbol known, declaration retained
extern IBase* heightmapCluster; // [CHOSEN, not recovered] global symbol known, declaration retained
namespace { typedef object_detail::LayoutAccess L; } // [CHOSEN, not recovered] existing template accessor alias retained

 
class ObjectPredicator // [CHOSEN, not recovered] local copy of out-of-line header variant
{ // [CHOSEN, not recovered] local copy of out-of-line header variant
public: // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual bool         predicate(IObject* object) = 0; // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual unsigned int getFlags() const = 0; // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual bool         performCulling(IObject* object) = 0; // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual bool         predicateSurface(int surface); // [CHOSEN, not recovered] local copy of out-of-line header variant
protected: // [CHOSEN, not recovered] local copy of out-of-line header variant

}; // [CHOSEN, not recovered] local copy of out-of-line header variant

class ObjectFlagPredicator : public ObjectPredicator // [CHOSEN, not recovered] local copy of out-of-line header variant
{ // [CHOSEN, not recovered] local copy of out-of-line header variant
public: // [CHOSEN, not recovered] local copy of out-of-line header variant
    explicit ObjectFlagPredicator(unsigned int flags); // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual bool         predicate(IObject* object); // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual unsigned int getFlags() const /* RECON: unverified */ { return m_flags; } // [CHOSEN, not recovered] local copy of out-of-line header variant
    virtual bool         performCulling(IObject*) /* RECON: unverified */ { return true; } // [CHOSEN, not recovered] local copy of out-of-line header variant

    unsigned int m_flags; // [CHOSEN, not recovered] local copy of out-of-line header variant
}; // [CHOSEN, not recovered] local copy of out-of-line header variant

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
    const GroundEffectBundleTemplate* const objectTemplate = // [CHOSEN, not recovered] template access form at offset 0x14
        static_cast<const GroundEffectBundleTemplate*>(L::objectTemplate(this)); // [CHOSEN, not recovered] template access form at offset 0x14
    ObjectFlagPredicator predicator(0x100u); // [CHOSEN, not recovered] constructor syntax chosen for observed values
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] constructor syntax chosen for observed values
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f ); // [CHOSEN, not recovered] constructor syntax chosen for observed values
    int hitPart = -1; // [CHOSEN, not recovered] name follows intersectLine declaration
    const float distance = objectTemplate->m_maxTriggerDistance; // [CHOSEN, not recovered] local for saved trigger distance
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
    Vec3 direction(0.0f, -1.0f, 0.0f); // [CHOSEN, not recovered] reuse vector for transformed direction
#else // [CHOSEN, not recovered] retain other platform implementation
    const Vec3 down( 0.0f, -1.0f, 0.0f ); // [CHOSEN, not recovered] other platform path unverified
#endif

    const Mat4& transform = getVisualAbsoluteTransformation(); // [CHOSEN, not recovered] local name and declaration inferred
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
    direction.set((transform.m[0] * direction.x + transform.m[4] * direction.y + transform.m[8] * direction.z) * distance, // [CHOSEN, not recovered] use set for in-place rotation
                  (transform.m[1] * direction.x + transform.m[5] * direction.y + transform.m[9] * direction.z) * distance, // [CHOSEN, not recovered] component expression order inferred
                  (transform.m[2] * direction.x + transform.m[6] * direction.y + transform.m[10] * direction.z) * distance); // [CHOSEN, not recovered] component expression order inferred
#else // [CHOSEN, not recovered] retain other platform implementation
    Vec3 direction; // [CHOSEN, not recovered] other platform path unverified
    direction.x = (transform.m[8] * down.z + transform.m[0] * down.x + transform.m[4] * down.y) * distance; // [CHOSEN, not recovered] other platform path unverified
    direction.y = (transform.m[1] * down.x + transform.m[5] * down.y + transform.m[9] * down.z) * distance; // [CHOSEN, not recovered] other platform path unverified
    direction.z = (transform.m[2] * down.x + transform.m[6] * down.y + transform.m[10] * down.z) * distance; // [CHOSEN, not recovered] other platform path unverified
#endif

    IObject* hitObject = 0; // [CHOSEN, not recovered] local names inferred from interface

    objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, // [CHOSEN, not recovered] call syntax inferred from interface
                                 getAbsolutePosition(), direction, &predicator, // [CHOSEN, not recovered] call syntax inferred from interface
                                 false, false, false, true, 0); // [CHOSEN, not recovered] call syntax inferred from interface
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain separate endpoint construction paths
    float endpoint[3]; // [CHOSEN, not recovered] separate uninitialized storage for ray endpoint
#endif
    if (!hitObject) // [CHOSEN, not recovered] branch expressed as early exit or fallback
    {
        const Vec3& from = getAbsolutePosition(); // [CHOSEN, not recovered] local name and declaration inferred
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
        const float x = from.x + direction.x; // [CHOSEN, not recovered] compute all components before storing
        const float y = from.y + direction.y; // [CHOSEN, not recovered] compute all components before storing
        const float z = from.z + direction.z; // [CHOSEN, not recovered] compute all components before storing
        endpoint[0] = x; // [CHOSEN, not recovered] component form for endpoint storage
        endpoint[1] = y; // [CHOSEN, not recovered] component form for endpoint storage
        endpoint[2] = z; // [CHOSEN, not recovered] component form for endpoint storage
        const Vec3& to = *reinterpret_cast<const Vec3*>(endpoint); // [CHOSEN, not recovered] vector view following Mat4 convention
#else // [CHOSEN, not recovered] retain other platform implementation
        const Vec3 to( direction.x + from.x, direction.y + from.y, direction.z + from.z ); // [CHOSEN, not recovered] other platform path unverified
#endif
        float hitFraction; // [CHOSEN, not recovered] local names inferred from interface
        unsigned char terrainMaterial; // [CHOSEN, not recovered] local names inferred from interface
        if (!static_cast<IHeightmapCluster*>(heightmapCluster)->intersectRayInWorldCoords( // [CHOSEN, not recovered] call syntax inferred from interface
                getAbsolutePosition(), to, hitPoint, hitFraction, hitNormal, terrainMaterial, // [CHOSEN, not recovered] call syntax inferred from interface
                true)) // [CHOSEN, not recovered] call syntax inferred from interface
            return; // [CHOSEN, not recovered] branch expressed as early exit or fallback
    }

    const Vec3& position = getAbsolutePosition(); // [CHOSEN, not recovered] local name and declaration inferred
#if DEDICATED && !defined(_MSC_VER) // [CHOSEN, not recovered] retain existing platform split
    { // [CHOSEN, not recovered] limit lifetime of distance vector
        const Vec3 delta(position.x - hitPoint.x, position.y - hitPoint.y, position.z - hitPoint.z); // [CHOSEN, not recovered] named vector for stored difference
        if (!(sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z) <= objectTemplate->m_maxTriggerDistance)) // [CHOSEN, not recovered] inline distance expression order inferred
            return; // [CHOSEN, not recovered] distance test as early return
    } // [CHOSEN, not recovered] limit lifetime of distance vector
#else // [CHOSEN, not recovered] retain other platform implementation
    const float dx = position.x - hitPoint.x; // [CHOSEN, not recovered] other platform path unverified
    const float dy = position.y - hitPoint.y; // [CHOSEN, not recovered] other platform path unverified
    const float dz = position.z - hitPoint.z; // [CHOSEN, not recovered] other platform path unverified
     
    if (!(std::sqrt(dx * dx + dy * dy + dz * dz) <= objectTemplate->m_maxTriggerDistance)) // [CHOSEN, not recovered] other platform path unverified
        return; // [CHOSEN, not recovered] other platform path unverified
#endif

    IObjectTemplate* const effectTemplate = static_cast<IObjectTemplate*>( // [CHOSEN, not recovered] call syntax inferred from interface
        static_cast<MaterialManager*>(materialManager)->getEffectTemplate( // [CHOSEN, not recovered] call syntax inferred from interface
            static_cast<unsigned int>(L::objectTemplate(this)->getMaterial()), // [CHOSEN, not recovered] call syntax inferred from interface
            0, 0)); // [CHOSEN, not recovered] call syntax inferred from interface
    if (effectTemplate) // [CHOSEN, not recovered] nest play under template check
    {
        const Mat4& visual = getVisualAbsoluteTransformation(); // [CHOSEN, not recovered] local name and declaration inferred
        gameLogic->playCollisionEffect(hitPoint, effectTemplate, hitNormal, // [CHOSEN, not recovered] call syntax inferred from interface
                                       Vec3(visual.m[8], visual.m[9], visual.m[10])); // [CHOSEN, not recovered] construct forward from matrix components
    }
}
} } }
/* RECON: missing 33:11542 dice::hfe::world::GroundEffectBundleTemplate::getClassID */
/* RECON: missing 33:19662 dice::hfe::world::GroundEffectBundleTemplate::queryImplementation */
/* RECON: missing 33:46045 _ZThn8_N4dice3hfe5world26GroundEffectBundleTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:56285 dice::hfe::world::GroundEffectBundleTemplate::~GroundEffectBundleTemplate */
/* RECON: missing 33:61008 dice::hfe::world::GroundEffectBundleTemplate::~GroundEffectBundleTemplate */
