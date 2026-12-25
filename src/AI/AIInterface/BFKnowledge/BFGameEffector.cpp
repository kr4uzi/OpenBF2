/* RECON: partial 33:4184 */ #line 1 "AI/AIInterface/BFKnowledge/BFGameEffector.cpp"
 

#include "BFGameEffector.h"

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"    
#include "../../../Core/ClassManager.h"
#include "../../../Core/Ids.h"                           
#include "../../../Game/IGame.h"                         
#include "../../../Game/IGameServer.h"                   
#include "../../../Scene/Object/PlayerManager.h"         
#include "../../../Game/IGameLogic.h"                    
#include "../../../Game/GameLogic/ServerGameLogic.h"     
#include "../../../Core/SettingsRepostitory.h"           
#include "../../../Physics/MaterialManager.h"
#include "AIPlayer.h"
#include "IAIObject.h"
#include "BFTimer.h"

namespace dice {
namespace hfe {

extern ClassManager* classManager;
namespace world { extern IBase* materialManager; }

namespace ai {

 
 
IAIGameEffector::IAIGameEffector()
/* RECON: different 33:17403 33:56434 */ {
    if (!CommonSingletonServer::m_iaiGameEffector)
        classManager->registerSimpleSingleton(std::string("IAIGameEffector"), this);
}

 
 
IAIGameEffector::~IAIGameEffector()
/* RECON: unverified 33:12643 33:31781 33:37406 */ {
    if (CommonSingletonServer::m_iaiGameEffector == this)
        classManager->unregisterSimpleSingleton(std::string("IAIGameEffector"));
}

 
BFGameEffector::BFGameEffector()
{
}

 
 
BFGameEffector::~BFGameEffector()
{
}

 
 
 
int BFGameEffector::enterVehicle(IAIPlayer* player, IAIObject* vehicle)
/* RECON: unverified 33:57405 */ {
    world::IObject* const object = vehicle->getObject();
    return game->enterVehicle(player->getPlayer(), object, false);
}

 
 
int BFGameEffector::exitVehicle(IAIPlayer* player)
/* RECON: unverified 33:12089 */ {
    return game->exitVehicle(player->getPlayer(), true, true);
}

 
 
 
 
int BFGameEffector::terminatePlayer(int playerId)
/* RECON: different 33:17719 */ {
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    IGameServer* const server =
        game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    server->destroyPlayer(player);
    return 0;
}

 
 
int BFGameEffector::terminatePlayer(IAIPlayer* player)
/* RECON: different 33:64755 */ {
    world::IPlayer* const target = player->getPlayer();
    IGameServer* const server =
        game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    server->destroyPlayer(target);
    return 0;
}

 
 
int BFGameEffector::addBot(int& a, int& b, std::string& name)
/* RECON: unverified 33:16557 */ {
    if (name.empty())
    {
        const IAISettings* const settings =
            static_cast<const IAISettings*>(CommonSingletonServer::m_iaiSettings);

        name.assign(settings->getBotName());
    }

     
    b = world::playerManager->getTeamToAddPlayer(1.0f, 1.0f);

    IGameServer* const server =
        game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;

    if (server)
    {
         
        IGameServer* const target =
            game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;

        a = target->createPlayer(name, true);
        return a;
    }

    a = -1;
}

 
 
int BFGameEffector::respawnBot(IAIPlayer* player)
/* RECON: different 33:59629 */ {
    return gameLogic->reSpawnPlayer(player->getPlayer());
}

 
 
 
void BFGameEffector::forceSpawnBot(IAIPlayer* player, const Vec3& position, const Vec3& rotation)
/* RECON: different 33:37977 */ {
    if (!settings->boolGet(std::string("GSIsServer"), false))
        return;
    std::pair<Vec3, Vec3> at;
    at.first = position;
    at.second = rotation;
    static_cast<ServerGameLogic*>(gameLogic)->spawnPlayer(player->getPlayer(), &at);
}

 
 
 
 
int BFGameEffector::giveDamage(IAIObject* target, world::IPlayer* from, int type, float amount)
/* RECON: different 33:24588 */ {
    world::IObject* const object = target->getObject();
    Vec3 position;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    Vec3 direction;
    direction.x = 0.0f;
    direction.y = 1.0f;
    direction.z = 0.0f;
    return gameLogic->giveDamage(object, amount, from, 0, 0, type, 0, 0, position, direction, -1,
                                 false, true, false);
}

 
void BFGameEffector::playEffect(const Vec3& position, int a, int b)
/* RECON: different 33:62955 */ {
    queueSoundEffect(position, a, b);
    const Vec3 up( 0.0f, 1.0f, 0.0f );
    const world::IObjectTemplate* const effect = static_cast<const world::IObjectTemplate*>(
        static_cast<world::MaterialManager*>(world::materialManager)
            ->getEffectTemplate(static_cast<unsigned int>(a), static_cast<unsigned int>(b), 0));
    const Vec3 point = position;
    gameLogic->playEffect(point, effect, up);
}

 
 
 
 
void BFGameEffector::playSoundEffects(double budget)
{
#if !DEDICATED
    IBFTimer* const timer = static_cast<IBFTimer*>(CommonSingletonServer::m_iBFTimer);
     
     
#if defined(BF2X87_NATIVE_EXTENDED)
    typedef float ClockValue;
#else
    typedef double ClockValue;
#endif
     
    const double deadline = static_cast<ClockValue>(timer->getUpdateTime()) + budget;
    for (std::vector<SoundEffect>::const_iterator it = m_soundEffects.begin();
         it != m_soundEffects.end(); ++it)
    {
        const Vec3 up( 0.0f, 1.0f, 0.0f );
        const world::IObjectTemplate* const effect = static_cast<const world::IObjectTemplate*>(
            static_cast<world::MaterialManager*>(world::materialManager)
                ->getEffectTemplate(static_cast<unsigned int>(it->materialA),
                                    static_cast<unsigned int>(it->materialB), 0));
        const Vec3 point = it->position;
        gameLogic->playEffect(point, effect, up);
        if (static_cast<ClockValue>(timer->getUpdateTime()) > deadline)
            break;
    }
    m_soundEffects.clear();
#endif
}

 
 
void BFGameEffector::queueSoundEffect(const Vec3&  , int  , int  )
{
     
     
     
     
     
     
     
}

 
 
 
int BFGameEffector::suicide(IAIPlayer* player)
{
    const int side = player->getSide();
    world::IPlayer* const from = player->getPlayer();
    IAIObject* const soldier = player->getSoldier();
    return giveDamage(soldier, from, side, 1e8f);
}

}  
}  
}  
