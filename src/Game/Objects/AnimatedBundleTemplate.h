#line 1 "Game/Objects/AnimatedBundleTemplate.h"
 
 

#ifndef GAME_OBJECTS_ANIMATEDBUNDLETEMPLATE_H      
#define GAME_OBJECTS_ANIMATEDBUNDLETEMPLATE_H

#include "Base/BundleTemplate.h"
#include <string>

namespace dice {
namespace anim {
class IAnimationSystemTemplate;
class Skeleton;
}
namespace hfe {
namespace world {

class AnimatedBundle;                             
class AnimatedBundleTemplate : public BundleTemplate
{
public:
    friend class AnimatedBundle;                  
     
    AnimatedBundleTemplate();                         
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual ~AnimatedBundleTemplate();
    virtual void* queryImplementation(unsigned int);
    virtual IObject* createObject() const;            
    virtual bool makeScript(io::IStream* stream);

     
     
     
    void skeleton(const std::string& name);
    void animationSystem1P(const std::string& name);
    void animationSystem3P(const std::string& name);

protected:
     
      int         m_refCount3;

     
      anim::Skeleton* m_skeleton;             
      anim::IAnimationSystemTemplate* m_animationSystem1P;  
      anim::IAnimationSystemTemplate* m_animationSystem3P;  

     
     
     
      char _pad18C[8];
};

}  
}  
}  

#endif  
