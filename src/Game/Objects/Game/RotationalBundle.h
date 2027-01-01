#line 1 "Game/Objects/Game/RotationalBundle.h"
 
 

#ifndef GAME_OBJECTS_GAME_ROTATIONALBUNDLE_H      
#define GAME_OBJECTS_GAME_ROTATIONALBUNDLE_H

#include "../Base/Bundle.h"
#include "../../../Sound/ISoundNode.h"

namespace dice {
namespace hfe {
class ISound;
class EngineNetworkable;                     
class RotationalBundleNetworkable;           
namespace io { class PlayerInput; }
namespace world {

class RotationalBundleTemplate;
class GenericFireArm;

class RotationalBundle : public Bundle, public ISoundNode      
{
public:
    explicit RotationalBundle(const RotationalBundleTemplate* objectTemplate);
    virtual ~RotationalBundle();

    virtual void init();
    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void handleUpdate(float, unsigned int);
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void initNetworkableComp();

     
    virtual void setCurrentRotation(const Vec3& rotation);
    virtual const Vec3& getCurrentRotation() const;
    virtual void setCurrentRotationalSpeed(const Vec3& speed);
    virtual const Vec3& getCurrentRotationalSpeed() const;
    virtual const Mat4& getTransform();                                           
    virtual const Vec3* getVelocity();                                      
    virtual void applyStabilizedRotation();
    virtual void preHandlePlayerInput(io::PlayerInput&, float) const;

     
    void setState();
     
     
    bool goToSleep(float);
    void applyRotation(const Vec3& rotation);
     
     
    void calculateAndClipAngle(const RotationalBundleTemplate*, int axis, float deltaTime);
     
     
    void updateRegulate(Vec3&, float) const;
    void updateRotationalSound(bool fromSpeed, float level);
    static void initSoundTemplates(RotationalBundleTemplate* objectTemplate);     

    friend class ResponsePhysics;        
    friend class ::dice::hfe::EngineNetworkable;    
                                         
    friend class ::dice::hfe::RotationalBundleNetworkable;  
     
    friend class GenericFireArm;

protected:
      Vec3    m_currentRotation;
      Vec3    m_currentRotationalSpeed;
      Vec3    m_rotationInput;    
                                            
                                            
      Vec3    m_excessInput;      
                                            
      Vec3    m_forwardAxis;               
      Vec3    m_restoreRotation;
      bool    m_byte188;
      bool    m_byte189;  
      float   m_soundValue;
      float   m_dword190; // [CHOSEN, not recovered] float type of member is guessed
      bool    m_byte194;
      bool    m_autoRotating;
      bool    m_rotatesContinuously;
     
     
      float   m_inputRegulateAmount;
     
     
      IPlayer* m_inputOwner;                 
      ISound* m_rotationSound;
      Vec3    m_regulate;                    
};

}  
}  
}  

#endif  
