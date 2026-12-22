#line 1 "Game/Objects/Game/Engine.h"
 
 

#ifndef GAME_OBJECTS_GAME_ENGINE_H      
#define GAME_OBJECTS_GAME_ENGINE_H

#include "EngineBase.h"
#if !DEDICATED
#include "../../../Platform/X87Compat.h"
#endif

namespace dice {
namespace hfe {
namespace world {

class Engine : public EngineBase
{
public:
    explicit Engine(const EngineTemplate* objectTemplate);
    virtual ~Engine();

    virtual void  handleUpdate(float, unsigned int);
    virtual void  reset();
    virtual float getCurrentTorque() const;
    virtual void  updatePhysics(float dt);                                   
    virtual float getCurrentRatio() const;                      

    void  feedbackLoop(Vec3 force, const Vec3& direction);
    LiveScalar getAirDensity(float height) const;
    LiveScalar forceIntoEngine(float input);
    void  debugDraw();
    void  resetTrackFriction();
    void  setTrackHasContact(float side);
    LiveScalar getSlope();
#if !DEDICATED
    float getMeanTrackFriction() const;
#endif

    friend class ResponsePhysics;                

protected:
      float    m_dword210;              
      int      m_dword214;              
      unsigned m_trackContact;
      float    m_slope;
};

}  
}  
}  

#endif  
