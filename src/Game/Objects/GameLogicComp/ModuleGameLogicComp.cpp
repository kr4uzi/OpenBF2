#line 1 "Game/Objects/GameLogicComp/ModuleGameLogicComp.cpp"
 
 
 
 
 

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
{
    return static_cast<ArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate));    
}
AbilityGLCompTemplate* activeAbility()
{
    return static_cast<AbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate));    
}
RadioGLCompTemplate* activeRadio()
{
    return static_cast<RadioGLCompTemplate*>(getActiveTemplateComponent(IID_IRadioGLCompTemplate));    
}

void armorAddArmorEffect(int state, const std::string& name, const Vec3& a, const Vec3& b)
{
    activeArmor()->addArmorEffect(state, name, a, b);                                            
}
void armorAddArmorEffectSpectacular(int state, const std::string& name, const Vec3& a, const Vec3& b)
{
    activeArmor()->addArmorEffectSpectacular(state, name, a, b);                                 
}
void armorAddWreckArmorEffect(int state, const std::string& name, const Vec3& a, const Vec3& b)
{
    activeArmor()->addWreckArmorEffect(state, name, a, b);                                       
}
}  

 
BF2_CONSOLE_OBJECT("ObjectTemplate", 2, 0)

    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
    
  
    
  
    
    
    
    

    
    
    

    
    
    
    

    
    
    
    
    

 
 
ConsoleObjectList& gameLogicCompConsoleObjects()
{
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
