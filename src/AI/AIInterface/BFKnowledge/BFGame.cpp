/* RECON: partial 33:4176 */ #line 1 "AI/AIInterface/BFKnowledge/BFGame.cpp"
 
 
 
 
#include <iostream>
#include "BFGame.h"

#include "../../../Core/Debug.h"         

#include "../../../Game/Objects/ISpawnPoint.h"    
#include "../../../Game/Objects/IObject.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"     
#include "../../../Game/GeneralSettings.h"                  
#include "../../../Game/LocalProfileManager.h"              
#include "../../../Core/StringUtil.h"                       
#include "../../../Core/ClassManager.h"
#include "../../../Game/GameServer/ServerSettings.h"
#include "../../../Game/IGame.h"        
#include "../../../Game/IGameLogic.h"   
#include "../../../Core/Ids.h"          
#include "../../../Core/SettingsRepostitory.h"    
#include "../../../Game/Objects/IObject.h"                   
#include "../../../Game/Objects/ControlPointTemplate.h"      
#include "../../../Game/Objects/Game/ControlPoint.h"         
#include "../../../Game/GameLogic/ScoreSystem/ScoreManager.h"  
#include "../../../Game/GameLogic/SpawnSystem/SpawnManager.h"
#include "../../../Game/GameLogic/SpawnSystem/SpawnGroup.h"

#include "../../../Game/Objects/Projectiles/IProjectileObject.h"
#include "../../../Game/Objects/Projectiles/GenericProjectile.h"    
#include "../../../Game/Objects/ObjectLayoutAccess.h"               
#include "../../../Game/Objects/IPlayer.h"                          
#include "../../../IO/Network/INetworkable.h"                       
#include "../../../Math/Vec3.h"                                     
#include "AIPlayer.h"
#include "IAIObject.h"

#include <algorithm>                                         
#include <map>                                               

namespace dice {
namespace hfe {

std::string defaultSquadNames[] =
{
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

extern ClassManager* classManager;
extern IBase* spawnManager;  
namespace world { extern IBase* scoreManager; }  

namespace ai {

 
 
IAIGame::IAIGame()
/* RECON: different 33:24349 33:66989 */ {
    if (!CommonSingletonServer::m_iaiGame)
        classManager->registerSimpleSingleton(std::string("IAIGame"), this);
}

 
 
IAIGame::~IAIGame()
{
    if (CommonSingletonServer::m_iaiGame == this)
        classManager->unregisterSimpleSingleton(std::string("IAIGame"));
}

 
BFGame::BFGame()
    : m_isPrecaching(true)
{
}

BFGame::~BFGame()
{
}

 
 
int BFGame::getMaxNumberOfPlayers() const
{
    return serverSettings->getMaxPlayers();
}

 
 
 
 
 
 
 
 
 
 
 
 
 
int BFGame::getAISettingsFromGame(int& a, bool& b, float& c) const // [CHOSEN, not recovered] existing output parameter names retained
/* RECON: different 33:24018 */ {
    IGeneralSettings* generalSettings = static_cast<IGeneralSettings*>( // [CHOSEN, not recovered] cast at lookup chosen
        classManager->getSingleton("GeneralSettings")); // [CHOSEN, not recovered] implicit temporary string chosen
    if (generalSettings) // [CHOSEN, not recovered] profile check before server fallback
    {
        ILocalProfileManager* profiles = static_cast<ILocalProfileManager*>( // [CHOSEN, not recovered] typed profile local retained
            classManager->getSingleton("LocalProfileManager")); // [CHOSEN, not recovered] implicit temporary string chosen
        if (!profiles) // [CHOSEN, not recovered] separate manager check chosen
            return 0; // [CHOSEN, not recovered] separate manager failure return
        if (!profiles->getCurrentProfile()) // [CHOSEN, not recovered] separate profile check chosen
            return 0; // [CHOSEN, not recovered] separate profile failure return
    }
    else // [CHOSEN, not recovered] fallback before game mode lookup
    {
        if (!serverSettings) // [CHOSEN, not recovered] error first in fallback
        {
            Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/BFGame.cpp", 104).getStream() // [CHOSEN, not recovered] explicit stream accessor chosen
                << "GeneralSettings are not available, no settings importade from menu.";
            return 0; // [CHOSEN, not recovered] separate failure return after logging
        }
        a = serverSettings->getCoopBotCount();
        b = false;
        c = serverSettings->getCoopBotDifficulty() * 0.01f; // [CHOSEN, not recovered] percentage scale inferred from existing source
        return 1; // [CHOSEN, not recovered] separate server success return
    }

    const std::string gameMode(settings->stringGet("GSGameMode", // [CHOSEN, not recovered] const local and direct initialization retained
                                                   "gpm_cq")); // [CHOSEN, not recovered] implicit temporary string chosen
    if (compareIgnoreCase(gameMode, "sp1") == 0) // [CHOSEN, not recovered] implicit string and explicit equality chosen
    {
        int count = 16; // [CHOSEN, not recovered] default count local retained
        if (const IAISettings* aiSettings = static_cast<const IAISettings*>(CommonSingletonServer::m_iaiSettings)) // [CHOSEN, not recovered] typed local in condition
        {
            if (aiSettings->overrideMenuSettings()) // [CHOSEN, not recovered] nested override guard chosen
                count = static_cast<const IAISettings*>(CommonSingletonServer::m_iaiSettings)->getMaxNBots(); // [CHOSEN, not recovered] cast reloaded pointer at use
        }
        generalSettings->setMaxBots(count);
    }
    a = generalSettings->getMaxBots();
    b = generalSettings->getMaxBotsIncludeHumans();
    c = generalSettings->getBotSkill();
    return 1; // [CHOSEN, not recovered] separate menu success return
}

 
bool BFGame::isServer() const
{
    int result = 0;
    if (game && game->queryInterface(IID_IGameServer))
        result = 1;
    return result != 0;
}

 
 
int BFGame::getTickets(int team) const
{
    return static_cast<world::IScoreManager*>(world::scoreManager)->getTeamScore(team)->m_tickets;
}

 
 
 
 
 
 
 
 
int BFGame::getClosestHostileMine(IAIPlayer* player, Vec3 from, bool& found, Vec3& position, Vec3& normal, unsigned int& id, std::vector<unsigned int>& ignore) const
/* RECON: different 33:33428 */ {
    bool any = false;
    world::IPlayer* const owner = player->getPlayer();                                     
    const int side = player->getSide();                                                    
    std::vector<world::IObject*> mines;
    owner->getCloseMines(mines);                                                           
    int count = 0;
    Vec3 minePosition;
    minePosition.x = 0.0f;
    minePosition.y = 0.0f;
    minePosition.z = 0.0f;
    float best = 3.4028235e38f;
    if (!mines.empty())
    {
        for (std::vector<world::IObject*>::iterator it = mines.begin(); it != mines.end(); ++it)
        {
            if (++count > 100)
                break;
            world::IObject* const mine = *it;
             
             
            world::GenericProjectile* const projectile = static_cast<world::GenericProjectile*>(
                static_cast<world::IProjectileObject*>(
                    mine->queryInterface(world::IID_IProjectileObject)));                  
            if (projectile->getTeam() == side)                                             
                continue;
            const unsigned int mineId = mine->getObjectId();                               
            if (std::find(ignore.begin(), ignore.end(), mineId) != ignore.end())
                continue;
            minePosition = mine->getAbsolutePosition();                                    
            const Vec3 at = from;
            const float dx = at.x - minePosition.x;
            const float dy = at.y - minePosition.y;
            const float dz = at.z - minePosition.z;
            const float distance = dx * dx + dy * dy + dz * dz;
            if (distance < best)
            {
                any = true;
                id = mineId;
                best = distance;
                position = minePosition;
                const float* const m = mine->getAbsoluteTransformation().m;               
                normal.x = m[8];
                normal.y = m[9];
                normal.z = m[10];
                world::IProjectileDetonationComp* const detonation =
                    static_cast<world::IProjectileDetonationComp*>(
                        mine->queryComponent(world::IID_IProjectileDetonationComp,
                                             world::IID_IProjectileDetonationComp));       
                found = true;
                if (detonation->getRadiusTriggerType() == 2)                               
                    found = false;
            }
        }
    }
    return any;
}

 
 
 
 
int BFGame::getNumberOfControlPoints(int team) const
/* RECON: different 33:34781 */ {
    if (!gameLogic)
        return 0;

    typedef std::map<unsigned int, world::IObject*> ControlPointMap;
    ControlPointMap* const points = gameLogic->getControlPointMap();
    int count = 0;
    for (ControlPointMap::iterator it = points->begin(); it != points->end(); ++it)
    {
        if (static_cast<world::ControlPoint*>(it->second)->getTeam() == team)
            ++count;
    }
    return count;
}

 
 
 
 
 

 
 
 
int BFGame::getOwnerOfControlPoint(unsigned int index) const
/* RECON: different 33:42706 */ {
    typedef std::map<unsigned int, world::IObject*> ControlPointMap;

    const ControlPointMap* const points = gameLogic->getControlPointMap();
    const ControlPointMap::const_iterator found = points->find(index);
    return static_cast<world::ControlPoint*>(found->second)->getTeam();
}

 
 
 
 
float BFGame::getControlPointTakeOverCounter(unsigned int index) const
/* RECON: different 33:22152 */ {
    typedef std::map<unsigned int, world::IObject*> ControlPointMap;

    const ControlPointMap* const points = gameLogic->getControlPointMap();
    const ControlPointMap::const_iterator found = points->find(index);
    return static_cast<world::ControlPoint*>(found->second)->getTakeOverCounter();
}

 
 
 
bool BFGame::getControlPointInfo(unsigned int index, Vec3& position, float& radius, bool& active) const
/* RECON: different 33:16385 */ {
    typedef std::map<unsigned int, world::IObject*> ControlPointMap;

    const ControlPointMap* const points = gameLogic->getControlPointMap();
    const ControlPointMap::const_iterator found = points->find(index);
    world::IObject* const object = found->second;

    position = object->getAbsolutePosition();
    radius = static_cast<const world::ControlPointTemplate*>(
        object->getTemplate())->getRadius();
    active = !static_cast<const world::ControlPointTemplate*>(
        object->getTemplate())->getUnableToChangeTeam();

    // The original falls through without returning a value.
}

 
 
 
int BFGame::findControlPoint(const Vec2& a, const Vec2& b) const
/* RECON: different 33:55784 */ {
    Vec2 position;
    position.x = 0.0f;
    position.y = 0.0f;
    if (!gameLogic)
        return -1;
    typedef std::map<unsigned int, world::IObject*> ControlPointMap;
    ControlPointMap::iterator it(0);
    ControlPointMap* const points = gameLogic->getControlPointMap();                       
    for (it = points->begin(); it != points->end(); ++it)
    {
        vec3ToVec2XZ(it->second->getAbsolutePosition(), position);                         
        if (insideCentreBox(position, a, b))
            return static_cast<int>(it->first);
    }
    return -1;
}

 
 
const std::list<int>& BFGame::getSpawnPointList(int team) const
{
    return static_cast<SpawnManager*>(spawnManager)->getGroupsForTeam(team);
}

 
 
const Vec3& BFGame::getSpawnPointPosition(int index) const
{
    return static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(index)->getPos();
}

 
 
 
int BFGame::getControlPointId(int index) const
{
    return static_cast<int>(static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(index)->getControlPointId());
}

 
 
 
 
int BFGame::getSpawnPointPositions(std::vector<Vec3>& out, unsigned char) const
{
    const std::map<int, ISpawnGroup*>& groups =
        static_cast<SpawnManager*>(spawnManager)->getSpawnGroups();
    for (std::map<int, ISpawnGroup*>::const_iterator group = groups.begin();
         group != groups.end(); ++group)
    {
        const std::vector<ISpawnPoint*> points = group->second->getSpawnPoints();
        for (std::vector<ISpawnPoint*>::const_iterator it = points.begin(); it != points.end(); ++it)
        {
            ISpawnPoint* const point = *it;
            if (point->getAIEnterOnSpawn() || point->getEnterOnSpawn() || point->getOnlyForHuman())
                continue;
            Vec3 position;
            position.x = 0.0f;
            position.y = 0.0f;
            position.z = 0.0f;
            point->getSpawnPosition(position, true);
            out.push_back(position);
        }
    }
    // The original falls through without returning a value.
}

 
 
void BFGame::getControlPointPositions(std::vector<Vec3>& out, unsigned char) const
/* RECON: different 33:58559 */ {
    if (!gameLogic)
        return;
    std::map<unsigned int, world::IObject*>* const points = gameLogic->getControlPointMap();
    for (std::map<unsigned int, world::IObject*>::iterator it = points->begin(); it != points->end(); ++it)
        out.push_back(it->second->getAbsolutePosition());
}

 
 
 
int BFGame::isEligibleSpawnpoint(int team, int groupId) const
{
    if (groupId == 0)
        return 0;

    ISpawnGroup* const group = static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(groupId);
    if (!group)
        return 0;

    const int groupTeam = group->getTeam();
    const bool active = group->getActive(true);
    int eligible = 0;
    if (groupTeam == team && !group->getOnlyForHuman() && active)
        eligible = 1;
    return eligible;
}

 
 
 
bool BFGame::isEnterOnSpawnSpawnpoint(int index) const
{
    if (index == 0)
        return false;
    ISpawnGroup* const group = static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(index);   
    if (!group)
        return false;
    ISpawnPoint* const point = group->getSpawnPoint(true);                                  
    return point->getEnterOnSpawn() || point->getAIEnterOnSpawn();                           
}

 
 
 
 
int BFGame::getEnterOnSpawnSpawnpointObject(int a, int b) const
{
    if (a == 0)
        return 0;
    ISpawnGroup* const group = static_cast<SpawnManager*>(spawnManager)->getSpawnGroup(a);   
    if (!group)
        return 0;
    world::IObject* const object = group->getSpawnPoint(true)->getObjectToEnter(true, b);    
    IAIObject* const aiObject =
        static_cast<IAIObject*>(world::object_detail::LayoutAccess::aiObject(object));      
    if (!aiObject)
        return -1;
    return static_cast<int>(aiObject->getInformation(b));                                   
}

 
std::string BFGame::getLevelPath() const
{
    return settings->stringGet(std::string("GSLevelDirectory"), std::string("")) +
           settings->stringGet(std::string("GSLoadLevel"), std::string(""));
}

 
int BFGame::getMaxNumberOfSquads() const
{
    return 10;
}

 
int BFGame::getMaxNumberOfSquadMembers() const
{
    return 6;
}

 
float BFGame::getRecomendedViewDistance() const
/* RECON: different 33:46454 */ {
    const Vec4& values = gameLogic->getFogStartEndAndBase();
    const Vec4 fog(values.x, values.y, values.z, values.w);
    const float start = fog.x;
    const float end = fog.y;
    const float slope = fog.z;
    const float base = fog.w;

    float t = 0.0f;
    for (;;)
    {
        const float linear  = slope * t;
        const float density = (base > linear) ? linear : (t * t * t + base);

        if (density >= 0.8f)
            break;

        t += 0.01f;
        if (t > 1.0f)
            break;
    }

    const float fogged = t * (end - start) + start;

    float distance = gameLogic->getMaximumLevelViewDistance();
    if (distance > fogged)
        distance = fogged;
    if (distance > 300.0f)
        distance = 300.0f;

    return distance;
}

 
bool BFGame::isPlaying() const
{
    return gameLogic->getGameStatus() == GameStatus_Playing;
}

void BFGame::setIsPrecaching(bool precaching)
{
    m_isPrecaching = precaching;
}

bool BFGame::getIsPrecaching() const
{
    return m_isPrecaching;
}

 
 
 
 
 
void BFGame::enemySpottedByAI(world::IPlayer* player, world::IObject* object) const
{
    if (!game)
        return;
    unsigned short networkableId = 0;
    if (io::INetworkable* const networkable = object->getNetworkable())                   
        networkableId = networkable->m_networkableId;
    game->sendSpottedMessage(player, networkableId, Vec2(0.0f, 0.0f), static_cast<world::VehicleType>(26));
    const unsigned int playerId = static_cast<unsigned int>(player->getId());             
    const std::string message = game->getSpottedMessage(networkableId);                   
    game->radioMessageFromPlayer(TCTeam, message, playerId, 0, false, false);             
}

}  
}  
}  

#if 0    

#endif
