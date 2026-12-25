/* RECON: partial 33:1232 */ #line 1 "Game/Objects/Game/ControlPoint.cpp"
 

#include "ControlPoint.h"
#include "../ObjectTickArithmetic.h"
#include "TriggerManager.h"

#include "../../../Core/Ids.h"
#include "../../IGame.h"                      
#include "../../IGameLogic.h"                 
#include "../../SingletonServer.h"            
#include "../ObjectLayoutAccess.h"            
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../../../Scene/Object/ObjectUtil.h"                                
#include "../../../Core/Debug.h"
#include "../../../Core/System.h"             
#include "../../../Scene/Object/PlayerManager.h"    
#include "../../GameLogic/SpawnSystem/SpawnManager.h"    
#include "../../GameLogic/SpawnSystem/SpawnGroup.h"      
#include "../../Common/GameEvent.h"           
#include "../../Python/PythonHost.h"          
#include "../../Python/PyRef.h"
#include "../IObjectSpawner.h"                
#include "../IPlayer.h"                       
#include "../../../Math/LocalBoundingBox.h"   
#include <cmath>

namespace dice {
namespace hfe {
namespace world {

}  
extern IBase* spawnManager;                   
namespace world {

 
ControlPoint::ControlPoint(const ControlPointTemplate* objectTemplate)
    : Bundle(objectTemplate)
     
    , m_capturingState(0)
/* RECON: different 33:28432 33:65744 */ {
    m_refCount = 1;                                   
    m_template = objectTemplate;                      
    m_team = objectTemplate->getStartTeam();          

    m_takeOverChangePerSecond = 0.0f;                 
    m_takeOverChangeTime = 0.0f;                      
    m_takeOverCounter = 0.0f;                         
    m_isNeutral = false;                              
     
     
     
     
    m_currentFlagTeam = 0;                            
    m_allowCaptureByTeam[0] = true;                   
    m_allowCaptureByTeam[1] = true;                   
    m_flagPoleHeight = 3.0f;                          
    m_player = -1;                                    

    if (game->queryInterface(IID_IGameServer))
    {
        Object::updateFlags(0x800, 0);                
    }
    else if (!objectTemplate->getUnableToChangeTeam())    
    {
        m_team = -1;                                  
    }

    Object::updateFlags(0x602, 1);                    
}

 
 
ControlPoint::~ControlPoint() /* RECON: different 33:21368 33:27117 33:42218 */ {}

void ControlPoint::addRef()  { ++m_refCount; }
int  ControlPoint::getRef()  { return m_refCount; }
int  ControlPoint::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

 
 
 
void* ControlPoint::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)   return const_cast<ControlPoint*>(this);
    if (iid == IID_IObject) return const_cast<ControlPoint*>(this);
    if (iid == IID_IControlPoint)
        return static_cast<IControlPoint*>(const_cast<ControlPoint*>(this));    
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<ControlPoint*>(this));    
    return 0;
}

 
void ControlPoint::init()
/* RECON: unverified 33:39714 */ {
    typedef object_detail::LayoutAccess L;

    Bundle::init();
    L::createdOnLoad(this) = true;                    

    gameLogic->addControlPoint(this, m_template->groupId);        

    INametagManager* nametagManager = SingletonServer::m_iNametagManager;
    if (nametagManager)
        nametagManager->addTouchItem(this);

    addFlags();

    if (game->queryInterface(IID_IGameServer))
        updateFlags(0x602, 1);                        
}

 
 
 
 
 
 
void ControlPoint::addFlags()
/* RECON: different 33:56667 */ {
    for (int i = 0; i <= 2; ++i)
    {
        const std::string& name = m_template->m_flagTemplateTeam[i].empty()
                                ? gameLogic->getTeamFlag(i)
                                : m_template->m_flagTemplateTeam[i];

        IObjectTemplate* t = objectTemplateManager->getTemplate(name);
        IObject* flag = t ? t->createObject() : 0;
        m_flagObjects[i] = flag;

        if (flag)
        {
            flag->init();                             
            addChild(flag);                           
            Vec3 pos;
            pos.x = 0.0f;
            pos.y = m_template->hoistMinMax.y * m_flagPoleHeight;
            pos.z = 0.0f;
            flag->setRelativePosition(pos);           
        }
    }

    setFlag(m_team, true);                            
}

 
 
 
 
 
 
void ControlPoint::setFlag(int team, bool raise)
/* RECON: different 33:11887 */ {
    if (team == m_currentFlagTeam && !raise)
        return;

    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(this);

    for (int i = 0; i <= 2; ++i)
        if (m_flagObjects[i])
            m_flagObjects[i]->updateFlags(1, 0);      

    if (static_cast<unsigned int>(team) <= 2)
    {
        if (m_flagObjects[team])
            m_flagObjects[team]->updateFlags(0, 1);   

        m_currentFlagTeam = team;

        if (m_template->signalTriggerId != -1)
        {
            if (triggerManager)
                triggerManager->handleEvent(TriggerType_ControlPoint, this, m_template->signalTriggerId);
        }

        m_capturingState = team;                      
        updateFlagPosition();
    }
}

 
 
void ControlPoint::updateFlagPosition()
/* RECON: different 33:13004 */ {
    if (m_flagPoleHeight == 3.0f && !game->queryInterface(IID_IGameServer))
        m_flagPoleHeight = getFullBoundingBox()->m_max.y;                     

    IObject* flag = m_flagObjects[m_currentFlagTeam];
    if (!flag)
        return;

#if !(DEDICATED && !defined(_MSC_VER))
    const float span = m_template->hoistMinMax.y - m_template->hoistMinMax.x;
    float t = m_takeOverCounter;
    if (t < 0.0f)      t = 0.0f;
    else if (t > 1.0f) t = 1.0f;
#endif

    Vec3 pos;
    pos.x = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
    pos.y = object_tick_arithmetic::flagHeight(m_takeOverCounter,
        m_template->hoistMinMax.x,m_template->hoistMinMax.y,m_flagPoleHeight);
#else
    pos.y = (t * span + m_template->hoistMinMax.x) * m_flagPoleHeight;
#endif
    pos.z = 0.0f;
    flag->setRelativePosition(pos);
}

 
int ControlPoint::getControlerId()
{
    return m_template->controlPointId;
}

int   ControlPoint::getTeam()                          { return m_team; }                         
float ControlPoint::getTakeOverChangePerSecond() const { return m_takeOverChangePerSecond; }      
float ControlPoint::getTakeOverCounter()               { return m_takeOverCounter; }              
void  ControlPoint::setCapturingState(int state)       { m_capturingState = state; }              
int   ControlPoint::getCapturingState() const          { return m_capturingState; }
void  ControlPoint::setPlayer(int player)              { m_player = player; }                     
int   ControlPoint::getPlayer()                        { return m_player; }
int   ControlPoint::getFlag() const                    { return m_currentFlagTeam; }              

 
 
 
bool ControlPoint::getAllowCaptureByTeam(int team)
{
    if (static_cast<unsigned int>(team - 1) <= 1u)
        return m_allowCaptureByTeam[team - 1];
    return false;
}
void ControlPoint::setAllowCaptureByTeam(int team, bool allow)
{
    if (static_cast<unsigned int>(team - 1) <= 1u)
        m_allowCaptureByTeam[team - 1] = allow;
}

 
bool ControlPoint::getShowOnMinimap()
{
    return m_template->showOnMinimap;
}

 
void ControlPoint::destroy(bool force)
/* RECON: unverified 33:17862 */ {
    gameLogic->removeControlPoint(this);              

    INametagManager* nametagManager = SingletonServer::m_iNametagManager;
    if (nametagManager)
        nametagManager->removeItem(2, this);

    SimpleObject::destroy(force);
}

 
void ControlPoint::initNetworkableComp()
/* RECON: different 33:34423 */ {
    if (m_template && !m_template->getNetworkableInfo().empty()
        && !setNetworkableComp(this, CID_ControlPointNetworkable))
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/ControlPoint.cpp", 147, __FUNCTION__)
            << "Failed to create ControlPointNetworkable";
    }
}

 

 
namespace {
 
 
 
const unsigned int kHudControlPointCaptured = 64;
const unsigned int kHudControlPointLost     = 65;
 
 
const int kScriptEventControlPointStatus = 25;
}  

 
 
 
 
void ControlPoint::handleUpdate(float dt, unsigned int)
/* RECON: different 33:39301 */ {
    if (!game->queryInterface(IID_IGameServer))
        return;
    if (gameLogic->getGameStatus() != 1)
        return;
    if (!(fabsf(m_takeOverChangePerSecond) > 9.9999997e-6f))     
        return;
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__(object_tick_arithmetic::capture(m_takeOverChangePerSecond,dt,
        m_takeOverCounter,m_takeOverCounter)) counter = object_tick_arithmetic::capture(m_takeOverChangePerSecond,dt,
        m_takeOverCounter,m_takeOverCounter);
#else
    const float counter = m_takeOverChangePerSecond * dt + m_takeOverCounter;    
    m_takeOverCounter = counter;
#endif
    if (counter > 1.0f)
    {
        m_takeOverCounter = 1.0f;
        m_takeOverChangePerSecond = 0.0f;
        IObject* self = this;
        python::PyRef args = python::buildArgs(self, 1);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(kScriptEventControlPointStatus), args.get());
    }
#if DEDICATED && !defined(_MSC_VER)
    else if (!(counter < (0)))  
#else
    else if (counter >= 0.0f)
#endif
    {
        updateFlagPosition();
        return;
    }
    else
    {
        m_takeOverCounter = 0.0f;
        m_takeOverChangePerSecond = 0.0f;
        IObject* self = this;
        python::PyRef args = python::buildArgs(self, 0);
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(kScriptEventControlPointStatus), args.get());
    }
    updateFlagPosition();
}

 
 
void ControlPoint::setTeam(unsigned int team)
/* RECON: different 33:32332 */ {
    if (gameLogic->getGameStatus() == 1 && m_team != -1 && gameLogic->isServer())
    {
        IPlayer* localHuman = playerManager->getLocalHumanPlayer();           
        int payload[2];
        payload[0] = getControlerId();
        payload[1] = m_player;                                                
        bool notifyEveryone = false;
        bool notifyOldTeam  = false;
        if (team != 0)
            notifyEveryone = (m_team == 0);
        else if (m_team == 0)
            notifyEveryone = true;
        else
            notifyOldTeam = true;

        if (notifyEveryone)
        {
            const std::list<IPlayer*>& players = playerManager->getPlayers();           
            if (!players.empty())
            {
                for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
                {
                    IPlayer* player = *it;
                    if (!player)
                        continue;
                    const unsigned int id = (static_cast<unsigned int>(player->getTeam()) == team)
                                          ? kHudControlPointCaptured : kHudControlPointLost;
                    PostRemoteEvent* event = new PostRemoteEvent(ECHud, id, localHuman == player, payload, 8, 0.0f);
                    game->sendGameEventIfPlaying(static_cast<unsigned int>(player->getId()), event);    
                }
            }
        }
        else if (notifyOldTeam)
        {
            const std::list<IPlayer*>& players = playerManager->getPlayers(m_team);    
            if (!players.empty())
            {
                for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
                {
                    IPlayer* player = *it;
                    if (!player)
                        continue;
                    PostRemoteEvent* event = new PostRemoteEvent(ECHud, kHudControlPointLost, localHuman == player, payload, 8, 0.0f);
                    game->sendGameEventIfPlaying(static_cast<unsigned int>(player->getId()), event);
                }
            }
        }
    }

    m_team = static_cast<int>(team);                                          
    if (SingletonServer::m_iNametagManager)
        SingletonServer::m_iNametagManager->addTouchItem(this);               
    if (!gameLogic->isServer())
        return;
    m_takeOverChangePerSecond = 0.0f;                                         

    const std::map<int, ISpawnGroup*>& groups = static_cast<SpawnManager*>(spawnManager)->getSpawnGroups();    
    for (std::map<int, ISpawnGroup*>::const_iterator it = groups.begin(); it != groups.end(); ++it)
    {
        ISpawnGroup* group = it->second;
        if (group->getControlPointId() == static_cast<unsigned int>(m_template->controlPointId))    
            group->setTeam(m_team);                                           
    }
    const std::map<unsigned int, IObject*>& spawners =
        *static_cast<const std::map<unsigned int, IObject*>*>(gameLogic->getObjectSpawnerMap());    
    for (std::map<unsigned int, IObject*>::const_iterator it = spawners.begin(); it != spawners.end(); ++it)
    {
        IObjectSpawner* spawner = static_cast<IObjectSpawner*>(it->second->queryInterface(IID_IObjectSpawner));
        if (spawner->getControlPointId() == m_template->controlPointId)       
            spawner->setTeam(m_team);                                         
    }
}

 
 
 
 
void ControlPoint::reset()
/* RECON: different 33:18546 */ {
    setTeam(static_cast<unsigned int>(m_template->getStartTeam()));          
    m_takeOverCounter = (m_team != 0) ? 1.0f : 0.0f;                         
    m_takeOverChangePerSecond = 0.0f;                                         
    m_isNeutral = (m_team == 0);                                              
    setFlag(m_team, true);                                                    
    m_flagPoleHeight = getFullBoundingBox()->m_max.y;                         
    updateFlagPosition();
}

 
 
void ControlPoint::removeFlags()
{
    for (int i = 0; i <= 2; ++i)
    {
        if (m_flagObjects[i])
        {
            removeChild(m_flagObjects[i]);                                    
            m_flagObjects[i]->destroy(true);                                  
        }
    }
}

void ControlPoint::refreshFlags()
{
    removeFlags();
    addFlags();
}

 
 
 
void ControlPoint::setTakeOverChangePerSecond(float rate)
{
    if (m_takeOverCounter >= 1.0f && rate > 0.0f)
        return;
#if DEDICATED && !defined(_MSC_VER)
     
    if (!(m_takeOverCounter <= 0.0f) || !(rate < 0.0f))
#else
    if (0.0f < m_takeOverCounter || 0.0f <= rate)
#endif
    {
        m_takeOverChangePerSecond = rate;                                     
#if DEDICATED && !defined(_MSC_VER)
        m_takeOverChangeTime=((float)((WorldPref::getWorldTime())));
#else
        m_takeOverChangeTime = static_cast<float>(WorldPref::getWorldTime());  
#endif
    }
}

 
 
float ControlPoint::getTimeUntilTakeOver()
/* RECON: different 33:51727 */ {
    if (m_takeOverChangePerSecond == 0.0f)
        return -1.0f;
    float extrapolated = 0.0f;
    if (!gameLogic->isServer())
    {
        const float now = static_cast<float>(WorldPref::getWorldTime());
        extrapolated = (now - m_takeOverChangeTime) * m_takeOverChangePerSecond;
    }
    return (1.0f - (extrapolated + m_takeOverCounter)) / fabsf(m_takeOverChangePerSecond);
}

 
 
unsigned int ControlPoint::getAreaValueTeam1() { return m_isNeutral ? m_template->areaValueTeam1 : 0u; }    
unsigned int ControlPoint::getAreaValueTeam2() { return m_isNeutral ? m_template->areaValueTeam2 : 0u; }    

 
bool ControlPoint::getSupplyGroupsNeeded(int team, std::vector<SupplyGroup>& out)
{
    if (static_cast<unsigned int>(team - 1) <= 1u)
    {
        out = m_template->m_supplyGroupsNeeded[team - 1];                     
        return true;
    }
    return false;
}

 
std::string ControlPoint::getName()
/* RECON: different 33:15010 */ {
    return std::string(m_template->getName());                                
}

}  
}  
}  
/* RECON: missing 33:10614 dice::hfe::world::ControlPointTemplate::setDisableIfEnemyInsideRadius */
/* RECON: missing 33:11479 dice::hfe::world::ControlPointTemplate::addRef */
/* RECON: missing 33:11504 dice::hfe::world::ControlPointTemplate::setHoistFlag */
/* RECON: missing 33:11568 dice::hfe::world::ControlPointTemplate::getShowOnMinimap */
/* RECON: missing 33:12673 _ZThn380_N4dice3hfe5world20ControlPointTemplate15getIsHemisphereEv */
/* RECON: missing 33:12679 dice::hfe::world::ControlPointTemplate::setFlagTemplateTeam2 */
/* RECON: missing 33:13121 _ZThn380_N4dice3hfe5world20ControlPointTemplate9setRadiusEf */
/* RECON: missing 33:14207 _ZNSt6vectorISt4pairISsjESaIS1_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS1_S3_EEjRKS1_ */
/* RECON: missing 33:14236 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getFlagTemplateTeam0Ev */
/* RECON: missing 33:14503 _ZThn380_N4dice3hfe5world20ControlPointTemplate19setTimeToGetControlEf */
/* RECON: missing 33:15062 dice::hfe::world::ControlPointTemplate::setIsHemisphere */
/* RECON: missing 33:15071 dice::hfe::world::ControlPointTemplate::getFlagTemplateTeam1 */
/* RECON: missing 33:15218 dice::hfe::world::ControlPointTemplate::queryInterface */
/* RECON: missing 33:15350 _ZThn380_NK4dice3hfe5world20ControlPointTemplate18getSignalTriggerIdEv */
/* RECON: missing 33:16942 _ZThn48_N4dice3hfe5world20ControlPointTemplate6addRefEv */
/* RECON: missing 33:17300 _ZThn380_N4dice3hfe5world20ControlPointTemplate30setEnemyTicketLossWhenCapturedEi */
/* RECON: missing 33:17331 dice::hfe::world::ControlPointTemplate::~ControlPointTemplate */
/* RECON: missing 33:17806 dice::hfe::world::ControlPointTemplate::setMinimapNameOffset */
/* RECON: missing 33:17906 _ZThn380_N4dice3hfe5world20ControlPointTemplate24setHasGreyCapturingStateEb */
/* RECON: missing 33:18175 dice::hfe::world::ControlPointTemplate::setTimeToLoseControl */
/* RECON: missing 33:18807 dice::hfe::world::ControlPointTemplate::getSignalTriggerId */
/* RECON: missing 33:18986 _ZThn380_N4dice3hfe5world20ControlPointTemplate7releaseEv */
/* RECON: missing 33:19115 dice::hfe::world::ControlPointTemplate::setRadius */
/* RECON: missing 33:19540 _ZThn380_N4dice3hfe5world20ControlPointTemplate28setIsUnstrategicControlPointEb */
/* RECON: missing 33:20282 _ZThn380_N4dice3hfe5world20ControlPointTemplate17setAreaValueTeam2Ej */
/* RECON: missing 33:21196 _ZThn380_N4dice3hfe5world20ControlPointTemplate16getShowOnMinimapEv */
/* RECON: missing 33:21246 _ZThn380_N4dice3hfe5world20ControlPointTemplate19getTimeToGetControlEv */
/* RECON: missing 33:21602 _ZThn380_N4dice3hfe5world20ControlPointTemplate23removeSupplyGroupNeededEii */
/* RECON: missing 33:22107 dice::hfe::world::ControlPointTemplate::getSupplyValue */
/* RECON: missing 33:22196 _ZThn380_N4dice3hfe5world20ControlPointTemplate20setFlagTemplateTeam1ESs */
/* RECON: missing 33:23276 _ZThn380_N4dice3hfe5world20ControlPointTemplate19getControlPointNameEv */
/* RECON: missing 33:23331 dice::hfe::world::ControlPointTemplate::setMinNrToTakeControl */
/* RECON: missing 33:23452 dice::hfe::world::ControlPointTemplate::getGroupId */
/* RECON: missing 33:23615 _ZNSt6vectorISt4pairISsjESaIS1_EE5eraseEN9__gnu_cxx17__normal_iteratorIPS1_S3_EES7_ */
/* RECON: missing 33:23621 _ZThn380_N4dice3hfe5world20ControlPointTemplate17getAreaValueTeam2Ev */
/* RECON: missing 33:23737 _ZThn380_N4dice3hfe5world20ControlPointTemplate15setIsHemisphereEb */
/* RECON: missing 33:23783 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getFlagTemplateTeam1Ev */
/* RECON: missing 33:23860 dice::hfe::world::ControlPointTemplate::release */
/* RECON: missing 33:24183 _ZThn380_N4dice3hfe5world20ControlPointTemplate20setFlagTemplateTeam2ESs */
/* RECON: missing 33:24363 dice::hfe::world::ControlPointTemplate::createObject */
/* RECON: missing 33:24615 dice::hfe::world::ControlPointTemplate::getSupplyValueNeeded */
/* RECON: missing 33:24800 dice::hfe::world::ControlPointTemplate::setControlPointName */
/* RECON: missing 33:24812 _ZThn380_N4dice3hfe5world20ControlPointTemplate20addSupplyGroupNeededEiib */
/* RECON: missing 33:24945 dice::hfe::world::ControlPointTemplate::getStartTeam */
/* RECON: missing 33:26423 _ZThn380_N4dice3hfe5world20ControlPointTemplate17getControlPointIdEv */
/* RECON: missing 33:26587 dice::hfe::world::ControlPointTemplate::setStartTeam */
/* RECON: missing 33:26641 dice::hfe::world::ControlPointTemplate::setGroupId */
/* RECON: missing 33:26703 _ZThn380_NK4dice3hfe5world20ControlPointTemplate9getRadiusEv */
/* RECON: missing 33:26855 _ZThn380_N4dice3hfe5world20ControlPointTemplate20setMinimapNameOffsetENS0_4Vec2E */
/* RECON: missing 33:27228 dice::hfe::world::ControlPointTemplate::getControlPointId */
/* RECON: missing 33:27675 _ZThn8_N4dice3hfe5world20ControlPointTemplate6addRefEv */
/* RECON: missing 33:28253 dice::hfe::world::ControlPointTemplate::getTimeToLoseControl */
/* RECON: missing 33:28329 dice::hfe::world::ControlPointTemplate::setFlagTemplateTeam0 */
/* RECON: missing 33:28519 dice::hfe::world::ControlPointTemplate::getControlPointName */
/* RECON: missing 33:28531 dice::hfe::world::ControlPointTemplate::getForSoldierOnly */
/* RECON: missing 33:28648 dice::hfe::world::ControlPointTemplate::getMinimapNameOffset */
/* RECON: missing 33:28705 dice::hfe::world::ControlPointTemplate::getEnemyTicketLossWhenCaptured */
/* RECON: missing 33:28936 dice::hfe::world::ControlPointTemplate::setFlagTemplateTeam1 */
/* RECON: missing 33:28989 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getFlagTemplateTeam2Ev */
/* RECON: missing 33:29099 _ZThn380_N4dice3hfe5world20ControlPointTemplate17setAreaValueTeam1Ej */
/* RECON: missing 33:29429 _ZThn380_N4dice3hfe5world20ControlPointTemplate21setOnlyTakeableByTeamEj */
/* RECON: missing 33:29595 dice::hfe::world::ControlPointTemplate::setUnableToChangeTeam */
/* RECON: missing 33:30632 _ZThn8_NK4dice3hfe5world20ControlPointTemplate14queryInterfaceEj */
/* RECON: missing 33:30805 _ZThn380_N4dice3hfe5world20ControlPointTemplate17setControlPointIdEi */
/* RECON: missing 33:30946 _ZThn356_NK4dice3hfe5world20ControlPointTemplate14queryInterfaceEj */
/* RECON: missing 33:31054 dice::hfe::world::ControlPointTemplate::setControlPointId */
/* RECON: missing 33:31897 dice::hfe::world::ControlPointTemplate::setForSoldierOnly */
/* RECON: missing 33:32056 dice::hfe::world::ControlPointTemplate::getRadius */
/* RECON: missing 33:32092 _ZThn48_NK4dice3hfe5world20ControlPointTemplate14queryInterfaceEj */
/* RECON: missing 33:32241 _ZThn380_NK4dice3hfe5world20ControlPointTemplate12getStartTeamEv */
/* RECON: missing 33:32428 dice::hfe::world::ControlPointTemplate::getLoseControlWhenEnemyClose */
/* RECON: missing 33:32530 _ZThn380_N4dice3hfe5world20ControlPointTemplate17getAreaValueTeam1Ev */
/* RECON: missing 33:32645 _ZThn356_N4dice3hfe5world20ControlPointTemplate6getRefEv */
/* RECON: missing 33:33106 _ZThn380_N4dice3hfe5world20ControlPointTemplate21getMinNrToTakeControlEv */
/* RECON: missing 33:33170 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairISsjESt6vectorIS3_SaIS3_EEEES8_ET0_T_SA_S9_12__false_type */
/* RECON: missing 33:33330 _ZThn380_N4dice3hfe5world20ControlPointTemplate20setFlagTemplateTeam0ESs */
/* RECON: missing 33:33935 _ZThn380_N4dice3hfe5world20ControlPointTemplate10getGroupIdEv */
/* RECON: missing 33:34110 _ZThn356_N4dice3hfe5world20ControlPointTemplate6addRefEv */
/* RECON: missing 33:34507 _ZThn8_N4dice3hfe5world20ControlPointTemplate10makeScriptEPNS0_2io7IStreamE */
/* RECON: missing 33:35382 _ZSt26__uninitialized_fill_n_auxIPSt4pairISsjEjS1_ET_S3_T0_RKT1_12__false_type */
/* RECON: missing 33:35540 dice::hfe::world::ControlPointTemplate::getFlagTemplateTeam2 */
/* RECON: missing 33:35552 dice::hfe::python::buildArgs */
/* RECON: missing 33:35907 dice::hfe::world::ControlPointTemplate::getHasGreyCapturingState */
/* RECON: missing 33:35913 dice::hfe::world::ControlPointTemplate::getRef */
/* RECON: missing 33:36704 dice::hfe::world::ControlPointTemplate::getLoseControlWhenNotClose */
/* RECON: missing 33:36764 _ZThn380_N4dice3hfe5world20ControlPointTemplate29setDisableIfEnemyInsideRadiusEb */
/* RECON: missing 33:36800 dice::hfe::world::ControlPointTemplate::~ControlPointTemplate */
/* RECON: missing 33:37964 dice::hfe::world::ControlPointTemplate::setHoistMinMax */
/* RECON: missing 33:38680 dice::hfe::world::ControlPointTemplate::setEnemyTicketLossWhenCaptured */
/* RECON: missing 33:38844 _ZThn380_N4dice3hfe5world20ControlPointTemplate16setShowOnMinimapEb */
/* RECON: missing 33:39547 dice::hfe::world::ControlPointTemplate::mapMaterial */
/* RECON: missing 33:39754 _ZThn380_N4dice3hfe5world20ControlPointTemplate12setHoistFlagEb */
/* RECON: missing 33:40014 _ZThn380_N4dice3hfe5world20ControlPointTemplate24getHasGreyCapturingStateEv */
/* RECON: missing 33:40147 _ZThn48_N4dice3hfe5world20ControlPointTemplate11mapMaterialEjRKSsj */
/* RECON: missing 33:40492 dice::hfe::world::ControlPointTemplate::setIsUnstrategicControlPoint */
/* RECON: missing 33:40734 dice::hfe::world::ControlPointTemplate::setShowOnMinimap */
/* RECON: missing 33:41081 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPSt4pairISsjESt6vectorIS3_SaIS3_EEEES3_EvT_S9_RKT0_ */
/* RECON: missing 33:41119 _ZThn380_N4dice3hfe5world20ControlPointTemplate6getRefEv */
/* RECON: missing 33:41208 dice::hfe::world::ControlPointTemplate::setAreaValueTeam2 */
/* RECON: missing 33:41663 _ZThn380_N4dice3hfe5world20ControlPointTemplate10setGroupIdEi */
/* RECON: missing 33:42443 _ZThn380_NK4dice3hfe5world20ControlPointTemplate14queryInterfaceEj */
/* RECON: missing 33:42895 dice::hfe::world::ControlPointTemplate::setRadiusOffset */
/* RECON: missing 33:42927 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getSupplyValueNeededEi */
/* RECON: missing 33:43188 _ZThn380_N4dice3hfe5world20ControlPointTemplate26setLoseControlWhenNotCloseEb */
/* RECON: missing 33:43712 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getTimeToLoseControlEv */
/* RECON: missing 33:43896 _ZThn380_N4dice3hfe5world20ControlPointTemplate27getDisableWhenLosingControlEv */
/* RECON: missing 33:43937 dice::hfe::world::ControlPointTemplate::queryImplementation */
/* RECON: missing 33:44936 dice::hfe::world::ControlPointTemplate::getClassID */
/* RECON: missing 33:45009 _ZThn380_N4dice3hfe5world20ControlPointTemplate30getEnemyTicketLossWhenCapturedEv */
/* RECON: missing 33:46604 _ZThn380_N4dice3hfe5world20ControlPointTemplate18setSignalTriggerIdEi */
/* RECON: missing 33:47383 _ZThn48_N4dice3hfe5world20ControlPointTemplate7releaseEv */
/* RECON: missing 33:47462 _ZThn380_N4dice3hfe5world20ControlPointTemplate6addRefEv */
/* RECON: missing 33:47816 dice::hfe::world::ControlPointTemplate::getAreaValueTeam2 */
/* RECON: missing 33:48365 _ZThn380_N4dice3hfe5world20ControlPointTemplate21setUnableToChangeTeamEb */
/* RECON: missing 33:48489 _ZThn380_N4dice3hfe5world20ControlPointTemplate21getOnlyTakeableByTeamEv */
/* RECON: missing 33:49010 dice::hfe::world::ControlPointTemplate::getTimeToGetControl */
/* RECON: missing 33:49191 _ZThn380_N4dice3hfe5world20ControlPointTemplate26getLoseControlWhenNotCloseEv */
/* RECON: missing 33:49396 dice::hfe::world::ControlPointTemplate::getAreaValueTeam1 */
/* RECON: missing 33:49530 dice::hfe::world::ControlPointTemplate::getDisableWhenLosingControl */
/* RECON: missing 33:49796 dice::hfe::world::ControlPointTemplate::getFlagTemplateTeam0 */
/* RECON: missing 33:49985 _ZNSt6vectorIN4dice3hfe5world11SupplyGroupESaIS3_EE5eraseEN9__gnu_cxx17__normal_iteratorIPS3_S5_EE */
/* RECON: missing 33:50129 dice::hfe::world::ControlPointTemplate::getHoistMinMax */
/* RECON: missing 33:50296 _ZThn380_N4dice3hfe5world20ControlPointTemplate20setTimeToLoseControlEf */
/* RECON: missing 33:50528 dice::hfe::world::ControlPointTemplate::setSignalTriggerId */
/* RECON: missing 33:50856 _ZThn380_N4dice3hfe5world20ControlPointTemplate15getRadiusOffsetEv */
/* RECON: missing 33:51112 _ZThn380_N4dice3hfe5world20ControlPointTemplate14setHoistMinMaxENS0_4Vec2E */
/* RECON: missing 33:51581 _ZThn380_N4dice3hfe5world20ControlPointTemplate14getSupplyValueEi */
/* RECON: missing 33:51602 dice::hfe::world::ControlPointTemplate::getOnlyTakeableByTeam */
/* RECON: missing 33:52184 _ZThn380_N4dice3hfe5world20ControlPointTemplate17getForSoldierOnlyEv */
/* RECON: missing 33:52907 _ZThn48_N4dice3hfe5world20ControlPointTemplate6getRefEv */
/* RECON: missing 33:53051 dice::hfe::world::ControlPointTemplate::setOnlyTakeableByTeam */
/* RECON: missing 33:53162 _ZThn380_N4dice3hfe5world20ControlPointTemplate28setLoseControlWhenEnemyCloseEb */
/* RECON: missing 33:53760 _ZThn380_N4dice3hfe5world20ControlPointTemplate15setRadiusOffsetERKNS0_4Vec3E */
/* RECON: missing 33:54067 dice::hfe::world::ControlPointTemplate::setDisableWhenLosingControl */
/* RECON: missing 33:54161 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairISsjESt6vectorIS3_SaIS3_EEEES4_ET0_T_SA_S9_12__false_type */
/* RECON: missing 33:54286 dice::hfe::world::ControlPointTemplate::setLoseControlWhenNotClose */
/* RECON: missing 33:55682 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getSupplyGroupNeededEi */
/* RECON: missing 33:56110 _ZThn380_N4dice3hfe5world20ControlPointTemplate20getMinimapNameOffsetEv */
/* RECON: missing 33:56116 _ZThn380_N4dice3hfe5world20ControlPointTemplate21setMinNrToTakeControlEj */
/* RECON: missing 33:56216 _ZThn380_N4dice3hfe5world20ControlPointTemplate12setStartTeamEi */
/* RECON: missing 33:56505 _ZThn8_N4dice3hfe5world20ControlPointTemplate7releaseEv */
/* RECON: missing 33:56796 _ZSt26__uninitialized_fill_n_auxIN9__gnu_cxx17__normal_iteratorIPSt4pairISsjESt6vectorIS3_SaIS3_EEEEjS3_ET_S9_T0_RKT1_12__false_type */
/* RECON: missing 33:56921 _ZThn380_N4dice3hfe5world20ControlPointTemplate29getDisableIfEnemyInsideRadiusEv */
/* RECON: missing 33:57256 _ZThn380_N4dice3hfe5world20ControlPointTemplate14getHoistMinMaxEv */
/* RECON: missing 33:57491 _ZThn380_NK4dice3hfe5world20ControlPointTemplate21getUnableToChangeTeamEv */
/* RECON: missing 33:57629 _ZNSt6vectorIN4dice3hfe5world11SupplyGroupESaIS3_EE13_M_insert_auxEN9__gnu_cxx17__normal_iteratorIPS3_S5_EERKS3_ */
/* RECON: missing 33:57812 _ZThn356_N4dice3hfe5world20ControlPointTemplate7releaseEv */
/* RECON: missing 33:59151 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe5world11SupplyGroupESt6vectorIS5_SaIS5_EEEESA_ET0_T_SC_SB_12__false_type */
/* RECON: missing 33:59986 _ZSt24__uninitialized_copy_auxIPSt4pairISsjES2_ET0_T_S4_S3_12__false_type */
/* RECON: missing 33:61266 _ZThn380_N4dice3hfe5world20ControlPointTemplate27setDisableWhenLosingControlEb */
/* RECON: missing 33:61293 dice::hfe::world::ControlPointTemplate::getHoistFlag */
/* RECON: missing 33:61515 dice::hfe::world::ControlPointTemplate::setAreaValueTeam1 */
/* RECON: missing 33:62036 _ZThn380_N4dice3hfe5world20ControlPointTemplate17setForSoldierOnlyEb */
/* RECON: missing 33:62207 dice::hfe::world::ControlPointTemplate::getIsUnstrategicControlPoint */
/* RECON: missing 33:62276 _ZThn380_N4dice3hfe5world20ControlPointTemplate28getLoseControlWhenEnemyCloseEv */
/* RECON: missing 33:62425 _ZThn380_N4dice3hfe5world20ControlPointTemplate28getIsUnstrategicControlPointEv */
/* RECON: missing 33:62489 dice::hfe::world::ControlPointTemplate::setHasGreyCapturingState */
/* RECON: missing 33:62704 dice::hfe::world::ControlPointTemplate::getRadiusOffset */
/* RECON: missing 33:64131 dice::hfe::world::ControlPointTemplate::getDisableIfEnemyInsideRadius */
/* RECON: missing 33:64332 _ZThn380_N4dice3hfe5world20ControlPointTemplate12getHoistFlagEv */
/* RECON: missing 33:64370 dice::hfe::world::ControlPointTemplate::getUnableToChangeTeam */
/* RECON: missing 33:64833 dice::hfe::world::ControlPointTemplate::setTimeToGetControl */
/* RECON: missing 33:65174 dice::hfe::world::ControlPointTemplate::getIsHemisphere */
/* RECON: missing 33:65822 _ZThn380_N4dice3hfe5world20ControlPointTemplate19setControlPointNameESs */
/* RECON: missing 33:66624 _ZThn8_N4dice3hfe5world20ControlPointTemplate6getRefEv */
/* RECON: missing 33:67776 dice::hfe::world::ControlPointTemplate::setLoseControlWhenEnemyClose */
/* RECON: missing 33:67909 dice::hfe::world::ControlPointTemplate::getMinNrToTakeControl */
