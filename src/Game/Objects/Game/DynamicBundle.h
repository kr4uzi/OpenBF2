#line 1 "Game/Objects/Game/DynamicBundle.h"
 
#ifndef GAME_OBJECTS_GAME_DYNAMICBUNDLE_H
#define GAME_OBJECTS_GAME_DYNAMICBUNDLE_H

#include "../Base/Bundle.h"

namespace dice { namespace hfe { namespace world {
class DynamicBundleTemplate;

 
class DynamicBundle : public Bundle
{
public:
    explicit DynamicBundle(const DynamicBundleTemplate*);
    virtual ~DynamicBundle();
};
} } }
#endif
