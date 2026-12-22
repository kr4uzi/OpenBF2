#line 1 "Game/Objects/Game/RopeLink.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_ROPELINK_H      
#define GAME_OBJECTS_GAME_ROPELINK_H

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
class GrapplingHookContainerUpdateEvent;
class ServerGameLogic;
namespace world {

class GrapplingHookRope;
class GrapplingHookRopeContainer;
class HookLinkTemplate;
class RopeLinkTemplate;
struct RopeParticle;

class RopeLink : public SimpleObject           
{
public:
    Vec3 getMidpoint();                        
    void setTransformation();
    void setAwake();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  initNetworkableComp();

private:
    explicit RopeLink(const RopeLinkTemplate*);
    virtual ~RopeLink();

    friend class GrapplingHookRope;
    friend class GrapplingHookRopeContainer;
    friend class HookLinkTemplate;
    friend class RopeLinkTemplate;
    friend class ::dice::hfe::GrapplingHookContainerUpdateEvent;
    friend class ::dice::hfe::ServerGameLogic;  

     
     
     
      volatile int m_refCount;
      GrapplingHookRope* m_rope;
      RopeParticle* m_startParticle;
      RopeParticle* m_endParticle;
      int m_climbDirection;       
      int _dword14C;              
                                                 
};

}  
}  
}  

#endif  
