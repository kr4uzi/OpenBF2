#line 1 "AI/AIInterface/BFKnowledge/BFCollisionHandler.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_BFCOLLISIONHANDLER_H
#define AI_AIINTERFACE_BFKNOWLEDGE_BFCOLLISIONHANDLER_H

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "AIAdapterTypes.h"

namespace dice {
namespace hfe {

class IBase;

namespace ai {

class IBFCollisionHandler
{
public:
    IBFCollisionHandler();
    virtual ~IBFCollisionHandler();

    virtual void removeAllProjectiles() = 0;
    virtual void handleCollision(world::IObject* a, world::IObject* b, const Vec3& at) = 0;
    virtual int handleProjectileTimeout(world::IProjectileObject* projectile, world::IObject* owner) = 0;
    virtual int handleProjectileFire(const Vec3& from, world::IProjectileObject* projectile, world::IObject* weapon, world::IPlayer* player) = 0;
    virtual void handleProjectileFire(world::IProjectileObject* projectile, world::IObject* weapon) = 0;
    virtual void handleProjectileDamage(world::IObject* target, float amount, int type, unsigned int id, Vec3 at) = 0;
    virtual void handleExplosionDamage(world::IObject* target, float amount, int type, unsigned int id, Vec3 at) = 0;
    virtual int handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, const Vec3& at, int a) = 0;
    virtual int handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, int a, const Vec3& at, int b) = 0;
    virtual int handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, world::IProjectileObject* projectile, world::IObject* weapon, int a) = 0;
    virtual int handleProjectileMiss(int a, world::IObject* object, int b, const Vec3& at) = 0;
    virtual void reset() = 0;
    virtual void updateBotProjectiles() = 0;
     
     
     
    virtual void addBotProjectile(int id, world::IObject* object, const Vec3& at) = 0;
    virtual void removeBotProjectile(int id) = 0;
    virtual bool botProjectilePassedPoint(int id) const = 0;
    virtual void botProjectilePrePostPoints(int id, Vec3& pre, Vec3& post) = 0;
    virtual const Vec3& botProjectilePrePoint(int id) = 0;
    virtual const Vec3& botProjectilePostPoint(int id) = 0;
    virtual const Vec3& botProjectileTargetPoint(int id) = 0;
    virtual float botProjectileMaxHeight(int id) = 0;
};

class BFCollisionHandler : public IBFCollisionHandler
{
public:
     
    struct BotProjectile
    {
        BotProjectile();      

          world::IObject* m_object;   
          bool m_active;              
          bool m_passed;              
          Vec3 m_prePoint;            
          Vec3 m_postPoint;           
          Vec3 m_startPoint;          
          Vec3 m_targetPoint;         
          float m_passDistanceSq;     
          float m_maxHeight;          
    };

    BFCollisionHandler();
    virtual ~BFCollisionHandler();

    virtual void removeAllProjectiles();
    virtual void handleCollision(world::IObject* a, world::IObject* b, const Vec3& at);
    virtual int handleProjectileTimeout(world::IProjectileObject* projectile, world::IObject* owner);
    virtual int handleProjectileFire(const Vec3& from, world::IProjectileObject* projectile, world::IObject* weapon, world::IPlayer* player);
    virtual void handleProjectileFire(world::IProjectileObject* projectile, world::IObject* weapon);
    virtual void handleProjectileDamage(world::IObject* target, float amount, int type, unsigned int id, Vec3 at);
    virtual void handleExplosionDamage(world::IObject* target, float amount, int type, unsigned int id, Vec3 at);
    virtual int handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, const Vec3& at, int a);
    virtual int handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, int a, const Vec3& at, int b);
    virtual int handleIndirectProjectileHit(world::IPlayer* player, IAIObject* object, world::IProjectileObject* projectile, world::IObject* weapon, int a);
    virtual int handleProjectileMiss(int a, world::IObject* object, int b, const Vec3& at);
    virtual void reset();
    virtual void updateBotProjectiles();
    virtual void addBotProjectile(int id, world::IObject* object, const Vec3& at);
    virtual void removeBotProjectile(int id);
    virtual bool botProjectilePassedPoint(int id) const;
    virtual void botProjectilePrePostPoints(int id, Vec3& pre, Vec3& post);
    virtual const Vec3& botProjectilePrePoint(int id);
    virtual const Vec3& botProjectilePostPoint(int id);
    virtual const Vec3& botProjectileTargetPoint(int id);
    virtual float botProjectileMaxHeight(int id);

private:
     
       
     
     
      int m_count;
      BotProjectile** m_projectiles;
};

}  
}  
}  

#endif  
