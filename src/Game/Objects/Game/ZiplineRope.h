#line 1 "Game/Objects/Game/ZiplineRope.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_GAME_ZIPLINEROPE_H
#define GAME_OBJECTS_GAME_ZIPLINEROPE_H

#include "../Base/SimpleObject.h"

namespace dice {
namespace hfe {
namespace world {

class ZiplineRopeTemplate;
class Zipline;

class ZiplineRope : public SimpleObject
{
public:
    explicit ZiplineRope(const ZiplineRopeTemplate* objectTemplate);
    virtual ~ZiplineRope();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

    virtual void  init();
    virtual void  handleVisualUpdate(float deltaTime, float interpolation);
    virtual void  handleUpdate(float deltaTime, unsigned int flags);
    virtual float getBoundingRadiusModifier() const;

protected:
    friend class Zipline;

     
    int   m_refCount;
    float m_boundingRadiusModifier;
};

}  
}  
}  

#endif  
