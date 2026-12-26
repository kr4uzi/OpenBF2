/* RECON: partial */ #line 1 "Game/Objects/Game/ControlPoint.cpp"
 

#include "ControlPointTemplate.h"
#include "../../Core/ConsoleVectorCopy.h"

#include "../../Core/Ids.h"
#include "../../Core/Debug.h"
#include "../../IO/Stream/IStream.h"
#include <cmath>
#include <sstream>

 
#include "IObject.h"                                           
#include "Game/ControlPoint.h"                                 
#include "../IGameLogic.h"                                     
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
ControlPointTemplate::ControlPointTemplate()
/* RECON: different 33:43536 33:63240 */ {
    m_refCount = 1;                               
    radius = 1.0f;                                
    startTeam = 0;                                
     
    controlPointId = -1;                          
    timeToGetControl = 10.0f;                     
    timeToLoseControl = 10.0f;                    

    disableIfEnemyInsideRadius = false;           
    disableWhenLosingControl = false;             
    loseControlWhenEnemyClose = true;             
    loseControlWhenNotClose = false;              
    unableToChangeTeam = false;                   
    minNrToTakeControl = 1;                       
    isUnstrategicControlPoint = false;            
    isHemisphere = false;                         
    onlyTakeableByTeam = 0;                       
    areaValueTeam1 = 0;                           
    areaValueTeam2 = 0;                           
    enemyTicketLossWhenCaptured = 0;              
    showOnMinimap = true;                         
    groupId = -1;                                 

     
     
    m_supplyValueNeeded[0] = 0;                   
    m_supplyValueNeeded[1] = 0;                   
    m_supplyValue[0] = 0;                         
    m_supplyValue[1] = 0;                         

    hoistFlag = true;                             
     

    hoistMinMax.x = 0.2f;                         
    hoistMinMax.y = 0.9f;                         
    signalTriggerId = -1;                         
    radiusOffset.x = 0.0f;                        
    radiusOffset.y = 0.0f;                        
    radiusOffset.z = 0.0f;                        
    forSoldierOnly = false;                       
    hasGreyCapturingState = false;                
    minimapNameOffset.x = 0.0f;                   
    minimapNameOffset.y = 0.0f;                   

     
     
     
    m_networkableInfo.assign("ControlPointInfo");

    updateFlags(0x50, 0);                         
                                                  

     
    if (m_materialVector.size() < 2)
        m_materialVector.resize(2);
    m_materialVector[0] = std::make_pair(std::string("Rock_or_concrete"), 78u);
    m_materialVector[1] = std::make_pair(std::string("Metal_solid"), 21u);
}

 
 
ControlPointTemplate::~ControlPointTemplate() /* RECON: different 33:36800 */ {}

unsigned int ControlPointTemplate::getClassID() const { return CID_ControlPointTemplate; }

void* ControlPointTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_ControlPointTemplate)
        return this;
    return BundleTemplate::queryImplementation(classId);
}

 
void* ControlPointTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)                    return const_cast<ControlPointTemplate*>(this);
    if (iid == IID_IObjectTemplate)          return const_cast<ControlPointTemplate*>(this);
     
     
    if (iid == IID_ISimpleObjectTemplate)
        return static_cast<ISimpleObjectTemplate*>(const_cast<ControlPointTemplate*>(this));
    if (iid == IID_IBundleTemplate)
        return static_cast<IBundleTemplate*>(const_cast<ControlPointTemplate*>(this));
    if (iid == IID_IControlPointTemplate)
        return static_cast<IControlPointTemplate*>(const_cast<ControlPointTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<ControlPointTemplate*>(this));
    return 0;
}

void ControlPointTemplate::addRef()  { ++m_refCount; }
int  ControlPointTemplate::getRef()  { return m_refCount; }
int  ControlPointTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
void ControlPointTemplate::mapMaterial(unsigned int, const std::string&, unsigned int) {}

 
 
void  ControlPointTemplate::setStartTeam(int v)                 { startTeam = v; }
int   ControlPointTemplate::getStartTeam() const                { return startTeam; }
void  ControlPointTemplate::setRadius(float v)                  { radius = v; }
float ControlPointTemplate::getRadius() const                   { return radius; }

 
 
 
void ControlPointTemplate::setControlPointName(std::string v)   { controlPointName.assign(v); }
const std::string& ControlPointTemplate::getControlPointName()  { return controlPointName; }

void ControlPointTemplate::setControlPointId(int v)             { controlPointId = v; }
int  ControlPointTemplate::getControlPointId()                  { return controlPointId; }

void ControlPointTemplate::setDisableIfEnemyInsideRadius(bool v){ disableIfEnemyInsideRadius = v; }
bool ControlPointTemplate::getDisableIfEnemyInsideRadius()      { return disableIfEnemyInsideRadius; }
void ControlPointTemplate::setDisableWhenLosingControl(bool v)  { disableWhenLosingControl = v; }
bool ControlPointTemplate::getDisableWhenLosingControl()        { return disableWhenLosingControl; }
void ControlPointTemplate::setLoseControlWhenEnemyClose(bool v) { loseControlWhenEnemyClose = v; }
bool ControlPointTemplate::getLoseControlWhenEnemyClose()       { return loseControlWhenEnemyClose; }
void ControlPointTemplate::setLoseControlWhenNotClose(bool v)   { loseControlWhenNotClose = v; }
bool ControlPointTemplate::getLoseControlWhenNotClose()         { return loseControlWhenNotClose; }

void  ControlPointTemplate::setTimeToGetControl(float v)        { timeToGetControl = v; }
float ControlPointTemplate::getTimeToGetControl()               { return timeToGetControl; }
void  ControlPointTemplate::setTimeToLoseControl(float v)       { timeToLoseControl = v; }
float ControlPointTemplate::getTimeToLoseControl()              { return timeToLoseControl; }
void  ControlPointTemplate::setUnableToChangeTeam(bool v)       { unableToChangeTeam = v; }
bool  ControlPointTemplate::getUnableToChangeTeam() const       { return unableToChangeTeam; }

void ControlPointTemplate::setOnlyTakeableByTeam(unsigned int v){ onlyTakeableByTeam = v; }
unsigned int ControlPointTemplate::getOnlyTakeableByTeam()      { return onlyTakeableByTeam; }
void ControlPointTemplate::setMinNrToTakeControl(unsigned int v){ minNrToTakeControl = v; }
unsigned int ControlPointTemplate::getMinNrToTakeControl()      { return minNrToTakeControl; }

void ControlPointTemplate::setIsUnstrategicControlPoint(bool v) { isUnstrategicControlPoint = v; }
bool ControlPointTemplate::getIsUnstrategicControlPoint()       { return isUnstrategicControlPoint; }

void ControlPointTemplate::setAreaValueTeam1(unsigned int v)    { areaValueTeam1 = v; }
unsigned int ControlPointTemplate::getAreaValueTeam1()          { return areaValueTeam1; }
void ControlPointTemplate::setAreaValueTeam2(unsigned int v)    { areaValueTeam2 = v; }
unsigned int ControlPointTemplate::getAreaValueTeam2()          { return areaValueTeam2; }

void ControlPointTemplate::setEnemyTicketLossWhenCaptured(int v){ enemyTicketLossWhenCaptured = v; }
int  ControlPointTemplate::getEnemyTicketLossWhenCaptured()     { return enemyTicketLossWhenCaptured; }
void ControlPointTemplate::setShowOnMinimap(bool v)             { showOnMinimap = v; }
bool ControlPointTemplate::getShowOnMinimap()                   { return showOnMinimap; }
void ControlPointTemplate::setSignalTriggerId(int v)            { signalTriggerId = v; }
int  ControlPointTemplate::getSignalTriggerId() const           { return signalTriggerId; }

 
void ControlPointTemplate::setRadiusOffset(const Vec3& v)       /* RECON: different 33:42895 */ { radiusOffset = v; }
Vec3 ControlPointTemplate::getRadiusOffset()                    /* RECON: different 33:62704 */ { return radiusOffset; }

void ControlPointTemplate::setGroupId(int v)                    { groupId = v; }
int  ControlPointTemplate::getGroupId()                         { return groupId; }

void ControlPointTemplate::setHoistFlag(bool v)                 { hoistFlag = v; }
bool ControlPointTemplate::getHoistFlag()                       { return hoistFlag; }

void ControlPointTemplate::setFlagTemplateTeam0(std::string v)  { m_flagTemplateTeam[0].assign(v); }
const std::string& ControlPointTemplate::getFlagTemplateTeam0() { return m_flagTemplateTeam[0]; }
void ControlPointTemplate::setFlagTemplateTeam1(std::string v)  { m_flagTemplateTeam[1].assign(v); }
const std::string& ControlPointTemplate::getFlagTemplateTeam1() { return m_flagTemplateTeam[1]; }
void ControlPointTemplate::setFlagTemplateTeam2(std::string v)  { m_flagTemplateTeam[2].assign(v); }
const std::string& ControlPointTemplate::getFlagTemplateTeam2() { return m_flagTemplateTeam[2]; }

void ControlPointTemplate::setHoistMinMax(Vec2 v)
{
    float x = v.x;
    float y = v.y;
    hoistMinMax.x = x;
    hoistMinMax.y = y;
}
Vec2 ControlPointTemplate::getHoistMinMax()                     { return Vec2(hoistMinMax.x, hoistMinMax.y); }

void ControlPointTemplate::setIsHemisphere(bool v)              { isHemisphere = v; }
bool ControlPointTemplate::getIsHemisphere()                    { return isHemisphere; }
void ControlPointTemplate::setForSoldierOnly(bool v)            { forSoldierOnly = v; }
bool ControlPointTemplate::getForSoldierOnly()                  { return forSoldierOnly; }
void ControlPointTemplate::setHasGreyCapturingState(bool v)     { hasGreyCapturingState = v; }
bool ControlPointTemplate::getHasGreyCapturingState()           { return hasGreyCapturingState; }

void ControlPointTemplate::setMinimapNameOffset(Vec2 v)
{
    float x = v.x;
    float y = v.y;
    minimapNameOffset.x = x;
    minimapNameOffset.y = y;
}
Vec2 ControlPointTemplate::getMinimapNameOffset()
{
    float x = minimapNameOffset.x;
    float y = minimapNameOffset.y;
    return Vec2(x, y);
}
#if !DEDICATED
 
void ControlPointTemplate::setMinimapNameOffsetValue(const Vec2& value)
/* RECON: unverified */ {
    const __typeof__(copyConsoleVector(value)) copy = copyConsoleVector(value);
    minimapNameOffset.y = copy.y;
    std::memcpy(&minimapNameOffset.x, &copy.x, sizeof(float));
}
#endif

 
 
int ControlPointTemplate::getSupplyValueNeeded(int team)
{
    if (static_cast<unsigned int>(team - 1) > 1)
        return -1;
    return m_supplyValueNeeded[team - 1];
}

int ControlPointTemplate::getSupplyValue(int team)
{
    if (static_cast<unsigned int>(team - 1) > 1)
        return -1;
    return m_supplyValue[team - 1];
}

void ControlPointTemplate::removeSupplyGroupNeeded(int team, int group)
/* RECON: different 33:51337 */ {
    if (static_cast<unsigned int>(team - 1) > 1)
        return;

    std::vector<SupplyGroup>& v = m_supplyGroupsNeeded[team - 1];
    for (std::vector<SupplyGroup>::iterator i = v.begin(); i != v.end(); ++i)
        if (i->group == group)
        {
            v.erase(i);
            return;                               
        }
}

 
std::list<int> ControlPointTemplate::getSupplyGroupNeeded(int team)
{
    std::list<int> out;
    for (std::vector<SupplyGroup>::iterator i = m_supplyGroupsNeeded[team - 1].begin();
         i != m_supplyGroupsNeeded[team - 1].end(); ++i)
        out.insert(out.end(), i->group);
    return out;
}

 
 
 
 
 
 
void ControlPointTemplate::addSupplyGroupNeeded(int team, int group, bool needed)
/* RECON: different 33:37161 */ {
    if (static_cast<unsigned int>(team - 1) > 1)
        return;

    for (std::vector<SupplyGroup>::iterator i = m_supplyGroupsNeeded[team - 1].begin();
         i != m_supplyGroupsNeeded[team - 1].end(); ++i)
        if (i->group == group)
        {
            Debug(DEBUGTYPE_6, "Game/Objects/Game/ControlPoint.cpp", 616)
                << "Supply group " << group << " already added.";
            return;
        }

    SupplyGroup g;
    g.group = group;
    g.needed = needed;
    m_supplyGroupsNeeded[team - 1].push_back(g);
}

 
 
void ControlPointTemplate::preCache() const
{
    ObjectTemplate::preCache();                   

    for (int team = 0; team <= 2; ++team)
    {
        std::string name = m_flagTemplateTeam[team].empty()
                         ? gameLogic->getTeamFlag(team)
                         : m_flagTemplateTeam[team];

        IObjectTemplate* t = objectTemplateManager->getTemplate(name);
        IObject* obj = t ? t->createObject() : 0;                     
        if (obj)
        {
            obj->init();                                              
            obj->forceDestroy();                                      
        }
    }
}


 
IObject* ControlPointTemplate::createObject() const
{
    return new ControlPoint(this);
}

 
 
static inline bool isNearlyEqual(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    const float eps = 1.19209290e-7f;
    return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
}

static inline bool isNearlyEqual(const Vec2& a, const Vec2& b)
/* RECON: unverified */ {
    const float eps = 1.19209290e-7f;
    return std::fabs(a.x - b.x) + std::fabs(a.y - b.y) <= eps;
}

bool ControlPointTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:14879 */ {
    if (!BundleTemplate::makeScript(stream)) return false;
    std::ostringstream out;
    if (!m_templateName.empty()) out << "ObjectTemplate.setControlPointName " << m_templateName << std::endl;
    if (radius != 1.0f) out << "ObjectTemplate.radius " << radius << std::endl;
    if (!isNearlyEqual(radiusOffset, Vec3(0.0f, 0.0f, 0.0f)))
        out << "ObjectTemplate.radiusOffset " << radiusOffset.x << '/' << radiusOffset.y << '/' << radiusOffset.z << std::endl;
    if (startTeam) out << "ObjectTemplate.team " << startTeam << std::endl;
    if (controlPointId != -1) out << "ObjectTemplate.controlPointId " << controlPointId << std::endl;
    if (areaValueTeam1) out << "ObjectTemplate.areaValueTeam1 " << areaValueTeam1 << std::endl;
    if (areaValueTeam2) out << "ObjectTemplate.areaValueTeam2 " << areaValueTeam2 << std::endl;
    if (enemyTicketLossWhenCaptured) out << "ObjectTemplate.enemyTicketLossWhenCaptured " << enemyTicketLossWhenCaptured << std::endl;
    if (timeToGetControl != 10.0f) out << "ObjectTemplate.timeToGetControl " << timeToGetControl << std::endl;
    if (timeToLoseControl != 10.0f) out << "ObjectTemplate.timeToLoseControl " << timeToLoseControl << std::endl;
    if (disableIfEnemyInsideRadius) out << "ObjectTemplate.disableIfEnemyInsideRadius " << disableIfEnemyInsideRadius << std::endl;
    if (disableWhenLosingControl) out << "ObjectTemplate.disableWhenLosingControl " << disableWhenLosingControl << std::endl;
    if (loseControlWhenEnemyClose != true) out << "ObjectTemplate.loseControlWhenEnemyClose " << loseControlWhenEnemyClose << std::endl;
    if (loseControlWhenNotClose) out << "ObjectTemplate.loseControlWhenNotClose " << loseControlWhenNotClose << std::endl;
    if (minNrToTakeControl != 1) out << "ObjectTemplate.minNrToTakeControl " << minNrToTakeControl << std::endl;
    if (unableToChangeTeam) out << "ObjectTemplate.unableToChangeTeam " << unableToChangeTeam << std::endl;
    if (showOnMinimap != true) out << "ObjectTemplate.showOnMinimap " << showOnMinimap << std::endl;
    if (isUnstrategicControlPoint) out << "ObjectTemplate.isUnstrategicControlPoint " << isUnstrategicControlPoint << std::endl;
    if (isHemisphere) out << "ObjectTemplate.isHemisphere " << isHemisphere << std::endl;
    if (forSoldierOnly) out << "ObjectTemplate.ForSoldierOnly " << forSoldierOnly << std::endl;
    if (hasGreyCapturingState) out << "ObjectTemplate.HasGreyCapturingState 1" << std::endl;
     
    if (!isNearlyEqual(minimapNameOffset, Vec2(0.0f, 0.0f)))
        out << "ObjectTemplate.MinimapNameOffset " << minimapNameOffset.x << '/' << minimapNameOffset.y << std::endl;
    if (groupId != -1) out << "ObjectTemplate.supplyGroupId " << groupId << std::endl;
    if (signalTriggerId != -1) out << "ObjectTemplate.signalTriggerId " << signalTriggerId << std::endl;
    for (int team = 0; team < 2; ++team)
    {
        for (std::vector<SupplyGroup>::iterator it = m_supplyGroupsNeeded[team].begin(); it != m_supplyGroupsNeeded[team].end(); ++it)
            out << "ObjectTemplate.supplyGroupNeeded " << team + 1 << ' ' << it->group << ' ' << it->needed << std::endl;
        if (m_supplyValueNeeded[team]) out << "ObjectTemplate.supplyValueNeededTeam" << team + 1 << ' ' << m_supplyValueNeeded[team] << std::endl;
        if (m_supplyValue[team]) out << "ObjectTemplate.supplyValueTeam" << team + 1 << ' ' << m_supplyValue[team] << std::endl;
    }
    if (hoistFlag != true) out << "ObjectTemplate.hoistFlag " << hoistFlag << std::endl;
    out << "ObjectTemplate.hoistMinMax " << hoistMinMax.x << '/' << hoistMinMax.y << std::endl;
    for (int team = 0; team < 3; ++team)
        if (!m_flagTemplateTeam[team].empty()) out << "ObjectTemplate.flagTemplateTeam" << team << ' ' << m_flagTemplateTeam[team] << std::endl;
    const std::string text = out.str();
    stream->write(text.c_str(), static_cast<unsigned int>(text.size()));
    return true;
}

}  
}  
}  
