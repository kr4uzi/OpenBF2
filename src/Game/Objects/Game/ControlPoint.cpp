/* RECON: partial 33:1232 */ #line 1 "Game/Objects/Game/ControlPoint.cpp"
 
#include <iostream>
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

std::string formatString(const char*, ...);

std::string defaultSquadNames[] = {
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

namespace world {

}  
extern IBase* spawnManager;                   
namespace world {

 
ControlPoint::ControlPoint(const ControlPointTemplate* objectTemplate)
    : Bundle(objectTemplate)
{
    m_refCount = 1;                                   
    m_template = objectTemplate;                      
    m_team = objectTemplate->startTeam;

    m_takeOverChangePerSecond = 0.0f;                 
    m_takeOverChangeTime = 0.0f;                      
    m_takeOverCounter = 0.0f;                         
    m_isNeutral = false;                              
     
     
     
     
    m_currentFlagTeam = 0;                            
    m_allowCaptureByTeam[0] = true;                   
    m_flagPoleHeight = 3.0f;                          
    m_player = -1;                                    
    m_allowCaptureByTeam[1] = true;                   

    if (game->queryInterface(IID_IGameServer))
    {
        Object::updateFlags(0x800, 0);                
    }
    else if (!m_template->unableToChangeTeam)
    {
        m_team = -1;                                  
    }

    Object::updateFlags(0x602, 1);                    
}

 
 
ControlPoint::~ControlPoint() {}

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
{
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

 
 
 
 
 
 
void ControlPoint::setFlag(int team, bool raise)
/* RECON: different 33:11887 */ {
    if (team == m_currentFlagTeam && !raise)
        return;

    INametagManager* nametagManager = SingletonServer::m_iNametagManager;
    if (nametagManager)
        nametagManager->addTouchItem(this);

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
            if (TriggerManager::m_instance)
                TriggerManager::m_instance->handleEvent(TriggerType_ControlPoint, this, m_template->signalTriggerId);
        }

        m_capturingState = team;                      
        updateFlagPosition();
    }
}

 
 
void ControlPoint::updateFlagPosition()
/* RECON: different 33:13004 */ {
    if (m_flagPoleHeight == 3.0f && !game->queryInterface(IID_IGameServer))
        m_flagPoleHeight = getFullBoundingBox()->m_max.y;                     

    if (!m_flagObjects[m_currentFlagTeam])
        return;

    float t = m_takeOverCounter;
    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;

    const Vec2& hoistMinMax = m_template->hoistMinMax;
    Vec3 pos(0.0f, (t * (hoistMinMax.y - hoistMinMax.x) + hoistMinMax.x) * m_flagPoleHeight, 0.0f);
    m_flagObjects[m_currentFlagTeam]->setRelativePosition(pos);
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

 
void ControlPoint::initNetworkableComp()
/* RECON: different 33:34423 */ {
    if (getTemplate() && !getTemplate()->getNetworkableInfo().empty())
    {
        if (!setNetworkableComp(this, CID_ControlPointNetworkable))
        {
            Debug(DEBUGTYPE_6, "Game/Objects/Game/ControlPoint.cpp", 147, "")
                << formatString("Failed to create ControlPointNetworkable");
        }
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

 
 
void ControlPoint::destroy(bool force)
{
    gameLogic->removeControlPoint(this);

    INametagManager* nametagManager = SingletonServer::m_iNametagManager;
    if (nametagManager)
        nametagManager->removeItem(2, this);

    SimpleObject::destroy(force);
}



void ControlPoint::setTeam(unsigned int team)
{
    if (gameLogic->getGameStatus() == 1 && m_team != -1 && gameLogic->isServer())
    {
        IPlayer* localHuman = playerManager->getLocalHumanPlayer();           
        int controlPointId = getControlerId();
        int playerId = m_player;
        int payload[2];
        payload[0] = controlPointId;
        payload[1] = playerId;
        if (team == 0 && m_team != 0)
        {
            const std::list<IPlayer*>& players = playerManager->getPlayers(m_team);
            if (players.size() > 0)
            {
                std::list<IPlayer*>::const_iterator it;
                for (it = players.begin(); it != players.end(); ++it)
                {
                    IPlayer* player = *it;
                    if (!player)
                        continue;
                    PostRemoteEvent* event = new PostRemoteEvent(ECHud, kHudControlPointLost, localHuman == player, payload, 8, 0.0f);
                    game->sendGameEventIfPlaying(static_cast<unsigned int>(player->getId()), event);
                }
            }
        }
        else if (m_team == 0)
        {
            const std::list<IPlayer*>& players = playerManager->getPlayers();
            if (players.size() > 0)
            {
                for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
                {
                    IPlayer* player = *it;
                    if (!player)
                        continue;
                    if (static_cast<unsigned int>(player->getTeam()) == team)
                    {
                        PostRemoteEvent* event = new PostRemoteEvent(ECHud, kHudControlPointCaptured, localHuman == player, payload, 8, 0.0f);
                        game->sendGameEventIfPlaying(static_cast<unsigned int>(player->getId()), event);
                    }
                    else
                    {
                        PostRemoteEvent* event = new PostRemoteEvent(ECHud, kHudControlPointLost, localHuman == player, payload, 8, 0.0f);
                        game->sendGameEventIfPlaying(static_cast<unsigned int>(player->getId()), event);
                    }
                }
            }
        }
    }

    m_team = static_cast<int>(team);                                          
    INametagManager* nametagManager = SingletonServer::m_iNametagManager;
    if (nametagManager)
        nametagManager->addTouchItem(this);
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
{
    setTeam(static_cast<unsigned int>(m_template->startTeam));
    if (m_team != 0)
        m_takeOverCounter = 1.0f;
    else
        m_takeOverCounter = 0.0f;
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

void ControlPoint::addFlags()
{
    for (int i = 0; i <= 2; ++i)
    {
        std::string name = m_template->m_flagTemplateTeam[i].empty()
                         ? gameLogic->getTeamFlag(i)
                         : m_template->m_flagTemplateTeam[i];

        IObjectTemplate* t = objectTemplateManager->getTemplate(name);
        m_flagObjects[i] = t ? t->createObject() : 0;

        if (m_flagObjects[i])
        {
            m_flagObjects[i]->init();
            addChild(m_flagObjects[i]);
            Vec3 pos(0.0f, m_flagPoleHeight * m_template->hoistMinMax.y, 0.0f);
            m_flagObjects[i]->setRelativePosition(pos);
        }
        else if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
        {
            Debug(DEBUGTYPE_6, "Game/Objects/Game/ControlPoint.cpp", 147, "")
                << "Failed to create flag " << name;
        }
    }

    setFlag(m_team, true);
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
{
    if (m_takeOverChangePerSecond != 0.0f)
    {
        float extrapolated = 0.0f;
        if (!gameLogic->isServer())
        {
            const float now = static_cast<float>(WorldPref::getWorldTime());
            extrapolated = (now - m_takeOverChangeTime) * m_takeOverChangePerSecond;
        }
        return (1.0f - (extrapolated + m_takeOverCounter)) / fabsf(m_takeOverChangePerSecond);
    }
    return -1.0f;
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
{
    const char* templateData = reinterpret_cast<const char*>(m_template);
    return *reinterpret_cast<const std::string*>(templateData + 0xc);
}

}  
}  
}  

/* RECON: second source of this file record */ #include "Game/Objects/ControlPointTemplate.cpp"
/* RECON: missing 33:35552 dice::hfe::python::buildArgs */
