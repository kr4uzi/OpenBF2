/* RECON: partial 33:8510 */ #line 1 "Game/Objects/GameLogicComp/ModuleGameLogicComp.cpp"
 
 
 
 
 

#include "../../../Core/ConsoleObjectMacro.h"
#include "../../../Core/Ids.h"                             
#include "../../../Scene/Object/ObjectTemplateUtil.h"      
#include "../../../Math/Vec3.h"
#include "ArmorGLCompTemplate.h"
#include "../AbilityGLCompTemplate.h"
#include "../RadioGLCompTemplate.h"
#include <string>

namespace dice {
namespace hfe {
namespace world {

namespace {
const char* const kGameLogicCompConsoleTag = "world.gameLogicComp";      

 
 
ArmorGLCompTemplate* activeArmor()
/* RECON: unverified */ {
    return static_cast<ArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate));    
}
AbilityGLCompTemplate* activeAbility()
/* RECON: unverified */ {
    return static_cast<AbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate));    
}
RadioGLCompTemplate* activeRadio()
/* RECON: unverified */ {
    return static_cast<RadioGLCompTemplate*>(getActiveTemplateComponent(IID_IRadioGLCompTemplate));    
}

void armorAddArmorEffect(int state, const std::string& name, const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    activeArmor()->addArmorEffect(state, name, a, b);                                            
}
void armorAddArmorEffectSpectacular(int state, const std::string& name, const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    activeArmor()->addArmorEffectSpectacular(state, name, a, b);                                 
}
void armorAddWreckArmorEffect(int state, const std::string& name, const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    activeArmor()->addWreckArmorEffect(state, name, a, b);                                       
}
}  

 
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 0)

    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
  
    
  
    
    
    
    

    
    
    

    
    
    
    

    
    
    
    
    

 
 
ConsoleObjectList& gameLogicCompConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kGameLogicCompConsoleTag);
}

}  
}  
}  

 
namespace dice { namespace hfe { namespace world {
BF2_CONSOLE_OBJECT("objectTemplate", 2, 0)
BF2_CONSOLE_PROPERTY(armor.wreckHitPoints,               float, activeArmor(), setWreckHitPoints,              getWreckHitPoints,              kGameLogicCompConsoleTag)
 
 
BF2_CONSOLE_PROPERTY(armor.hitPoints,                    float, activeArmor(), setHitPoints,                   getHitPoints,                   kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.maxHitPoints,                 float, activeArmor(), setMaxHitPoints,                getMaxHitPoints,                kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.attackDamage,                 float, activeArmor(), setAttackDamage,                getAttackDamage,                kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.angleMod,                     float, activeArmor(), setAngleMod,                    getAngleMod,                    kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.speedMod,                     float, activeArmor(), setSpeedMod,                    getSpeedMod,                    kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.defaultMaterial,              int,   activeArmor(), setDefaultMaterial,             getDefaultMaterial,             kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.explosionRadius,              float, activeArmor(), setExplosionRadius,             getExplosionRadius,             kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.explosionDamage,              float, activeArmor(), setExplosionDamage,             getExplosionDamage,             kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.explosionMaterial,            int,   activeArmor(), setExplosionMaterial,           getExplosionMaterial,           kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.explosionForce,               float, activeArmor(), setExplosionForce,              getExplosionForce,              kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.explosionForceMax,            float, activeArmor(), setExplosionForceMax,           getExplosionForceMax,           kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.explosionForceMod,            float, activeArmor(), setExplosionForceMod,           getExplosionForceMod,           kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckExplosionRadius,         float, activeArmor(), setWreckExplosionRadius,        getWreckExplosionRadius,        kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckExplosionDamage,         float, activeArmor(), setWreckExplosionDamage,        getWreckExplosionDamage,        kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckExplosionMaterial,       int,   activeArmor(), setWreckExplosionMaterial,      getWreckExplosionMaterial,      kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckExplosionForce,          float, activeArmor(), setWreckExplosionForce,         getWreckExplosionForce,         kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckExplosionForceMax,       float, activeArmor(), setWreckExplosionForceMax,      getWreckExplosionForceMax,      kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckExplosionForceMod,       float, activeArmor(), setWreckExplosionForceMod,      getWreckExplosionForceMod,      kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.hpLostWhileCriticalDamage,    float, activeArmor(), setHpLostWhileCriticalDamage,   getHpLostWhileCriticalDamage,   kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.hpLostWhileUpSideDown,        float, activeArmor(), setHpLostWhileUpSideDown,       getHpLostWhileUpSideDown,       kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.hpLostWhileInWater,           float, activeArmor(), setHpLostWhileInWater,          getHpLostWhileInWater,          kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.hpLostWhileInDeepWater,       float, activeArmor(), setHpLostWhileInDeepWater,      getHpLostWhileInDeepWater,      kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.waterDamageDelay,             float, activeArmor(), setWaterDamageDelay,            getWaterDamageDelay,            kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.deepWaterDamageDelay,         float, activeArmor(), setDeepWaterDamageDelay,        getDeepWaterDamageDelay,        kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.waterLevel,                   float, activeArmor(), setWaterLevel,                  getWaterLevel,                  kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.deepWaterLevel,               float, activeArmor(), setDeepWaterLevel,              getDeepWaterLevel,              kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.canBeRepairedWhenWreck,       bool,  activeArmor(), setCanBeRepairedWhenWreck,      getCanBeRepairedWhenWreck,      kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.criticalDamage,               float, activeArmor(), setCriticalDamage,              getCriticalDamage,              kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.timeToStayAsWreck,            float, activeArmor(), setTimeToStayAsWreck,           getTimeToStayAsWreck,           kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.timeToStayAfterDestroyed,     float, activeArmor(), setTimeToStayAfterDestroyed,    getTimeToStayAfterDestroyed,    kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.alignLastEffectToHitDirection,bool,  activeArmor(), setAlignLastEffectToHitDirection, getAlignLastEffectToHitDirection, kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.wreckDelay,                   float, activeArmor(), setWreckDelay,                  getWreckDelay,                  kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.hideChildrenOnSpectacularDeath, bool, activeArmor(), setHideChildrenOnSpectacularDeath, getHideChildrenOnSpectacularDeath, kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.destroyOnSpectacularDeath,    bool,  activeArmor(), setDestroyOnSpectacularDeath,   getDestroyOnSpectacularDeath,   kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.canBeDestroyed,               bool,  activeArmor(), setCanBeDestroyed,              getCanBeDestroyed,              kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.showDamageAsDirt,             float, activeArmor(), setShowDamageAsDirt,            getShowDamageAsDirt,            kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(armor.useMMOnDeath,                 bool,  activeArmor(), setUseMMOnDeath,                getUseMMOnDeath,                kGameLogicCompConsoleTag)
 
 
BF2_CONSOLE_METHOD_4(armor.addArmorEffect,            armorAddArmorEffect,            activeArmor() != 0, int, std::string, Vec3, Vec3, kGameLogicCompConsoleTag)
BF2_CONSOLE_METHOD_4(armor.addArmorEffectSpectacular, armorAddArmorEffectSpectacular, activeArmor() != 0, int, std::string, Vec3, Vec3, kGameLogicCompConsoleTag)
BF2_CONSOLE_METHOD_4(armor.addWreckArmorEffect,       armorAddWreckArmorEffect,       activeArmor() != 0, int, std::string, Vec3, Vec3, kGameLogicCompConsoleTag)
 
BF2_CONSOLE_PROPERTY(ability.hasHealingAbility,          bool,        activeAbility(), setHasHealingAbility,   getHasHealingAbility,   kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(ability.hasRepairingAbility,        bool,        activeAbility(), setHasRepairingAbility, getHasRepairingAbility, kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(ability.hasAmmoAbility,             bool,        activeAbility(), setHasAmmoAbility,      getHasAmmoAbility,      kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(ability.radarRadius,                int,         activeAbility(), setRadarRadius,         getRadarRadius,         kGameLogicCompConsoleTag)
 
 
BF2_CONSOLE_PROPERTY(radio.failMessage,                  std::string, activeRadio(),   setFailMessage,         getFailMessage,         kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(radio.useMessage,                   std::string, activeRadio(),   setUseMessage,          getUseMessage,          kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(radio.destroyedMessage,             std::string, activeRadio(),   setDestroyedMessage,    getDestroyedMessage,    kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(radio.repairedMessage,              std::string, activeRadio(),   setRepairedMessage,     getRepairedMessage,     kGameLogicCompConsoleTag)
BF2_CONSOLE_PROPERTY(radio.spottedMessage,               std::string, activeRadio(),   setSpottedMessage,      getSpottedMessage,      kGameLogicCompConsoleTag)
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 0)
} } }  
/* RECON: missing 33:10472 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::executeObjectMethod */
/* RECON: missing 33:10500 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::~ConsoleClass80 */
/* RECON: missing 33:10517 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::getObjectRange */
/* RECON: missing 33:10564 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::executeObjectMethod */
/* RECON: missing 33:10715 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::getObjectRangeAsString */
/* RECON: missing 33:10792 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::checkObjectRange */
/* RECON: missing 33:10931 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::isObjectActive */
/* RECON: missing 33:11074 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::executeObjectMethod */
/* RECON: missing 33:11193 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::executeObjectMethod */
/* RECON: missing 33:11370 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::getReturnValueAsString */
/* RECON: missing 33:11531 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::executeObjectMethod */
/* RECON: missing 33:11643 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::getObjectRangeAsString */
/* RECON: missing 33:11828 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::~ConsoleClass73 */
/* RECON: missing 33:12022 dice::hfe::world::GameLogicCompModule::getRef */
/* RECON: missing 33:12058 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::getObjectRangeAsString */
/* RECON: missing 33:12115 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::getObjectRangeAsString */
/* RECON: missing 33:12232 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::executeObjectMethod */
/* RECON: missing 33:12316 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::objectHasRange */
/* RECON: missing 33:12520 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::getReturnValueAsString */
/* RECON: missing 33:12592 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::isObjectActive */
/* RECON: missing 33:12598 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::~ConsoleClass57 */
/* RECON: missing 33:12599 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:12915 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::getObjectRangeAsString */
/* RECON: missing 33:12981 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:13013 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::objectHasRange */
/* RECON: missing 33:13094 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::objectHasRange */
/* RECON: missing 33:13104 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::getObjectRangeAsString */
/* RECON: missing 33:13158 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:13388 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::checkObjectRange */
/* RECON: missing 33:14014 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::objectHasRange */
/* RECON: missing 33:14123 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::setArgFromString */
/* RECON: missing 33:14217 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::objectHasRange */
/* RECON: missing 33:14241 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::checkObjectRange */
/* RECON: missing 33:14278 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:14575 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::getObjectRangeAsString */
/* RECON: missing 33:14608 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::checkObjectRange */
/* RECON: missing 33:14609 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::checkObjectRange */
/* RECON: missing 33:14801 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::executeObjectMethod */
/* RECON: missing 33:15229 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::getObjectRange */
/* RECON: missing 33:15347 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::isObjectActive */
/* RECON: missing 33:15388 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::~ConsoleClass101 */
/* RECON: missing 33:15444 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::setArgFromString */
/* RECON: missing 33:15591 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::getReturnValueAsString */
/* RECON: missing 33:15904 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::executeObjectMethod */
/* RECON: missing 33:15947 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::objectHasRange */
/* RECON: missing 33:16004 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::isObjectActive */
/* RECON: missing 33:16059 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::executeObjectMethod */
/* RECON: missing 33:16163 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::getObjectRangeAsString */
/* RECON: missing 33:16591 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::executeObjectMethod */
/* RECON: missing 33:16731 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::~ConsoleClass87 */
/* RECON: missing 33:16867 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::setArgFromString */
/* RECON: missing 33:17060 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::~ConsoleClass58 */
/* RECON: missing 33:17074 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::objectHasRange */
/* RECON: missing 33:17106 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::checkObjectRange */
/* RECON: missing 33:17423 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::setArgFromString */
/* RECON: missing 33:17463 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::getObjectRangeAsString */
/* RECON: missing 33:17505 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::executeObjectMethod */
/* RECON: missing 33:17565 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::~ConsoleClass65 */
/* RECON: missing 33:17581 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:17664 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::setArgFromString */
/* RECON: missing 33:18015 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::isObjectActive */
/* RECON: missing 33:18101 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::setArgFromString */
/* RECON: missing 33:18126 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::~ConsoleClass62 */
/* RECON: missing 33:18181 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::~ConsoleClass76 */
/* RECON: missing 33:18247 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::checkObjectRange */
/* RECON: missing 33:18253 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::getObjectRange */
/* RECON: missing 33:18267 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::isObjectActive */
/* RECON: missing 33:18589 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::getObjectRange */
/* RECON: missing 33:18643 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::objectHasRange */
/* RECON: missing 33:18661 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::getObjectRange */
/* RECON: missing 33:18773 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::~ConsoleClass63 */
/* RECON: missing 33:18839 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:19091 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::checkObjectRange */
/* RECON: missing 33:19117 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::getObjectRange */
/* RECON: missing 33:19248 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::getObjectRange */
/* RECON: missing 33:19275 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::setArgFromString */
/* RECON: missing 33:19494 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::getObjectRangeAsString */
/* RECON: missing 33:19573 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::executeObjectMethod */
/* RECON: missing 33:19576 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::~ConsoleClass75 */
/* RECON: missing 33:19598 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::setArgFromString */
/* RECON: missing 33:19716 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::isObjectActive */
/* RECON: missing 33:20048 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::getObjectRange */
/* RECON: missing 33:20208 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::getObjectRange */
/* RECON: missing 33:20317 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::objectHasRange */
/* RECON: missing 33:20759 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::getObjectRangeAsString */
/* RECON: missing 33:20798 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::setArgFromString */
/* RECON: missing 33:20821 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::isObjectActive */
/* RECON: missing 33:20832 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:20961 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::~ConsoleClass101 */
/* RECON: missing 33:21166 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::setArgFromString */
/* RECON: missing 33:21175 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::getReturnValueAsString */
/* RECON: missing 33:21189 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::getObjectRangeAsString */
/* RECON: missing 33:21281 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::getReturnValueAsString */
/* RECON: missing 33:21329 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::getReturnValueAsString */
/* RECON: missing 33:21517 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::objectHasRange */
/* RECON: missing 33:21520 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::checkObjectRange */
/* RECON: missing 33:21529 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::getReturnValueAsString */
/* RECON: missing 33:21543 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:21640 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::getObjectRange */
/* RECON: missing 33:21748 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::checkObjectRange */
/* RECON: missing 33:21797 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::checkObjectRange */
/* RECON: missing 33:21926 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::objectHasRange */
/* RECON: missing 33:22086 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::getObjectRangeAsString */
/* RECON: missing 33:22142 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::objectHasRange */
/* RECON: missing 33:22151 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::checkObjectRange */
/* RECON: missing 33:22338 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::setArgFromString */
/* RECON: missing 33:22499 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::getReturnValueAsString */
/* RECON: missing 33:22605 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::getReturnValueAsString */
/* RECON: missing 33:22609 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::~ConsoleClass64 */
/* RECON: missing 33:22626 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::getObjectRange */
/* RECON: missing 33:22742 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::isObjectActive */
/* RECON: missing 33:22872 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::getObjectRangeAsString */
/* RECON: missing 33:23231 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::getObjectRange */
/* RECON: missing 33:23246 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::checkObjectRange */
/* RECON: missing 33:23277 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::getReturnValueAsString */
/* RECON: missing 33:23420 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::~ConsoleClass74 */
/* RECON: missing 33:23769 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::~ConsoleClass81 */
/* RECON: missing 33:24297 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::getReturnValueAsString */
/* RECON: missing 33:24302 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::getReturnValueAsString */
/* RECON: missing 33:24306 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::~ConsoleClass73 */
/* RECON: missing 33:24339 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::~ConsoleClass50 */
/* RECON: missing 33:24373 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::setArgFromString */
/* RECON: missing 33:24514 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::executeObjectMethod */
/* RECON: missing 33:24542 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::checkObjectRange */
/* RECON: missing 33:24546 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:24628 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::~ConsoleClass95 */
/* RECON: missing 33:24698 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::getObjectRange */
/* RECON: missing 33:24821 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::executeObjectMethod */
/* RECON: missing 33:24909 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:24924 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::isObjectActive */
/* RECON: missing 33:24965 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::getObjectRange */
/* RECON: missing 33:25055 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::checkObjectRange */
/* RECON: missing 33:25105 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::executeObjectMethod */
/* RECON: missing 33:25416 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::executeObjectMethod */
/* RECON: missing 33:25443 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::getObjectRangeAsString */
/* RECON: missing 33:25646 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:26011 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::~ConsoleClass84 */
/* RECON: missing 33:26243 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::getObjectRange */
/* RECON: missing 33:26293 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:26386 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::~ConsoleClass86 */
/* RECON: missing 33:26400 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::checkObjectRange */
/* RECON: missing 33:26628 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::executeObjectMethod */
/* RECON: missing 33:26647 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::~ConsoleClass49 */
/* RECON: missing 33:26758 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::setArgFromString */
/* RECON: missing 33:26814 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::isObjectActive */
/* RECON: missing 33:27040 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::setArgFromString */
/* RECON: missing 33:27197 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::~ConsoleClass97 */
/* RECON: missing 33:27672 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::executeObjectMethod */
/* RECON: missing 33:27735 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::isObjectActive */
/* RECON: missing 33:27803 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::objectHasRange */
/* RECON: missing 33:27923 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::getObjectRange */
/* RECON: missing 33:28139 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::~ConsoleClass53 */
/* RECON: missing 33:28256 dice::hfe::world::ClassFactory */
/* RECON: missing 33:28455 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::~ConsoleClass85 */
/* RECON: missing 33:28584 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::getObjectRange */
/* RECON: missing 33:28761 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::setArgFromString */
/* RECON: missing 33:28798 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::~ConsoleClass95 */
/* RECON: missing 33:28892 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::objectHasRange */
/* RECON: missing 33:29065 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::~ConsoleClass74 */
/* RECON: missing 33:29088 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::executeObjectMethod */
/* RECON: missing 33:29168 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::isObjectActive */
/* RECON: missing 33:29205 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::getObjectRangeAsString */
/* RECON: missing 33:29232 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::getReturnValueAsString */
/* RECON: missing 33:29389 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::getReturnValueAsString */
/* RECON: missing 33:29531 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::objectHasRange */
/* RECON: missing 33:29588 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::objectHasRange */
/* RECON: missing 33:29593 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::~ConsoleClass50 */
/* RECON: missing 33:29632 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::getObjectRange */
/* RECON: missing 33:29659 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::getReturnValueAsString */
/* RECON: missing 33:29853 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::setArgFromString */
/* RECON: missing 33:29854 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::setArgFromString */
/* RECON: missing 33:30031 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::executeObjectMethod */
/* RECON: missing 33:30039 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::~ConsoleClass98 */
/* RECON: missing 33:30153 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::isObjectActive */
/* RECON: missing 33:30247 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::getReturnValueAsString */
/* RECON: missing 33:30359 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::isObjectActive */
/* RECON: missing 33:30467 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::getObjectRange */
/* RECON: missing 33:30484 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::setArgFromString */
/* RECON: missing 33:30603 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::objectHasRange */
/* RECON: missing 33:30644 dice::hfe::world::ClassFactory */
/* RECON: missing 33:30802 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::checkObjectRange */
/* RECON: missing 33:30804 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::getReturnValueAsString */
/* RECON: missing 33:30938 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::getReturnValueAsString */
/* RECON: missing 33:31022 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::objectHasRange */
/* RECON: missing 33:31023 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::isObjectActive */
/* RECON: missing 33:31094 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::getObjectRangeAsString */
/* RECON: missing 33:31139 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::executeObjectMethod */
/* RECON: missing 33:31219 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::objectHasRange */
/* RECON: missing 33:31284 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::getReturnValueAsString */
/* RECON: missing 33:31391 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::isObjectActive */
/* RECON: missing 33:31406 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::getReturnValueAsString */
/* RECON: missing 33:31440 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::executeObjectMethod */
/* RECON: missing 33:31463 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::~ConsoleClass48 */
/* RECON: missing 33:31530 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::setArgFromString */
/* RECON: missing 33:32178 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::~ConsoleClass79 */
/* RECON: missing 33:32281 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::objectHasRange */
/* RECON: missing 33:32340 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::checkObjectRange */
/* RECON: missing 33:32367 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::getReturnValueAsString */
/* RECON: missing 33:32572 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::checkObjectRange */
/* RECON: missing 33:32637 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::~ConsoleClass54 */
/* RECON: missing 33:32737 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::getObjectRange */
/* RECON: missing 33:32784 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:32951 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::getObjectRangeAsString */
/* RECON: missing 33:33083 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::isObjectActive */
/* RECON: missing 33:33232 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::objectHasRange */
/* RECON: missing 33:33358 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::objectHasRange */
/* RECON: missing 33:33390 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::getReturnValueAsString */
/* RECON: missing 33:33417 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::executeObjectMethod */
/* RECON: missing 33:33462 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::objectHasRange */
/* RECON: missing 33:33643 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::~ConsoleClass53 */
/* RECON: missing 33:33774 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::getObjectRange */
/* RECON: missing 33:33982 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::setArgFromString */
/* RECON: missing 33:33991 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::getReturnValueAsString */
/* RECON: missing 33:34028 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::executeObjectMethod */
/* RECON: missing 33:34121 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::executeObjectMethod */
/* RECON: missing 33:34243 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::setArgFromString */
/* RECON: missing 33:34314 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::isObjectActive */
/* RECON: missing 33:34356 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::getReturnValueAsString */
/* RECON: missing 33:34382 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::checkObjectRange */
/* RECON: missing 33:34383 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::checkObjectRange */
/* RECON: missing 33:34419 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::getReturnValueAsString */
/* RECON: missing 33:34470 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::getObjectRangeAsString */
/* RECON: missing 33:34474 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::checkObjectRange */
/* RECON: missing 33:34517 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::setArgFromString */
/* RECON: missing 33:34705 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::getObjectRange */
/* RECON: missing 33:34788 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::~ConsoleClass85 */
/* RECON: missing 33:34820 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::isObjectActive */
/* RECON: missing 33:35077 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::~ConsoleClass84 */
/* RECON: missing 33:35488 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::executeObjectMethod */
/* RECON: missing 33:35608 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::getObjectRangeAsString */
/* RECON: missing 33:35738 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::getReturnValueAsString */
/* RECON: missing 33:35878 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::setArgFromString */
/* RECON: missing 33:35980 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::checkObjectRange */
/* RECON: missing 33:36051 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::objectHasRange */
/* RECON: missing 33:36338 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::~ConsoleClass55 */
/* RECON: missing 33:36339 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:36762 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::checkObjectRange */
/* RECON: missing 33:36930 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::getObjectRange */
/* RECON: missing 33:37003 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::~ConsoleClass52 */
/* RECON: missing 33:37077 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::executeObjectMethod */
/* RECON: missing 33:37411 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::setArgFromString */
/* RECON: missing 33:37538 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::getReturnValueAsString */
/* RECON: missing 33:37599 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::getReturnValueAsString */
/* RECON: missing 33:37889 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::executeObjectMethod */
/* RECON: missing 33:37923 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::~ConsoleClass82 */
/* RECON: missing 33:38032 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::getObjectRange */
/* RECON: missing 33:38041 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::getObjectRange */
/* RECON: missing 33:38050 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::isObjectActive */
/* RECON: missing 33:38055 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::getObjectRangeAsString */
/* RECON: missing 33:38126 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::setArgFromString */
/* RECON: missing 33:38322 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:38790 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::getObjectRange */
/* RECON: missing 33:38865 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::executeObjectMethod */
/* RECON: missing 33:38866 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::executeObjectMethod */
/* RECON: missing 33:38930 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::setArgFromString */
/* RECON: missing 33:38948 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::checkObjectRange */
/* RECON: missing 33:39006 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:39033 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::~ConsoleClass83 */
/* RECON: missing 33:39137 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::~ConsoleClass97 */
/* RECON: missing 33:39303 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::~ConsoleClass98 */
/* RECON: missing 33:39399 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::getObjectRangeAsString */
/* RECON: missing 33:39436 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::objectHasRange */
/* RECON: missing 33:39485 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::getObjectRangeAsString */
/* RECON: missing 33:39557 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:40004 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::~ConsoleClass75 */
/* RECON: missing 33:40049 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::isObjectActive */
/* RECON: missing 33:40474 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::~ConsoleClass77 */
/* RECON: missing 33:40777 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::objectHasRange */
/* RECON: missing 33:41073 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::objectHasRange */
/* RECON: missing 33:41110 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::getObjectRangeAsString */
/* RECON: missing 33:41282 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::getObjectRangeAsString */
/* RECON: missing 33:41331 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::checkObjectRange */
/* RECON: missing 33:41551 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::getObjectRangeAsString */
/* RECON: missing 33:41808 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::objectHasRange */
/* RECON: missing 33:41913 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::objectHasRange */
/* RECON: missing 33:42065 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::~ConsoleClass62 */
/* RECON: missing 33:42288 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::getObjectRange */
/* RECON: missing 33:42352 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::executeObjectMethod */
/* RECON: missing 33:42400 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::executeObjectMethod */
/* RECON: missing 33:42406 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::setArgFromString */
/* RECON: missing 33:42505 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::objectHasRange */
/* RECON: missing 33:42936 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::objectHasRange */
/* RECON: missing 33:43045 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::checkObjectRange */
/* RECON: missing 33:43240 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::setArgFromString */
/* RECON: missing 33:43258 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::isObjectActive */
/* RECON: missing 33:43343 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::getReturnValueAsString */
/* RECON: missing 33:43369 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::isObjectActive */
/* RECON: missing 33:43604 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::getObjectRange */
/* RECON: missing 33:43804 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::~ConsoleClass76 */
/* RECON: missing 33:43817 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::setArgFromString */
/* RECON: missing 33:44103 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::objectHasRange */
/* RECON: missing 33:44462 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:44683 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::checkObjectRange */
/* RECON: missing 33:44793 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::objectHasRange */
/* RECON: missing 33:44831 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::getObjectRangeAsString */
/* RECON: missing 33:44892 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::~ConsoleClass83 */
/* RECON: missing 33:44926 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::getObjectRangeAsString */
/* RECON: missing 33:45243 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::~ConsoleClass88 */
/* RECON: missing 33:45524 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::getObjectRange */
/* RECON: missing 33:45602 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::getObjectRange */
/* RECON: missing 33:45679 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::isObjectActive */
/* RECON: missing 33:45715 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::isObjectActive */
/* RECON: missing 33:45839 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::isObjectActive */
/* RECON: missing 33:45841 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::objectHasRange */
/* RECON: missing 33:45845 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::isObjectActive */
/* RECON: missing 33:45914 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::isObjectActive */
/* RECON: missing 33:45983 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::getObjectRange */
/* RECON: missing 33:45985 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::setArgFromString */
/* RECON: missing 33:46062 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::isObjectActive */
/* RECON: missing 33:46465 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::objectHasRange */
/* RECON: missing 33:46526 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::getObjectRange */
/* RECON: missing 33:46549 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::checkObjectRange */
/* RECON: missing 33:46583 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::isObjectActive */
/* RECON: missing 33:46710 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::getObjectRangeAsString */
/* RECON: missing 33:46796 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::executeObjectMethod */
/* RECON: missing 33:46824 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::checkObjectRange */
/* RECON: missing 33:47097 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::~ConsoleClass57 */
/* RECON: missing 33:47098 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:47179 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::getReturnValueAsString */
/* RECON: missing 33:47528 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::setArgFromString */
/* RECON: missing 33:47667 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::getReturnValueAsString */
/* RECON: missing 33:47721 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::getObjectRangeAsString */
/* RECON: missing 33:47773 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::getObjectRangeAsString */
/* RECON: missing 33:47877 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::executeObjectMethod */
/* RECON: missing 33:47921 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::checkObjectRange */
/* RECON: missing 33:48050 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::setArgFromString */
/* RECON: missing 33:48397 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::executeObjectMethod */
/* RECON: missing 33:48398 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::executeObjectMethod */
/* RECON: missing 33:48495 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::~ConsoleClass79 */
/* RECON: missing 33:48615 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::~ConsoleClass58 */
/* RECON: missing 33:48665 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::~ConsoleClass48 */
/* RECON: missing 33:48711 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::isObjectActive */
/* RECON: missing 33:48762 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::getObjectRange */
/* RECON: missing 33:48797 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::objectHasRange */
/* RECON: missing 33:48927 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::~ConsoleClass80 */
/* RECON: missing 33:49041 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::objectHasRange */
/* RECON: missing 33:49082 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::getObjectRangeAsString */
/* RECON: missing 33:49270 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::isObjectActive */
/* RECON: missing 33:49393 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::getObjectRangeAsString */
/* RECON: missing 33:49397 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::getObjectRangeAsString */
/* RECON: missing 33:49471 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::setArgFromString */
/* RECON: missing 33:49656 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::~ConsoleClass55 */
/* RECON: missing 33:49657 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:49710 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::checkObjectRange */
/* RECON: missing 33:50028 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::getObjectRange */
/* RECON: missing 33:50050 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::~ConsoleClass77 */
/* RECON: missing 33:50195 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::checkObjectRange */
/* RECON: missing 33:50353 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::~ConsoleClass81 */
/* RECON: missing 33:50392 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::setArgFromString */
/* RECON: missing 33:50423 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::setArgFromString */
/* RECON: missing 33:50468 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass79::getObjectRange */
/* RECON: missing 33:50729 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::executeObjectMethod */
/* RECON: missing 33:50751 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::~ConsoleClass56 */
/* RECON: missing 33:50752 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::~ConsoleClass91 */
/* RECON: missing 33:50789 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::getReturnValueAsString */
/* RECON: missing 33:50870 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::setArgFromString */
/* RECON: missing 33:51227 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::~ConsoleClass63 */
/* RECON: missing 33:51239 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::executeObjectMethod */
/* RECON: missing 33:51240 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::executeObjectMethod */
/* RECON: missing 33:51574 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::checkObjectRange */
/* RECON: missing 33:51798 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:51851 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::getReturnValueAsString */
/* RECON: missing 33:51888 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::isObjectActive */
/* RECON: missing 33:52127 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::executeObjectMethod */
/* RECON: missing 33:52196 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::setArgFromString */
/* RECON: missing 33:52197 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::setArgFromString */
/* RECON: missing 33:52785 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::getObjectRange */
/* RECON: missing 33:53035 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::getObjectRangeAsString */
/* RECON: missing 33:53072 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::getReturnValueAsString */
/* RECON: missing 33:53140 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::objectHasRange */
/* RECON: missing 33:53368 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:53681 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::objectHasRange */
/* RECON: missing 33:53717 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::executeObjectMethod */
/* RECON: missing 33:53729 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:53954 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::setArgFromString */
/* RECON: missing 33:54126 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::getObjectRange */
/* RECON: missing 33:54204 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::isObjectActive */
/* RECON: missing 33:54209 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass84::executeObjectMethod */
/* RECON: missing 33:54260 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::objectHasRange */
/* RECON: missing 33:54546 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::~ConsoleClass82 */
/* RECON: missing 33:54818 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::checkObjectRange */
/* RECON: missing 33:54819 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::checkObjectRange */
/* RECON: missing 33:55266 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::getReturnValueAsString */
/* RECON: missing 33:55553 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::isObjectActive */
/* RECON: missing 33:55565 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::getObjectRangeAsString */
/* RECON: missing 33:55589 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::setArgFromString */
/* RECON: missing 33:55645 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::getObjectRangeAsString */
/* RECON: missing 33:55683 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::isObjectActive */
/* RECON: missing 33:55888 dice::hfe::world::GameLogicCompModule::queryInterface */
/* RECON: missing 33:56034 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass85::executeObjectMethod */
/* RECON: missing 33:56113 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::getReturnValueAsString */
/* RECON: missing 33:56395 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::getReturnValueAsString */
/* RECON: missing 33:56411 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::getObjectRange */
/* RECON: missing 33:56657 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::checkObjectRange */
/* RECON: missing 33:56698 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::getObjectRangeAsString */
/* RECON: missing 33:56949 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::executeObjectMethod */
/* RECON: missing 33:57040 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::~ConsoleClass66 */
/* RECON: missing 33:57149 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::isObjectActive */
/* RECON: missing 33:57295 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::objectHasRange */
/* RECON: missing 33:57322 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::executeObjectMethod */
/* RECON: missing 33:57617 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::getReturnValueAsString */
/* RECON: missing 33:57836 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::getObjectRange */
/* RECON: missing 33:57855 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::checkObjectRange */
/* RECON: missing 33:58025 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::getObjectRangeAsString */
/* RECON: missing 33:58065 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::getObjectRangeAsString */
/* RECON: missing 33:58308 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::checkObjectRange */
/* RECON: missing 33:58349 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::objectHasRange */
/* RECON: missing 33:58516 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::isObjectActive */
/* RECON: missing 33:58614 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::checkObjectRange */
/* RECON: missing 33:58877 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::getObjectRange */
/* RECON: missing 33:58940 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::checkObjectRange */
/* RECON: missing 33:59061 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::getReturnValueAsString */
/* RECON: missing 33:59083 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::isObjectActive */
/* RECON: missing 33:59236 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::setArgFromString */
/* RECON: missing 33:59249 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::objectHasRange */
/* RECON: missing 33:59279 dice::hfe::world::ClassFactory */
/* RECON: missing 33:59319 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::isObjectActive */
/* RECON: missing 33:59406 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::getObjectRangeAsString */
/* RECON: missing 33:59438 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:59574 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::getObjectRange */
/* RECON: missing 33:59582 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::checkObjectRange */
/* RECON: missing 33:59592 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::objectHasRange */
/* RECON: missing 33:59630 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::getObjectRange */
/* RECON: missing 33:59732 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::~ConsoleClass67 */
/* RECON: missing 33:59734 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::setArgFromString */
/* RECON: missing 33:59761 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::isObjectActive */
/* RECON: missing 33:60036 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::isObjectActive */
/* RECON: missing 33:60037 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::isObjectActive */
/* RECON: missing 33:60139 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::getObjectRangeAsString */
/* RECON: missing 33:60146 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::checkObjectRange */
/* RECON: missing 33:60497 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::~ConsoleClass56 */
/* RECON: missing 33:60498 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::~ConsoleClass91 */
/* RECON: missing 33:60632 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::isObjectActive */
/* RECON: missing 33:60917 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::setArgFromString */
/* RECON: missing 33:61076 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::setArgFromString */
/* RECON: missing 33:61303 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::getObjectRange */
/* RECON: missing 33:61361 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass82::objectHasRange */
/* RECON: missing 33:61506 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::isObjectActive */
/* RECON: missing 33:61590 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass75::getObjectRangeAsString */
/* RECON: missing 33:61611 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::getObjectRange */
/* RECON: missing 33:61824 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::~ConsoleClass88 */
/* RECON: missing 33:61831 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass88::getObjectRange */
/* RECON: missing 33:62380 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass67::~ConsoleClass67 */
/* RECON: missing 33:62487 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass63::executeObjectMethod */
/* RECON: missing 33:62538 dice::hfe::world::GameLogicCompModule::addRef */
/* RECON: missing 33:62776 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass76::checkObjectRange */
/* RECON: missing 33:62840 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass66::~ConsoleClass66 */
/* RECON: missing 33:62898 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::getReturnValueAsString */
/* RECON: missing 33:62918 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::getReturnValueAsString */
/* RECON: missing 33:62986 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass77::executeObjectMethod */
/* RECON: missing 33:63178 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::checkObjectRange */
/* RECON: missing 33:63250 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::getReturnValueAsString */
/* RECON: missing 33:63286 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::setArgFromString */
/* RECON: missing 33:63346 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::getReturnValueAsString */
/* RECON: missing 33:63398 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass52::~ConsoleClass52 */
/* RECON: missing 33:63448 dice::hfe::world::GameLogicCompModule::release */
/* RECON: missing 33:63453 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::setArgFromString */
/* RECON: missing 33:63454 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::setArgFromString */
/* RECON: missing 33:63585 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::getReturnValueAsString */
/* RECON: missing 33:63683 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::~ConsoleClass86 */
/* RECON: missing 33:63769 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:63846 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::checkObjectRange */
/* RECON: missing 33:63945 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::setArgFromString */
/* RECON: missing 33:63997 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::getObjectRange */
/* RECON: missing 33:64032 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass62::getObjectRangeAsString */
/* RECON: missing 33:64126 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::getObjectRangeAsString */
/* RECON: missing 33:64162 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass73::isObjectActive */
/* RECON: missing 33:64224 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::getObjectRangeAsString */
/* RECON: missing 33:64330 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::isObjectActive */
/* RECON: missing 33:64547 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::getObjectRange */
/* RECON: missing 33:64897 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass81::setArgFromString */
/* RECON: missing 33:64900 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass86::getReturnValueAsString */
/* RECON: missing 33:65069 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass64::~ConsoleClass64 */
/* RECON: missing 33:65147 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::objectHasRange */
/* RECON: missing 33:65153 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass53::isObjectActive */
/* RECON: missing 33:65773 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass87::~ConsoleClass87 */
/* RECON: missing 33:65861 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass58::setArgFromString */
/* RECON: missing 33:66002 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass65::~ConsoleClass65 */
/* RECON: missing 33:66035 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass98::getObjectRangeAsString */
/* RECON: missing 33:66226 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::getReturnValueAsString */
/* RECON: missing 33:66264 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::~ConsoleClass54 */
/* RECON: missing 33:66360 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:66363 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::~ConsoleClass49 */
/* RECON: missing 33:66400 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::objectHasRange */
/* RECON: missing 33:66452 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::executeObjectMethod */
/* RECON: missing 33:66465 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::checkObjectRange */
/* RECON: missing 33:66767 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass74::executeObjectMethod */
/* RECON: missing 33:66923 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass55::getObjectRange */
/* RECON: missing 33:67014 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass97::getObjectRangeAsString */
/* RECON: missing 33:67015 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass49::getObjectRangeAsString */
/* RECON: missing 33:67051 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:67118 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::objectHasRange */
/* RECON: missing 33:67135 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::getObjectRange */
/* RECON: missing 33:67263 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::checkObjectRange */
/* RECON: missing 33:67363 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass83::getReturnValueAsString */
/* RECON: missing 33:67523 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::checkObjectRange */
/* RECON: missing 33:67544 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::getReturnValueAsString */
/* RECON: missing 33:67568 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass95::getObjectRangeAsString */
/* RECON: missing 33:67647 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass59::getReturnValueAsString */
/* RECON: missing 33:67656 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::isObjectActive */
/* RECON: missing 33:67814 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass56::objectHasRange */
/* RECON: missing 33:67923 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass50::executeObjectMethod */
/* RECON: missing 33:67940 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::checkObjectRange */
/* RECON: missing 33:67946 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass48::objectHasRange */
/* RECON: missing 33:67955 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::getReturnValueAsString */
/* RECON: missing 33:68057 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::getObjectRange */
/* RECON: missing 33:68368 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass70::~ConsoleClass70 */
