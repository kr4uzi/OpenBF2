#line 1 "Game/Objects/OverheadCameraTemplate.h"
 

#ifndef GAME_OBJECTS_OVERHEADCAMERATEMPLATE_H      
#define GAME_OBJECTS_OVERHEADCAMERATEMPLATE_H

#include "Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace hud { class BF2HudManager; }
namespace world {

struct BaseTemplateConsoleAccess;

 
class OverheadCameraTemplate : public BundleTemplate
{
public:
    OverheadCameraTemplate();

    virtual void  addRef();                           
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    
    virtual unsigned int getClassID() const;
    virtual ~OverheadCameraTemplate();                
    virtual void* queryImplementation(unsigned int);  
    virtual IObject* createObject() const;            
    virtual bool  makeScript(io::IStream*);           

protected:
     
    friend class OverheadCamera;
    friend class ::dice::hfe::hud::BF2HudManager;  
    friend struct BaseTemplateConsoleAccess;        

      int   m_refCount3;                      
      float m_activeFOV;                      
     
     
      float m_speed;                          
      float m_height;                         
};

}  
}  
}  

#endif  
