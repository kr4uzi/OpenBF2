#line 1 "Game/Objects/Game/ForceObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_FORCEOBJECT_H      
#define GAME_OBJECTS_GAME_FORCEOBJECT_H

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
namespace io { class PlayerInput; }
namespace world {

class ForceObjectTemplate;

class ForceObject : public SimpleObject
{
public:
    explicit ForceObject(const ForceObjectTemplate* objectTemplate);
    virtual ~ForceObject();

    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void handleUpdate(float, unsigned int);
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void initNetworkableComp();

    void addRotationalAcceleration(const Vec3& acceleration);

protected:
      const ForceObjectTemplate* m_template;
      float m_input;
      int   m_dword140;                     
      int   m_dword144;                     
};

}  
}  
}  

#endif  
