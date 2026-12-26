/* RECON: partial 33:813 */ #line 1 "Game/GameLogic/GameLogicDamage.cpp"
 

#include "GameLogicDamage.h"

#include <cmath>
#include <cstring>
#include <map>
#include <iostream>

#include "../../Core/Ids.h"
#include "../../Core/IBase.h"
#include "../../Core/EventManager.h"                       
#include "../../Core/StringUtil.h"
#include "../Utility/Vars.h"
#include "../IGame.h"                                      
#include "../IGameLogic.h"                                 
#include "../Common/GameEvent.h"                           
#include "../GameEvents/KilledByEvent.h"
#include "../GameServer/ServerSettings.h"                  
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"
#include "../Objects/IPlayer.h"
#include "../Objects/ObjectLayoutAccess.h"                 
#include "../Objects/Game/TargetObject.h"                   
#include "../Objects/GameLogicComp/IArmorGLComp.h"
#include "../Objects/Projectiles/GenericProjectile.h"       
#include "../Python/PythonHost.h"                          
#include "../Python/PyRef.h"
#include "../../Math/Mat4.h"                               
#include "../../Scene/Object/PlayerManager.h"              
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "Player.h"                                        
#include "../../AI/AIInterface/AIInstance.h"                
#include "../../AI/AIInterface/BFKnowledge/BFCollisionHandler.h"
#include "../../AI/AIDLL/AI/Main/CommonSingletonServer.h"

namespace dice {
namespace hfe {

namespace world {

namespace {
 
 
int* const g_showDamageIndicatorForAll = Vars::getInt("show-damage-ndicator-for-all", 1);    

 
 
const bool g_damageDebugLocalPlayer = false;

IArmorGLComp* findArmor(IObject* start, IObject*& owner)
/* RECON: unverified */ {
    for (IObject* o = start; o; o = o->getParent())
        if (IObjectComponent* c = object_detail::LayoutAccess::armorComponent(o))
        {
            owner = o;
            return static_cast<IArmorGLComp*>(c);
        }
    owner = 0;
    return 0;
}
IPlayerControlObject* findPco(IObject* start)
/* RECON: unverified */ {
    for (IObject* o = start; o; o = o->getParent())
        if (void* p = o->queryInterface(IID_IPlayerControlObject))
            return static_cast<IPlayerControlObject*>(p);
    return 0;
}

 
 
IObject* projectileObjectGetDesignatedTarget(void* projectileObject)
/* RECON: unverified */ {
    IProjectileObject* const projectile = static_cast<IProjectileObject*>(projectileObject);
    return static_cast<GenericProjectile*>(projectile)->getTargetObject();
}

int designatedTargetGetPlayerId(IObject* target)
/* RECON: unverified */ {
    return static_cast<TargetObject*>(target)->getTargetPlayerId();
}
}  

static void fillKilledByData(KilledByData& data, IPlayer* killer, IPlayer* victim, IObject* weapon,
                      IObject* vehicle, IArmorGLComp* armor, int material, bool vehicleKill)
/* RECON: different 33:817 */ {
    data.victimPlayerId = static_cast<unsigned char>(victim->getId());             
    data.field04 = static_cast<unsigned short>(material);
    if (killer)
    {
        data.killerPlayerId = static_cast<unsigned char>(killer->getId());
        data.isKillerPlayerAlive = true;
    }
    else
        data.isKillerPlayerAlive = false;
    if (!vehicleKill && weapon)
        data.someObjTemplateId = weapon->getTemplate()->getId();                   
    if (vehicle)
    {
        IPlayerControlObject* killerPco = 0;
        if (killer)
            killerPco = findPco(killer->getVehicle());                             
        if (killerPco && killerPco->isChildSoldierActive())                        
            data.vehicleTemplateId = killer->getDefaultVehicle()->getTemplate()->getId();    
        else
            data.vehicleTemplateId = getRootParent(vehicle)->getTemplate()->getId();
    }
    if (armor)
    {
        data.lastHitBoneIndex = static_cast<unsigned char>(armor->getLastHitBoneIndex());    
        data.lastHitDirection = armor->getLastHitDirection();                      
    }
}

void GameLogicDamage::serverGiveDamage(IObject* object, float damage, IPlayer* attacker,
                                       std::list<WeakPtr<IPlayer> >* assistList, IObject* sourceObject,
                                       int team, IObject* weapon, IObject* vehicle, Vec3 position,
                                       Vec3 direction, int material, bool lastDamageType, bool  ,
                                       bool canTK, bool vehicleKill)
/* RECON: different 33:51158 */ {
    IObject* owner = 0;
    IArmorGLComp* armor = findArmor(object, owner);
    if (!owner || !armor || armor->isInvunerable() || owner->isObjectDestroyed())    
        return;

     
    IPlayer* credited = attacker;
    bool stampLastHit = true;
    if (team > 0)
    {
        if (!attacker)
            stampLastHit = false;
        else if (attacker->getTeam() != team)                                      
        {
            attacker = 0;
            credited = 0;
        }
    }
    if (stampLastHit && credited)
    {
        armor->setLastHitPlayer(credited);                                         
        armor->setLastHitWeapon(weapon);                                           
        armor->setLastHitVehicle(vehicle);                                         
        armor->setLastHitCanTK(canTK);                                             
        armor->setLastDamageType(lastDamageType ? 1 : 0);                          
    }

    IObject* root = getRootParent(owner);
    const Vec3& rootPos = root->getAbsolutePosition();                             
    Vec3 hitPlace;
    hitPlace.x = position.x - rootPos.x;
    hitPlace.y = position.y - rootPos.y;
    hitPlace.z = position.z - rootPos.z;
    armor->setLastHitPlace(hitPlace);                                              
    armor->setLastHitDirection(direction, false);                                  
    if (!const_cast<IObjectTemplate*>(owner->getTemplate())->queryImplementation(CID_SimpleObjectTemplate))
        return;

     
    bool teamKill = false;
    IPlayer* seatPlayer = 0;
    bool fullDestroy = false;
    std::list<IPlayer*> victims;
    std::map<IPlayer*, int> assists;
    bool dies = false;
    bool wreckDies = false;
    const bool wasDamaged = armor->getStatus() != 0;                               
    bool soldier = owner->getTemplate()->getClassID() == CID_SoldierTemplate;

    IPlayerControlObject* pco = findPco(owner);
    if (pco)
    {
        std::map<int, IPlayerControlObject*>* pcos = pco->getPcos();               
        IPlayer* occupant = pco->getOccupingPlayer();                              
        if (occupant)
        {
            if (*g_showDamageIndicatorForAll || soldier)
            {
                const float norm = damage / armor->getMaxHitPoints();              
                armor->accumulateDamageNorm(norm);                                 
                if (!attacker || attacker == occupant || attacker->getTeam() != occupant->getTeam() || canTK)
                {
                    const float accumulated = armor->getAccumulatedDamageNorm();   
                    if (accumulated > gameLogic->getHitIndicationThreshold())      
                    {
                        armor->resetAccumulatedDamageNorm();                       
                         
                         
                        occupant->updateHitFromDirection(hitPlace);
                        if (occupant->getId() == 255)
                            eventManager->postEvent(ECHud, 52, 0, 0.0f);           
                    }
                }
                else
                    armor->resetAccumulatedDamageNorm();
                if (soldier)
                {
                    fullDestroy = occupant->getDefaultVehicle() != occupant->getVehicle();    
                    soldier = !fullDestroy;
                }
            }
        }

        if (!soldier)
        {
            const float hitPoints = armor->getHitPoints();                         
            if (hitPoints - damage > 0.001f)
                fullDestroy = false;
            else
                dies = true;
        }
        else if (armor->getStatus() != 1)
        {
            if (armor->getHitPoints() - damage <= 0.0f)
                dies = true;
        }
        if (soldier)
        {
            const float after = armor->getHitPoints() - damage;
            if (-armor->getMaxWreckHitPoints() >= after)                           
                wreckDies = true;
        }

        for (std::map<int, IPlayerControlObject*>::iterator it = pcos->begin(); it != pcos->end(); ++it)
        {
            seatPlayer = getPlayer(it->second->getOccupingPlayer());               
            if (!seatPlayer)
                continue;

            if (!dies)
            {
                if (wreckDies)
                    victims.push_back(seatPlayer);
            }
            else if (seatPlayer->getIsAlive() != true)                             
                game->exitVehicle(seatPlayer, true, true);                         
            else if (!attacker)
            {
                seatPlayer->getIsManDown();                                        
                victims.push_back(seatPlayer);
            }
            else if (seatPlayer->getIsManDown())
                victims.push_back(seatPlayer);
            else
            {
                if (attacker->getTeam() == seatPlayer->getTeam())
                {
                    teamKill = true;
                    if (canTK && attacker != seatPlayer)
                    {
                         
                        static_cast<Player*>(seatPlayer)->m_field264 = attacker->getId() + 256;
                        if (ai::g_aiInstance)
                        {
                            int ids[3] = { attacker->getId(), seatPlayer->getId(), 0 };
                            eventManager->postEvent(ECAI, 11, ids, 0.0f);          
                        }
                    }
                }
                else
                {
                    if (assistList)
                    {
                        for (std::list<WeakPtr<IPlayer> >::iterator a = assistList->begin();
                             a != assistList->end(); ++a)
                        {
                            if (IPlayer* p = a->get())
                            {
                                const int value = a == assistList->begin() ? 3 : 2;
                                assists.insert(std::make_pair(p, value));
                            }
                        }
                    }
                    if (sourceObject)
                    {
                        if (void* projectile = sourceObject->queryInterface(IID_IProjectileObject))
                        {
                            if (IObject* target = projectileObjectGetDesignatedTarget(projectile))    
                            {
                                const Vec3& a = owner->getAbsolutePosition();
                                const Vec3& b = target->getAbsolutePosition();
                                const float dy = a.y - b.y, dx = a.x - b.x, dz = a.z - b.z;
                                if (sqrtf(dy * dy + dx * dx + dz * dz) < 10.0f)
                                {
                                    IPlayer* designator =
                                        playerManager->getPlayerFromId(designatedTargetGetPlayerId(target));    
                                    if (designator && designator != attacker)
                                        assists.insert(std::make_pair(designator, 1));
                                }
                            }
                        }
                    }
                }

                 
                std::list<DamageFromPlayer>* ledger = armor->getDamageFromPlayers();    
                std::map<int, float> byId;
                float best = 0.0f;
                IPlayer* candidate = 0;
                for (std::list<DamageFromPlayer>::iterator r = ledger->begin(); r != ledger->end(); ++r)
                {
                    candidate = r->player.get();
                    if (!candidate || candidate == attacker)
                        continue;
                    if (candidate->getTeam() != seatPlayer->getTeam())
                    {
                        std::map<int, float>::iterator f = byId.find(candidate->getId());
                        if (f == byId.end())
                        {
                            byId.insert(std::make_pair(candidate->getId(), r->amount));
                            if (r->amount > best)
                                best = r->amount;
                        }
                        else
                        {
                            f->second = r->amount + f->second;
                            if (candidate->getId() == f->first)
                                best = f->second;
                            else if (f->second > best)
                            {
                                best = f->second;
                                candidate = playerManager->getPlayerFromId(f->first);
                            }
                        }
                    }
                }
                armor->getTeamDamagePlayers()->clear();                            
                ledger->clear();
                if (candidate)
                {
                    const float norm = best / armor->getMaxHitPoints();
                    if (norm >= 0.5f)
                        assists.insert(std::make_pair(candidate, 2));
                }
                victims.push_back(seatPlayer);
            }

             
             
             
            {
                Mat4 lookAt = Mat4::getIdentity();
                owner->getAbsoluteTransformation();                                
                owner->getAbsoluteTransformation();                                
                const Mat4& ownerTransform = owner->getAbsoluteTransformation();   
                Vec3 up( 0.0f, 1.0f, 0.0f );
                calcLookAtMatrix(lookAt, owner->getAbsolutePosition(), position, up);
                IPlayer* const localPlayer = playerManager->getLocalHumanPlayer();  
                (void) localPlayer; (void) ownerTransform;
                if (attacker && seatPlayer && attacker != seatPlayer)
                {
                    seatPlayer->getTeam();
                    attacker->getTeam();
                }
            }
        }
    }

     
    ai::IBFCollisionHandler* collisionHandler;
    if (attacker && weapon &&
        (collisionHandler = static_cast<ai::IBFCollisionHandler*>(
            ai::CommonSingletonServer::m_iBFCollisionHandler)) && seatPlayer)
    {
        Vec3 pos = position;
        const unsigned int weaponId = weapon->getObjectId();                        
         
         
         
         
        collisionHandler->handleProjectileDamage(owner, damage, seatPlayer->getId(), weaponId, pos);
    }

     
    if (dies && !wasDamaged)
    {
        if (owner->queryInterface(IID_IPlayerControlObject))
        {
            python::PyRef args = python::buildArgs(owner, attacker);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(24), args.get());
        }
    }

     
    for (std::list<IPlayer*>::iterator v = victims.begin(); v != victims.end(); ++v)
    {
        IPlayer* victim = *v;
        if (!victim->getIsManDown())                                               
        {
            if (teamKill && !canTK)
                continue;
            if (attacker && attacker->getScoreData())                              
                attacker->getScoreData();
            IObject* killerWeapon = (vehicle && vehicleKill) ? 0 : weapon;
            {
                python::PyRef args = python::buildArgs(victim, attacker, killerWeapon, assists, vehicle);
                python::pythonHost()->handleEvent(static_cast<ScriptEvent>(1), args.get());
            }
            KilledByData data;
            std::memset(&data, 0, sizeof(data));
            fillKilledByData(data, attacker, victim, weapon, vehicle, armor, material, vehicleKill);
            KilledByEvent* event = new KilledByEvent(data);
            game->sendGameEventToAllConnected(event);                              
            eventManager->postEvent(ECGameLogic, 3, &data, 0.0f);                  
            for (std::map<IPlayer*, int>::iterator a = assists.begin(); a != assists.end(); ++a)
            {
                IPlayer* player = a->first;
                int score = a->second;
                PostRemoteEvent* remote = new PostRemoteEvent(static_cast<EventCategory>(0), 9,
                                                              player->getId(), &score, 4, 0.0f);
                game->sendGameEventIfConnected(player->getId(), remote);           
            }
        }
        if (!soldier || wreckDies)
            gameLogic->killPlayer(victim, true, attacker == 0);                    
    }

     
    IPlayer* perpetrator = 0;
    if (attacker)
    {
        IObject* dummy = 0;
        IArmorGLComp* attackerArmor = findArmor(attacker->getVehicle(), dummy);    
        perpetrator = attackerArmor == armor ? 0 : attacker;
    }
    armor->damage(damage, perpetrator);                                            
    if (fullDestroy)
        armor->fullDestroy();                                                      
}

 
 
float GameLogicDamage::calcDamage(IObject* object, float damage, int team, bool splash,
                                  bool noFriendlyFireMod)
/* RECON: different 33:48038 */ {
    if (g_damageDebugLocalPlayer)
    {
        const std::list<IPlayer*>& players = playerManager->getPlayers();         
        for (std::list<IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it)
        {
            IPlayer* p = getPlayer(*it);
            if (p->getDefaultVehicle() == object                                    
                || (*it)->getVehicle() == object                                    
                || getRootParent((*it)->getVehicle()) == object)
            {
                if (*it == playerManager->getLocalHumanPlayer())                   
                    return 0.0f;
            }
        }
    }

    IObject* root = getRootParent(object);
    IPlayerControlObject* pco = findPco(object);
    float mod = 1.0f;
    if (pco && (!pco->getVehicleMod(static_cast<VehicleMod>(4))                   
                || !pco->getVehicleMod(static_cast<VehicleMod>(5))))
    {
        if (pco->getVehicleMod(static_cast<VehicleMod>(4)))
            mod = 0.9f;
        else
            mod = pco->getVehicleMod(static_cast<VehicleMod>(5)) ? 1.1f : 1.0f;
    }

    bool soldierLike = false;
    const IObjectTemplate* rootTemplate = root->getTemplate();
    if (rootTemplate
        && (rootTemplate->getClassID() == CID_SoldierTemplate
            || root->getTemplate()->getClassID() == CID_LadderContainerTemplate))
        soldierLike = true;

    if (team <= 0 || noFriendlyFireMod || !pco)
        return damage * mod;

    const bool sameTeam = pco->getTeam() == team;                                 
    int percent;
    if (splash)
    {
        if (soldierLike && sameTeam)
            percent = serverSettings->m_soldierSplashFriendlyFire;                 
        else if (!soldierLike && sameTeam)
            percent = serverSettings->m_vehicleSplashFriendlyFire;                 
        else
            return damage * mod;
    }
    else
    {
        if (soldierLike && sameTeam)
            percent = serverSettings->m_soldierFriendlyFire;                       
        else if (!soldierLike && sameTeam)
            percent = serverSettings->m_vehicleFriendlyFire;                       
        else
            return damage * mod;
    }
    damage = static_cast<float>(percent) / 100.0f * damage;
    return damage * mod;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:821 */ { int a[40]; a[0] = 0; a[1] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:11518 dice::hfe::python::to_py */
/* RECON: missing 33:12019 dice::hfe::python::buildArgs */
/* RECON: missing 33:57207 dice::hfe::python::buildArgs */
