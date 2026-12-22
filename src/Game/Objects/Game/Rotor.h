#line 1 "Game/Objects/Game/Rotor.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_ROTOR_H      
#define GAME_OBJECTS_GAME_ROTOR_H

#include "../Base/Bundle.h"

namespace dice {
namespace hfe {
namespace world {

class RotorTemplate;

 
 
 
void clipRotation(Vec3& rotation, int axis);

class Rotor : public Bundle
{
public:
    explicit Rotor(const RotorTemplate* objectTemplate);
    virtual ~Rotor();

    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void handleVisualUpdate(float, float);
    virtual void handleUpdate(float, unsigned int);
    virtual void SetActiveLod(ObjectLodType lod);                            

    IObject* getEngine();

protected:
      bool  m_needsEngine;
      int   m_geomState;         
      float m_spinDownTimer;     
      float m_spinDownSpeed;     
      IObject* m_engine;
      Vec3  m_rotation;
};

}  
}  
}  

#endif  
