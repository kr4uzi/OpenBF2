#line 1 "Game/Objects/Game/AreaObject.h"
 
#ifndef GAME_OBJECTS_GAME_AREAOBJECT_H
#define GAME_OBJECTS_GAME_AREAOBJECT_H

#include "../Base/Bundle.h"

namespace dice { namespace hfe { namespace world {
class AreaObjectTemplate;
class AreaObject : public Bundle
{
public:
    explicit AreaObject(const AreaObjectTemplate*);
    virtual ~AreaObject();
    virtual void init();
    virtual void handleFrameUpdate(float);
    void addAbsolutePoint();
    void renderLines();

private:
    const AreaObjectTemplate* m_areaTemplate;  
    Mat4 m_areaTransformation;                 
};
} } }
#endif
