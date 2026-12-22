/* RECON: partial */ #line 1 "Game/Objects/Game/KitTemplate.h"
 
 

#ifndef GAME_OBJECTS_KITTEMPLATE_H      
#define GAME_OBJECTS_KITTEMPLATE_H

#include "../ItemTemplate.h"
#include <iosfwd>      
#include <list>
#include <string>
#include <vector>
#include <utility>
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

namespace dice {
namespace hfe {

class Player;                                 
class HudInformationLayer;
namespace hud { class HudAmmo; }

 
 
 
 
 

#ifndef ENUMFWD_KitType
#define ENUMFWD_KitType
enum KitType {};
#endif


namespace world {

class IObject;

 
 
 
 
std::ostream& operator<<(std::ostream& stream, KitType type);
std::istream& operator>>(std::istream& stream, KitType& type);

 
unsigned int kitCreationIndex(IObject* kit);
int          kitChosenUnlockLevel(IObject* kit);

class KitTemplate : public ItemTemplate
{
public:
     
    KitTemplate();
    virtual void addTemplate(const std::string& name);

     
    virtual unsigned int getClassID() const;               
    virtual void* queryImplementation(unsigned int cid);   

     
     
    virtual IObject* createObject() const;                 

     
    virtual void addBundleChilds(IObject* object) const;
#if DEDICATED && !defined(_WIN32)
    virtual bool makeScript(io::IStream* stream);
#endif

     
     
     
     
    friend class ::dice::hfe::Player;
    friend class ::dice::hfe::HudInformationLayer;
     
     
    friend unsigned int kitCreationIndex(IObject* kit);
     
    friend class Kit;
     
    friend class Soldier;
    friend class hud::HudAmmo;  

    friend struct GameTemplateConsoleAccess;      

     
     
    int getKitType() const;

     
    void setKitType(int type) /* RECON: unverified */ { m_kitType = type; }
    void setDropHeadwear(const std::string& value) /* RECON: unverified */ { m_dropHeadwear = value; }

     
    void setAbilityRestoreRate(float rate);

     
     
    void addKitVehicleMod(std::string name, int mod);

     
    int getHighestUnlockLevel();
    std::vector<IObjectTemplate*>* getUnlockItems(int level);  

protected:
     
     
     
      int   m_defaultGeomIndex;               
      float m_timeToLiveAfterDeath;           
      int   m_kitType;
      int   m_kitTeam;                        
     
      int   m_creationIndex;                  
      int   m_defaultWeaponIndex;             
      int   m_dropGeom;                       
     
      std::string m_dropHeadwear;             
      float m_sprintStaminaDissipationFactor;  

     
     
      std::vector<std::pair<std::string, VehicleMod> > m_kitVehicleMods;
                                                      
                                                      

      float m_abilityRestoreRate;
      float m_abilityUpdate;

     
      int   m_abilityInVehicleMaterial;       
      float m_abilityInVehicleStrength;       
      float m_abilityInVehicleRadius;         
     
      int   _dword1DC;                        
     
     
      std::list<int> _list1E0;

     
     
      std::vector<IObjectTemplate*> m_unlockItems;
};

}  
}  
}  

#endif  
