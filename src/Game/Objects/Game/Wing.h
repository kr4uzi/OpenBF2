#line 1 "Game/Objects/Game/Wing.h"
 
 

#ifndef GAME_OBJECTS_GAME_WING_H      
#define GAME_OBJECTS_GAME_WING_H

#include "RotationalBundle.h"
#include "../../../Physics/LiveScalar.h"

namespace dice {
namespace hfe {
namespace world {

class WingTemplate;

class Wing : public RotationalBundle
{
public:
    explicit Wing(const WingTemplate* objectTemplate);
    virtual ~Wing();

    virtual void init();
    virtual void handleUpdate(float, unsigned int);                           
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);

    LiveScalar calculateNeutralLift(const Vec3& airflow, float pitchDegrees, float scale);

    friend class PhysicsWing;                                                 

protected:
      const WingTemplate* m_template;
      float m_liftRegulator;  
};

}  
}  
}  

#endif  
