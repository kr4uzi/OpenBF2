#line 1 "Game/Objects/ForceObjectTemplate.h"
 
 

#ifndef GAME_OBJECTS_FORCEOBJECTTEMPLATE_H      
#define GAME_OBJECTS_FORCEOBJECTTEMPLATE_H

#include "Base/SimpleObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class ForceObjectTemplate : public SimpleObjectTemplate
{
     
    friend class ForceObject;
    friend struct VehicleTemplateConsoleAccess;
public:
    ForceObjectTemplate();                             
    virtual unsigned int getClassID() const;
    virtual ~ForceObjectTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;
    virtual bool  makeScript(io::IStream*);
#if !DEDICATED
    void setRotationalForce(const Vec3& value);
    Vec3 getRotationalForce() const;
#endif

protected:
      int   input;                      
                                                  
                                                  
      float force;                      

     
     
      float rotationalForce[3];         

      float constantForce;

     
     
      bool  isCounterForce;
      bool  useAbsoluteDirection;
      char  _pad17E[2];

      float startDelay;                 
      bool  onlyWhenOccupied;           
};

}  
}  
}  

#endif  
