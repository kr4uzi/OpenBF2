#line 1 "Animation/BoneAnimation/BoneAnimation.h"

 


#ifndef ANIMATION_BONEANIMATION_BONEANIMATION_H      
#define ANIMATION_BONEANIMATION_BONEANIMATION_H

#include <string>

#include "CompressedAnim.h"

namespace dice {

namespace hfe {
    struct Quat;
     struct Vec3; 
    typedef Vec3 Vec3;
    namespace io { class IStream; }
}

namespace anim {

class Skeleton;

 

class BoneAnimation
{
public:
    BoneAnimation();
    ~BoneAnimation();

     
     
     
    bool load(const std::string& path);                            
    bool reload(const std::string& path);                          
    void makeScript(hfe::io::IStream* stream);

     
     
    void setLength(float length);
    void cleanup();

     
    void applyOnSkeleton(Skeleton& skeleton, float a, float b, int c);
     
     
    void applyOnSkeletonBone(Skeleton& skeleton, int bone,
                             float time, float weight, int c);
     
     
     
    bool getBonePose(int bone, float time, hfe::Quat& rotation, hfe::Vec3& position);
     
     
     
    void getValue(int bone, float time, hfe::Quat& rotation, hfe::Vec3& position, float jitter);
     
     
    void updateFrameCache(float time);


     
     

     
     
     
      bool m_loaded;                  
      bool looping;                   
     
     
     
      float originalLength;           
      float length;                   
     
      float m_invLength;              
     
      float m_blendInTime;            
     
     
     
     
      float m_lastTime;               
      int   m_frameA;                 
      float m_frameFraction;
      int   m_frameB;
     
      int   m_baseBone;               
      int   m_boneCount;              
     
     
      unsigned short* m_boneIds;      
     
      unsigned short* m_boneIdToIndex;
     
      unsigned short m_maxBoneId;     
      unsigned short m_hole36;        
     
     
      unsigned short m_minBoneId;     
      unsigned short m_hole3A;        
     
      CompressedAnim m_compressed;
     
      int   m_jitterChance;           
      float m_jitterAmplitude;        
     
     
      int m_memoryUsed;               
};

}  
}  

#endif  
