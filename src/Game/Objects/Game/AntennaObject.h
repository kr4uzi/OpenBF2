#line 1 "Game/Objects/Game/AntennaObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_ANTENNAOBJECT_H      
#define GAME_OBJECTS_GAME_ANTENNAOBJECT_H

#include "../Base/SimpleObject.h"

namespace dice {
namespace anim { class Skeleton; }
namespace hfe {
namespace world {

class AntennaObjectTemplate;

class AntennaObject : public SimpleObject
{
public:
    explicit AntennaObject(const AntennaObjectTemplate* objectTemplate);
    virtual ~AntennaObject();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  handleVisualUpdate(float, float);

protected:
      volatile int   m_refCount;
      const AntennaObjectTemplate* m_template;
      anim::Skeleton* m_skeleton;

     
     
     
      float m_swayAngleX;           
      float m_swayAngleZ;           
      float m_swayVelocityX;        
      float m_swayVelocityZ;
      Vec3  m_previousPosition;     
      Vec3  m_previousVelocity;     
      float m_heading;              
      float m_wobblePhase;          
};

}  
}  
}  

#endif  
