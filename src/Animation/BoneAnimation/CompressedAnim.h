#ifndef ANIMATION_BONEANIMATION_COMPRESSEDANIM_H
#define ANIMATION_BONEANIMATION_COMPRESSEDANIM_H

#include "../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
    struct Quat;
    namespace Math { struct Vec3; }
    typedef Math::Vec3 Vec3;
}
namespace anim {

typedef bf2x87::Real AnimationSampleScalar;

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
