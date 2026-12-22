#line 1 "Game/Objects/FreeCameraTemplate.h"
 
 

#ifndef GAME_OBJECTS_FREECAMERATEMPLATE_H      
#define GAME_OBJECTS_FREECAMERATEMPLATE_H

#include "Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class FreeCameraTemplate : public BundleTemplate
{
public:
     
    FreeCameraTemplate();                             
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual ~FreeCameraTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;            
    virtual bool makeScript(io::IStream* stream);

protected:
     
     
    friend class FreeCamera;
    friend struct BaseTemplateConsoleAccess;

      int   m_refCount;
      float m_defaultFoV;
      float m_activeFoV;
};

}  
}  
}  

#endif  
