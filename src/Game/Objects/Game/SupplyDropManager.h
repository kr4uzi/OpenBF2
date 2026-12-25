#line 1 "Game/Objects/Game/SupplyDropManager.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_SUPPLYDROPMANAGER_H      
#define GAME_OBJECTS_GAME_SUPPLYDROPMANAGER_H

#include <map>

namespace dice {
namespace hfe {

 struct Vec2; struct Vec3;               
typedef Vec2 Vec2;
typedef Vec3 Vec3;

namespace world {

class IObject;

class SupplyDropManager
{
public:
    SupplyDropManager();
    virtual ~SupplyDropManager();

    static SupplyDropManager* Instance();
    static void               Release();
    void reset();                                             

    bool requestSupplyDrop(unsigned char team, Vec2& where);
    bool spawnSupplyDrop(unsigned char team, const Vec2& where);
    bool spawnSupplyDrop(unsigned char team, const Vec3& where);
    void reportSupplyDrop(unsigned char team, const Vec3& where);
    bool handleSuppliesLanding(IObject* supplyObject, IObject* collidedWith);
    bool collidedWithSpawningObject(IObject* object);
    bool disableChute(IObject* supplyObject, IObject* chute);
    bool destroyCrate(IObject* crate);
    bool addCrate(int id);
    bool removeCrate(int id);
    void update();

      std::map<int, float> m_dropTimers;            
      float m_lastDropTimes[2];                     

private:
    static SupplyDropManager* m_pInstance;                    
};

extern SupplyDropManager* supplyDropManager;                  

}  
}  
}  

#endif  
