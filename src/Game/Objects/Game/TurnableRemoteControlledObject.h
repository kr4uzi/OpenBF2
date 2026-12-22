#line 1 "Game/Objects/Game/TurnableRemoteControlledObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_TURNABLEREMOTECONTROLLEDOBJECT_H      
#define GAME_OBJECTS_GAME_TURNABLEREMOTECONTROLLEDOBJECT_H

#include "RemoteControlledObject.h"

namespace dice {
namespace hfe {
namespace world {

class TurnableRemoteControlledObjectTemplate;

class TurnableRemoteControlledObject : public RemoteControlledObject
{
public:
    explicit TurnableRemoteControlledObject(const TurnableRemoteControlledObjectTemplate* objectTemplate);
    virtual ~TurnableRemoteControlledObject();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  initMission(Vec3& target);
    virtual int   updateMission(float dt);
    virtual int   getStatus() const;

    void setHostObjectRelativeTransformation(Mat4& transform);

protected:
      volatile int   m_refCount;
      const TurnableRemoteControlledObjectTemplate* m_template;
      Vec3  m_targetDirection;
      Vec3  m_initialHostForward;
      int   m_turnDirection;                                       
      int   m_projectionAxis;                                      
      int   m_rotationAxis;
      int   m_fixedAxis;
      float m_targetAngle;                                         
      float m_previousAngle;                                       
      Vec3  m_lastRotation;                                        
      int   m_status;
};

}  
}  
}  

#endif  
