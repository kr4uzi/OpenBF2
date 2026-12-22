/* RECON: partial */ #line 1 "Sound/ObjectSoundNode.h"
 


#ifndef SOUND_OBJECTSOUNDNODE_H      
#define SOUND_OBJECTSOUNDNODE_H

#include "ISoundNode.h"

namespace dice {
namespace hfe {
namespace world { class IObject; }

class ObjectSoundNodeFixed : public ISoundNode
{
public:
    explicit ObjectSoundNodeFixed(world::IObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual const Mat4& getTransform();
    virtual const Vec3* getVelocity();                                       

      world::IObject* m_object;
};

class ObjectSoundNode : public ISoundNode
{
public:
    explicit ObjectSoundNode(world::IObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual const Mat4& getTransform();
    virtual const Vec3* getVelocity();

      world::IObject* m_object;
};

}  
}  

#endif  
