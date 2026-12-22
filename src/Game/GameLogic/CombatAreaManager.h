/* RECON: partial */ #line 1 "Game/GameLogic/CombatAreaManager.h"
 
#ifndef GAME_GAMELOGIC_COMBATAREAMANAGER_H
#define GAME_GAMELOGIC_COMBATAREAMANAGER_H

#include <vector>
#include <map>
#include <string>
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

class CombatArea;
namespace world { class IPlayer; class IObject; 
#ifndef ENUMFWD_VehicleCategory
#define ENUMFWD_VehicleCategory
enum VehicleCategory {};
#endif
 }

 
 
class CombatAreaManager
{
public:
    CombatAreaManager();                                     
    ~CombatAreaManager();                                    

     
     
    bool isPlayerInside(world::IPlayer* player);

     
    bool getAiCombatAreas(std::vector<CombatArea*>& areas) const;
     
    float calculateCircumferenceSqrs(CombatArea* area) const;

     
    bool isAiPositionInside(const Vec3& position, const std::vector<CombatArea*>& areas) const;

     
     
    float getTimeAllowedOutside(world::IObject* object);

     
    float getDamage(world::IObject* object);
    void reset();                                            

     
    CombatArea* createCombatArea(const std::string& name);

     
    CombatArea* setActiveCombatArea(const std::string& name);

     
    void deleteActiveCombatArea();

     
    std::string getActiveCombatAreaName();

     
    void addVehicleDamage(world::VehicleCategory vehicleCategory, float damage);

     
    void addVehicleTimer(world::VehicleCategory vehicleCategory, float seconds);

    static CombatAreaManager* getInstance() /* RECON: unverified */ { return m_instance; }    

     
     
      CombatArea* m_activeArea;                    
      std::vector<CombatArea*> m_areas;            

     
      bool m_useCombatAreas;                        

     
      float m_defaultTimeAllowedOutside;            
      float m_defaultDamage;                        

     
      std::map<world::VehicleCategory, float> m_vehicleDamage;  
      std::map<world::VehicleCategory, float> m_vehicleTimers;  

private:
    static CombatAreaManager* m_instance;                     
};

}  
}  

#endif  
