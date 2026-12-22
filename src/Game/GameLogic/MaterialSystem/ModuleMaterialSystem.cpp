/* RECON: partial 33:6053 */ #line 1 "Game/GameLogic/MaterialSystem/ModuleMaterialSystem.cpp"
 
 
 
 

#include "../../../Core/ConsoleObjectMacro.h"
#include "../../../Core/IBase.h"
#include "../../../Scene/Object/ObjectTemplateUtil.h"      
#include "../../../Physics/MaterialManager.h"
#include "../../../Physics/MMCell.h"
#include "../../../Physics/Material.h"
#include <string>

namespace dice {
namespace hfe {

namespace world { extern IBase* materialManager; }        

namespace world {

namespace {
const char* const kMaterialSystemConsoleTag = "world.materialSystem";    

inline MaterialManager* materials() /* RECON: unverified */ { return static_cast<MaterialManager*>(materialManager); }

 
 
inline Material* activeMaterial() /* RECON: unverified */ { return materials()->getMaterialPtr(); }           
inline IMMCell*  currentCellCreate() /* RECON: unverified */ { return materials()->getCreateCell(); }          
inline IMMCell*  currentCell() /* RECON: unverified */ { return materials()->getCell(); }                      

void mmCreateCell(unsigned int a, unsigned int b)
/* RECON: unverified */ {
    materials()->getCreateCell(a, b);                                                  
}
void mmAttMaterial(unsigned int id)
/* RECON: unverified */ {
    materials()->setAttMaterial(id);                                                   
}
void mmDefMaterial(unsigned int id)
/* RECON: unverified */ {
    materials()->setDefMaterial(id);                                                   
}
void mmSetEffectTemplate(unsigned int index, IObjectTemplate_ptrproxy t)
/* RECON: unverified */ {
    currentCell()->setEffectTemplate(static_cast<int>(index), const_cast<IObjectTemplate*>(t.ptr));    
}
void mmSetDecalTemplate(unsigned int index, IObjectTemplate_ptrproxy t)
/* RECON: unverified */ {
    currentCell()->setDecalTemplate(static_cast<int>(index), const_cast<IObjectTemplate*>(t.ptr));     
}
void mmSetSoundTemplate(unsigned int index, IObjectTemplate_ptrproxy t)
/* RECON: unverified */ {
    currentCell()->setSoundTemplate(static_cast<int>(index), const_cast<IObjectTemplate*>(t.ptr));     
}
}  

 
BF2_CONSOLE_OBJECT("Material", 2, 0)
BF2_CONSOLE_PROPERTY(active,                      unsigned int, materials(),      setAttMaterial,                 getAttMaterial,                 kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(name,                        std::string,  activeMaterial(), setName,                        getName,                        kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(type,                        int,          activeMaterial(), setType,                        getType,                        kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(friction,                    float,        activeMaterial(), setFriction,                    getFriction,                    kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(elasticity,                  float,        activeMaterial(), setElasticity,                  getElasticity,                  kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(resistance,                  float,        activeMaterial(), setResistance,                  getResistance,                  kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(projectileCollisionHardness, float,        activeMaterial(), setProjectileCollisionHardness, getProjectileCollisionHardness, kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(damageLoss,                  float,        activeMaterial(), setDamageLoss,                  getDamageLoss,                  kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(minDamageLoss,               float,        activeMaterial(), setMinDamageLoss,               getMinDamageLoss,               kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(maxDamageLoss,               float,        activeMaterial(), setMaxDamageLoss,               getMaxDamageLoss,               kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(penetrationDeviation,        float,        activeMaterial(), setPenetrationDeviation,        getPenetrationDeviation,        kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(overrideNeverPenetrate,      bool,         activeMaterial(), setOverrideNeverPenetrate,      getOverrideNeverPenetrate,      kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(hasWaterPhysics,             bool,         activeMaterial(), setHasWaterPhysics,             getHasWaterPhysics,             kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(isBarbwire,                  bool,         activeMaterial(), setIsBarbwire,                  getIsBarbwire,                  kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(isOneSided,                  bool,         activeMaterial(), setIsOneSided,                  getIsOneSided,                  kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(isSeeThrough,                bool,         activeMaterial(), setIsSeeThrough,                getIsSeeThrough,                kMaterialSystemConsoleTag)    

 
BF2_CONSOLE_OBJECT("MaterialManager", 2, 0)
 
 
BF2_CONSOLE_METHOD_1_ACTIVE(attMaterial,       mmAttMaterial,       materials() != 0,   unsigned int,                           kMaterialSystemConsoleTag)    
BF2_CONSOLE_METHOD_1_ACTIVE(defMaterial,       mmDefMaterial,       materials() != 0,   unsigned int,                           kMaterialSystemConsoleTag)    
BF2_CONSOLE_METHOD_2_ACTIVE(createCell,        mmCreateCell,        materials() != 0,   unsigned int, unsigned int,             kMaterialSystemConsoleTag)    
BF2_CONSOLE_PROPERTY(damageMod,                float, currentCellCreate(), setDamageMod, getDamageMod,                           kMaterialSystemConsoleTag)    
BF2_CONSOLE_METHOD_2_ACTIVE(setDecalTemplate,  mmSetDecalTemplate,  currentCell() != 0, unsigned int, IObjectTemplate_ptrproxy, kMaterialSystemConsoleTag)    
BF2_CONSOLE_METHOD_2_ACTIVE(setEffectTemplate, mmSetEffectTemplate, currentCell() != 0, unsigned int, IObjectTemplate_ptrproxy, kMaterialSystemConsoleTag)    
BF2_CONSOLE_METHOD_2_ACTIVE(setSoundTemplate,  mmSetSoundTemplate,  currentCell() != 0, unsigned int, IObjectTemplate_ptrproxy, kMaterialSystemConsoleTag)    

 
 
 
ConsoleObjectList& materialSystemConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kMaterialSystemConsoleTag);
}

}  
}  
}  
/* RECON: missing 33:10735 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::getObjectRangeAsString */
/* RECON: missing 33:10866 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::~ConsoleClass26 */
/* RECON: missing 33:11041 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::getObjectRangeAsString */
/* RECON: missing 33:11268 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::executeObjectMethod */
/* RECON: missing 33:11546 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::executeObjectMethod */
/* RECON: missing 33:11990 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::getObjectRangeAsString */
/* RECON: missing 33:12075 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::checkObjectRange */
/* RECON: missing 33:12400 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::setArgFromString */
/* RECON: missing 33:12803 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:12906 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::getObjectRangeAsString */
/* RECON: missing 33:13201 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::getObjectRange */
/* RECON: missing 33:13281 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::getReturnValueAsString */
/* RECON: missing 33:14013 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::checkObjectRange */
/* RECON: missing 33:14162 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::getReturnValueAsString */
/* RECON: missing 33:14486 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::getObjectRange */
/* RECON: missing 33:14782 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::setArgFromString */
/* RECON: missing 33:14930 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::getObjectRange */
/* RECON: missing 33:14942 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::checkObjectRange */
/* RECON: missing 33:15095 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::getObjectRangeAsString */
/* RECON: missing 33:15208 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::getReturnValueAsString */
/* RECON: missing 33:15290 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::setArgFromString */
/* RECON: missing 33:15566 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::getReturnValueAsString */
/* RECON: missing 33:15609 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:15619 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::objectHasRange */
/* RECON: missing 33:15626 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::executeObjectMethod */
/* RECON: missing 33:15740 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::objectHasRange */
/* RECON: missing 33:15924 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::~ConsoleClass41 */
/* RECON: missing 33:16182 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::getObjectRange */
/* RECON: missing 33:16216 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::getObjectRangeAsString */
/* RECON: missing 33:16501 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::getObjectRangeAsString */
/* RECON: missing 33:17096 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::objectHasRange */
/* RECON: missing 33:17665 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::objectHasRange */
/* RECON: missing 33:17837 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:17968 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::getReturnValueAsString */
/* RECON: missing 33:18469 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::getReturnValueAsString */
/* RECON: missing 33:18798 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::isObjectActive */
/* RECON: missing 33:18935 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::getObjectRange */
/* RECON: missing 33:19225 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::~ConsoleClass38 */
/* RECON: missing 33:19257 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::isObjectActive */
/* RECON: missing 33:19264 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::executeObjectMethod */
/* RECON: missing 33:19346 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::getObjectRangeAsString */
/* RECON: missing 33:19597 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::getObjectRange */
/* RECON: missing 33:19654 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::executeObjectMethod */
/* RECON: missing 33:20629 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::setArgFromString */
/* RECON: missing 33:21089 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::objectHasRange */
/* RECON: missing 33:21116 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::checkObjectRange */
/* RECON: missing 33:21675 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::~ConsoleClass61 */
/* RECON: missing 33:21834 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::~ConsoleClass55 */
/* RECON: missing 33:22240 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::setArgFromString */
/* RECON: missing 33:22717 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::getObjectRange */
/* RECON: missing 33:22841 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::~ConsoleClass37 */
/* RECON: missing 33:23070 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::setArgFromString */
/* RECON: missing 33:23536 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::executeObjectMethod */
/* RECON: missing 33:23597 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::objectHasRange */
/* RECON: missing 33:23792 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::getObjectRange */
/* RECON: missing 33:24004 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::~ConsoleClass35 */
/* RECON: missing 33:24206 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:24984 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::getObjectRangeAsString */
/* RECON: missing 33:24998 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::isObjectActive */
/* RECON: missing 33:26233 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::getReturnValueAsString */
/* RECON: missing 33:26326 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::objectHasRange */
/* RECON: missing 33:26374 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::~ConsoleClass40 */
/* RECON: missing 33:26637 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::~ConsoleClass55 */
/* RECON: missing 33:26761 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::~ConsoleClass32 */
/* RECON: missing 33:26960 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::checkObjectRange */
/* RECON: missing 33:26995 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::getReturnValueAsString */
/* RECON: missing 33:27677 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::getObjectRange */
/* RECON: missing 33:27783 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::~ConsoleClass38 */
/* RECON: missing 33:28875 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::checkObjectRange */
/* RECON: missing 33:29125 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::checkObjectRange */
/* RECON: missing 33:29266 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::checkObjectRange */
/* RECON: missing 33:29746 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::getObjectRange */
/* RECON: missing 33:30023 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::checkObjectRange */
/* RECON: missing 33:30147 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::checkObjectRange */
/* RECON: missing 33:30660 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::setArgFromString */
/* RECON: missing 33:31088 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::getObjectRangeAsString */
/* RECON: missing 33:31123 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::executeObjectMethod */
/* RECON: missing 33:31184 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::objectHasRange */
/* RECON: missing 33:31289 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::setArgFromString */
/* RECON: missing 33:31332 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::getObjectRange */
/* RECON: missing 33:31448 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::isObjectActive */
/* RECON: missing 33:31586 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::checkObjectRange */
/* RECON: missing 33:32121 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::~ConsoleClass50 */
/* RECON: missing 33:32187 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:32310 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::checkObjectRange */
/* RECON: missing 33:32523 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::getObjectRangeAsString */
/* RECON: missing 33:32841 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::setArgFromString */
/* RECON: missing 33:32943 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::objectHasRange */
/* RECON: missing 33:33442 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::isObjectActive */
/* RECON: missing 33:33717 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::checkObjectRange */
/* RECON: missing 33:33764 dice::hfe::world::MaterialManager::create */
/* RECON: missing 33:33912 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::getObjectRange */
/* RECON: missing 33:34739 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::objectHasRange */
/* RECON: missing 33:35148 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::~ConsoleClass53 */
/* RECON: missing 33:35381 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::objectHasRange */
/* RECON: missing 33:35582 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::executeObjectMethod */
/* RECON: missing 33:36012 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::objectHasRange */
/* RECON: missing 33:36034 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::getReturnValueAsString */
/* RECON: missing 33:36342 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::setArgFromString */
/* RECON: missing 33:36732 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::setArgFromString */
/* RECON: missing 33:36977 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::executeObjectMethod */
/* RECON: missing 33:37287 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::~ConsoleClass50 */
/* RECON: missing 33:38542 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::isObjectActive */
/* RECON: missing 33:39664 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::getReturnValueAsString */
/* RECON: missing 33:39707 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::setArgFromString */
/* RECON: missing 33:40119 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::getObjectRange */
/* RECON: missing 33:40276 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::~ConsoleClass43 */
/* RECON: missing 33:40619 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::setArgFromString */
/* RECON: missing 33:40859 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::getReturnValueAsString */
/* RECON: missing 33:40916 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::getObjectRangeAsString */
/* RECON: missing 33:41722 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::getObjectRangeAsString */
/* RECON: missing 33:41938 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::objectHasRange */
/* RECON: missing 33:42256 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::getObjectRangeAsString */
/* RECON: missing 33:43118 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::executeObjectMethod */
/* RECON: missing 33:43311 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::isObjectActive */
/* RECON: missing 33:43323 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::getReturnValueAsString */
/* RECON: missing 33:43602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::objectHasRange */
/* RECON: missing 33:43771 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::getObjectRange */
/* RECON: missing 33:43859 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::~ConsoleClass39 */
/* RECON: missing 33:43986 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::executeObjectMethod */
/* RECON: missing 33:44311 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::~ConsoleClass42 */
/* RECON: missing 33:44385 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:44489 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::getReturnValueAsString */
/* RECON: missing 33:44915 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::objectHasRange */
/* RECON: missing 33:45755 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::~ConsoleClass61 */
/* RECON: missing 33:46446 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::executeObjectMethod */
/* RECON: missing 33:46490 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::~ConsoleClass37 */
/* RECON: missing 33:46505 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::executeObjectMethod */
/* RECON: missing 33:46541 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::checkObjectRange */
/* RECON: missing 33:46593 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::isObjectActive */
/* RECON: missing 33:46682 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::getObjectRange */
/* RECON: missing 33:46751 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::checkObjectRange */
/* RECON: missing 33:46898 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::setArgFromString */
/* RECON: missing 33:46944 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::setArgFromString */
/* RECON: missing 33:47042 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::getObjectRange */
/* RECON: missing 33:47134 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::~ConsoleClass34 */
/* RECON: missing 33:47230 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::isObjectActive */
/* RECON: missing 33:47567 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::~ConsoleClass28 */
/* RECON: missing 33:48051 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::~ConsoleClass35 */
/* RECON: missing 33:48112 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::getObjectRange */
/* RECON: missing 33:48191 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::isObjectActive */
/* RECON: missing 33:48333 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::checkObjectRange */
/* RECON: missing 33:49086 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::~ConsoleClass42 */
/* RECON: missing 33:49165 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::isObjectActive */
/* RECON: missing 33:49250 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::checkObjectRange */
/* RECON: missing 33:49260 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::~ConsoleClass33 */
/* RECON: missing 33:50003 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::~ConsoleClass36 */
/* RECON: missing 33:50117 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::getReturnValueAsString */
/* RECON: missing 33:50773 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::getObjectRange */
/* RECON: missing 33:51162 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::objectHasRange */
/* RECON: missing 33:51182 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::~ConsoleClass36 */
/* RECON: missing 33:51386 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::objectHasRange */
/* RECON: missing 33:51509 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::getReturnValueAsString */
/* RECON: missing 33:51934 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::checkObjectRange */
/* RECON: missing 33:52019 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::setArgFromString */
/* RECON: missing 33:52814 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::getReturnValueAsString */
/* RECON: missing 33:52846 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::~ConsoleClass34 */
/* RECON: missing 33:53173 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::checkObjectRange */
/* RECON: missing 33:53339 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::getObjectRangeAsString */
/* RECON: missing 33:53685 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::isObjectActive */
/* RECON: missing 33:53728 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::isObjectActive */
/* RECON: missing 33:53916 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::objectHasRange */
/* RECON: missing 33:53972 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::~ConsoleClass32 */
/* RECON: missing 33:54131 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:54403 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::isObjectActive */
/* RECON: missing 33:54452 dice::hfe::world::BFMaterialSystemModule::getRef */
/* RECON: missing 33:54494 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::checkObjectRange */
/* RECON: missing 33:54574 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::~ConsoleClass28 */
/* RECON: missing 33:54679 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::getObjectRangeAsString */
/* RECON: missing 33:54905 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::getObjectRange */
/* RECON: missing 33:54985 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::executeObjectMethod */
/* RECON: missing 33:55110 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::getReturnValueAsString */
/* RECON: missing 33:55464 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::isObjectActive */
/* RECON: missing 33:55470 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::executeObjectMethod */
/* RECON: missing 33:55559 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::getObjectRangeAsString */
/* RECON: missing 33:55614 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::getReturnValueAsString */
/* RECON: missing 33:55854 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::getObjectRangeAsString */
/* RECON: missing 33:55963 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::setArgFromString */
/* RECON: missing 33:55971 dice::hfe::world::BFMaterialSystemModule::release */
/* RECON: missing 33:56052 dice::hfe::world::BFMaterialSystemModule::addRef */
/* RECON: missing 33:56132 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::checkObjectRange */
/* RECON: missing 33:56268 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::setArgFromString */
/* RECON: missing 33:56560 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::setArgFromString */
/* RECON: missing 33:56737 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::checkObjectRange */
/* RECON: missing 33:56845 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::getObjectRange */
/* RECON: missing 33:56898 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::getObjectRangeAsString */
/* RECON: missing 33:57733 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::~ConsoleClass33 */
/* RECON: missing 33:58069 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::getObjectRangeAsString */
/* RECON: missing 33:58075 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::setArgFromString */
/* RECON: missing 33:58510 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::getReturnValueAsString */
/* RECON: missing 33:58785 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::executeObjectMethod */
/* RECON: missing 33:58882 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::executeObjectMethod */
/* RECON: missing 33:58933 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::setArgFromString */
/* RECON: missing 33:58954 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::getReturnValueAsString */
/* RECON: missing 33:59602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:59617 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::objectHasRange */
/* RECON: missing 33:59681 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::setArgFromString */
/* RECON: missing 33:60160 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::isObjectActive */
/* RECON: missing 33:60327 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::objectHasRange */
/* RECON: missing 33:60682 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::setArgFromString */
/* RECON: missing 33:61458 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::~ConsoleClass53 */
/* RECON: missing 33:61467 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::getObjectRangeAsString */
/* RECON: missing 33:61562 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::isObjectActive */
/* RECON: missing 33:61610 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::executeObjectMethod */
/* RECON: missing 33:61706 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::~ConsoleClass41 */
/* RECON: missing 33:61736 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::getReturnValueAsString */
/* RECON: missing 33:61758 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::isObjectActive */
/* RECON: missing 33:61782 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::getObjectRangeAsString */
/* RECON: missing 33:61947 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::executeObjectMethod */
/* RECON: missing 33:62279 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::objectHasRange */
/* RECON: missing 33:62351 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::isObjectActive */
/* RECON: missing 33:62373 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::getObjectRange */
/* RECON: missing 33:62390 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::getObjectRange */
/* RECON: missing 33:62607 dice::hfe::world::BFMaterialSystemModule::queryInterface */
/* RECON: missing 33:62715 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::isObjectActive */
/* RECON: missing 33:63028 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::getObjectRange */
/* RECON: missing 33:63195 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::getObjectRangeAsString */
/* RECON: missing 33:63285 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::~ConsoleClass44 */
/* RECON: missing 33:63373 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::isObjectActive */
/* RECON: missing 33:63444 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::executeObjectMethod */
/* RECON: missing 33:63691 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::~ConsoleClass39 */
/* RECON: missing 33:63839 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::~ConsoleClass26 */
/* RECON: missing 33:63938 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::objectHasRange */
/* RECON: missing 33:64436 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::objectHasRange */
/* RECON: missing 33:64469 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::executeObjectMethod */
/* RECON: missing 33:65352 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::~ConsoleClass40 */
/* RECON: missing 33:65472 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::executeObjectMethod */
/* RECON: missing 33:65785 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::isObjectActive */
/* RECON: missing 33:66187 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::getReturnValueAsString */
/* RECON: missing 33:66350 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::executeObjectMethod */
/* RECON: missing 33:67079 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::getReturnValueAsString */
/* RECON: missing 33:67143 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::checkObjectRange */
/* RECON: missing 33:67409 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::isObjectActive */
/* RECON: missing 33:67468 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::~ConsoleClass44 */
/* RECON: missing 33:67702 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::~ConsoleClass43 */
