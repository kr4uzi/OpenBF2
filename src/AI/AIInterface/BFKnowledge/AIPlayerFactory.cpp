/* RECON: partial 33:4444 */ #line 1 "AI/AIInterface/BFKnowledge/AIPlayerFactory.cpp"
 

#include "AIPlayerFactory.h"
#include <algorithm>

#include "AIPlayer.h"                                  
#include "IAIObject.h"                                 
#include "IAIObjectPlugIn.h"                           
#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../../Game/GameLogic/Player.h"            

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Scene/Object/PlayerManager.h"    
#include "../SingletonServer.h"    

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

 
 
bool isOccupiedObject(IAIObject* object, IAIObject* exclude)
{
    IAIObject* const primary = object->getPrimaryObject();           
    IAIObjectUnit* const unit = primary->getUnit();                  
    if (!unit)
        return false;
    if (exclude != primary && unit->isOccupied())                    
        return true;
    int iterator;
    for (IAIObject* secondary = primary->getFirstSecondaryObject(iterator);    
         secondary;
         secondary = primary->getSecondaryObject(iterator))                    
    {
        IAIObjectUnit* const secondaryUnit = secondary->getUnit();
        if (exclude != secondary && secondaryUnit->isOccupied())
            return true;
    }
    return false;
}

 
 
AIPlayerFactory::AIPlayerFactory()
{
    m_players.resize(256, 0);
}

 
AIPlayerFactory::~AIPlayerFactory()
{
    for (std::vector<IAIPlayer*>::iterator it = m_players.begin(); it != m_players.end(); ++it)
        delete *it;
}

 
 
 
 
IAIPlayer* AIPlayerFactory::create()
/* RECON: different 33:25904 */ {
    return checkPointer(new AIPlayer());
}

 
IAIPlayer* AIPlayerFactory::create(int id)
/* RECON: unverified 33:37049 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromId(id);
    return player ? create(player) : 0;
}

 
IAIPlayer* AIPlayerFactory::create(const std::string& name)
/* RECON: unverified 33:21145 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromName(name);
    return player ? create(player) : 0;
}

 
 
 
IAIPlayer* AIPlayerFactory::create(world::IPlayer* player)
/* RECON: different 33:13948 */ {
    AIPlayer* const created = checkPointer(new AIPlayer(player));

     
    m_players[player->getId()] = created;

    return created;
}

 
 
void AIPlayerFactory::setIdToPlayerMapping(IAIPlayer* player)
{
    m_players[player->getId()] = player;
}

 
 
 
void AIPlayerFactory::removeIdToPlayerMapping(IAIPlayer* player)
{
    m_players[player->getId()] = 0;
}

 
 
 
 
void AIPlayerFactory::destroy(IAIPlayer* player)
{
    if (player->getPlayer())
    {
        m_players[player->getId()] = 0;
    }
    else
    {
        const std::vector<IAIPlayer*>::iterator it = std::find(m_players.begin(), m_players.end(), player);
        if (it != m_players.end())
            *it = 0;
    }
    if (player)
        delete player;
}

 
 
IAIPlayer* AIPlayerFactory::getPlayerFromId(int id)
{
    if (id < 0)
        return 0;

    return m_players[id];
}

 
 
 
 
const std::vector<IAIPlayer*>& AIPlayerFactory::getAllPlayers()
{
    return m_players;
}

 
 
int AIPlayerFactory::getPlayerIdFromName(const std::string& name)
/* RECON: unverified 33:52687 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromName(name);
    return player ? player->getId() : -1;
}

 
IAIPlayer* AIPlayerFactory::getPlayerFromLocalHumanPlayer()
/* RECON: unverified 33:14702 */ {
    world::IPlayer* const player = world::playerManager->getLocalHumanPlayer();
    return player ? m_players[player->getId()] : 0;
}

 
 
IAIPlayerFactory::IAIPlayerFactory()
/* RECON: different 33:33225 33:46331 */ {
    if (!CommonSingletonServer::m_iaiPlayerFactory)
    {
         
        classManager->registerSimpleSingleton(std::string("IAIPlayerFactory"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

 
 
IAIPlayerFactory::~IAIPlayerFactory()
/* RECON: unverified 33:30525 33:56976 33:62051 */ {
    if (CommonSingletonServer::m_iaiPlayerFactory == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IAIPlayerFactory"));
        BFSingletonServer::updateStaticMethods();
    }
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:4450 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
