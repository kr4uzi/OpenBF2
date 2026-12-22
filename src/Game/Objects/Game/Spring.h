#line 1 "Game/Objects/Game/Spring.h"
 
 

#ifndef GAME_OBJECTS_GAME_SPRING_H      
#define GAME_OBJECTS_GAME_SPRING_H

#include "../Base/Bundle.h"
#include "../../../Core/WeakPtr.h"

namespace dice {
namespace hfe {
class WheelSound;
namespace world {

class SpringTemplate;
class IObjectTemplate;

 
 
bool isEffectBundle(const IObjectTemplate* objectTemplate);

class Spring : public Bundle
{
public:
    explicit Spring(const SpringTemplate* objectTemplate);
    virtual ~Spring();

    virtual void init();
    virtual void handleUpdate(float, unsigned int);
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void initNetworkableComp();
    virtual IObject* getEngine() const;                                      

    friend class hfe::WheelSound;                                            
    friend class PhysicsSpring;                                              
                                                                             

protected:
      bool  m_hasContact;
      bool  m_byte13D;
      bool  m_occupied;
      int   m_dword140;
      int   m_material;
      int   m_prevMaterial;
      Vec3  m_contactPosition;
      Vec3  m_contactNormal;
      float m_rotationSpeed;
      WheelSound* m_wheelSound;
      mutable WeakPtr<IObject> m_engine;                           
};

}  
}  
}  

#endif  
