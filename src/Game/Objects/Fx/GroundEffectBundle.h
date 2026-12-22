#line 1 "Game/Objects/Fx/GroundEffectBundle.h"
 
 
 
#ifndef GAME_OBJECTS_FX_GROUNDEFFECTBUNDLE_H
#define GAME_OBJECTS_FX_GROUNDEFFECTBUNDLE_H
#include "../Base/SimpleObject.h"

namespace dice { namespace hfe { namespace world {
class GroundEffectBundleTemplate;

 
 
class GroundEffectBundle : public SimpleObject
{
public:
    explicit GroundEffectBundle(const GroundEffectBundleTemplate* objectTemplate);
    virtual ~GroundEffectBundle();
    virtual void init();
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool recursive);

    void calculateCurrentDistanceAndEffectPosition();
};
} } }
#endif
