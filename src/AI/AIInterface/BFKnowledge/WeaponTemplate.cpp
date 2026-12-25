/* RECON: partial 33:4402 */ #line 1 "AI/AIInterface/BFKnowledge/WeaponTemplate.cpp"
 

#include "WeaponTemplate.h"

#include "BFGame.h"                                           
#include "WeaponObject.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

namespace dice {
namespace hfe {
namespace ai {

template <class T>
inline T* checkAllocation(T* pointer)
/* RECON: unverified */ {
    if (!pointer)
        Debug(static_cast<DebugType>(6), std::string("AI/AIDLL/AI/AIUtils/checkPointer.h"), 46,
              std::string("")) << "AI::Allocation failed";
    return pointer;
}

 
static int stub_1(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_1(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_1(a); } return x+y+z; }  
WeaponTemplate::WeaponTemplate(int strengthCount)
    : m_indirect(false), m_initialized(false), m_isThrown(false), m_useAimerOnly(false),
      m_projectileMaterial(-1), m_maxAmmo(0), m_maxAmmoInMag(0), m_fireRate(-1), m_drag(0.0f),
      m_minRange(0.0f), m_maxRange(0.0f), m_explosionRadius(0.0f), m_soundSphereRadius(50.0f),
      m_exitVelocity(0.0f), m_gravityModifier(0.0f), m_deviation(14.0f),
      m_deviationCorrectionTime(15.0f), m_deviationCorrectionRate(0.06666667f),
      m_weaponGuidingSystem(WGSNone)
/* RECON: different 33:68278 */ {
    m_strengths = checkAllocation(new int[strengthCount]);
    m_firesThroughTransparent = true;
    m_optimalRangePercentage = 0.35f;
    m_firingPose = SPStanding;
    m_allowedDeviation = 0.5f;
    for (int i = 0; i < strengthCount; ++i)
        m_strengths[i] = 0;
}

static int stub_2(int*) /* RECON: stub 33:68278 */ { int a[40]; a[0] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
WeaponTemplate::~WeaponTemplate()
{
    delete[] m_strengths;
}

 
 
 
IWeapon* WeaponTemplate::createWeapon(world::IObject*  )
{
    return checkAllocation(new WeaponObject(this));
}

 
bool WeaponTemplate::getIsThrown() const
{
    return m_isThrown;
}

void WeaponTemplate::setIsThrown(bool thrown)
{
    m_isThrown = thrown;
}

 
 
 
bool WeaponTemplate::init(float drag, float gravityModifier, float exitVelocity, int projectileMaterial,
                          int maxAmmoInMag, int maxAmmo, io::PlayerInputMap weaponFire,
                          io::PlayerInputMap weaponZoom, io::PlayerInputMap altFire, int itemIndex,
                          WeaponType weaponType, float replenishRadius,
                          WeaponGuidingSystem guidingSystem)
/* RECON: unverified 33:44763 */ {
    if (m_initialized ||
        static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame)->getIsPrecaching())     
        return false;

    m_drag = drag;
    m_gravityModifier = gravityModifier;
    if (m_exitVelocity == 0.0f)
        m_exitVelocity = exitVelocity;
    m_initialized = true;
    m_projectileMaterial = projectileMaterial;
    m_maxAmmo = maxAmmo;
    m_maxAmmoInMag = maxAmmoInMag;
    m_weaponFire = weaponFire;
    m_weaponZoom = weaponZoom;
    m_altFire = altFire;
    initActivate(itemIndex);
    m_weaponType = weaponType;
    m_replenishRadius = replenishRadius;
    m_weaponGuidingSystem = guidingSystem;
    return true;
}

 
 
void WeaponTemplate::initActivate(int itemIndex)
{
    switch (itemIndex)
    {
    case 1:  m_weaponActivate = io::PIWeaponSelect1; break;
    case 2:  m_weaponActivate = io::PIWeaponSelect2; break;
    case 3:  m_weaponActivate = io::PIWeaponSelect3; break;
    case 4:  m_weaponActivate = io::PIWeaponSelect4; break;
    case 5:  m_weaponActivate = io::PIWeaponSelect5; break;
    case 6:  m_weaponActivate = io::PIWeaponSelect6; break;
    case 7:  m_weaponActivate = io::PIWeaponSelect7; break;
    case 8:  m_weaponActivate = io::PIWeaponSelect8; break;
    case 9:  m_weaponActivate = io::PIWeaponSelect9; break;
    default: m_weaponActivate = io::PINone; break;
    }
}

}  
}  
}  
