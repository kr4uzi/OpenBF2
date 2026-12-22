/* RECON: partial 33:6000 */ #line 1 "Game/GameLogic/ScoreSystem/ModuleScoreSystem.cpp"
 
 
 
#include "../../../Core/ConsoleObjectMacro.h"
#include "ScoreManager.h"
#include <string>

namespace dice {
namespace hfe {
namespace world {

extern IBase* scoreManager;                               

namespace {

 
 
const char* const kScoreSystemConsoleTag = "world.scoreSystem";

 
 
inline ScoreManager* getScoreManager()
/* RECON: unverified */ {
    return reinterpret_cast<ScoreManager*>(scoreManager);
}

}  

BF2_CONSOLE_OBJECT("ScoreManager", 2, 0)                  

 
 
 
 
BF2_CONSOLE_PROPERTY(death,               int, getScoreManager(), setDeath,               getDeath,               kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(kill,                int, getScoreManager(), setKill,                getKill,                kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(ammo,                int, getScoreManager(), setAmmo,                getAmmo,                kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(assistKill,          int, getScoreManager(), setAssistKill,          getAssistKill,          kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(inDirectKill,        int, getScoreManager(), setInDirectKill,        getInDirectKill,        kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(TK,                  int, getScoreManager(), setTK,                  getTK,                  kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(heal,                int, getScoreManager(), setHeal,                getHeal,                kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(soldierRevive,       int, getScoreManager(), setSoldierRevive,       getSoldierRevive,       kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(repair,              int, getScoreManager(), setRepair,              getRepair,              kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(vehicleRevive,       int, getScoreManager(), setVehicleRevive,       getVehicleRevive,       kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(flagCapture,         int, getScoreManager(), setFlagCapture,         getFlagCapture,         kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(flagReturn,          int, getScoreManager(), setFlagReturn,          getFlagReturn,          kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(controlPointCapture, int, getScoreManager(), setControlPointCapture, getControlPointCapture, kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(objective,           int, getScoreManager(), setObjective,           getObjective,           kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(driverPassenger,     int, getScoreManager(), setDriverPassenger,     getDriverPassenger,     kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(teamDamage,          int, getScoreManager(), setTeamDamage,          getTeamDamage,          kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(teamVehicleDamage,   int, getScoreManager(), setTeamVehicleDamage,   getTeamVehicleDamage,   kScoreSystemConsoleTag)   

 
 
 
BF2_CONSOLE_PROPERTY(healScoreLimit,         float, getScoreManager(), setHealScoreLimit,         getHealScoreLimit,         kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(repairScoreLimit,       float, getScoreManager(), setRepairScoreLimit,       getRepairScoreLimit,       kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(ammoScoreLimit,         float, getScoreManager(), setAmmoScoreLimit,         getAmmoScoreLimit,         kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(teamDamageLimit,        float, getScoreManager(), setTeamDamageLimit,        getTeamDamageLimit,        kScoreSystemConsoleTag)   
BF2_CONSOLE_PROPERTY(teamVehicleDamageLimit, float, getScoreManager(), setTeamVehicleDamageLimit, getTeamVehicleDamageLimit, kScoreSystemConsoleTag)   

 
ConsoleObjectList& scoreSystemConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kScoreSystemConsoleTag);
}

}  
}  
}  
/* RECON: missing 33:10419 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::getReturnValueAsString */
/* RECON: missing 33:10475 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::getObjectRangeAsString */
/* RECON: missing 33:10476 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::setArgFromString */
/* RECON: missing 33:10483 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::~ConsoleClass32 */
/* RECON: missing 33:10494 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::executeObjectMethod */
/* RECON: missing 33:10695 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::executeObjectMethod */
/* RECON: missing 33:10729 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::isObjectActive */
/* RECON: missing 33:11687 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::objectHasRange */
/* RECON: missing 33:11859 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::getObjectRangeAsString */
/* RECON: missing 33:12092 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::getObjectRangeAsString */
/* RECON: missing 33:12136 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::getObjectRangeAsString */
/* RECON: missing 33:12422 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::checkObjectRange */
/* RECON: missing 33:12504 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::setArgFromString */
/* RECON: missing 33:12669 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::~ConsoleClass46 */
/* RECON: missing 33:12904 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::getObjectRange */
/* RECON: missing 33:12971 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::getObjectRangeAsString */
/* RECON: missing 33:13230 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::isObjectActive */
/* RECON: missing 33:13439 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::checkObjectRange */
/* RECON: missing 33:13519 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::getObjectRange */
/* RECON: missing 33:13644 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::getReturnValueAsString */
/* RECON: missing 33:14228 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::isObjectActive */
/* RECON: missing 33:14377 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::objectHasRange */
/* RECON: missing 33:14383 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::getReturnValueAsString */
/* RECON: missing 33:14394 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::getObjectRangeAsString */
/* RECON: missing 33:15020 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::setArgFromString */
/* RECON: missing 33:15160 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::getReturnValueAsString */
/* RECON: missing 33:15520 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::isObjectActive */
/* RECON: missing 33:15569 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::getObjectRange */
/* RECON: missing 33:16184 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::getObjectRangeAsString */
/* RECON: missing 33:16220 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::getReturnValueAsString */
/* RECON: missing 33:17578 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::~ConsoleClass47 */
/* RECON: missing 33:17736 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::checkObjectRange */
/* RECON: missing 33:18008 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::isObjectActive */
/* RECON: missing 33:18377 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::getObjectRangeAsString */
/* RECON: missing 33:18655 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::~ConsoleClass45 */
/* RECON: missing 33:18690 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::executeObjectMethod */
/* RECON: missing 33:19148 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::getReturnValueAsString */
/* RECON: missing 33:19231 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::checkObjectRange */
/* RECON: missing 33:19684 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::getReturnValueAsString */
/* RECON: missing 33:20566 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::objectHasRange */
/* RECON: missing 33:20602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::~ConsoleClass38 */
/* RECON: missing 33:21607 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::~ConsoleClass33 */
/* RECON: missing 33:22322 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::checkObjectRange */
/* RECON: missing 33:22425 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::checkObjectRange */
/* RECON: missing 33:22603 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::getObjectRange */
/* RECON: missing 33:22848 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::objectHasRange */
/* RECON: missing 33:23089 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::~ConsoleClass40 */
/* RECON: missing 33:23636 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::getReturnValueAsString */
/* RECON: missing 33:24522 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::objectHasRange */
/* RECON: missing 33:24530 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::objectHasRange */
/* RECON: missing 33:24583 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::~ConsoleClass39 */
/* RECON: missing 33:25183 dice::hfe::world::ScoreSystemModule::queryInterface */
/* RECON: missing 33:25256 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::executeObjectMethod */
/* RECON: missing 33:25360 dice::hfe::world::ScoreSystemModule::release */
/* RECON: missing 33:25422 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::~ConsoleClass35 */
/* RECON: missing 33:26306 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::isObjectActive */
/* RECON: missing 33:26550 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::executeObjectMethod */
/* RECON: missing 33:26551 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::getObjectRange */
/* RECON: missing 33:26602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::setArgFromString */
/* RECON: missing 33:26949 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::setArgFromString */
/* RECON: missing 33:26952 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::getReturnValueAsString */
/* RECON: missing 33:27095 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::isObjectActive */
/* RECON: missing 33:27160 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::setArgFromString */
/* RECON: missing 33:27537 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::objectHasRange */
/* RECON: missing 33:27662 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::setArgFromString */
/* RECON: missing 33:27690 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::getObjectRangeAsString */
/* RECON: missing 33:28007 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::executeObjectMethod */
/* RECON: missing 33:28095 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::checkObjectRange */
/* RECON: missing 33:28243 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::getObjectRangeAsString */
/* RECON: missing 33:28392 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::getReturnValueAsString */
/* RECON: missing 33:28488 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::executeObjectMethod */
/* RECON: missing 33:28593 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::isObjectActive */
/* RECON: missing 33:28711 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::~ConsoleClass29 */
/* RECON: missing 33:28884 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::getObjectRangeAsString */
/* RECON: missing 33:29180 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::getObjectRange */
/* RECON: missing 33:29613 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::~ConsoleClass28 */
/* RECON: missing 33:29730 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::getObjectRangeAsString */
/* RECON: missing 33:29852 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::~ConsoleClass36 */
/* RECON: missing 33:29924 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::getObjectRange */
/* RECON: missing 33:31135 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::getObjectRange */
/* RECON: missing 33:31345 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::~ConsoleClass29 */
/* RECON: missing 33:32040 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::~ConsoleClass30 */
/* RECON: missing 33:32104 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::~ConsoleClass39 */
/* RECON: missing 33:32551 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::isObjectActive */
/* RECON: missing 33:34096 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::getReturnValueAsString */
/* RECON: missing 33:34182 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::~ConsoleClass47 */
/* RECON: missing 33:34311 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:34475 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::executeObjectMethod */
/* RECON: missing 33:34975 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::getObjectRange */
/* RECON: missing 33:35191 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::checkObjectRange */
/* RECON: missing 33:35458 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::checkObjectRange */
/* RECON: missing 33:35832 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::getObjectRange */
/* RECON: missing 33:36180 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::setArgFromString */
/* RECON: missing 33:36242 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::getObjectRangeAsString */
/* RECON: missing 33:36269 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::getObjectRangeAsString */
/* RECON: missing 33:36445 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::objectHasRange */
/* RECON: missing 33:36487 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::executeObjectMethod */
/* RECON: missing 33:36637 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::executeObjectMethod */
/* RECON: missing 33:36677 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:36960 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::~ConsoleClass49 */
/* RECON: missing 33:37080 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::objectHasRange */
/* RECON: missing 33:37725 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::checkObjectRange */
/* RECON: missing 33:37739 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::objectHasRange */
/* RECON: missing 33:37986 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::~ConsoleClass26 */
/* RECON: missing 33:38036 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::~ConsoleClass28 */
/* RECON: missing 33:38168 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::executeObjectMethod */
/* RECON: missing 33:38175 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::~ConsoleClass48 */
/* RECON: missing 33:38546 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::executeObjectMethod */
/* RECON: missing 33:38665 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::~ConsoleClass31 */
/* RECON: missing 33:39153 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::objectHasRange */
/* RECON: missing 33:39241 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::setArgFromString */
/* RECON: missing 33:39468 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::objectHasRange */
/* RECON: missing 33:40002 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::getReturnValueAsString */
/* RECON: missing 33:40011 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::getReturnValueAsString */
/* RECON: missing 33:40042 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::isObjectActive */
/* RECON: missing 33:40563 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::setArgFromString */
/* RECON: missing 33:41049 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::getObjectRange */
/* RECON: missing 33:41070 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::getObjectRangeAsString */
/* RECON: missing 33:41125 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::~ConsoleClass32 */
/* RECON: missing 33:41592 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::getReturnValueAsString */
/* RECON: missing 33:41810 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::getObjectRange */
/* RECON: missing 33:41954 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::setArgFromString */
/* RECON: missing 33:42014 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::~ConsoleClass45 */
/* RECON: missing 33:42221 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::checkObjectRange */
/* RECON: missing 33:42304 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::getObjectRangeAsString */
/* RECON: missing 33:42433 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::setArgFromString */
/* RECON: missing 33:42586 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::checkObjectRange */
/* RECON: missing 33:42748 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::isObjectActive */
/* RECON: missing 33:42910 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::getReturnValueAsString */
/* RECON: missing 33:43233 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::~ConsoleClass24 */
/* RECON: missing 33:43246 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::getReturnValueAsString */
/* RECON: missing 33:43396 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::isObjectActive */
/* RECON: missing 33:43450 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::objectHasRange */
/* RECON: missing 33:43615 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::checkObjectRange */
/* RECON: missing 33:43730 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::getObjectRangeAsString */
/* RECON: missing 33:44005 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::getObjectRange */
/* RECON: missing 33:44234 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::getReturnValueAsString */
/* RECON: missing 33:44463 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::isObjectActive */
/* RECON: missing 33:44814 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::~ConsoleClass33 */
/* RECON: missing 33:45909 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::executeObjectMethod */
/* RECON: missing 33:46618 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::getReturnValueAsString */
/* RECON: missing 33:46854 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::checkObjectRange */
/* RECON: missing 33:47593 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::~ConsoleClass48 */
/* RECON: missing 33:47814 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::getObjectRangeAsString */
/* RECON: missing 33:48428 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::checkObjectRange */
/* RECON: missing 33:48555 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::~ConsoleClass24 */
/* RECON: missing 33:48815 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::executeObjectMethod */
/* RECON: missing 33:49772 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::setArgFromString */
/* RECON: missing 33:49843 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::~ConsoleClass40 */
/* RECON: missing 33:50499 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::getObjectRange */
/* RECON: missing 33:50549 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::~ConsoleClass37 */
/* RECON: missing 33:50895 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::~ConsoleClass26 */
/* RECON: missing 33:51164 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::executeObjectMethod */
/* RECON: missing 33:51402 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::objectHasRange */
/* RECON: missing 33:51838 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::executeObjectMethod */
/* RECON: missing 33:51867 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::checkObjectRange */
/* RECON: missing 33:52234 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::~ConsoleClass25 */
/* RECON: missing 33:52297 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::getObjectRangeAsString */
/* RECON: missing 33:52407 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::getObjectRangeAsString */
/* RECON: missing 33:52739 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::setArgFromString */
/* RECON: missing 33:52843 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::getObjectRange */
/* RECON: missing 33:52929 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::getObjectRange */
/* RECON: missing 33:53314 dice::hfe::world::ScoreSystemModule::getRef */
/* RECON: missing 33:53372 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::setArgFromString */
/* RECON: missing 33:53844 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::checkObjectRange */
/* RECON: missing 33:54488 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::setArgFromString */
/* RECON: missing 33:54665 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::isObjectActive */
/* RECON: missing 33:54807 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::getReturnValueAsString */
/* RECON: missing 33:55082 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::setArgFromString */
/* RECON: missing 33:55515 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::executeObjectMethod */
/* RECON: missing 33:55729 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::objectHasRange */
/* RECON: missing 33:55778 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::setArgFromString */
/* RECON: missing 33:56284 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::executeObjectMethod */
/* RECON: missing 33:56391 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::isObjectActive */
/* RECON: missing 33:56655 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::getObjectRangeAsString */
/* RECON: missing 33:57180 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::~ConsoleClass37 */
/* RECON: missing 33:57369 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::isObjectActive */
/* RECON: missing 33:57446 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::~ConsoleClass49 */
/* RECON: missing 33:57975 dice::hfe::world::ScoreSystemModule::addRef */
/* RECON: missing 33:57998 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::objectHasRange */
/* RECON: missing 33:58068 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::checkObjectRange */
/* RECON: missing 33:58175 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::getReturnValueAsString */
/* RECON: missing 33:58381 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::objectHasRange */
/* RECON: missing 33:59188 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::setArgFromString */
/* RECON: missing 33:59243 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::isObjectActive */
/* RECON: missing 33:59382 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::executeObjectMethod */
/* RECON: missing 33:59473 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::getObjectRange */
/* RECON: missing 33:59869 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::objectHasRange */
/* RECON: missing 33:60096 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::isObjectActive */
/* RECON: missing 33:60870 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::~ConsoleClass36 */
/* RECON: missing 33:61183 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::getObjectRangeAsString */
/* RECON: missing 33:61621 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::objectHasRange */
/* RECON: missing 33:61846 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::checkObjectRange */
/* RECON: missing 33:61934 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::~ConsoleClass25 */
/* RECON: missing 33:62432 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::isObjectActive */
/* RECON: missing 33:62469 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::~ConsoleClass34 */
/* RECON: missing 33:62491 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::executeObjectMethod */
/* RECON: missing 33:62536 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::setArgFromString */
/* RECON: missing 33:62788 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::~ConsoleClass38 */
/* RECON: missing 33:62856 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::getReturnValueAsString */
/* RECON: missing 33:62999 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::checkObjectRange */
/* RECON: missing 33:63572 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::getObjectRange */
/* RECON: missing 33:63600 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::~ConsoleClass31 */
/* RECON: missing 33:63625 dice::hfe::world::ScoreManager::create */
/* RECON: missing 33:63779 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::objectHasRange */
/* RECON: missing 33:64538 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::executeObjectMethod */
/* RECON: missing 33:64690 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::~ConsoleClass35 */
/* RECON: missing 33:65035 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::isObjectActive */
/* RECON: missing 33:65718 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::checkObjectRange */
/* RECON: missing 33:65844 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::objectHasRange */
/* RECON: missing 33:65949 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::isObjectActive */
/* RECON: missing 33:66022 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::~ConsoleClass46 */
/* RECON: missing 33:66352 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::objectHasRange */
/* RECON: missing 33:66354 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::executeObjectMethod */
/* RECON: missing 33:66442 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::getObjectRange */
/* RECON: missing 33:66817 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::setArgFromString */
/* RECON: missing 33:66819 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::~ConsoleClass30 */
/* RECON: missing 33:66962 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::getReturnValueAsString */
/* RECON: missing 33:67562 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::~ConsoleClass34 */
/* RECON: missing 33:67575 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::getObjectRange */
/* RECON: missing 33:67654 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::setArgFromString */
/* RECON: missing 33:67705 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::getObjectRange */
/* RECON: missing 33:68133 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::checkObjectRange */
/* RECON: missing 33:68136 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::isObjectActive */
/* RECON: missing 33:68172 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::getObjectRange */
