#line 1 "Game/Objects/SupplyObjectTemplate.h"
 

#ifndef GAME_OBJECTS_SUPPLYOBJECTTEMPLATE_H      
#define GAME_OBJECTS_SUPPLYOBJECTTEMPLATE_H

#include "Base/BundleTemplate.h"

#include <vector>

namespace dice {
namespace hfe {
namespace world {

struct GameTemplateConsoleAccess;

 
class SupplyObjectTemplate : public BundleTemplate
{
public:
    SupplyObjectTemplate();

    virtual unsigned int getClassID() const;
    virtual ~SupplyObjectTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool  makeScript(io::IStream*);        

     
     
    bool testVehicleType(IObject* object) const;

protected:
     
     
    friend class SupplyObject;
    friend struct GameTemplateConsoleAccess;        

     
     
      float radius;                     

      int   team;                       

      bool  workOnVehicles;             
      bool  workOnSoldiers;             
                                                  
      char  _pad186[2];

     
      float damageSpeed;
      float healSpeed;
      float refillAmmoSpeed;
      float restoreSpeed;

     
      float healStorageSize;            
      float ammoStorageSize;            
      float sharedStorageSize;          
                                                  

     
     
      bool  visibleOn3dMap;             
      char  _pad1A5[3];

     
      int   mapIcon3d;                  
      bool  destroyWhenEmptyStorage;    
      char  _pad1AD[3];

     
      std::vector<int> vehicleTypes;    
                                                  
                                                  

      bool  teamFromClosestCP;          
};

}  
}  
}  

#endif  
