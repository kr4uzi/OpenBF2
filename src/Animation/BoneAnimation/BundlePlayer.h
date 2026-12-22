#line 1 "Animation/BoneAnimation/BundlePlayer.h"

 


#ifndef ANIMATION_BONEANIMATION_BUNDLEPLAYER_H      
#define ANIMATION_BONEANIMATION_BUNDLEPLAYER_H

#include "Bundle.h"

namespace dice {
namespace hfe { namespace world { class IObject; } }
namespace anim {

class Trigger;
class Skeleton;
class BoneAnimation;

class BundlePlayer
{
public:
    BundlePlayer(Bundle& bundle, Trigger& trigger);
    ~BundlePlayer();                                               

     
     
    void resetTime();

     
     
     
    void setBlendAnimations(float blend, int indexA, int indexB);
     
     
     
    void setParameters(float parameter, float speed);
    float getSlerpFactor() const;
     
    void setIsPlaying(bool playing);
     
    void applyAnimations(Skeleton* skeleton);
     
    bool isFadingOut() const;
     
     
    bool update(hfe::world::IObject* object, float dt);
    bool applyAnimationOnSkeleton(Skeleton* skeleton, BoneAnimation* animation,
                                  float start, float weight);
    bool applyAnimationsOnSkeleton(Skeleton* skeleton, BoneAnimation* animationA,
                                   BoneAnimation* animationB, float blend, float offset);

     
     
     
     
      Bundle::AnimationList::iterator m_animIt;    
      Bundle::EventList::iterator     m_eventIt;   
      Bundle*  m_bundle;
      Trigger* m_trigger;
      float    m_time;                  
      float    m_forceTime;             
      bool     m_forceTimeSet;          
      float    m_fade;                  
      float    m_weight;                
      float    m_parameterWeight;       
      float    m_fadeWeight;            
      float    m_blendTransition;       
      float    m_timeOffset;            
      bool     m_isPlaying;
      bool     m_hasParameter;          
      bool     m_isMovement;            
      bool     m_isPostTrigger;         
      float    m_speed;                 
      int      m_prio;                  
      float    m_blendFactor;           
      int      m_blendIndexA;           
      int      m_blendIndexB;           
};

}  
}  

#endif  
