#line 1 "Game/Objects/Game/AnimatedBundle.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_ANIMATEDBUNDLE_H      
#define GAME_OBJECTS_GAME_ANIMATEDBUNDLE_H

#include "../Base/Bundle.h"
#include "../IAnimatedBundle.h"

namespace dice {
namespace anim {
class IAnimationSystem;
class Skeleton;
}
namespace hfe {
namespace world {

class AnimatedBundleTemplate;

class AnimatedBundle : public Bundle, public IAnimatedBundle      
{
public:
    explicit AnimatedBundle(const AnimatedBundleTemplate* objectTemplate);
    virtual ~AnimatedBundle();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual void  handleVisualUpdate(float, float);   

     
    virtual void  setTriggerMessage(int message);
    virtual void  clearTriggerMessage(int message);
    virtual void  setActiveAnimationSystem(int index);
    virtual void* getActiveAnimationSystem();

protected:
     
     
      volatile int             m_refCount;                  
      anim::IAnimationSystem* m_animationSystems[2];  
      int             m_activeAnimationSystemIndex;    
      anim::Skeleton* m_skeleton;                  
};

}  
}  
}  

#endif  
