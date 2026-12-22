#line 1 "Game/GameLogic/ScoreSystem/ModuleScoreSystem.cpp"
 
 
 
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
{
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
{
    return consoleBindingList(kScoreSystemConsoleTag);
}

}  
}  
}  
