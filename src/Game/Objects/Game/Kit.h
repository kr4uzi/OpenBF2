#line 1 "Game/Objects/Game/Kit.h"
 
 

#ifndef GAME_OBJECTS_GAME_KIT_H      
#define GAME_OBJECTS_GAME_KIT_H

#include <map>
#include <vector>
#include <string>
#include <utility>
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

#include "../Item.h"

namespace dice {
namespace hfe {
class GameClient;    
namespace world {

class KitTemplate;

class Kit : public Item
{
public:
     
     
     
     
    explicit Kit(const KitTemplate* objectTemplate);
    virtual ~Kit();                                        

     
    virtual void init();
    virtual void disableCachedObject();
    virtual void initNetworkableComp();
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool remote);
    virtual void handlePickup(IPlayer* player, IObject* obj);
    virtual void handleDrop(IPlayer* player, IObject* obj);
    virtual bool enableItem();
    virtual void disableItem();

     
     
     
    virtual int getType() const;

     
     
     
    unsigned int getCreationIndex() const;

    void updateUnlockStatus();                             
    void updateGeometry(bool pickedUp);
    void setGeomIndex(int index);                          
    bool checkIfPartExists(IObject* skip, int itemIndex) const;

     
    void  updateAbility();
    float getAbilityUpdate() const;                        
    float getCurrentAbility() const;
    void  setCurrentAbility(float ability);
    bool  taxAbility(float cost);                          

     
    std::vector<std::pair<std::string, VehicleMod> >* getKitVehicleMods();

     
    void giveSoldierKitItems(IObject* soldier, IPlayer* player);
    void addObjectToSoldier(IObject* soldier, IPlayer* player, IObject* obj);

     
     
     
    friend int kitChosenUnlockLevel(IObject* kit);
     
    friend class PlayerControlObject;
     
    friend class ::dice::hfe::GameClient;

protected:
     
     
     
     
    const KitTemplate* kitTemplate() const;

     
      std::map<IObject*, IObject*> m_partOwners;                     
      std::map<IObject*, std::vector<IObject*> > m_itemContainers;   
      IObject* m_recycleBin;                      
      float m_currentAbility;                     
      int   m_chosenUnlockLevel;                  
      int   m_geomIndex;                          
      int   m_defaultGeomIndex;                   
      int   m_dropGeomIndex;                      
      const KitTemplate* m_kitTemplate;           
};

}  
}  
}  

#endif  
