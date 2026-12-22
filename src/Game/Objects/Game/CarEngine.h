#line 1 "Game/Objects/Game/CarEngine.h"
 
 

#ifndef GAME_OBJECTS_GAME_CARENGINE_H      
#define GAME_OBJECTS_GAME_CARENGINE_H

#include "EngineBase.h"

namespace dice {
namespace hfe {
namespace world {

class CarEngine : public EngineBase
{
public:
    explicit CarEngine(const EngineTemplate* objectTemplate);
    virtual ~CarEngine();

    virtual void  handleUpdate(float, unsigned int);
    virtual void  reset();
    virtual float getGearRatio(int gear) const;
    virtual float getCurrentTorque() const;
    virtual int   getGearChange() const;
    virtual void  setGearChange(int change);

    void revDownEngine(float targetInput, float dt);
    void applyBrakes(float throttle, float threshold);

protected:
      int   m_gearChange;
      float m_gearChangeRatio;
};

}  
}  
}  

#endif  
