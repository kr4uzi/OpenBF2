#ifndef GAME_OBJECTS_IOBJECTTEMPLATECOMPONENT_H
#define GAME_OBJECTS_IOBJECTTEMPLATECOMPONENT_H

#include "../../Core/IPersistant.h"
#include "IObject.h"

namespace dice {
namespace hfe {
namespace world {

class ObjectTemplate;
class IObjectTemplate;

class IObjectTemplateComponent : public IPersistant
{
public:
    virtual unsigned int getClassID() const                = 0;
    virtual unsigned int getInterfaceID()                  = 0;

    virtual IObjectComponent* createComponent()            = 0;

    virtual void         objectCreated(IObject*)           = 0;
    virtual void         objectDestroyed(IObject*)         = 0;

    virtual void         setTemplate(IObjectTemplate*)     = 0;

    virtual void*        queryImplementation(unsigned int) = 0;
};

extern const unsigned int IID_IObjectTemplateComponent;

extern const unsigned int IID_IObjectComponent;

}
}
}

#endif
