#ifndef GAME_OBJECTS_IOBJECTCOMPONENT_H
#define GAME_OBJECTS_IOBJECTCOMPONENT_H

#include "../../Core/IBase.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;
class IPlayer;

enum TemplateMessage {   };

class IObjectComponent : public IBase
{
public:
    virtual unsigned int getInterfaceID() const;
    virtual void init(IObject*);
    virtual void destroy();

    virtual void setObject(IObject*) = 0;
    virtual IObject* getObject() const = 0;

    virtual bool hasUpdate() const;
    virtual void handleUpdate(float);
    virtual bool hasFrameUpdate() const;
    virtual void handleFrameUpdate(float);

    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
};

}
}
}

#endif
