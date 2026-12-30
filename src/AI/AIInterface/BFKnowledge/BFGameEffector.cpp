/* RECON: partial 33:4184 */ #line 1 "AI/AIInterface/BFKnowledge/BFGameEffector.cpp"
 
#include <iostream>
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

namespace {

class IGameServerDestroyResult : public IBase
{
public:
    virtual void slot0() = 0;
    virtual void slot1() = 0;
    virtual void slot2() = 0;
    virtual void slot3() = 0;
    virtual void slot4() = 0;
    virtual void slot5() = 0;
    virtual bool destroyPlayer(world::IPlayer* player) = 0;
};

class IGameLogicRespawnResult : public IBase
{
public:
    virtual void slot04() = 0;
    virtual void slot05() = 0;
    virtual void slot06() = 0;
    virtual void slot07() = 0;
    virtual void slot08() = 0;
    virtual void slot09() = 0;
    virtual void slot10() = 0;
    virtual void slot11() = 0;
    virtual void slot12() = 0;
    virtual void slot13() = 0;
    virtual void slot14() = 0;
    virtual void slot15() = 0;
    virtual void slot16() = 0;
    virtual void slot17() = 0;
    virtual void slot18() = 0;
    virtual void slot19() = 0;
    virtual void slot20() = 0;
    virtual void slot21() = 0;
    virtual void slot22() = 0;
    virtual void slot23() = 0;
    virtual void slot24() = 0;
    virtual void slot25() = 0;
    virtual void slot26() = 0;
    virtual void slot27() = 0;
    virtual int reSpawnPlayer(world::IPlayer* player) = 0;
};

class IGameLogicEffectDamage : public IGameLogicRespawnResult
{
public:
    virtual void slot29() = 0;
    virtual void slot30() = 0;
    virtual void slot31() = 0;
    virtual void slot32() = 0;
    virtual void slot33() = 0;
    virtual void slot34() = 0;
    virtual void slot35() = 0;
    virtual void slot36() = 0;
    virtual void slot37() = 0;
    virtual void slot38() = 0;
    virtual void slot39() = 0;
    virtual void slot40() = 0;
    virtual void slot41() = 0;
    virtual void slot42() = 0;
    virtual void slot43() = 0;
    virtual void slot44() = 0;
    virtual void slot45() = 0;
    virtual void slot46() = 0;
    virtual void slot47() = 0;
    virtual void slot48() = 0;
    virtual void slot49() = 0;
    virtual void slot50() = 0;
    virtual void slot51() = 0;
    virtual void slot52() = 0;
    virtual void slot53() = 0;
    virtual void slot54() = 0;
    virtual void slot55() = 0;
    virtual void playEffect(const Vec3& position, const world::IObjectTemplate* effect,
                            const Vec3& direction) = 0;
    virtual int giveDamage(world::IObject*, float, world::IPlayer*,
                           std::list<WeakPtr<world::IPlayer> >*, world::IObject*,
                           int, world::IObject*, world::IObject*,
                           const Vec3&, const Vec3&, int, bool, bool, bool) = 0;
};

inline void setVec3(Vec3& out, const float* v)
/* RECON: unverified */ {
    out.set(v[0], v[1], v[2]);
}

}

 
 
IAIGameEffector::IAIGameEffector()
/* RECON: different 33:17403 33:56434 */ {
    if (!CommonSingletonServer::m_iaiGameEffector)
        classManager->registerSimpleSingleton(std::string("IAIGameEffector"), this);
}

 
 
IAIGameEffector::~IAIGameEffector()
{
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
{
    world::IObject* const object = vehicle->getObject();
    return game->enterVehicle(player->getPlayer(), object, false);
}

 
 
int BFGameEffector::exitVehicle(IAIPlayer* player)
{
    return game->exitVehicle(player->getPlayer(), true, true);
}

 
 
 
 
int BFGameEffector::terminatePlayer(int playerId)
{
    world::IPlayer* const player = world::playerManager->getPlayerFromId(playerId);
    IGameServer* const server =
        game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    return reinterpret_cast<IGameServerDestroyResult*>(server)->destroyPlayer(player);
}

 
 
int BFGameEffector::terminatePlayer(IAIPlayer* player)
{
    world::IPlayer* const target = player->getPlayer();
    IGameServer* const server =
        game ? static_cast<IGameServer*>(game->queryInterface(IID_IGameServer)) : 0;
    return reinterpret_cast<IGameServerDestroyResult*>(server)->destroyPlayer(target);
}

 
 
int BFGameEffector::addBot(int& a, int& b, std::string& name)
{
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
{
    return reinterpret_cast<IGameLogicRespawnResult*>(gameLogic)
        ->reSpawnPlayer(player->getPlayer());
}

 
 
 
void BFGameEffector::forceSpawnBot(IAIPlayer* player, const Vec3& position, const Vec3& rotation)
{
    if (!settings->boolGet(std::string("GSIsServer"), false))
        return;
    std::pair<Vec3, Vec3> at;
    setVec3(at.first, &position.x);
    setVec3(at.second, &rotation.x);
    static_cast<ServerGameLogic*>(gameLogic)->spawnPlayer(player->getPlayer(), &at);
}

 
 
 
 
int BFGameEffector::giveDamage(IAIObject* target, world::IPlayer* from, int type, float amount)
{
    const Vec3 direction(0.0f, 1.0f, 0.0f);
    const Vec3 position(0.0f, 0.0f, 0.0f);
    return reinterpret_cast<IGameLogicEffectDamage*>(gameLogic)->giveDamage(
        target->getObject(), amount, from, 0, 0, type, 0, 0, position, direction, -1,
        false, true, false);
}

 
void BFGameEffector::playEffect(const Vec3& position, int a, int b)
{
    queueSoundEffect(position, a, b);
    const Vec3 up( 0.0f, 1.0f, 0.0f );
    const world::IObjectTemplate* const effect = static_cast<const world::IObjectTemplate*>(
        static_cast<world::MaterialManager*>(world::materialManager)
            ->getEffectTemplate(static_cast<unsigned int>(a), static_cast<unsigned int>(b), 0));
    const Vec3 point(position.x, position.y, position.z);
    reinterpret_cast<IGameLogicEffectDamage*>(gameLogic)->playEffect(point, effect, up);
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
