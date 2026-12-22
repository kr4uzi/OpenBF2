#line 1 "Game/Objects/Game/SupplyObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_SUPPLYOBJECT_H      
#define GAME_OBJECTS_GAME_SUPPLYOBJECT_H

#include "../Base/Bundle.h"
#include "../SupplyObjectTemplate.h"

namespace dice {
namespace hfe {
class SimpleObjectNetworkable;
namespace world {

 
class SupplyObject : public Bundle
{
public:
    explicit SupplyObject(const SupplyObjectTemplate* objectTemplate);   
    virtual ~SupplyObject();                          

     
    virtual void init();                              
    virtual void disableCachedObject();               
    virtual void enableCachedObject();                
    virtual void destroy(bool force);                 
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
                                                      
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
                                                      
    virtual std::string getArmorInfo();               
                                                      
    virtual void initNetworkableComp();               

     
    void reset();                                     
    bool getWorkOnVehicles();                         
    bool getWorkOnSoldiers();                         
    bool hasHealAbility();                            
    bool hasAmmoAbility();                            
    bool hasEmptyHealStorage();                       
    bool hasEmptyAmmoStorage();
    void SubtractHeal(float amount);                  
    void SubtractAmmo(float amount);                  
    void setSuppliesLanded(bool landed);              

     
    void update(float dt);
    void workOnSoldiers();

    void heal(IObject* object);                       
    void reloadAmmo(IObject* object);                 
    void workOnVehicles();                            
                                                      
    void healAndReload(IObject* object);              
    int  updateTeamFromClosestCP();                   
                                                      

private:
     
     
    friend class ::dice::hfe::SimpleObjectNetworkable;
     
      const SupplyObjectTemplate* m_template;   
                                                          
                                                          
                                                          
                                                          
      int   m_team;                         
      float m_healStorage;                  
      float m_ammoStorage;                  
      float m_sharedStorage;                
                                                      
                                                      
                                                      
      bool  m_suppliesLanded;               
      char  _pad151[3];
};

}  
}  
}  

#endif  
