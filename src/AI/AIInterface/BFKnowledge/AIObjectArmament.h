#line 1 "AI/AIInterface/BFKnowledge/AIObjectArmament.h"
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTARMAMENT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTARMAMENT_H

#include <set>
#include <vector>

#include "IAIObjectPlugIn.h"

namespace dice {
namespace hfe {
namespace world { class IObject; }
namespace ai {

class AITemplateArmament;

class AIObjectArmament : public IAIObjectArmament
{
public:
    AIObjectArmament(IAIObject* object, AITemplateArmament* aiTemplate);
    virtual ~AIObjectArmament();

    virtual int getId() const;                                   
    virtual void createInformationPlugIn(unsigned int handle, bool real);    
    virtual void init();                                         
    virtual void update();                                       

    virtual int isAntiAircraft() const;                          
    virtual int getActiveWeapon() const;                         
    virtual void setActiveWeapon(unsigned int index, int side);  
    virtual IWeapon* getWeapon(unsigned int index) const;        
    virtual void setLastFiredWeapon();                           
    virtual IWeapon* getLastFiredWeapon() const;                 
    virtual const std::vector<IWeapon*>& getWeapons() const;     
    virtual int getWeaponIdFromActivationId(int activation, int fire) const;    
    virtual bool rearm(IWeapon* weapon, float amount, int side);     
    virtual bool getProjectilePosition(Vec3& out) const;         
    virtual bool getProjectileSpeed(Vec3& out) const;            

     
    void traverseObject(world::IObject* object);

private:
      std::vector<IWeapon*> m_weapons;
      int m_lastFiredWeapon;
      AITemplateArmament* m_template;
      unsigned int m_activeWeapon;
      std::set<unsigned int> m_informationHandles;
};

}  
}  
}  

#endif  
