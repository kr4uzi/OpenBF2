#line 1 "Game/Objects/Game/LandingGear.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_GAME_LANDINGGEAR_H
#define GAME_OBJECTS_GAME_LANDINGGEAR_H

#include "RotationalBundle.h"

namespace dice {
namespace hfe {
namespace world {

class LandingGearTemplate;

class LandingGear : public RotationalBundle
{
public:
    explicit LandingGear(const LandingGearTemplate* objectTemplate);
    virtual ~LandingGear() {}

    virtual void handleUpdate(float deltaTime, unsigned int updateFlags);
    virtual void handleMessage(TemplateMessage message, IPlayer* player,
                               bool flag);

protected:
      float        m_gearUpDelayRemaining;
      float        m_gearDownDelayRemaining;
      bool         m_gearUp;
     
     
      Vec3         m_savedRotation;
      unsigned int m_lastFullUpdateTick;                             
};

}  
}  
}  

#endif  
