#line 1 "Game/Objects/GrapplingHookRopeTemplate.h"
 
 

#ifndef GAME_OBJECTS_GRAPPLINGHOOKROPETEMPLATE_H      
#define GAME_OBJECTS_GRAPPLINGHOOKROPETEMPLATE_H

#include "Base/SimpleObjectTemplate.h"

#include <string>

namespace dice {
namespace anim { class IAnimationSystemTemplate; }
namespace hfe {
namespace world {

class GrapplingHookRope;
class GrapplingHookRopeContainer;
class IPlayer;
class PlayerControlObject;
struct GameTemplateConsoleAccess;                     

 
class GrapplingHookRopeTemplate : public SimpleObjectTemplate
{
public:
    GrapplingHookRopeTemplate();

     
    virtual void  addRef();                           
    virtual int   getRef();                           
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;    
    virtual unsigned int getClassID() const;
    virtual ~GrapplingHookRopeTemplate();             
    virtual void* queryImplementation(unsigned int);  
    virtual IObject* createObject() const;            

     
     
    void setSeatAnimationSystem(const std::string& name);
    const std::string& getSeatAnimationSystem();

     
     
    GrapplingHookRope* createGrapplingHookObject(IPlayer*, Mat4&, float);

protected:
    friend class GrapplingHookRope;
    friend class GrapplingHookRopeContainer;
    friend class PlayerControlObject;
    friend struct GameTemplateConsoleAccess;       

     
     
      int   m_refCount2;                      
      anim::IAnimationSystemTemplate* m_seatAnimationSystem;  
      std::string m_animationName;            
                                                      
                                                      
                                                      
                                                      
                                                      

     
      IPlayer* m_player;                      

      float m_maxRopeLength;                  
      int   m_numberOfLinks;                  

     
     
     
     
     
     
      float m_ropeUnusedLifetime;             
      float m_throwStrength;                  
      float m_upThrowBoost;                   
      float m_degradeThrowStrength;           
      float m_throwStrength2;                 
      float m_upThrowBoost2;                  
      float m_degradeThrowStrength2;          
      float m_dropStrength;                   
      float m_upDropBoost;                    
      float m_degradeDropStrength;            
      float m_linkAttachMovement;             
      float m_linkAttachTime;                 
      float m_dismountCheckOffset;            
      float m_minYNormal;                     
      float m_attachClimberRadius;            
      float m_climbingSpeed;                  
      float m_elasticity;                     
      float m_airFriction;                    
      float m_climbableAngle;                 
      float m_dismountAngle;                  
      float m_climbersAttachForce;            
      float m_awakeTime;                      
                                                      
};

}  
}  
}  

#endif  
