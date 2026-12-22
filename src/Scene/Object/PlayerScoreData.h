#line 1 "Scene/Object/PlayerScoreData.h"
 
 
 
 
 
 

#ifndef SCENE_OBJECT_PLAYERSCOREDATA_H      
#define SCENE_OBJECT_PLAYERSCOREDATA_H

#include <map>

namespace dice {
namespace hfe {
namespace world {

class IPlayer;
class IObject;

class PlayerScoreData                         
{
public:
    PlayerScoreData();

    void reset();
     
    void setRank(unsigned int rank, IPlayer* player);
     
     
     
    void addToHealScoreAmount(float amount, IObject* object);
    bool receiveHealScore(float limit);
    void addFractionalScore(float amount);
    bool receiveFractionalScore();
    void addToRepairScoreAmount(float amount, IObject* object);
    bool receiveRepairScore(float limit);
    void addToAmmoScoreAmount(float amount, IObject* object);
    bool receiveAmmoScore(float limit);
     
    void addVehicleDestroyed(unsigned int id);
    void addBulletsFired(unsigned int id, int count);
    void addBulletsGivingDamage(unsigned int id, int count, IObject* object);
     
    void setVehicleDestroyed(unsigned int id, unsigned short count);
    void setBulletsFired(unsigned int id, unsigned short count);
    void setBulletsGivingDamage(unsigned int id, unsigned short count);

     
      int   m_score;                   
      int m_field04;
      int m_field08;
      int m_field0C;
      int m_field10;
      int m_field14;
      int m_field18;
      float m_fractionalScore;         
      int   m_rank;                    
      float m_healScoreAmount;         
      float m_repairScoreAmount;       
      float m_ammoScoreAmount;         
      std::map<unsigned int, unsigned short> m_destroyedVehicles;     
      std::map<unsigned int, unsigned short> m_bulletsFired;          
      std::map<unsigned int, unsigned short> m_bulletsGivingDamage;   
      int m_field54;
      int m_field58;
      int m_field5C;
};

}  
}  
}  

#endif  
