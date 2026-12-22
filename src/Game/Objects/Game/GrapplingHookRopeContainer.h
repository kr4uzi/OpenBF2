#line 1 "Game/Objects/Game/GrapplingHookRopeContainer.h"
 
 

#ifndef GAME_OBJECTS_GAME_GRAPPLINGHOOKROPECONTAINER_H
#define GAME_OBJECTS_GAME_GRAPPLINGHOOKROPECONTAINER_H

#include "PlayerControlObject.h"

#include <vector>

namespace dice {
namespace hfe {

class GrapplingHookContainerCreateEvent;
class GrapplingHookContainerUpdateEvent;
class GrapplingHookContainerDetachEvent;
class ServerConnection;

namespace world {

class GrapplingHookRope;
class GrapplingHookRopeContainerTemplate;
class RopeLink;
class Soldier;

 
 
class GrapplingHookRopeContainer : public PlayerControlObject
{
public:
    
#ifndef ENUMDEF_AnimationState
#define ENUMDEF_AnimationState
enum AnimationState
    {
        AnimationState_1 = 1,      
        AnimationState_2 = 2,      
        AnimationState_4 = 4       
    };
#endif


    void initialize(Soldier*, GrapplingHookRope*, unsigned int);
    void setCurrentState(unsigned int segmentIndex, float t);
    void setState(AnimationState);
    IObject* getCamera();

    explicit GrapplingHookRopeContainer(const GrapplingHookRopeContainerTemplate*);
    virtual ~GrapplingHookRopeContainer();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  destroy(bool force);
    virtual io::INetworkable* getNetworkable() const;
    virtual void  handleFrameUpdate(float deltaTime);
    virtual void  handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
    virtual bool  enter(IPlayer*);
    virtual void  exit();
    virtual bool  isAllowedToExit();

     
    virtual bool _enter(IPlayer*);
    virtual void _exit();
    virtual bool applyCameraAnimation(const Mat4&, Mat4&);
    virtual bool allowEnterOtherVehicle();

private:
    void updateClimbAnimation();
    void handleClimber();
    void handleDismount(std::vector<RopeLink*>::iterator, int);

    friend class GrapplingHookRope;
    friend class GrapplingHookRopeContainerTemplate;
    friend class PlayerControlObject;
    friend class ::dice::hfe::GrapplingHookContainerCreateEvent;
    friend class ::dice::hfe::GrapplingHookContainerUpdateEvent;
    friend class ::dice::hfe::GrapplingHookContainerDetachEvent;
     
     
    friend class ::dice::hfe::ServerConnection;

      int m_refCount;
      float _float3C0;                    
      const GrapplingHookRopeContainerTemplate* m_containerTemplate;
      GrapplingHookRope* m_rope;
      Soldier* m_soldier;
      RopeLink* m_segment;
      unsigned int m_segmentIndex;
      float m_entryAngle;
      float _float3DC;                    
      float m_segmentProgress;
      Vec3 m_initialSoldierPosition;
      Vec3 m_detachPosition;
      float _float3FC;
      float _float400;
      float _float404;                    
      float m_eventField18;
      float _float40C;
      float m_animationTime;               
      float _float414;
      AnimationState m_animationState;
      AnimationState m_previousAnimationState;
};

}  
}  
}  

#endif  
