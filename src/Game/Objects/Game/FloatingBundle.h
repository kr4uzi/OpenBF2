#line 1 "Game/Objects/Game/FloatingBundle.h"
 
 

#ifndef GAME_OBJECTS_GAME_FLOATINGBUNDLE_H      
#define GAME_OBJECTS_GAME_FLOATINGBUNDLE_H

#include "RotationalBundle.h"

namespace dice {
namespace hfe {
namespace world {

class FloatingBundleTemplate;

class FloatingBundle : public RotationalBundle
{
public:
    explicit FloatingBundle(const FloatingBundleTemplate* objectTemplate);
    virtual ~FloatingBundle();

    virtual void init();
    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void handleUpdate(float, unsigned int);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);

protected:
      float m_floaterAngle;
};

}  
}  
}  

#endif  
