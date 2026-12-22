#line 1 "Game/GameLogic/MaterialSystem/ModuleMaterialSystem.cpp"
 
 
 
 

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

inline MaterialManager* materials() { return static_cast<MaterialManager*>(materialManager); }

 
 
inline Material* activeMaterial() { return materials()->getMaterialPtr(); }           
inline IMMCell*  currentCellCreate() { return materials()->getCreateCell(); }          
inline IMMCell*  currentCell() { return materials()->getCell(); }                      

void mmCreateCell(unsigned int a, unsigned int b)
{
    materials()->getCreateCell(a, b);                                                  
}
void mmAttMaterial(unsigned int id)
{
    materials()->setAttMaterial(id);                                                   
}
void mmDefMaterial(unsigned int id)
{
    materials()->setDefMaterial(id);                                                   
}
void mmSetEffectTemplate(unsigned int index, IObjectTemplate_ptrproxy t)
{
    currentCell()->setEffectTemplate(static_cast<int>(index), const_cast<IObjectTemplate*>(t.ptr));    
}
void mmSetDecalTemplate(unsigned int index, IObjectTemplate_ptrproxy t)
{
    currentCell()->setDecalTemplate(static_cast<int>(index), const_cast<IObjectTemplate*>(t.ptr));     
}
void mmSetSoundTemplate(unsigned int index, IObjectTemplate_ptrproxy t)
{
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
{
    return consoleBindingList(kMaterialSystemConsoleTag);
}

}  
}  
}  
