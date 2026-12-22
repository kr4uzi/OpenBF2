/* RECON: partial 33:2316 */ #line 1 "Game/Objects/Weapons/DeviationComponents/DeviationComp.cpp"
 
 
 

#include "DeviationComp.h"
#include "../../../../Core/RandomSample.h"

#include <string>

#include "../GenericFireArm.h"
#include "../../ObjectLayoutAccess.h"
#include "../../IObject.h"
#include "../../IPlayer.h"
#include "../../../../Core/IBase.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/StringUtil.h"
#include "../../../IGame.h"
#include "../../../GameServer/ServerSettings.h"
#include "../../../../Physics/IPhysicsNode.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

bool g_normalTableInitialized = false;
float g_normalTable[1024];

}  

DeviationComp::DeviationComp(DeviationCompTemplate* objectTemplate)
    : m_deviation(0.0f)
    , m_fireDeviation(0.0f)
    , m_cachedDeviationX(0.0f)
    , m_cachedDeviationY(0.0f)
    , m_random()
    , m_template(objectTemplate)
/* RECON: different 33:28687 33:50802 */ {
     
     
    m_refCount = 1;

     
     
    if (!g_normalTableInitialized)
    {
        m_random.m_seed = 135150u;
        for (int i = 0; i != 1024; ++i)
        {
#if DEDICATED
             
            g_normalTable[i] = ((float)(((randomNormalExtended(m_random))+((0.0f)))));
#else
            g_normalTable[i] = m_random.getNormal();
#endif
        }
        g_normalTableInitialized = true;
    }
}

 
DeviationComp::~DeviationComp()
/* RECON: different 33:30134 33:35559 33:50057 */ {
}

unsigned int DeviationComp::getInterfaceID() const { return IID_IWeaponDeviationComp; }
void DeviationComp::initComponent(WeaponInitEvent&) {}
bool DeviationComp::preUpdate() { return false; }
void DeviationComp::updateComponent(float, unsigned int) {}
bool DeviationComp::isSelectable() const { return true; }
void DeviationComp::fireStop(bool) {}
bool DeviationComp::requestFire(bool, bool) { return true; }

 
 
 
void DeviationComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:65349 */ {
    IObject* const projectile = event.projectile;
    if (!projectile)
        return;

    const Mat4 transform = projectile->getAbsoluteTransformation();

     
     
    (void)projectile->queryInterface(IID_IProjectileObject);

    IPhysicsNode* const node = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(projectile));
    if (!node)
        return;

    Vec3 speed = node->getPositionalSpeed();
    float deviation = event.dummyProjectile ? m_template->getSubProjectileDev() : m_deviation;

    std::string gameMode;
    if (game)
        gameMode = game->getCurrentMapGameMode();
    if (compareIgnoreCase(gameMode, std::string("gpm_coop")) == 0)
    {
        GenericFireArm* const weapon = firearm();
        if (weapon)
        {
            IPlayer* const player = weapon->getPlayer();
            if (player && player->getIsAIPlayer())
#if DEDICATED && !defined(_MSC_VER)
                 
                deviation = ((float)((((((100))-((serverSettings->getCoopBotDifficulty()))))/((10)))));
#elif DEDICATED
                 
                deviation = ((float)((((((100))-((serverSettings->getCoopBotDifficulty()))))*((0.1f)))));
#else
                 
                deviation = (100.0f - serverSettings->getCoopBotDifficulty()) * 0.1f;
#endif
        }
    }

    if (deviation > 0.01f)
    {
        const int tableIndex =
            (event.projectileIndex + game->getCurrentInputIndex()) & 0x3FF;
#if DEDICATED && !defined(_MSC_VER)
         
         
        __typeof__((((deviation))*((g_normalTable[tableIndex])))) x = (((deviation))*((g_normalTable[tableIndex])));
        float y = ((float)((((deviation))*((g_normalTable[(tableIndex+1)&0x3ff])))));
        if (event.dummyProjectile)
        {
            m_cachedDeviationX = ((float)(x));
            m_cachedDeviationY = y;
        }
        else
        {
            y = ((float)((((y))+((m_cachedDeviationY)))));
            x = ((x)+((m_cachedDeviationX)));
        }
        const float deviationX = ((float)(x));
        const __typeof__((((firearm()->getVelocity()))/((100)))) scaleX = (((firearm()->getVelocity()))/((100)));
        for (int lane = 0; lane < 3; ++lane)
            (&speed.x)[lane] = ((float)((((((((transform.m[4+lane]))*(scaleX)))*((deviationX))))+(((&speed.x)[lane])))));
        const __typeof__((((firearm()->getVelocity()))/((100)))) scaleY = (((firearm()->getVelocity()))/((100)));
        for (int lane = 0; lane < 3; ++lane)
            (&speed.x)[lane] = ((float)((((((((transform.m[lane]))*(scaleY)))*((y))))+(((&speed.x)[lane])))));
#elif DEDICATED
         
         
         
        __typeof__((((deviation))*((g_normalTable[tableIndex])))) x = (((deviation))*((g_normalTable[tableIndex])));
        float y=((float)((((deviation))*((g_normalTable[(tableIndex+1)&0x3ff])))));
        if (event.dummyProjectile) {
            m_cachedDeviationX=((float)(x)); m_cachedDeviationY=y;
        } else {
            x=((x)+((m_cachedDeviationX)));
            y=((float)((((y))+((m_cachedDeviationY)))));
        }
        const float deviationX=((float)(x));
        const auto applySpread=[&](int axis,float amount) {
            const __typeof__((((firearm()->getVelocity()))*((0.01f)))) scale = (((firearm()->getVelocity()))*((0.01f)));
            const __typeof__((((transform.m[axis]))*(scale))) first = (((transform.m[axis]))*(scale));
            const float second=((float)((((transform.m[axis+1]))*(scale))));
            const float third=((float)((((transform.m[axis+2]))*(scale))));
            const __typeof__(((first)*((amount)))) dx = ((first)*((amount)));
            const __typeof__((((second))*((amount)))) dy = (((second))*((amount)));
            const float dz=((float)((((third))*((amount)))));
            speed.x=((float)(((dx)+((speed.x)))));
            speed.y=((float)(((dy)+((speed.y)))));
            speed.z=((float)((((dz))+((speed.z)))));
        };
        applySpread(4,deviationX);
        applySpread(0,y);
#else
        float deviationX = deviation * g_normalTable[tableIndex];
        float deviationY = deviation * g_normalTable[(tableIndex + 1) & 0x3FF];

        if (event.dummyProjectile)
        {
            m_cachedDeviationX = deviationX;
            m_cachedDeviationY = deviationY;
        }
        else
        {
            deviationX += m_cachedDeviationX;
            deviationY += m_cachedDeviationY;
        }

         
         
        const float velocityScaleX = firearm()->getVelocity() * 0.01f;
        speed.x += (transform.m[4] * velocityScaleX) * deviationX;
        speed.y += (transform.m[5] * velocityScaleX) * deviationX;
        speed.z += (transform.m[6] * velocityScaleX) * deviationX;

        const float velocityScaleY = firearm()->getVelocity() * 0.01f;
        speed.x += (transform.m[0] * velocityScaleY) * deviationY;
        speed.y += (transform.m[1] * velocityScaleY) * deviationY;
        speed.z += (transform.m[2] * velocityScaleY) * deviationY;
#endif
    }

#if DEDICATED && !defined(_MSC_VER)
     
    const __typeof__((((m_template->getFireDevAdd()))+((m_fireDeviation)))) accumulated = (((m_template->getFireDevAdd()))+((m_fireDeviation)));
    m_fireDeviation = ((float)(accumulated));
    if (((accumulated)>((m_template->getFireDevMax()))))
        m_fireDeviation = m_template->getFireDevMax();
#elif DEDICATED
     
    const __typeof__((((m_template->getFireDevAdd()))+((m_fireDeviation)))) accumulated = (((m_template->getFireDevAdd()))+((m_fireDeviation)));
    m_fireDeviation=((float)(accumulated));
    if (((accumulated)>((m_template->getFireDevMax()))))
        m_fireDeviation=m_template->getFireDevMax();
#else
    m_fireDeviation += m_template->getFireDevAdd();
    if (m_fireDeviation > m_template->getFireDevMax())
        m_fireDeviation = m_template->getFireDevMax();
#endif

    node->setPositionalSpeed(speed);
}

void DeviationComp::fireComplete(unsigned int) {}
void DeviationComp::postSwitchFireRate(FireRate) {}
bool DeviationComp::requestReload(bool) { return true; }
void DeviationComp::reload(ReloadState) {}
void DeviationComp::postReload() {}
void DeviationComp::outOfAmmo(bool) {}
void DeviationComp::stoppedTracking() {}
void DeviationComp::postChangeTarget(IObject*) {}
void DeviationComp::projectileWasReset(IObject*) {}
void DeviationComp::enable() {}
void DeviationComp::disable() {}
void DeviationComp::stop() {}
bool DeviationComp::busy() { return false; }
void DeviationComp::exit() {}
void DeviationComp::destroy() {}
void DeviationComp::pickup() {}
void DeviationComp::reset() {}
void DeviationComp::updateDeviation(io::PlayerInput, bool, bool) {}
void DeviationComp::setZoom(int) {}
Vec3 DeviationComp::deviatePosition(Vec3&, int) /* RECON: different 33:44066 */ { return Vec3::getZero(); }
void DeviationComp::setProjectileDeviationFixed(Vec3&, int) {}
float DeviationComp::getMinDeviation() const { return m_template->getMinDev(); }
float DeviationComp::getMaxDeviation() const { return 0.0f; }
float DeviationComp::getDeviation() const { return m_deviation; }

}  
}  
}  
/* RECON: missing 33:19256 dice::hfe::world::DeviationCompTemplate::getInterfaceID */
/* RECON: missing 33:23571 dice::hfe::world::DeviationCompTemplate::objectCreated */
/* RECON: missing 33:24675 dice::hfe::world::DeviationCompTemplate::getClassID */
/* RECON: missing 33:25304 dice::hfe::world::DeviationCompTemplate::createComponent */
/* RECON: missing 33:29708 dice::hfe::world::DeviationCompTemplate::setTemplate */
/* RECON: missing 33:36300 dice::hfe::world::IWeaponDeviationComp::~IWeaponDeviationComp */
/* RECON: missing 33:46199 dice::hfe::world::DeviationCompTemplate::objectDestroyed */
/* RECON: missing 33:47301 dice::hfe::world::DeviationCompTemplate::~DeviationCompTemplate */
/* RECON: missing 33:53871 dice::hfe::world::DeviationCompTemplate::~DeviationCompTemplate */
/* RECON: missing 33:56764 dice::hfe::world::IWeaponDeviationComp::~IWeaponDeviationComp */
/* RECON: missing 33:60672 _ZThn4_N4dice3hfe5world21DeviationCompTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:64975 dice::hfe::world::DeviationCompTemplate::queryImplementation */
