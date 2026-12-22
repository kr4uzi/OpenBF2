#line 1 "Game/Objects/Game/MaskObject.h"
 

 
#ifndef GAME_OBJECTS_GAME_MASKOBJECT_H
#define GAME_OBJECTS_GAME_MASKOBJECT_H

#include "AnimatedBundle.h"
#include "../MaskObjectTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class Soldier;

class MaskObject : public AnimatedBundle
{
public:
    explicit MaskObject(const MaskObjectTemplate*);
    virtual ~MaskObject();
    virtual void init();
    virtual void handleUpdate(float, unsigned int);
    virtual void handleVisualUpdate(float, float);
    virtual MaskObjectType getType() const;  

    void updateGeometryPosition(Soldier*);
    Soldier* getSoldier() const;

private:
    const MaskObjectTemplate* m_maskTemplate;  
    bool m_geometryPositionInitialized;       
};

}  
}  
}  

#endif
