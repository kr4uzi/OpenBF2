/* RECON: partial 33:897 */ #line 1 "Game/GameLogic/SpawnSystem/SpawnManager.cpp"
 
#include <iostream>
#include "SpawnManager.h"

#include <cstdio>                                       
#include <cstdlib>                                      

#include "SpawnGroup.h"                                 
#include "../../Objects/ISpawnPoint.h"                  
#include "../../Objects/ISpawnPointTemplate.h"          
#include "../../Objects/IObject.h"
#include "../../Objects/IObjectTemplate.h"
#include "../../Objects/IPlayer.h"
#include "../../Objects/ObjectLayoutAccess.h"           
#include "../../IGame.h"                                
#include "../../Common/SpawnGroupEvents.h"              
#include "../../../IO/Network/NetworkManager.h"         
#include "../../../IO/Network/INetworkable.h"
#include "../../../Core/SettingsRepostitory.h"         
#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"

namespace dice {
namespace hfe {

static int stub_0(int*) /* RECON: stub 33:26393 */ { int a[40]; a[0] = 0; a[1] = 0; stub_0(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_0(a); } return x+y+z; }  
SpawnManager::SpawnManager()
    : m_refCount(1)                   
    , m_nextGroupId(1)
    , m_soldierSpawn("soldier_spawn")
    , m_vehicleSpawn("vehicle_spawn")
{
     
     
}

SpawnManager::~SpawnManager()
/* RECON: different 33:37465 33:64296 33:64902 */ {
    removeAll();
}

ISpawnGroup* SpawnManager::getCreateSpawnGroup(unsigned int groupId, unsigned int netId, bool clientCreated)
/* RECON: different 33:24931 */ {
    if (!game->queryInterface(IID_IGameServer) && !clientCreated)
        return 0;
    ISpawnGroup* existing = getSpawnGroup(static_cast<int>(groupId));
    if (existing)
        return existing;

    SpawnGroup* group = new SpawnGroup();
    m_spawnGroups.insert(std::make_pair(static_cast<int>(groupId), static_cast<ISpawnGroup*>(group)));
    group->m_spawnGroupId = static_cast<int>(groupId);
    if (!clientCreated)
    {
        unsigned int slot;
        if (groupId <= 0xBFu)
        {
            unsigned int staticCount = 0;
            for (std::map<int, ISpawnGroup*>::iterator it = m_spawnGroups.begin(); it != m_spawnGroups.end(); ++it)
            {
                if (static_cast<unsigned int>(it->first) <= 0xBFu)
                    ++staticCount;
            }
            slot = staticCount;
            if (staticCount > 0x3Fu)
            {
                Debug(DEBUGTYPE_7, "Game/GameLogic/SpawnSystem/SpawnManager.cpp", 498, __FUNCTION__)
                    << "Too many static spawngroups " << staticCount;
            }
        }
        else
        {
            slot = groupId - 128;
        }
        netId = slot + 514;
    }
    io::INetworkable* networkable = static_cast<io::INetworkable*>(group->queryInterface(io::IID_INetworkable));
    if (networkable)
    {
        networkable->init(0);                                     
        networkable->m_basePriority = -1.0f;                      
        if (netId - 514 > 127)
            std::abort();
        io::networkManager->addNetworkable(networkable, static_cast<unsigned short>(netId));
        if (!clientCreated)
            createSpawnGroupOnClients(-1, group);
    }
    return group;
}

 
 
void SpawnManager::createAllSpawnGroupsOnClient(int connectionId)
/* RECON: different 33:66619 */ {
    for (std::map<int, ISpawnGroup*>::iterator it = m_spawnGroups.begin(); it != m_spawnGroups.end(); ++it)
        createSpawnGroupOnClients(connectionId, it->second);
}

 
 
 
 
int SpawnManager::createClientSpawnGroup(unsigned char spawnGroupId, unsigned int netId, int team,
                                         bool active, bool onlyForAI, bool hasSpawnPoints,
                                         unsigned char quantisedX, unsigned char quantisedZ)
/* RECON: different 33:56793 */ {
    ISpawnGroup* const group = getCreateSpawnGroup(spawnGroupId, netId, true);

    const int worldSizeX = settings->intGet("GLSWorldSizeX", 0);                    
    const int worldSizeZ = settings->intGet("GLSWorldSizeZ", 0);

    static_cast<SpawnGroup*>(group)->m_hasSpawnPoints = hasSpawnPoints;             
    group->setTeam(team);                                                           
    group->setActive(active);                                                       
    static_cast<SpawnGroup*>(group)->m_onlyForAI = onlyForAI;                       

    Vec3 position;
    position.x = quantisedX / 255.0f * worldSizeX - (worldSizeX / 2);    
    position.y = 0.0f;
    position.z = quantisedZ / 255.0f * worldSizeZ - (worldSizeZ / 2);
    group->setPos(position);                                                        

     
     
     
    {
        static int s_trace = -1;
        static int s_count = 0;
        if (s_trace < 0)
            s_trace = std::getenv("BF2_TRACE_OBJECTDB") ? 1 : 0;
        if (s_trace)
        {
            std::fprintf(stderr,
                "[SPAWNGRP] #%d id=%u netId=%u team=%d active=%d aiOnly=%d points=%d "
                "q=(%u,%u) world=(%d,%d) pos=(%.1f, %.1f)\n",
                ++s_count, static_cast<unsigned>(spawnGroupId), netId, team,
                active ? 1 : 0, onlyForAI ? 1 : 0, hasSpawnPoints ? 1 : 0,
                static_cast<unsigned>(quantisedX), static_cast<unsigned>(quantisedZ),
                worldSizeX, worldSizeZ,
                static_cast<double>(position.x), static_cast<double>(position.z));
            std::fflush(stderr);
        }
    }

    return static_cast<SpawnGroup*>(group)->m_spawnGroupId;                         
}

 
 
void SpawnManager::removeClientSpawnGroup(int groupId) { _removeGroup(groupId, true); }

 
int SpawnManager::createDynamicSpawnGroup()
/* RECON: different 33:12237 */ {
    unsigned int id = 192;
    while (getSpawnGroup(static_cast<int>(id)))
    {
        if (++id > 0xFFu)
            return -1;
    }
    getCreateSpawnGroup(id, 0, false);
    return static_cast<int>(id);
}

static int stub_7(int*) /* RECON: stub 33:12237 */ { int a[40]; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }  
int SpawnManager::createExistingDynamicSpawnGroup(int groupId)
{
    if (getSpawnGroup(groupId))
        return -1;                                    
    getCreateSpawnGroup(static_cast<unsigned int>(groupId), 0, false);
    return groupId;
}

 
bool SpawnManager::addSpawnPoint(ISpawnPoint* point, int groupId)
/* RECON: different 33:37239 */ {
    if (!point)
        return false;
    if (!game->queryInterface(IID_IGameServer))
        return false;
    char text[288];  // [CHOSEN, not recovered] unused buffer for stack size
    world::IObject* object = static_cast<world::IObject*>(point->queryInterface(world::IID_IObject));
    ISpawnPointTemplate* spawnTemplate = static_cast<ISpawnPointTemplate*>(
        world::object_detail::LayoutAccess::objectTemplate(object)->queryInterface(IID_ISpawnPointTemplate));
    ISpawnGroup* group;
    if (groupId == -1)
    {
        group = getCreateSpawnGroup(static_cast<unsigned int>(point->getSpawnGroupId()), 0, false);
        spawnTemplate->getControlPointId();                       
        group->setControlPointId(static_cast<unsigned int>(spawnTemplate->getControlPointId()));
    }
    else
    {
        group = getSpawnGroup(groupId);
        point->setSpawnGroupId(groupId);                          
    }
    if (!group)
        return false;
    m_spawnPoints.push_back(point);
    static_cast<SpawnGroup*>(group)->addSpawnPoint(point);
    return true;
}

 
 
 
const std::list<int>& SpawnManager::getGroupsForTeam(int team)
{
    std::map<int, ISpawnGroup*>::iterator it;
    m_groupsForTeam.clear();
    for (it = m_spawnGroups.begin(); it != m_spawnGroups.end(); ++it)
    {
        SpawnGroup* group = static_cast<SpawnGroup*>(it->second);
        if (group->getTeam() == team && group->m_hasSpawnPoints)
        {
            int groupId = it->first;
            m_groupsForTeam.push_back(groupId);
        }
    }
    return m_groupsForTeam;
}

 
 
 
 
const std::list<int>& SpawnManager::getGroupsForPlayer(world::IPlayer* player)
/* RECON: different 33:53346 */ {
    std::map<int, ISpawnGroup*>::iterator it = std::map<int, ISpawnGroup*>::iterator();
    m_groupsForTeam.clear();
    if (!player)
        return m_groupsForTeam;

    for (it = m_spawnGroups.begin(); it != m_spawnGroups.end(); ++it)
    {
        SpawnGroup* group = static_cast<SpawnGroup*>(it->second);
        if (group->getTeam() == player->getTeam() &&
            (!group->m_onlyForAI || player->getIsAIPlayer()))
        {
            if (group->getSquad() == -1 ||
                (group->getSquad() == player->getSquadId() && !player->getIsSquadLeader()))
            {
                if (group->m_hasSpawnPoints)
                {
                    int groupId = it->first;
                    m_groupsForTeam.push_back(groupId);
                }
            }
        }
    }
    return m_groupsForTeam;
}

 
void SpawnManager::markGroupDirty(ISpawnGroup* group)
/* RECON: unverified */ {
    static_cast<SpawnGroup*>(group)->m_positionDirty = true;
}

 
 
 
void SpawnManager::listSpawnGroups()
{
    std::map<int, ISpawnGroup*>::iterator it = std::map<int, ISpawnGroup*>::iterator();
    for (it = m_spawnGroups.begin(); it != m_spawnGroups.end(); ++it)
    {
        ISpawnGroup* group = it->second;
        if (group->getSpawnPoints().size() == 1)
            group->getSpawnPoints()[0]->getOverrideEnterOnSpawn();
    }
    char text[336];  // [CHOSEN, not recovered] unused buffer for stack size
}

 
 
 
bool SpawnManager::canTeamGetAnySpawnGroup(int team)
{
    std::map<int, ISpawnGroup*>::iterator it;
    for (it = m_spawnGroups.begin(); it != m_spawnGroups.end(); ++it)
    {
        SpawnGroup* group = static_cast<SpawnGroup*>(it->second);
        if (group->getTeam() != team && static_cast<int>(group->m_spawnPoints.size()) > 0 && group->m_teamSettable)
            return true;
    }
    return false;
}

 
 
void SpawnManager::remove(const ISpawnPoint* point)
/* RECON: different 33:44211 */ {
    ISpawnPoint* mutablePoint = const_cast<ISpawnPoint*>(point);
    const int groupId = mutablePoint->getSpawnGroupId();
    if (getSpawnGroup(groupId))
    {
        ISpawnGroup*& slot = m_spawnGroups[groupId];
        static_cast<SpawnGroup*>(slot)->removeSpawnPoint(mutablePoint);
    }
    for (std::list<ISpawnPoint*>::iterator it = m_spawnPoints.begin(); it != m_spawnPoints.end(); ++it)
    {
        if (*it == point)
        {
            m_spawnPoints.erase(it);
            return;
        }
    }
}

 
void SpawnManager::removeGroup(int groupId)
/* RECON: different 33:38845 */ {
    char text[288];  // [CHOSEN, not recovered] unused buffer for stack size
    if (game->queryInterface(IID_IGameServer))
        _removeGroup(groupId, false);
}

 
 
 
void SpawnManager::_removeGroup(int groupId, bool clientRemoved)
/* RECON: different 33:59526 */ {
    std::map<int, ISpawnGroup*>::iterator it = m_spawnGroups.find(groupId);
    if (it == m_spawnGroups.end())
        return;
    SpawnGroup* group = static_cast<SpawnGroup*>(it->second);
    if (!clientRemoved)
        removeSpawnGroupOnClients(-1, group);
    io::networkManager->removeNetworkable(group->m_networkableId);
    group->m_networkableId = 0;
    if (group)
        delete group;
    m_spawnGroups.erase(it);
}

 
 
void SpawnManager::removeAll()
/* RECON: different 33:66825 */ {
    while (!m_spawnGroups.empty())
        _removeGroup(m_spawnGroups.begin()->first, true);
    m_mappedGroupIds.clear();
    m_nextGroupId = 1;
}

 
 
 
 
ISpawnGroup* SpawnManager::getSpawnGroup(int groupId)
/* RECON: different 33:35828 */ {
    std::map<int, ISpawnGroup*>::iterator it = m_spawnGroups.find(groupId);
    return it != m_spawnGroups.end() ? it->second : 0;
}

 
 
 
 
void SpawnManager::makeAverageGroupPositionDirty(int groupId)
/* RECON: different 33:53926 */ {
    ISpawnGroup* group = getSpawnGroup(groupId);      
    if (!group)
        return;

    ISpawnGroup*& slot = m_spawnGroups[groupId];      
    (void)slot;                                       
    markGroupDirty(group);                            
}

int SpawnManager::getMappedSpawnGroupId(int groupId, int forWhom)
/* RECON: different 33:36387 */ {
    const std::pair<int, int> key(groupId, forWhom);

    std::map<std::pair<int, int>, int>::iterator it = m_mappedGroupIds.find(key);
    if (it != m_mappedGroupIds.end())
        return it->second;

    char text[288];  // [CHOSEN, not recovered] unused buffer for stack size
    const int id = m_nextGroupId++;
    m_mappedGroupIds.insert(std::make_pair(key, id));
    return id;
}

 
 
void SpawnManager::addRef()
{
    ++m_refCount;
}
int SpawnManager::getRef()
{
    return m_refCount;
}

 
 
 
int SpawnManager::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0)
        delete this;                  

    return remaining;
}


void* SpawnManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<SpawnManager*>(this);

    if (iid == IID_ISpawnManager)
        return const_cast<SpawnManager*>(this);

    return 0;
}
const std::map<int, ISpawnGroup*>& SpawnManager::getSpawnGroups()
{
    return m_spawnGroups;
}

 
 
bool SpawnManager::createSpawnGroupOnClients(int connectionId, ISpawnGroup* igroup)
/* RECON: unverified */ {
    SpawnGroup* group = static_cast<SpawnGroup*>(igroup);
    unsigned char x = 0, z = 0;
    group->getUnsignedWorldPosition(&x, &z);
    CreateSpawnGroupEvent* event = new CreateSpawnGroupEvent(
        static_cast<unsigned char>(group->m_spawnGroupId), group->m_networkableId,
        group->getTeam(), group->getActive(false), group->m_onlyForAI, group->m_hasSpawnPoints, x, z);
    if (connectionId == -1)
        game->sendGameEventToAllPlaying(event);
    else
        game->sendGameEventIfConnected(static_cast<unsigned int>(connectionId), event);
    return true;
}
void SpawnManager::removeSpawnGroupOnClients(int connectionId, ISpawnGroup* igroup)
/* RECON: unverified */ {
    SpawnGroup* group = static_cast<SpawnGroup*>(igroup);
    RemoveSpawnGroupEvent* event = new RemoveSpawnGroupEvent(
        static_cast<unsigned char>(group->m_spawnGroupId), group->m_networkableId);
    if (connectionId == -1)
        game->sendGameEventToAllPlaying(event);
    else
        game->sendGameEventIfConnected(static_cast<unsigned int>(connectionId), event);
}

 
 
 
IBase* SpawnManager::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;

    SpawnManager* self = new SpawnManager();                     

    void* itf = self->queryInterface(iid);                       
    if (itf == 0)
        self->release();                                         

    return static_cast<IBase*>(itf);
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:904 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:13592 dice::hfe::SpawnGroup::getRef */
/* RECON: missing 33:14481 std::_Rb_tree::find */
/* RECON: missing 33:15166 dice::hfe::SpawnGroup::setControlPointId */
/* RECON: missing 33:16151 dice::hfe::SpawnGroup::getSquad */
/* RECON: missing 33:20681 dice::hfe::SpawnGroup::getOnlyForHuman */
/* RECON: missing 33:22710 _ZThn4_NK4dice3hfe10SpawnGroup14queryInterfaceEj */
/* RECON: missing 33:22867 dice::hfe::SpawnGroup::getControlPointId */
/* RECON: missing 33:26928 std::vector::erase */
/* RECON: missing 33:27070 _ZThn4_N4dice3hfe10SpawnGroup12setNetUpdateERNS0_2io9BitStreamEfbPNS2_12BaseLineDataEi */
/* RECON: missing 33:27479 std::_Rb_tree::lower_bound */
/* RECON: missing 33:29566 dice::hfe::SpawnGroup::setOnlyForHuman */
/* RECON: missing 33:29995 std::_Rb_tree::_M_erase */
/* RECON: missing 33:30487 _ZThn4_N4dice3hfe10SpawnGroup4initEPv */
/* RECON: missing 33:31175 dice::hfe::SpawnGroup::queryInterface */
/* RECON: missing 33:31285 _ZThn4_N4dice3hfe10SpawnGroup12getNetUpdateERNS0_2io9BitStreamEPNS2_12BaseLineDataEji */
/* RECON: missing 33:31703 dice::hfe::SpawnGroup::getMinimumBitSize */
/* RECON: missing 33:33624 _ZThn4_N4dice3hfe10SpawnGroup6getRefEv */
/* RECON: missing 33:35305 dice::hfe::SpawnGroup::release */
/* RECON: missing 33:36056 std::_Rb_tree::_M_insert */
/* RECON: missing 33:36271 _ZThn4_N4dice3hfe10SpawnGroupD0Ev */
/* RECON: missing 33:36705 _ZThn4_N4dice3hfe10SpawnGroup15updateStateMaskEPj */
/* RECON: missing 33:39607 dice::hfe::SpawnGroup::setPos */
/* RECON: missing 33:41259 dice::hfe::SpawnGroup::addRef */
/* RECON: missing 33:42133 dice::hfe::SpawnGroup::setTeam */
/* RECON: missing 33:45025 dice::hfe::SpawnGroup::setSquad */
/* RECON: missing 33:45461 std::_Rb_tree::insert_unique */
/* RECON: missing 33:48200 _ZThn4_N4dice3hfe10SpawnGroup6addRefEv */
/* RECON: missing 33:48781 _ZThn4_N4dice3hfe10SpawnGroupD1Ev */
/* RECON: missing 33:49218 dice::hfe::SpawnGroup::setActive */
/* RECON: missing 33:50314 std::_Rb_tree::insert_unique */
/* RECON: missing 33:50953 dice::hfe::SpawnGroup::getTeam */
/* RECON: missing 33:52421 std::vector::_M_insert_aux */
/* RECON: missing 33:52900 _ZThn4_N4dice3hfe10SpawnGroup7releaseEv */
/* RECON: missing 33:62991 _ZThn4_NK4dice3hfe10SpawnGroup17getMinimumBitSizeEv */
/* RECON: missing 33:67815 dice::hfe::SpawnGroup::getSpawnPoints */
