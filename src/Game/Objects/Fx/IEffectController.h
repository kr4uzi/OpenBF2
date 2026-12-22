#line 1 "Game/Objects/Fx/IEffectController.h"
 
 
#ifndef GAME_OBJECTS_FX_IEFFECTCONTROLLER_H
#define GAME_OBJECTS_FX_IEFFECTCONTROLLER_H

namespace dice { namespace hfe { namespace world {
class IObject;
class IEffectController
{
public:
    virtual void addNumEmittersPlaying() = 0;
    virtual void decNumEmittersPlaying() = 0;
    virtual IObject* getObject() const = 0;
};
} } }
#endif
