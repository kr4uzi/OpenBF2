/* RECON: partial 33:10349 */ #line 1 "AI/AIInterface/Module/BFConsole.cpp"

#include "BFConsole.h"
#include "../../../Platform/X87Compat.h"

#include <sstream>

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../AIInstance.h"
#include "../SingletonServer.h"
#include "../Main/AIEventListener.h"
#include "../BFKnowledge/AITemplateManager.h"
#include "../BFKnowledge/BFCollisionHandler.h"
#include "../BFKnowledge/BFTerrain.h"
#include <cmath>         

 
 
#include "../BFKnowledge/AIPlayerFactory.h"
#include "../BFKnowledge/AITemplate.h"               
#include "../BFKnowledge/AITemplateArmament.h"       
#include "../BFKnowledge/AITemplateControlInfo.h"
#include "../BFKnowledge/AITemplateCover.h"
#include "../BFKnowledge/AITemplateManager.h"
#include "../BFKnowledge/AITemplateMobile.h"
#include "../BFKnowledge/AITemplatePhysical.h"
#include "../BFKnowledge/AITemplatePlugIn.h"
#include "../BFKnowledge/AITemplatePlugInManager.h"
#include "../BFKnowledge/AITemplateUnit.h"
#include "../BFKnowledge/InformationType.h"          
#include "../BFKnowledge/SoldierPose.h"              
#include "../BFKnowledge/WeaponTemplate.h"           
#include "../BFKnowledge/BFCollisionHandler.h"
#include "../BFKnowledge/BFCommander.h"
#include "../BFKnowledge/BFGame.h"
#include "../BFKnowledge/BFGameEffector.h"
#include "../BFKnowledge/BFGraphCreator.h"
#include "../BFKnowledge/BFObjectEnvironment.h"
#include "../BFKnowledge/BFPhysics.h"
#include "../BFKnowledge/BFRadioComm.h"
#include "../BFKnowledge/BFSquad.h"
#include "../BFKnowledge/BFTerrain.h"
#include "../BFKnowledge/BFTimer.h"
#include "../BFKnowledge/DebugRenderer.h"
#include "../BFKnowledge/KitTemplateManager.h"
#include "../BFKnowledge/KitTemplate.h"
#include "../BFKnowledge/WeaponTemplateManager.h"
#include "../../../Core/ConsoleObjectMacro.h"
#include "../../../Core/StringUtil.h"
#include "../../../Game/IGameLogic.h"                   
#include "../../../Game/IGame.h"
#include "../../../Game/Objects/IPlayer.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../../Game/GameLogic/ScoreSystem/ScoreManager.h"
#include "../../../Physics/BasicPhysicsSystem.h"
#include "../../../Game/GameLogic/GameLogic.h"          
#include "../../../Game/GameLogic/VoiceMessages.h"      

#include <cstring>
#include <string>

namespace dice {
namespace hfe {

extern ClassManager* classManager;
namespace world { extern IBase* scoreManager; }

namespace ai {


#ifndef ENUMFWD_CombatStrengthType
#define ENUMFWD_CombatStrengthType
enum CombatStrengthType {};
#endif


 
std::ostream& operator<<(std::ostream& stream, KitType type)
/* RECON: different 33:29156 */ {
    switch (static_cast<int>(type))
    {
    case 0: stream << "KTSpecops"; break;
    case 1: stream << "KTSniper"; break;
    case 2: stream << "KTAssault"; break;
    case 3: stream << "KTSupport"; break;
    case 4: stream << "KTEngineer"; break;
    case 5: stream << "KTMedic"; break;
    case 6: stream << "KTAT"; break;
    case 7: stream << "KTExtended1"; break;
    case 8: stream << "KTExtended2"; break;
    case 9: stream << "KTExtended3"; break;
    case 10: stream << "KTExtended4"; break;
    case 11: stream << "KTExtended5"; break;
    case 12: stream << "KTExtended6"; break;
    default: break;
    }
    return stream;
}

std::istream& operator>>(std::istream& stream, KitType& type) // [CHOSEN, not recovered] parameter names retained from reconstruction
{
    std::string value; // [CHOSEN, not recovered] local name retained from reconstruction
    stream >> value; // [CHOSEN, not recovered] retained standalone extraction form
    if (value == "KTSpecops" || value == "Specops" || value == "0") type = static_cast<KitType>(0); // [CHOSEN, not recovered] retained comparison and cast spelling
    else if (value == "KTSniper" || value == "Sniper" || value == "1") type = static_cast<KitType>(1); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTAssault" || value == "Assault" || value == "2") type = static_cast<KitType>(2); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTSupport" || value == "Support" || value == "3") type = static_cast<KitType>(3); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTEngineer" || value == "Engineer" || value == "4") type = static_cast<KitType>(4); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTMedic" || value == "Medic" || value == "5") type = static_cast<KitType>(5); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTAT" || value == "AT" || value == "6") type = static_cast<KitType>(6); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTExtended1" || value == "Extended1" || value == "7") type = static_cast<KitType>(7); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTExtended2" || value == "Extended2" || value == "8") type = static_cast<KitType>(8); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTExtended3" || value == "Extended3" || value == "9") type = static_cast<KitType>(9); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTExtended4" || value == "Extended4" || value == "10") type = static_cast<KitType>(10); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTExtended5" || value == "Extended5" || value == "11") type = static_cast<KitType>(11); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else if (value == "KTExtended6" || value == "Extended6" || value == "12") type = static_cast<KitType>(12); // [CHOSEN, not recovered] alias tests and casts from reconstruction
    else { // [CHOSEN, not recovered] retained unknown kit fallback branch
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Unknown kit type " << value; // [CHOSEN, not recovered] removed diagnostic, text guessed
        type = static_cast<KitType>(13); // [CHOSEN, not recovered] fallback number and cast from reconstruction
    }
    return stream;
}

IBFModuleCourier::IBFModuleCourier()
/* RECON: different 33:30133 33:50049 */ {
    if (!CommonSingletonServer::m_iBFModuleCourier)
        classManager->registerSimpleSingleton(std::string("IBFModuleCourier"), this);
}

std::istream& operator>>(std::istream& stream, CombatStrengthType& type)
{
    std::string value;
    stream >> value;
    if (value == "0" || value == "CSTInfantry" || value == "CSTInfantery"
        || compareIgnoreCase(value, std::string("Infantry")) == 0
        || compareIgnoreCase(value, std::string("Infantery")) == 0)
        type = static_cast<CombatStrengthType>(0);
    else if (value == "1" || value == "CSTLightArmour" || compareIgnoreCase(value, std::string("LightArmour")) == 0)
        type = static_cast<CombatStrengthType>(1);
    else if (value == "2" || value == "CSTHeavyArmour" || compareIgnoreCase(value, std::string("HeavyArmour")) == 0)
        type = static_cast<CombatStrengthType>(2);
    else if (value == "3" || value == "CSTNavalArmour" || compareIgnoreCase(value, std::string("NavalArmour")) == 0)
        type = static_cast<CombatStrengthType>(3);
    else if (value == "4" || value == "CSTHelicopter" || compareIgnoreCase(value, std::string("Helicopter")) == 0)
        type = static_cast<CombatStrengthType>(4);
    else if (value == "5" || value == "CSTAirPlane" || compareIgnoreCase(value, std::string("AirPlane")) == 0)
        type = static_cast<CombatStrengthType>(5);
    else if (value == "CSTNumberOfTypes" || value == "All")
        type = static_cast<CombatStrengthType>(6);
    else { BF_ASSERT(false); type = static_cast<CombatStrengthType>(6); }
    return stream;
}

AITemplate* getActiveAITemplate()
{
    return AITemplateManager::m_instance ? AITemplateManager::m_instance->getActiveTemplate() : 0;
}

WeaponTemplate* getActiveWeaponTemplate()
{
    return WeaponTemplateManager::m_instance ? WeaponTemplateManager::m_instance->getActiveTemplate() : 0;
}

 
 
KitTemplate* getActiveKitTemplate()
{
    return KitTemplateManager::m_instance ? KitTemplateManager::m_instance->getActiveTemplate() : 0;
}

namespace {
 
 
 
const char* const kKitTemplateConsoleTag = "hfe.ai.kitTemplate";

 
 
 
 
template<class T>
void convertKitConsoleArgument(std::istream& stream, T& storage)
/* RECON: unverified */ {
    T value = storage;
    stream >> value;
    if (!stream.fail())
        storage = value;
}
void convertKitConsoleArgument(std::istream& stream, KitType& storage)
/* RECON: unverified */ {
    stream >> storage;
}
void convertKitConsoleArgument(std::istream& stream, CombatStrengthType& storage)
/* RECON: unverified */ {
    stream >> storage;
}
 
 
void convertKitConsoleArgument(std::istream& stream, InformationType& storage)
/* RECON: unverified */ {
    stream >> storage;
}
 
 
 
void convertKitConsoleArgument(std::istream& stream, std::string& storage)
/* RECON: unverified */ {
    stream >> storage;
}
 
 
void convertKitConsoleArgument(std::istream& stream, io::PlayerInputMap& storage)
/* RECON: unverified */ {
    stream >> storage;
}
 
 
void convertKitConsoleArgument(std::istream& stream, Vec3& storage)
/* RECON: unverified */ {
    stream >> storage;
}
 
 
void convertKitConsoleArgument(std::istream& stream, SoldierPose& storage)
/* RECON: unverified */ {
    stream >> storage;
}

 
 
 
std::string consoleAITemplateCreate(std::string name)
/* RECON: unverified */ {
    return AITemplateManager::m_instance->create(name);
}
void consoleAITemplateSetActive(std::string name)
/* RECON: unverified */ {
    AITemplateManager::m_instance->setActive(name);
}
void consoleAITemplateSetTypes(int value)            /* RECON: unverified */ { getActiveAITemplate()->m_types = value; }
void consoleAITemplateSetDegeneration(float value)   /* RECON: unverified */ { getActiveAITemplate()->m_degeneration = value; }
void consoleAITemplateSetAllowedTimeDiff(float value)/* RECON: unverified */ { getActiveAITemplate()->m_allowedTimeDiff = value; }
void consoleAITemplateSetBasicTemp(float value)      /* RECON: unverified */ { getActiveAITemplate()->m_basicTemp = value; }
void consoleAITemplateSetCommonKnowledge(bool value) /* RECON: unverified */ { getActiveAITemplate()->m_commonKnowledge = value; }
void consoleAITemplateSetSecondary(bool value)       /* RECON: unverified */ { getActiveAITemplate()->m_secondary = value; }
 
 
 
void consoleAITemplateAddType(InformationType type)
/* RECON: unverified */ {
    AITemplate* const aiTemplate = getActiveAITemplate();
    if (type >= 0)
        aiTemplate->m_types |= 1 << type;
}
std::string consoleAITemplateAddPlugIn(std::string name)
/* RECON: unverified */ {
    return AITemplateManager::m_instance->addPlugIn(name);
}

 
 
 
 
 
 
template<class T>
struct getActiveTemplatePlugInIfMatch
{
     
    static T* get(int id)
    /* RECON: unverified */ {
        if (AITemplatePlugInManager::m_instance)
        {
            AITemplatePlugIn* const plugIn = AITemplatePlugInManager::m_instance->getActiveTemplatePlugIn();
            if (plugIn && plugIn->getId() == id)
                return static_cast<T*>(plugIn);
        }
        return 0;
    }
};

 
 
 
std::string consolePlugInCreate(std::string type, std::string name)
/* RECON: unverified */ {
    return AITemplatePlugInManager::m_instance->create(type, name);
}
void consolePlugInSetActive(std::string name)
/* RECON: unverified */ {
    AITemplatePlugInManager::m_instance->setActive(name);
}

 
void consolePlugInSetPathfindingMap(std::string name)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3)->setPathfindingMap(name);
}
void consolePlugInSetCoverSearchRadius(float radius)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3)->setCoverSearchRadius(radius);
}
void consolePlugInSetSoundSphereRadius(float first, float second)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3)->setSoundSphereRadius(first, second);
}
void consolePlugInSetHearingProbability(float first, float second)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3)->setHearingProbability(first, second);
}

 
int consolePlugInGetStrType()
/* RECON: unverified */ {
    return getActiveTemplatePlugInIfMatch<AITemplatePhysical>::get(4)->m_strType;
}
void consolePlugInSetStrType(CombatStrengthType type)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplatePhysical>::get(4)->m_strType = static_cast<int>(type);
}

 
void consolePlugInSetIsAntiAircraft(int value)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateArmament>::get(0)->m_isAntiAircraft = value;
}

 
 
void consolePlugInSetCullDistance(float distance)
/* RECON: unverified */ {
    AITemplateUnit* const unit = getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5);
    unit->m_cullDistance = distance;
    unit->m_cullDistanceSquared = distance * distance;
}
void consolePlugInSetEquipmentTypeName(std::string name)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->setEquipmentTypeName(name);
}
void consolePlugInSetBattleStrength(int index, int strength)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->m_battleStrengths[index] = strength;
}
void consolePlugInSetStrategicStrength(int index, int strength)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->m_strategicStrengths[index] = strength;
}
void consolePlugInSetUseNoPathfindingToGetToObject(bool value)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->m_useNoPathfindingToGetToObject = value;
}
void consolePlugInSetHasExposedSoldier(bool value)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->m_hasExposedSoldier = value;
}
void consolePlugInSetAlwaysTargetSoldier(bool value)
/* RECON: unverified */ {
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->m_alwaysTargetSoldier = value;
}

 
AITemplateControlInfo* activeControlInfo()
/* RECON: unverified */ {
    return getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1);
}
void consolePlugInSetCameraRelativeDofRotationOffsetDeg(float degrees)
/* RECON: unverified */ {
    activeControlInfo()->m_cameraRelativeDofRotationOffset = degrees * 0.017453292f;
}
void consolePlugInSetCameraRelativeMinRotationDeg(hfe::Vec3 degrees)
/* RECON: unverified */ {
    activeControlInfo()->setCameraRelativeMinRotationDeg(degrees);
}
void consolePlugInSetCameraRelativeMaxRotationDeg(hfe::Vec3 degrees)
/* RECON: unverified */ {
    activeControlInfo()->setCameraRelativeMaxRotationDeg(degrees);
}

 
std::string consoleWeaponTemplateCreate(std::string name)
/* RECON: unverified */ {
    return WeaponTemplateManager::m_instance->create(name);
}
void consoleWeaponTemplateSetActive(std::string name)
/* RECON: unverified */ {
    WeaponTemplateManager::m_instance->setActive(name);
}
 
 
void consoleWeaponTemplateSetDeviationCorrectionTime(float seconds)
/* RECON: unverified */ {
    WeaponTemplate* const weapon = getActiveWeaponTemplate();
    float rate = 0.0f;
    weapon->m_deviationCorrectionTime = seconds;
    if (seconds != 0.0f)
        rate = 1.0f / seconds;
    weapon->m_deviationCorrectionRate = rate;
}
void consoleWeaponTemplateSetIsThrown(bool thrown)
/* RECON: unverified */ {
    getActiveWeaponTemplate()->setIsThrown(thrown);
}
 
 
void consoleWeaponTemplateGetStrength(CombatStrengthType)
/* RECON: unverified */ {
    getActiveWeaponTemplate();
}
 
void consoleWeaponTemplateSetStrength(CombatStrengthType type, int strength)
/* RECON: unverified */ {
    getActiveWeaponTemplate()->m_strengths[type] = strength;
}

std::string consoleKitTemplateCreate(std::string name, KitType type)
/* RECON: unverified */ {
    return KitTemplateManager::m_instance->create(name, type);
}
void consoleKitTemplateSetStrategicStrength(int index, int strength)
/* RECON: unverified */ {
    getActiveKitTemplate()->setStrategicStrength(index, strength);
}
void consoleKitTemplateSetBattleStrength(CombatStrengthType type, int strength)
/* RECON: unverified */ {
    getActiveKitTemplate()->setBattleStrength(static_cast<int>(type), strength);
}
}  

 
#pragma push_macro("BF2_CC_CONVERT")
#undef BF2_CC_CONVERT
#define BF2_CC_CONVERT(T, oneBasedIndex)                                              \
    if (index == (oneBasedIndex))                                                    \
    {                                                                               \
        static T storage;                                                           \
        std::istringstream stream(value);                                           \
        convertKitConsoleArgument(stream, storage);                                 \
        m_args[(oneBasedIndex) - 1] = reinterpret_cast<std::string*>(&storage);       \
    }

 
BF2_CONSOLE_OBJECT("AITemplate", 2, 0)
BF2_CONSOLE_METHOD_1_RET_ACTIVE(create, consoleAITemplateCreate, std::string,
    AITemplateManager::m_instance != 0, std::string, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(active, std::string, AITemplateManager::m_instance != 0,
    AITemplateManager::m_instance->getActive(), consoleAITemplateSetActive, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(types, int, getActiveAITemplate() != 0,
    getActiveAITemplate()->m_types, consoleAITemplateSetTypes, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(degeneration, float, getActiveAITemplate() != 0,
    getActiveAITemplate()->m_degeneration, consoleAITemplateSetDegeneration, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(allowedTimeDiff, float, getActiveAITemplate() != 0,
    getActiveAITemplate()->m_allowedTimeDiff, consoleAITemplateSetAllowedTimeDiff, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(basicTemp, float, getActiveAITemplate() != 0,
    getActiveAITemplate()->m_basicTemp, consoleAITemplateSetBasicTemp, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(commonKnowledge, bool, getActiveAITemplate() != 0,
    getActiveAITemplate()->m_commonKnowledge, consoleAITemplateSetCommonKnowledge, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(secondary, bool, getActiveAITemplate() != 0,
    getActiveAITemplate()->m_secondary, consoleAITemplateSetSecondary, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(addType, consoleAITemplateAddType, getActiveAITemplate() != 0,
    ai::InformationType, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_RET_ACTIVE(addPlugIn, consoleAITemplateAddPlugIn, std::string,
    AITemplateManager::m_instance != 0, std::string, kKitTemplateConsoleTag)

 

 
 
#define BF2_AI_PLUGIN_FIELD(fnName, T, PlugIn, id, member)                                        \
    namespace { void BF2_CC_CAT(consolePlugInSet_, fnName)(T value)                              \
        { getActiveTemplatePlugInIfMatch<PlugIn>::get(id)->member = value; } }                   \
    BF2_CONSOLE_PROPERTY_FN(fnName, T, getActiveTemplatePlugInIfMatch<PlugIn>::get(id) != 0,     \
        getActiveTemplatePlugInIfMatch<PlugIn>::get(id)->member,                                 \
        BF2_CC_CAT(consolePlugInSet_, fnName), kKitTemplateConsoleTag)

 
 
 
 
 
static unsigned long long consoleControlBit(io::PlayerInputMap input)
/* RECON: unverified */ {
    const unsigned bit = 1u << (static_cast<unsigned>(input) & 31u);
    return static_cast<unsigned long long>(bit)
        | ((bit & 0x80000000u) ? 0xffffffff00000000ull : 0ull);
}
#define BF2_AI_CONTROL_INPUT(fnName, member, mask)                                                \
    namespace { void BF2_CC_CAT(consolePlugInSet_, fnName)(io::PlayerInputMap input)             \
        { AITemplateControlInfo* const info = activeControlInfo();                               \
          info->member = input;                                                                  \
          info->mask |= consoleControlBit(input); } }                                             \
    BF2_CONSOLE_PROPERTY_FN(fnName, io::PlayerInputMap,                                          \
        getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0,                      \
        activeControlInfo()->member, BF2_CC_CAT(consolePlugInSet_, fnName), kKitTemplateConsoleTag)

 
 
#define BF2_AI_CONSOLE_READONLY_FN(fnName, T, typeName, activeExpr, getExpr, listTag)             \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 2, 0, 0, typeName, true)                                                   \
    BF2_CC_TAIL(0, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 0) return;                                                               \
        m_hasReturnValue = true;                                                                   \
        m_returnValue = (getExpr);                                                                 \
    }                                                                                              \
    virtual void setArgFromString(int, const std::string&) { }                                     \
    BF2_CC_RETURN_AS_STRING                                                                        \
    BF2_CC_COMMON_HOOKS                                                                            \
private:                                                                                           \
    T m_returnValue;                                                                               \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

BF2_CONSOLE_OBJECT("AITemplatePlugIn", 2, 0)
BF2_CONSOLE_METHOD_2_RET_ACTIVE(create, consolePlugInCreate, std::string,
    AITemplatePlugInManager::m_instance != 0, std::string, std::string, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(active, std::string, AITemplatePlugInManager::m_instance != 0,
    AITemplatePlugInManager::m_instance->getActive(), consolePlugInSetActive, kKitTemplateConsoleTag)
 
BF2_AI_PLUGIN_FIELD(coverValue, float, AITemplateCover, 2, m_coverValue)
BF2_AI_PLUGIN_FIELD(transparency, float, AITemplateCover, 2, m_transparency)
 
BF2_AI_PLUGIN_FIELD(vehicleNumber, int, AITemplateMobile, 3, m_vehicleNumber)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setPathfindingMap, consolePlugInSetPathfindingMap,
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3) != 0, std::string, kKitTemplateConsoleTag)
BF2_AI_PLUGIN_FIELD(maxSpeed, float, AITemplateMobile, 3, m_maxSpeed)
BF2_AI_PLUGIN_FIELD(lodHeight, float, AITemplateMobile, 3, m_lodHeight)
BF2_AI_PLUGIN_FIELD(turnRadius, float, AITemplateMobile, 3, m_turnRadius)
BF2_CONSOLE_PROPERTY_FN(coverSearchRadius, float, getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3) != 0,
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3)->m_coverSearchRadius,
    consolePlugInSetCoverSearchRadius, kKitTemplateConsoleTag)
BF2_AI_PLUGIN_FIELD(avoidCollisionLookAhead, float, AITemplateMobile, 3, m_avoidCollisionLookAhead)
BF2_AI_PLUGIN_FIELD(isTurnable, bool, AITemplateMobile, 3, m_isTurnable)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setSoundSphereRadius, consolePlugInSetSoundSphereRadius,
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3) != 0, float, float, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setHearingProbability, consolePlugInSetHearingProbability,
    getActiveTemplatePlugInIfMatch<AITemplateMobile>::get(3) != 0, float, float, kKitTemplateConsoleTag)
 
BF2_CONSOLE_METHOD_0_RET_ACTIVE(getStrType, consolePlugInGetStrType, int,
    getActiveTemplatePlugInIfMatch<AITemplatePhysical>::get(4) != 0, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setStrType, consolePlugInSetStrType,
    getActiveTemplatePlugInIfMatch<AITemplatePhysical>::get(4) != 0, CombatStrengthType, kKitTemplateConsoleTag)
 
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setIsAntiAircraft, consolePlugInSetIsAntiAircraft,
    getActiveTemplatePlugInIfMatch<AITemplateArmament>::get(0) != 0, int, kKitTemplateConsoleTag)
 
BF2_CONSOLE_PROPERTY_FN(cullDistance, float, getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->m_cullDistance,
    consolePlugInSetCullDistance, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(equipmentTypeName, std::string, getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5)->getEquipmentTypeName(),
    consolePlugInSetEquipmentTypeName, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setBattleStrength, consolePlugInSetBattleStrength,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0, int, int, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setStrategicStrength, consolePlugInSetStrategicStrength,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0, int, int, kKitTemplateConsoleTag)
BF2_AI_PLUGIN_FIELD(selectKey, io::PlayerInputMap, AITemplateUnit, 5, m_selectKey)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setUseNoPathfindingToGetToObject, consolePlugInSetUseNoPathfindingToGetToObject,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0, bool, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setHasExposedSoldier, consolePlugInSetHasExposedSoldier,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0, bool, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setAlwaysTargetSoldier, consolePlugInSetAlwaysTargetSoldier,
    getActiveTemplatePlugInIfMatch<AITemplateUnit>::get(5) != 0, bool, kKitTemplateConsoleTag)
 
BF2_AI_CONSOLE_READONLY_FN(driveControls, unsigned long long, "u64",
    getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0,
    activeControlInfo()->getDriveControls(), kKitTemplateConsoleTag)
BF2_AI_CONSOLE_READONLY_FN(aimControls, unsigned long long, "u64",
    getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0,
    activeControlInfo()->getAimControls(), kKitTemplateConsoleTag)
BF2_AI_CONSOLE_READONLY_FN(lookControls, unsigned long long, "u64",
    getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0,
    activeControlInfo()->getLookControls(), kKitTemplateConsoleTag)
BF2_AI_PLUGIN_FIELD(throttleSensitivity, float, AITemplateControlInfo, 1, m_throttleSensitivity)
BF2_AI_PLUGIN_FIELD(pitchSensitivity, float, AITemplateControlInfo, 1, m_pitchSensitivity)
BF2_AI_PLUGIN_FIELD(rollSensitivity, float, AITemplateControlInfo, 1, m_rollSensitivity)
BF2_AI_PLUGIN_FIELD(yawSensitivity, float, AITemplateControlInfo, 1, m_yawSensitivity)
namespace /* RECON: unverified */ {
void consolePlugInSet_proportionalConstant(float value) { activeControlInfo()->m_proportionalConstant = value; }
void consolePlugInSet_derivativeConstant(float value) { activeControlInfo()->m_derivativeConstant = value; }
float consolePlugInGet_proportionalConstant()
{
#if !DEDICATED
    return activeControlInfo()->getProportionalConstant();
#else
    return activeControlInfo()->m_proportionalConstant;
#endif
}
float consolePlugInGet_derivativeConstant()
{
#if !DEDICATED
    return activeControlInfo()->getDerivativeConstant();
#else
    return activeControlInfo()->m_derivativeConstant;
#endif
}
}
BF2_CONSOLE_PROPERTY_FN(proportionalConstant, float, getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0,
    consolePlugInGet_proportionalConstant(), consolePlugInSet_proportionalConstant, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(derivativeConstant, float, getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0,
    consolePlugInGet_derivativeConstant(), consolePlugInSet_derivativeConstant, kKitTemplateConsoleTag)
BF2_AI_PLUGIN_FIELD(angleSpeedConstant, float, AITemplateControlInfo, 1, m_angleSpeedConstant)
BF2_AI_PLUGIN_FIELD(throttleLookAhead, float, AITemplateControlInfo, 1, m_throttleLookAhead)
BF2_AI_PLUGIN_FIELD(pitchLookAhead, float, AITemplateControlInfo, 1, m_pitchLookAhead)
BF2_AI_PLUGIN_FIELD(rollLookAhead, float, AITemplateControlInfo, 1, m_rollLookAhead)
BF2_AI_PLUGIN_FIELD(yawLookAhead, float, AITemplateControlInfo, 1, m_yawLookAhead)
BF2_AI_PLUGIN_FIELD(throttleScale, float, AITemplateControlInfo, 1, m_throttleScale)
BF2_AI_PLUGIN_FIELD(pitchScale, float, AITemplateControlInfo, 1, m_pitchScale)
BF2_AI_PLUGIN_FIELD(rollScale, float, AITemplateControlInfo, 1, m_rollScale)
BF2_AI_PLUGIN_FIELD(yawScale, float, AITemplateControlInfo, 1, m_yawScale)
BF2_AI_PLUGIN_FIELD(lookVerticalSensitivity, float, AITemplateControlInfo, 1, m_lookVerticalSensitivity)
BF2_AI_PLUGIN_FIELD(lookHorizontalSensitivity, float, AITemplateControlInfo, 1, m_lookHorizontalSensitivity)
BF2_AI_PLUGIN_FIELD(lookVerticalLookAhead, float, AITemplateControlInfo, 1, m_lookVerticalLookAhead)
BF2_AI_PLUGIN_FIELD(lookHorizontalLookAhead, float, AITemplateControlInfo, 1, m_lookHorizontalLookAhead)
BF2_AI_PLUGIN_FIELD(lookVerticalScale, float, AITemplateControlInfo, 1, m_lookVerticalScale)
BF2_AI_PLUGIN_FIELD(lookHorizontalScale, float, AITemplateControlInfo, 1, m_lookHorizontalScale)
BF2_AI_PLUGIN_FIELD(maxSpeedBumpinessFallOff, float, AITemplateControlInfo, 1, m_maxSpeedBumpinessFallOff)
BF2_AI_CONTROL_INPUT(driveThrottleControl, m_driveThrottleControl, m_driveControls)
BF2_AI_CONTROL_INPUT(driveTurnControl, m_driveTurnControl, m_driveControls)
BF2_AI_CONTROL_INPUT(aimVerticalControl, m_aimVerticalControl, m_aimControls)
BF2_AI_CONTROL_INPUT(aimHorizontalControl, m_aimHorizontalControl, m_aimControls)
BF2_AI_CONTROL_INPUT(lookVerticalControl, m_lookVerticalControl, m_lookControls)
BF2_AI_CONTROL_INPUT(lookHorizontalControl, m_lookHorizontalControl, m_lookControls)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setCameraRelativeDofRotationOffsetDeg, consolePlugInSetCameraRelativeDofRotationOffsetDeg,
    getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0, float, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setCameraRelativeMinRotationDeg, consolePlugInSetCameraRelativeMinRotationDeg,
    getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0, hfe::Vec3, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_1_STATIC_ACTIVE(setCameraRelativeMaxRotationDeg, consolePlugInSetCameraRelativeMaxRotationDeg,
    getActiveTemplatePlugInIfMatch<AITemplateControlInfo>::get(1) != 0, hfe::Vec3, kKitTemplateConsoleTag)
BF2_AI_PLUGIN_FIELD(maxClimbAngle, float, AITemplateControlInfo, 1, m_maxClimbAngle)
BF2_AI_PLUGIN_FIELD(maxRollAngle, float, AITemplateControlInfo, 1, m_maxRollAngle)
BF2_AI_CONTROL_INPUT(driveRollControl, m_driveRollControl, m_driveControls)
BF2_AI_CONTROL_INPUT(drivePitchControl, m_drivePitchControl, m_driveControls)
BF2_AI_CONTROL_INPUT(aimThrottleControl, m_aimThrottleControl, m_aimControls)
BF2_AI_CONTROL_INPUT(aimRollControl, m_aimRollControl, m_aimControls)
#undef BF2_AI_CONSOLE_READONLY_FN
#undef BF2_AI_CONTROL_INPUT
#undef BF2_AI_PLUGIN_FIELD

 
 
 

 
#define BF2_AI_WEAPON_FIELD(fnName, T, member)                                                     \
    namespace { void BF2_CC_CAT(consoleWeaponSet_, fnName)(T value)                              \
        { getActiveWeaponTemplate()->member = value; } }                                         \
    BF2_CONSOLE_PROPERTY_FN(fnName, T, getActiveWeaponTemplate() != 0,                           \
        getActiveWeaponTemplate()->member, BF2_CC_CAT(consoleWeaponSet_, fnName), kKitTemplateConsoleTag)

 
 
#define BF2_AI_CONSOLE_DEAD_GETTER_1(fnName, target, retTypeName, activeExpr, A0, listTag)         \
namespace {                                                                                        \
class BF2_CC_NAME : public ::dice::hfe::ConsoleObjectBaseImpl                                      \
{                                                                                                  \
    BF2_CC_HEAD(fnName, 0, 1, 1, retTypeName, false)                                               \
            m_argTypes[0] = #A0;                                                                   \
    BF2_CC_TAIL(1, listTag)                                                                        \
    virtual bool isObjectActive() const { return (activeExpr); }                                   \
    virtual void executeObjectMethod()                                                             \
    {                                                                                              \
        if (m_argCount != 1) return;                                                               \
        m_hasReturnValue = false;                                                                  \
        target(BF2_CC_ARG(A0, 0));                                                                 \
    }                                                                                              \
    virtual void setArgFromString(int index, const std::string& value)                             \
    {                                                                                              \
        BF2_CC_CONVERT(A0, 1)                                                                      \
    }                                                                                              \
    BF2_CC_NO_RETURN_AS_STRING                                                                     \
    BF2_CC_COMMON_HOOKS                                                                            \
};                                                                                                 \
static BF2_CC_NAME BF2_CC_INSTANCE;                                                                \
}

BF2_CONSOLE_OBJECT("weaponTemplate", 2, 0)
BF2_CONSOLE_METHOD_1_RET_ACTIVE(create, consoleWeaponTemplateCreate, std::string,
    WeaponTemplateManager::m_instance != 0, std::string, kKitTemplateConsoleTag)
BF2_CONSOLE_PROPERTY_FN(active, std::string, WeaponTemplateManager::m_instance != 0,
    WeaponTemplateManager::m_instance->getActive(), consoleWeaponTemplateSetActive, kKitTemplateConsoleTag)
BF2_AI_WEAPON_FIELD(deviation, float, m_deviation)
BF2_CONSOLE_PROPERTY_FN(deviationCorrectionTime, float, getActiveWeaponTemplate() != 0,
    getActiveWeaponTemplate()->m_deviationCorrectionTime, consoleWeaponTemplateSetDeviationCorrectionTime,
    kKitTemplateConsoleTag)
BF2_AI_WEAPON_FIELD(indirect, bool, m_indirect)
BF2_AI_WEAPON_FIELD(useAimerOnly, bool, m_useAimerOnly)
BF2_AI_WEAPON_FIELD(drag, float, m_drag)
BF2_AI_WEAPON_FIELD(minRange, float, m_minRange)
BF2_AI_WEAPON_FIELD(maxRange, float, m_maxRange)
BF2_AI_WEAPON_FIELD(weaponActivate, hfe::io::PlayerInputMap, m_weaponActivate)
BF2_AI_WEAPON_FIELD(weaponFire, hfe::io::PlayerInputMap, m_weaponFire)
BF2_CONSOLE_PROPERTY_FN(isThrown, bool, getActiveWeaponTemplate() != 0,
    getActiveWeaponTemplate()->getIsThrown(), consoleWeaponTemplateSetIsThrown, kKitTemplateConsoleTag)
BF2_AI_WEAPON_FIELD(soundSphereRadius, float, m_soundSphereRadius)
BF2_AI_WEAPON_FIELD(exitVelocity, float, m_exitVelocity)
BF2_AI_CONSOLE_DEAD_GETTER_1(getStrength, consoleWeaponTemplateGetStrength, "int",
    getActiveWeaponTemplate() != 0, CombatStrengthType, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setStrength, consoleWeaponTemplateSetStrength,
    getActiveWeaponTemplate() != 0, CombatStrengthType, int, kKitTemplateConsoleTag)
BF2_AI_WEAPON_FIELD(fireRate, int, m_fireRate)
BF2_AI_WEAPON_FIELD(firingPose, SoldierPose, m_firingPose)
BF2_AI_WEAPON_FIELD(optimalRangePercentage, float, m_optimalRangePercentage)
BF2_AI_WEAPON_FIELD(explosionRadius, float, m_explosionRadius)
BF2_AI_WEAPON_FIELD(allowedDeviation, float, m_allowedDeviation)
BF2_AI_WEAPON_FIELD(firesThroughTransparent, bool, m_firesThroughTransparent)
#undef BF2_AI_WEAPON_FIELD

BF2_CONSOLE_OBJECT("kitTemplate", 2, 0)
BF2_CONSOLE_METHOD_2_RET_ACTIVE(create, consoleKitTemplateCreate, std::string,
    KitTemplateManager::m_instance != 0, std::string, KitType, kKitTemplateConsoleTag)
 
BF2_CONSOLE_PROPERTY(active, std::string, KitTemplateManager::m_instance,
    setActive, getActive, kKitTemplateConsoleTag)
 
 
BF2_AI_CONSOLE_DEAD_GETTER_1(getStrategicStrength, getActiveKitTemplate()->getStrategicStrength, "int",
    getActiveKitTemplate() != 0, int, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setStrategicStrength, consoleKitTemplateSetStrategicStrength,
    getActiveKitTemplate() != 0, int, int, kKitTemplateConsoleTag)
BF2_AI_CONSOLE_DEAD_GETTER_1(getBattleStrength, getActiveKitTemplate()->getBattleStrength, "int",
    getActiveKitTemplate() != 0, CombatStrengthType, kKitTemplateConsoleTag)
BF2_CONSOLE_METHOD_2_STATIC_ACTIVE(setBattleStrength, consoleKitTemplateSetBattleStrength,
    getActiveKitTemplate() != 0, CombatStrengthType, int, kKitTemplateConsoleTag)
 
BF2_CONSOLE_METHOD_0_RET_ACTIVE(getType, getActiveKitTemplate()->getType, KitType,
    getActiveKitTemplate() != 0, kKitTemplateConsoleTag)
#undef BF2_AI_CONSOLE_DEAD_GETTER_1
#pragma pop_macro("BF2_CC_CONVERT")

 
 
namespace /* RECON: unverified */ {
void consoleAddAIRadioMessage(std::string name, float modifier, float maxSendPeriod, float receiveTimeToLive)
{
    BFConsole::m_instance->addAIRadioMessage(name, modifier, maxSendPeriod, receiveTimeToLive);
}
}  
BF2_CONSOLE_OBJECT("aiComm", 2, 0)
BF2_CONSOLE_METHOD_4_STATIC_ACTIVE(addAIRadioMessage, consoleAddAIRadioMessage, BFConsole::m_instance != 0,
    std::string, float, float, float, kKitTemplateConsoleTag)

 
 
BF2_CONSOLE_OBJECT("aiCheats", 1, 0)
BF2_CONSOLE_METHOD_1_RET_ACTIVE(code, static_cast<BFConsole*>(BFConsole::getSinglePlayerInstance())->code,
    std::string, BFConsole::getSinglePlayerInstance() != 0, std::string, kKitTemplateConsoleTag)

ConsoleObjectList& kitTemplateConsoleObjects()
/* RECON: unverified */ {
    return consoleBindingList(kKitTemplateConsoleTag);
}

 
 
BFConsole* BFConsole::m_instance = 0;

 
static int stub_60(int*) /* RECON: stub */ { int a[40]; stub_60(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_60(a); } return x+y+z; }  
BFConsole::BFConsole()
    : m_skipBulkClear(false)
    , m_singletonsCreated(false)
    , m_aiEventListener(0)
{
     
    if (!m_instance)
        m_instance = this;

    m_radioMessageTypes.insert(std::make_pair("req_new_order",           static_cast<AIRadioMessageType>(14)));
    m_radioMessageTypes.insert(std::make_pair("defend",                  static_cast<AIRadioMessageType>(15)));
    m_radioMessageTypes.insert(std::make_pair("attack_position",         static_cast<AIRadioMessageType>(16)));
    m_radioMessageTypes.insert(std::make_pair("move",                    static_cast<AIRadioMessageType>(17)));
    m_radioMessageTypes.insert(std::make_pair("bail_out",                static_cast<AIRadioMessageType>(0)));
    m_radioMessageTypes.insert(std::make_pair("get_in",                  static_cast<AIRadioMessageType>(1)));
    m_radioMessageTypes.insert(std::make_pair("req_pickup",              static_cast<AIRadioMessageType>(2)));
    m_radioMessageTypes.insert(std::make_pair("medic",                   static_cast<AIRadioMessageType>(3)));
    m_radioMessageTypes.insert(std::make_pair("need_repair",             static_cast<AIRadioMessageType>(4)));
    m_radioMessageTypes.insert(std::make_pair("roger_that",              static_cast<AIRadioMessageType>(6)));
    m_radioMessageTypes.insert(std::make_pair("negative",                static_cast<AIRadioMessageType>(7)));
    m_radioMessageTypes.insert(std::make_pair("PLAYER_CONFIRM_thankyou", static_cast<AIRadioMessageType>(8)));
    m_radioMessageTypes.insert(std::make_pair("PLAYER_CONFIRM_sorry",    static_cast<AIRadioMessageType>(9)));
    m_radioMessageTypes.insert(std::make_pair("need_ammo",               static_cast<AIRadioMessageType>(10)));
    m_radioMessageTypes.insert(std::make_pair("PLAYER_TACTICS_gogogo",   static_cast<AIRadioMessageType>(11)));
    m_radioMessageTypes.insert(std::make_pair("PLAYER_TACTICS_followme", static_cast<AIRadioMessageType>(12)));
    m_radioMessageTypes.insert(std::make_pair("laserpaint",              static_cast<AIRadioMessageType>(13)));
}

 
 
BFConsole::~BFConsole()
/* RECON: different 33:29262 33:41872 */ {
    if (m_instance == this)
        m_instance = 0;
}

 
 
void BFConsole::createSingletons()
/* RECON: different 33:65762 */ {
    if (!m_singletonsCreated)
    {
        BFTimer* bfTimer = new BFTimer;                                      
        checkPointer(bfTimer);
        BFGameEffector* gameEffector = new BFGameEffector;                   
        checkPointer(gameEffector);
        BFObjectEnvironment* objectEnvironment = new BFObjectEnvironment;    
        checkPointer(objectEnvironment);
        BFPhysics* physics = new BFPhysics;                                  
        checkPointer(physics);
        DebugRenderer* debugRenderer = new DebugRenderer;                    
        checkPointer(debugRenderer);
        AIPlayerFactory* playerFactory = new AIPlayerFactory;                
        checkPointer(playerFactory);
        BFCommander* commander = new BFCommander;                            
        checkPointer(commander);
        BFSquad* squad = new BFSquad;                                        
        checkPointer(squad);
        BFRadioComm* radioComm = new BFRadioComm;                            
        checkPointer(radioComm);
        BFGame* game = new BFGame;                                           
        checkPointer(game);
        AITemplateManager* templateManager = new AITemplateManager;          
        checkPointer(templateManager);
        AITemplatePlugInManager* plugInManager = new AITemplatePlugInManager;    
        checkPointer(plugInManager);
         
        WeaponTemplateManager* weaponTemplates = new WeaponTemplateManager(6);    
        checkPointer(weaponTemplates);
        KitTemplateManager* kitTemplates = new KitTemplateManager;           
        checkPointer(kitTemplates);
        BFGraphCreator* graphCreator = new BFGraphCreator;                   
        checkPointer(graphCreator);

        m_singletonsCreated = true;
    }

    if (!m_aiEventListener)
    {
        AIEventListener* listener = new AIEventListener;                     
        checkPointer(listener);
        m_aiEventListener = listener;
        m_aiEventListener->init();
    }

    AIInstanceServer::updateInstance();
    BFSingletonServer::updateStaticMethods();
    RenderSingletonServer::updateStaticMethods();
}

 
 
void BFConsole::clearSingletons()
/* RECON: different 33:55579 */ {
    if (m_skipBulkClear)
    {
        m_skipBulkClear = false;
    }
    else
    {
         
         
         
        if (CommonSingletonServer::m_iaiGame)
            delete static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame);
        if (CommonSingletonServer::m_iaiGameEffector)
            delete static_cast<IAIGameEffector*>(CommonSingletonServer::m_iaiGameEffector);
        if (CommonSingletonServer::m_iaiObjectEnvironment)
            delete static_cast<IAIObjectEnvironment*>(CommonSingletonServer::m_iaiObjectEnvironment);
        if (CommonSingletonServer::m_iaiPhysics)
            delete static_cast<IAIPhysics*>(CommonSingletonServer::m_iaiPhysics);
         
        if (BFSingletonServer::m_iDebugRenderer)
            delete static_cast<IDebugRenderer*>(BFSingletonServer::m_iDebugRenderer);
        if (CommonSingletonServer::m_iaiPlayerFactory)
            delete static_cast<IAIPlayerFactory*>(CommonSingletonServer::m_iaiPlayerFactory);
        if (CommonSingletonServer::m_iBFTimer)
            delete static_cast<IBFTimer*>(CommonSingletonServer::m_iBFTimer);
        if (CommonSingletonServer::m_iBFCommander)
            delete static_cast<IBFCommander*>(CommonSingletonServer::m_iBFCommander);
        if (CommonSingletonServer::m_iBFSquad)
            delete static_cast<IBFSquad*>(CommonSingletonServer::m_iBFSquad);
        if (CommonSingletonServer::m_iBFGraphCreator)
            delete static_cast<IBFGraphCreator*>(CommonSingletonServer::m_iBFGraphCreator);

        m_singletonsCreated = false;
    }

     
    if (CommonSingletonServer::m_iaiTerrain)
        delete static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain);
    if (CommonSingletonServer::m_iBFCollisionHandler)
        delete static_cast<IBFCollisionHandler*>(CommonSingletonServer::m_iBFCollisionHandler);

     
     
    if (m_aiEventListener)
        delete m_aiEventListener;
    m_aiEventListener = 0;

    BFSingletonServer::updateStaticMethods();
    RenderSingletonServer::updateStaticMethods();
    AIInstanceServer::updateInstance();
}

void BFConsole::aiMainInit()
{
    if (!CommonSingletonServer::m_iaiTerrain)
    {
        BFTerrain* const newTerrain = new BFTerrain(); // [CHOSEN, not recovered] local and its name guessed
        if (!newTerrain) // [CHOSEN, not recovered] checkPointer written out for its stream form
            Debug(DebugTypeError, "AI/AIDLL/AI/AIUtils/checkPointer.h", 46, "").getStream() << "AI::Allocation failed"; // [CHOSEN, not recovered] stands for checkPointer, header file and line literal
    }
    IBFCollisionHandler* collisionHandler = static_cast<IBFCollisionHandler*>(CommonSingletonServer::m_iBFCollisionHandler); // [CHOSEN, not recovered] tested local as in reset, name guessed
    if (!collisionHandler) // [CHOSEN, not recovered] test through local removes alignment padding
    {
        BFCollisionHandler* const newHandler = new BFCollisionHandler(); // [CHOSEN, not recovered] local and its name guessed
        if (!newHandler) // [CHOSEN, not recovered] checkPointer written out for its stream form
            Debug(DebugTypeError, "AI/AIDLL/AI/AIUtils/checkPointer.h", 46, "").getStream() << "AI::Allocation failed"; // [CHOSEN, not recovered] stands for checkPointer, header file and line literal
    }

    IAITerrain* const terrain = static_cast<IAITerrain*>(CommonSingletonServer::m_iaiTerrain); // [CHOSEN, not recovered] local name and cast spelling guessed
    const float worldSizeX = static_cast<float>(terrain->getWorldSizeX()); // [CHOSEN, not recovered] local name guessed
    const float worldSizeZ = static_cast<float>(terrain->getWorldSizeZ()); // [CHOSEN, not recovered] local name guessed

    const double log2SizeX = std::log(static_cast<double>(worldSizeX)) / std::log(2.0); // [CHOSEN, not recovered] unused result, division and name guessed
    const double log2SizeZ = std::log(static_cast<double>(worldSizeZ)) / std::log(2.0); // [CHOSEN, not recovered] unused result, division and name guessed
    (void)log2SizeX; // [CHOSEN, not recovered] silences the unused local
    (void)log2SizeZ; // [CHOSEN, not recovered] silences the unused local

    AIInstanceServer::updateInstance();

    AITemplateManager::m_instance->createWreckTemplates();
}

void BFConsole::reset()
/* RECON: different 33:45423 */ {
    IBFCollisionHandler* collisionHandler = static_cast<IBFCollisionHandler*>(CommonSingletonServer::m_iBFCollisionHandler);
    if (collisionHandler)
        collisionHandler->removeAllProjectiles();
    AITemplateManager* oldTemplateManager = AITemplateManager::m_instance;
    if (oldTemplateManager)
        delete oldTemplateManager;
    AITemplatePlugInManager* oldPlugInManager = AITemplatePlugInManager::m_instance;
    if (oldPlugInManager)
        delete oldPlugInManager;
    WeaponTemplateManager* oldWeaponTemplates = WeaponTemplateManager::m_instance;
    if (oldWeaponTemplates)
        delete oldWeaponTemplates;
    IKitTemplateManager* oldKitTemplates = KitTemplateManager::m_instance;
    if (oldKitTemplates)
        delete oldKitTemplates;

    AITemplateManager* templateManager = new AITemplateManager;              
    checkPointer(templateManager);
    AITemplatePlugInManager* plugInManager = new AITemplatePlugInManager;    
    checkPointer(plugInManager);
    WeaponTemplateManager* weaponTemplates = new WeaponTemplateManager(6);   
    checkPointer(weaponTemplates);
    KitTemplateManager* kitTemplates = new KitTemplateManager;               
    checkPointer(kitTemplates);

    IAIGame* game = static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame);
    if (game)
        game->setIsPrecaching(true);
}

 
 
 
 
 
 
 
void* BFConsole::getSinglePlayerInstance()
{
    return 0;
}

 
 
 
 
 
 
 
void BFConsole::addAIRadioMessage(const std::string& name, float modifier, float maxSendPeriod,
                                  float receiveTimeToLive)
{
    int messageId;
    static_cast<GameLogic*>(gameLogic)->getVoiceMessages()->namesToIds(&messageId, 0, 0, name, "", "");
    BF_ASSERT(messageId != -1); // [CHOSEN, not recovered] guessed assertion condition
    std::map<std::string, AIRadioMessageType>::iterator it = m_radioMessageTypes.find(name);
    BF_ASSERT(it != m_radioMessageTypes.end()); // [CHOSEN, not recovered] guessed assertion condition
    AIRadioMessageSettings settings;
    AIRadioMessageType& type = *reinterpret_cast<AIRadioMessageType*>(settings.m_opaque0); // [CHOSEN, not recovered] guessed cast of an opaque member
    type = it->second;
    settings.m_modifier = modifier;
    settings.m_maxSendPeriod = maxSendPeriod;
    settings.m_receiveTimeToLive = receiveTimeToLive;
    m_messageSettings.insert(std::make_pair(messageId, settings));
    m_messageVoices.insert(std::make_pair(type, messageId));
}

 
 
bool BFConsole::getAIMessageSettings(int voiceId, AIRadioMessageSettings& settings)
{
    std::map<unsigned char, AIRadioMessageSettings>::iterator it = m_messageSettings.find(static_cast<unsigned char>(voiceId));
    if (it == m_messageSettings.end())
        return false;

    settings = it->second;
    return true;
}

 
bool BFConsole::getVoiceFromAiMessageType(AIRadioMessageType type, int& voice)
{
    std::map<AIRadioMessageType, unsigned char>::iterator it = m_messageVoices.find(type);
    if (it == m_messageVoices.end())
        return false;

    voice = it->second;
    return true;
}

 
std::string BFConsole::code(const std::string& command)
{
    std::stringstream result;
    world::IScoreManager* const scores = static_cast<world::IScoreManager*>(world::scoreManager);
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    Debug(DebugTypeError, "AI/AIInterface/Module/BFConsole.cpp", 322, "") << "Does not work";
    if (!player)
    {
        result << "Error, could not find local player.";
        return result.str();
    }

    const unsigned int team = static_cast<unsigned int>(player->getTeam());
    const int tickets = scores->getTeamScore(team)->m_tickets;
    if (equalsIgnoreCase(std::string(command.c_str()), std::string("Tobias.Karlsson")))
    {
        if (game)
            game->queryInterface(IID_IGameServer);
        else
            result << "Error, no game server active.";
         
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.25f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("Jonathan.Gustavsson")))
    {
        if (gameLogic->getGameStatus() != 1)
        {
            result << "Error, game must be running for this command.";
            return result.str();
        }
        IBase* const botManager = 0;
        if (!botManager)
        {
            result << "Error, no active BotManager found.";
            return result.str();
        }
        for (int i = 0; i < tickets; ++i)
            botManager->addRef();
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("Thomas.Skoldenborg")) ||
             equalsIgnoreCase(std::string(command.c_str()), std::string("Thomas.Sk\xF6ldenborg")))
    {
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.33f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("TheAllSeeingEyeOfTheAIProgrammer")))
    {
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.5f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("BotsCanCheatToo")))
    {
        result << "The bots are CHEATING now, be aware.";
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.75f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("ChallengeMyComputer")))
    {
        result << "There goes the FRAME RATE.";
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.75f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("EarthWalk")))
    {
        static_cast<world::IPhysicsSystem*>(world::basicPhysicsSystem)->setGravity(-10.0f);
        result << "GRAVITY set to EARTH. Home sweet home.";
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("MoonWalk")))
    {
        static_cast<world::IPhysicsSystem*>(world::basicPhysicsSystem)->setGravity(-1.67f);
        result << "GRAVITY set to MOON. Let's dance!";
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.75f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("SpaceWalk")))
    {
        static_cast<world::IPhysicsSystem*>(world::basicPhysicsSystem)->setGravity(-0.1f);
        result << "GRAVITY set to SPACE. Better hold on tight!";
        scores->getTeamScore(team)->setTickets(static_cast<int>(tickets * 0.5f));
    }
    else if (equalsIgnoreCase(std::string(command.c_str()), std::string("FUBAR")))
    {
        result << "QWERTY!";
    }
    else
    {
        result << "Trying to cheat? \nShame on you! \n Feel my Wrath.";
        const int remaining = tickets < 2 ? tickets : 1;
        scores->getTeamScore(team)->setTickets(remaining);
    }
     
    for (int i = 0; i < tickets - scores->getTeamScore(team)->m_tickets; ++i)
    {
    }
    return result.str();
}

 
BFModuleCourier::BFModuleCourier()
{
}

 
BFModuleCourier::~BFModuleCourier()
{
}

 
 
void BFModuleCourier::initSingletons()
/* RECON: unverified 33:63697 */ {
    BFConsole::m_instance->createSingletons();
}

void BFModuleCourier::clearSingletons()
/* RECON: unverified 33:50279 */ {
    BFConsole::m_instance->clearSingletons();
}

void BFModuleCourier::aiMainInit()
/* RECON: unverified 33:46828 */ {
    BFConsole::m_instance->aiMainInit();
}

void BFModuleCourier::reset()
/* RECON: unverified 33:42617 */ {
    BFConsole::m_instance->reset();
}

bool BFModuleCourier::getAIMessageSettings(int message, AIRadioMessageSettings& settings)
/* RECON: unverified 33:41697 */ {
    return BFConsole::m_instance->getAIMessageSettings(message, settings);
}

bool BFModuleCourier::getVoiceFromAiMessageType(AIRadioMessageType type, int& voice)
/* RECON: unverified 33:28942 */ {
    return BFConsole::m_instance->getVoiceFromAiMessageType(type, voice);
}

static int stub_80(int*) /* RECON: stub 33:30133 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_80(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_80(a); } return x+y+z; }
IBFModuleCourier::~IBFModuleCourier()
{
    if (CommonSingletonServer::m_iBFModuleCourier == this)
        classManager->unregisterSimpleSingleton("IBFModuleCourier");
}

 
 
 
typedef char BFModuleCourier_is_one_pointer[
    (sizeof(BFModuleCourier) == sizeof(void*)) ? 1 : -1];

}  
}  
}  

 
BF2_CONSOLE_OBJECT("aiCheats", 1, 0)
