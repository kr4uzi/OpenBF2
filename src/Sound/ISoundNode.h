/* RECON: partial */ #line 1 "Sound/ISoundNode.h"
 


#ifndef SOUND_ISOUNDNODE_H      
#define SOUND_ISOUNDNODE_H

namespace dice {
namespace hfe {

struct Mat4;
 struct Vec3; 

class ISoundNode
{
public:
    virtual const Mat4& getTransform() = 0;                   
    virtual const Vec3* getVelocity() = 0;              

protected:
    ~ISoundNode() /* RECON: unverified */ {}
};

}  
}  

#endif  
