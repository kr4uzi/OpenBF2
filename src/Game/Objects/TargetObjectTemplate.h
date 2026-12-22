#line 1 "Game/Objects/TargetObjectTemplate.h"
 

#ifndef GAME_OBJECTS_TARGETOBJECTTEMPLATE_H      
#define GAME_OBJECTS_TARGETOBJECTTEMPLATE_H

#include "Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class ArtilleryHandler;
class LPTargetComp;
struct GameTemplateConsoleAccess;

 
class TargetObjectTemplate : public BundleTemplate
{
public:
    TargetObjectTemplate();

    virtual unsigned int getClassID() const;
    virtual ~TargetObjectTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool  makeScript(io::IStream*);        

     
     
     
    void setTimeToLive(float seconds);

protected:
     
     
    friend class TargetObject;
    friend class ArtilleryHandler;                  
    friend class LPTargetComp;                       
    friend struct GameTemplateConsoleAccess;        

      int   targetType;                      

     
      float timeToLive;                      
      int   timeToLiveTicks;                 

     
     
      bool  disableWhenWreck;                 
      bool  disableWhenEmptyVehicle;          
      char  _pad18A[2];

      float disableWhenEmptyVehicleDelay;    
};

}  
}  
}  

#endif  
