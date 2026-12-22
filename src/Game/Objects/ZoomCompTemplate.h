/* RECON: partial */ #line 1 "Game/Objects/ZoomCompTemplate.h"
 
 

#ifndef GAME_OBJECTS_ZOOMCOMPTEMPLATE_H      
#define GAME_OBJECTS_ZOOMCOMPTEMPLATE_H

#include "CompTemplateInterfaces.h"
#include "../../IO/Console/IConsoleSaveable.h"
#include "../../IO/Input/Input.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

 
 
class ZoomCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{
public:
    ZoomCompTemplate();

    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent() = 0;   
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual bool  makeScript(io::IStream*);            

    void setCameraInput(io::PlayerInputMap input) /* RECON: unverified */ { m_cameraInput = input; }
    io::PlayerInputMap getCameraInput() const /* RECON: unverified */ { return m_cameraInput; }
    void setOnlyZoomWhenProne(bool value) /* RECON: unverified */ { m_onlyZoomWhenProne = value; }
    bool getOnlyZoomWhenProne() const /* RECON: unverified */ { return m_onlyZoomWhenProne; }

protected:
      io::PlayerInputMap m_cameraInput;
      bool  m_onlyZoomWhenProne;
      bool  _byteD;                             
      bool  _byteE;                             
      bool  _byteF;                             
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
