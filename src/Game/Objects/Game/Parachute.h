#line 1 "Game/Objects/Game/Parachute.h"
 
 
 

#ifndef GAME_OBJECTS_GAME_PARACHUTE_H      
#define GAME_OBJECTS_GAME_PARACHUTE_H

#include "PlayerControlObject.h"

namespace dice {
namespace hfe {
class SimpleObjectNetworkable;
namespace world {

class ParachuteTemplate;

class Parachute : public PlayerControlObject
{
public:
     
     
    explicit Parachute(const ParachuteTemplate* objectTemplate);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                          
    virtual void* queryInterface(unsigned int) const; 
    virtual ~Parachute();                             

    virtual void init();                              
                                                      
    virtual void disableCachedObject();               
    virtual void enableCachedObject();                
    virtual void destroy(bool force);                 
                                                      
    virtual void handleUpdate(float dt, unsigned int flags);    

     
    virtual bool handleCollision(IObject*, const Vec3&, const Vec3&, const Vec3&,
                                 int, int, CollisionFaceInfo*, CollisionFaceInfo*);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual bool enter(IPlayer*);
    virtual void exit();
    virtual void exitPlayer();

    virtual bool allowEnterOtherVehicle();            
                                                      
                                                      
     
     
    virtual void setTriggerMessage(int message);

private:
     
    friend class ::dice::hfe::SimpleObjectNetworkable;
     
    void reset();       
    void disable();     
                        
    void updateAnimationState();    
    void detachSoldier();           

      volatile int   m_refCount;
      float m_disableTimer;
      int   m_triggerMessage;
      int   m_prevTriggerMessage;
      int*  m_freeCameraWeak;                
};

}  
}  
}  

#endif  
