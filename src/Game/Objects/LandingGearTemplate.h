#line 1 "Game/Objects/LandingGearTemplate.h"
 
 

#ifndef GAME_OBJECTS_LANDINGGEARTEMPLATE_H      
#define GAME_OBJECTS_LANDINGGEARTEMPLATE_H

#include "RotationalBundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class LandingGearTemplate : public RotationalBundleTemplate
{
public:
    LandingGearTemplate();                               

    virtual unsigned int getClassID() const;             
    virtual ~LandingGearTemplate();
    virtual void* queryImplementation(unsigned int);     
    virtual IObject* createObject() const;               
    virtual bool makeScript(io::IStream*);               

     
    static bool m_forceGearUp;

      float m_gearDownHeight;                  
      float m_gearUpHeight;                    
      float m_gearDownSpeed;                   
      float m_gearUpSpeed;                     
      float m_gearUpDelay;                     
      float m_gearDownDelay;                   
      bool  m_invertGear;                      
};

}  
}  
}  

#endif
