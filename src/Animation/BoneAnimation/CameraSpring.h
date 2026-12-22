#line 1 "Animation/BoneAnimation/CameraSpring.h"
 
 
 

#ifndef ANIMATION_BONEANIMATION_CAMERASPRING_H      
#define ANIMATION_BONEANIMATION_CAMERASPRING_H

 
 
#include "../../Math/Vec3.h"

namespace dice {

namespace hfe { namespace io { class IStream; } }

namespace anim {

class CameraSpring
{
public:
    CameraSpring();

     
    void makeScript(hfe::io::IStream* stream);
    void merge(const CameraSpring* other);

     
     
#if !DEDICATED
    void setZoomDamping(const hfe::Vec3& value);
    void setStiffness(const hfe::Vec3& value);
    void setMove(const hfe::Vec3& value);
    void setHit(const hfe::Vec3& value);
    void setFire(const hfe::Vec3& value);
    void setLook(const hfe::Vec2& value);
#endif

     
      hfe::Vec3 amplitude;       
      hfe::Vec3 zoomDamping;     
      hfe::Vec3 stiffness;       
      hfe::Vec3 move;            
      hfe::Vec3 hit;             
      hfe::Vec3 fire;            
      hfe::Vec2 look;            
};

}  
}  

#endif  
