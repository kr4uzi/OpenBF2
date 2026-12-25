/* RECON: partial 33:1637 */ #line 1 "Game/Objects/Game/SupplyDropManager.cpp"
 

#include "SupplyDropManager.h"

#include <list>
#include <string>
#include <vector>

#include "../../../Core/Ids.h"
#include "../../../Core/EventManager.h"
#include "../../../Core/System.h"
#include "../../../Math/Vec3.h"
#include "../../../Physics/HeightmapCluster.h"
#include "../../../Scene/Object/ObjectManager.h"
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../../Scene/Object/PlayerManager.h"
#include "../../Common/GameEvent.h"
#include "../../GameEvents/SupplyDropEvent.h"
#include "../../IGame.h"
#include "../../IGameLogic.h"
#include "../../Main/Game.h"
#include "../IObject.h"
#include "../IObjectTemplate.h"
#include "../IPlayer.h"

namespace dice {
namespace hfe {

namespace world { extern IBase* heightmapCluster; }

namespace world {

SupplyDropManager* SupplyDropManager::m_pInstance = 0;        

SupplyDropManager::SupplyDropManager()
    : m_dropTimers()                                          
{
    reset();
}

SupplyDropManager* SupplyDropManager::Instance()
{
    if (!m_pInstance)
        m_pInstance = new SupplyDropManager();                
    return m_pInstance;
}

void SupplyDropManager::Release()
{
    if (m_pInstance)
    {
        delete m_pInstance;                                   
        m_pInstance = 0;
    }
}

void SupplyDropManager::reset()
{
    m_dropTimers.clear();                                     
    m_lastDropTimes[1] = 0.0f;                                
    m_lastDropTimes[0] = 0.0f;                                
}

bool SupplyDropManager::requestSupplyDrop(unsigned char team, Vec2& where)
/* RECON: different 33:20794 */ {
    const unsigned char index = static_cast<unsigned char>(team - 1);
    if (index > 1)
        return false;

    const float now = static_cast<float>(g_system->getExactTime());
    if (now - m_lastDropTimes[index] < 59.900002f)
        return false;

    m_lastDropTimes[index] = now;
    if (game->queryInterface(IID_IGameServer))
    {
        spawnSupplyDrop(team, where);
        return true;
    }

    game->sendGameEvent(0xFFFFFFFFu,
                        new SupplyDropEvent(where.x, where.y, static_cast<int>(team)));
    return true;
}

 
 
 
SupplyDropManager::~SupplyDropManager()
/* RECON: unverified */ {
}

bool SupplyDropManager::spawnSupplyDrop(unsigned char team, const Vec2& where)
/* RECON: different 33:45783 */ {
    Vec3 position( where.x, 500.0f, where.y );
    IHeightmapCluster* const cluster = static_cast<IHeightmapCluster*>(heightmapCluster);

#if DEDICATED && !defined(_MSC_VER)
    float landingHeight = ((float)(cluster->getHeightInWorldCoords(where.x, where.y)));  
#else
    float landingHeight = cluster->getHeightInWorldCoords(where.x, where.y);
#endif
    const float waterHeight = cluster->getWaterLevelInWorldCoords(position);
    if (waterHeight > landingHeight)
        landingHeight = waterHeight;

    const Vec3 rayEnd( position.x, position.y - 500.0f, position.z );
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    if (checkIfRayHitAnyObjectOrGround(position, rayEnd, 0, hitObject,
                                       false, false, true, &hitPoint)
        && hitPoint.y > landingHeight)
    {
        landingHeight = hitPoint.y;
    }

    position.y = gameLogic->getSupplyDropHeight() + landingHeight;
    return spawnSupplyDrop(team, position);
}

bool SupplyDropManager::spawnSupplyDrop(unsigned char team, const Vec3& where)
/* RECON: different 33:35645 */ {
    const std::string templateName("supply_crate");
    IObjectTemplate* const objectTemplate = objectTemplateManager->getTemplate(templateName);
    const Vec3 rotation( 0.0f, 0.0f, 0.0f );

    IObject* const crate =
        game->createObjectOnAllClients(objectTemplate, where, rotation, true, 0, 0);
    if (!crate)
        return false;

    reportSupplyDrop(team, where);
    return true;
}

void SupplyDropManager::reportSupplyDrop(unsigned char team, const Vec3& where)
/* RECON: different 33:22462 */ {
    IPlayer* const localHuman = playerManager->getLocalHumanPlayer();
    const std::list<IPlayer*>& players = playerManager->getPlayers(team);
    Vec3 payload = where;

    for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
    {
#if !DEDICATED
         
         
        if (!isDedicated() && (!localHuman || localHuman->getId() == (*it)->getId()))
        {
            if (!isDedicated())
                eventManager->postEvent(ECHud, 83u, &payload, 0.0f);
            continue;
        }
#endif
        PostRemoteEvent* const event =
            new PostRemoteEvent(ECHud, 83, false, &payload, 12, 0.0f);
        game->sendGameEventIfConnected((*it)->getId(), event);
    }
}

bool SupplyDropManager::handleSuppliesLanding(IObject* supplyObject, IObject* collidedWith)
/* RECON: different 33:59047 */ {
    if (!supplyObject)
        return false;
     
     
     
    if (supplyObject->getClassID() == CID_SupplyObjectTemplate)
        return false;

    if (collidedWithSpawningObject(collidedWith))
    {
        destroyCrate(supplyObject);
        return true;
    }

    std::vector<IObject*> children;
    getChilds(supplyObject, children, 0, 0);

    IObject* chute = 0;
    const IObjectTemplate* chuteTemplate = 0;
    for (std::vector<IObject*>::const_iterator it = children.begin(); it != children.end(); ++it)
    {
        IObject* const candidate = *it;
        const IObjectTemplate* const candidateTemplate =
            candidate ? candidate->getTemplate() : 0;
        if (candidateTemplate && candidateTemplate->getName() == "supply_parachute")
        {
            chute = candidate;
            chuteTemplate = candidateTemplate;
            break;
        }
    }
    if (!chute || !chuteTemplate)
        return false;

    addCrate(static_cast<int>(supplyObject->getObjectId()));
    return disableChute(supplyObject, chute);
}

bool SupplyDropManager::collidedWithSpawningObject(IObject* object)
/* RECON: different 33:43751 */ {
    if (!object)
        return false;

     
     
    const IObjectTemplate* const objectTemplate = object->getTemplate();
    if (!objectTemplate || objectTemplate->getClassID() != CID_PlayerControlObjectTemplate)
        return false;

    IPlayerControlObject* playerControlObject = 0;
    for (IObject* current = object; current; current = current->getParent())
    {
        playerControlObject = static_cast<IPlayerControlObject*>(
            current->queryInterface(IID_IPlayerControlObject));
        if (playerControlObject)
            break;
    }
    if (!playerControlObject)
        return false;

    const float now = static_cast<float>(g_system->getExactTime());
    return now - playerControlObject->getTimeSpawned() < 3.0f;
}

bool SupplyDropManager::disableChute(IObject*, IObject* chute)
{
    if (!chute)
        return false;
    chute->updateFlags(1, 0);
    return true;
}

bool SupplyDropManager::destroyCrate(IObject* crate)
/* RECON: unverified 33:60660 */ {
    if (!crate)
        return false;
    removeCrate(static_cast<int>(crate->getObjectId()));
    return game->destroyObject(crate);
}

bool SupplyDropManager::addCrate(int id)
/* RECON: unverified 33:38428 */ {
    if (m_dropTimers.find(id) != m_dropTimers.end())
        return false;
    const float now = static_cast<float>(g_system->getExactTime());
    m_dropTimers.insert(std::make_pair(id, now));
    return true;
}

bool SupplyDropManager::removeCrate(int id)
/* RECON: different 33:39026 */ {
    std::map<int, float>::iterator it;
    it = m_dropTimers.find(id);
    if (it == m_dropTimers.end())
        return false;
    m_dropTimers.erase(it);
    return true;
}

void SupplyDropManager::update()
/* RECON: different 33:18628 */ {
    for (std::map<int, float>::iterator it = m_dropTimers.begin(); it != m_dropTimers.end();)
    {
        std::map<int, float>::iterator current = it;
        IObject* const crate =
            objectManager->getObjectFromGrid(static_cast<unsigned int>(current->first));
        if (!crate)
        {
            ++it;
            m_dropTimers.erase(current);
            continue;
        }

        const double elapsed = g_system->getExactTime() - static_cast<double>(current->second);
        if (elapsed <= static_cast<double>(gameLogic->getSupplyDropNumSecsToLive()))
        {
            ++it;
            continue;
        }

        ++it;
        m_dropTimers.erase(current);
        destroyCrate(crate);                                  
    }
}

namespace {
 
 
SupplyDropManager* const initializedSupplyDropManager =
    (supplyDropManager = SupplyDropManager::Instance());
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:1643 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
