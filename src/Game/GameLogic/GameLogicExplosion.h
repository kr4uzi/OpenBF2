#line 1 "Game/GameLogic/GameLogicExplosion.h"
 
 
 
 

#ifndef GAME_GAMELOGIC_GAMELOGICEXPLOSION_H      
#define GAME_GAMELOGIC_GAMELOGICEXPLOSION_H

#include <vector>

#include "../../Core/WeakPtr.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPlayer;
class IArmorGLComp;

class GameLogicExplosion
{
public:
     
    static void serverUpdateExplosionDamage();
    static bool serverHandleExplosion(const Vec3&, float, int, float, IPlayer*,
                                      IArmorGLComp*, int, IObject*, IObject*, float,
                                      IObject*, IObject*, float, bool, bool);
    static bool serverHandleExplosionOnObject(IObject*, const Vec3&, const Vec3&,
                                              const Vec3&, float, float, int, float,
                                              IPlayer*, IArmorGLComp*, int, IObject*,
                                              IObject*, IObject*, float, float&);
     
     
    static void clientHandleExplosion(const Vec3&, float, int, float, IPlayer*, IArmorGLComp*, int,
                                      IObject*, IObject*, float, IObject*, IObject*, float, bool, bool);
    static void handleExplosion(const Vec3&, float, int, float, IPlayer*, IArmorGLComp*, int,
                                IObject*, IObject*, float, IObject*, IObject*, float,
                                bool, bool);
    static bool handleExplosionForceOnObject(IObject*, const Vec3&, const Vec3&,
                                             const Vec3&, float, float, IArmorGLComp*,
                                             float, IObject*, float, float, bool);
    static float checkExplosionOnSoldier(const Vec3&, IObject*, float, IObject*);
    static float getExplosionRadiusMod(float radius, float distance);

     
    static std::vector<WeakPtr<IObject> > m_explosionObject[2];
    static std::vector<WeakPtr<IObject> > m_explosionSourceObject[2];
    static std::vector<float>             m_explosionDamage[2];
    static std::vector<WeakPtr<IPlayer> > m_explosionPlayer[2];
    static std::vector<unsigned int>      m_explosionTeam[2];
    static std::vector<WeakPtr<IObject> > m_explosionWeapon[2];
    static std::vector<WeakPtr<IObject> > m_explosionVehicle[2];
    static std::vector<Vec3>              m_explosionPos[2];
    static int                            m_currentExplosion;
};

}  
}  
}  

#endif  
