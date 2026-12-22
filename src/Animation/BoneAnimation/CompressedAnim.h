#line 1 "Animation/BoneAnimation/CompressedAnim.h"
 

 


#ifndef ANIMATION_BONEANIMATION_COMPRESSEDANIM_H      
#define ANIMATION_BONEANIMATION_COMPRESSEDANIM_H

#include "../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
    struct Quat;
     struct Vec3;       
    typedef Vec3 Vec3;
}
namespace anim {

#if DEDICATED && !defined(_MSC_VER)
 
typedef float AnimationSampleScalar;
#else
typedef float AnimationSampleScalar;
#endif

 

struct BoneData
{
      unsigned short channelEnd[6];    
      unsigned short* samples;         
};

struct CompressedAnim
{
      unsigned short frameCount;       
      unsigned char  boneCount;        
      unsigned char  precisionBits;    
      BoneData*      boneData;         

     
    AnimationSampleScalar GetValue(int bone, int frame, int channel);
    void  GetQuat(int bone, int frame, hfe::Quat& out);           
    void  GetTrans(int bone, int frame, hfe::Vec3& out);          
};

}  
}  

#endif  
