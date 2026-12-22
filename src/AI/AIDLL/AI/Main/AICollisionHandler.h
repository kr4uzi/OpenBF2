#line 1 "AI/AIDLL/AI/Main/AICollisionHandler.h"
 
 
 
 
 
 

#ifndef AI_AIDLL_AI_MAIN_AICOLLISIONHANDLER_H
#define AI_AIDLL_AI_MAIN_AICOLLISIONHANDLER_H

#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>

#include "AIDllTypes.h"

namespace dice {
namespace hfe {
namespace ai {

 
 
class IAICollisionHandler
{
public:
    IAICollisionHandler();
    virtual ~IAICollisionHandler();
    virtual void handleProjectileFire(const Vec3&, world::IObject *, const Mat4&, int, IAIObject *, int, int) = 0;
    virtual int handleIndirectProjectileHit(int, IAIObject *, int, const Vec3&, int) = 0;
    virtual int handleIndirectProjectileHit(int, IAIObject *, const Vec3&, int) = 0;
    virtual int handleProjectileDamage(IAIObject *, IAIObject *, const int&, int) = 0;
    virtual int handleProjectileMiss(IAIObject *, int, int, const Vec3&) = 0;
    virtual int victimUpdate(int, int, const Vec3&, IAIObject *, IAIObject *) = 0;
    virtual int shooterUpdate(int, int, world::IObject *, IAIObject *, const Vec3&) = 0;
    virtual int handleProjectileTimeout(int, int, const Vec3&, bool) = 0;
};

 
class AICollisionHandler : public IAICollisionHandler
{
public:
    AICollisionHandler();
    virtual ~AICollisionHandler();

     
    virtual void handleProjectileFire(const Vec3&, world::IObject *, const Mat4&, int, IAIObject *, int, int);
    virtual int handleIndirectProjectileHit(int, IAIObject *, int, const Vec3&, int);
    virtual int handleIndirectProjectileHit(int, IAIObject *, const Vec3&, int);
    virtual int handleProjectileDamage(IAIObject *, IAIObject *, const int&, int);
    virtual int handleProjectileMiss(IAIObject *, int, int, const Vec3&);
    virtual int victimUpdate(int, int, const Vec3&, IAIObject *, IAIObject *);
    virtual int shooterUpdate(int, int, world::IObject *, IAIObject *, const Vec3&);
    virtual int handleProjectileTimeout(int, int, const Vec3&, bool);

     
     
    void checkIfGrenade(Bot* bot, IAIObject* projectile, const Vec3& position);    
    bool isC4(IAIObject* object);                                                  
    void updateBotsOnProjectile(IAIObject* projectile, const Vec3& position);      
};

}  
}  
}  

#endif  
