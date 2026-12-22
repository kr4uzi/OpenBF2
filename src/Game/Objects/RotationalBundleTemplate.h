/* RECON: partial */ #line 1 "Game/Objects/RotationalBundleTemplate.h"
 
 

#ifndef GAME_OBJECTS_ROTATIONALBUNDLETEMPLATE_H      
#define GAME_OBJECTS_ROTATIONALBUNDLETEMPLATE_H

#include "Base/BundleTemplate.h"
#include "../../Math/Vec3.h"
#include "../../IO/Input/PlayerInput.h"       

namespace dice {
namespace hfe {
namespace io { class NetworkManager; }       
class RotationalBundleNetworkable;            
namespace world {

 

class RotationalBundleTemplate : public BundleTemplate
{
public:
     
     
    RotationalBundleTemplate();                          

    virtual unsigned int getClassID() const;             
    virtual ~RotationalBundleTemplate();                 
    virtual void templateInitialize();                   
                                                         
    virtual void* queryImplementation(unsigned int);     
    virtual IObject* createObject() const;               
    virtual bool makeScript(io::IStream*);               

     
     

     
     
     
     
    io::PlayerInputMap getInputToYaw() const   /* RECON: unverified */ { return m_inputToYaw; }
    io::PlayerInputMap getInputToPitch() const /* RECON: unverified */ { return m_inputToPitch; }
    io::PlayerInputMap getInputToRoll() const  /* RECON: unverified */ { return m_inputToRoll; }
    void setInputToYaw(io::PlayerInputMap input);
    void setInputToPitch(io::PlayerInputMap input);
    void setInputToRoll(io::PlayerInputMap input);
    void setAcceleration(const Vec3& acceleration);
    bool getPotentiallyMouseControlled();

#if !DEDICATED
     
    void setMinRotation(const Vec3& value);
    void setPivotPosition(const Vec3& value);
    void setMaxSpeed(const Vec3& value);
    void setMaxResetSpeed(const Vec3& value);
    void setDeAcceleration(const Vec3& value);
    void setContinousRotationSpeed(const Vec3& value);
    void setRegulateYaw(const Vec2& value);
    void setRegulatePitch(const Vec2& value);
    void setRegulateRoll(const Vec2& value);
#endif

    bool getRememberExcessInput() const        /* RECON: unverified */ { return m_rememberExcessInput; }

     
     
    void setRememberExcessInput(bool value)    /* RECON: unverified */ { m_rememberExcessInput = value; }
     
    float getLesserYawAtSpeed() const          /* RECON: unverified */ { return m_lesserYawAtSpeed; }
     
     
    void setLesserYawAtSpeed(float value)
    /* RECON: unverified */ {
        if (value > 0.0f)
        {
            m_lesserYawAtSpeed = value;
            m_lesserYawAtSpeedSet = true;
        }
    }

    friend class ::dice::hfe::io::NetworkManager;
    friend class ::dice::hfe::RotationalBundleNetworkable;    
                                                              
    friend class FloatingBundle;                         
    friend class RotationalBundle;                       
                                                         

     
public:
     
      Vec3 m_minRotation;                  
      Vec3 m_maxRotation;                  
      Vec3 m_pivotPosition;                

     
      Vec3 m_maxSpeed;                     
      Vec3 m_maxResetSpeed;                
      Vec3 m_acceleration;                 
      Vec3 m_deAcceleration;               
      Vec3 m_continousRotationSpeed;       
                                                         
                                                         
                                                         
                                                         

     
      io::PlayerInputMap m_inputToYaw;
      io::PlayerInputMap m_inputToPitch;
      io::PlayerInputMap m_inputToRoll;
     
      bool m_automaticReset;

     
      bool m_snapToZeroOnNoInput;
      bool m_useDeAcceleration;
      bool m_restoreRotationOnExit;

     
      bool m_automaticYawStabilization;          
      bool m_automaticPitchStabilization;

      bool m_rememberExcessInput;

     
     
      bool  m_lesserYawAtSpeedSet;
      float m_lesserYawAtSpeed;

      bool m_startAutoRotateOnEnter;
      bool m_debugAutoRotate;                    
      char _pad1F6[2];

     
     
      Vec2 m_regulateYaw;                  
      Vec2 m_regulatePitch;                
      Vec2 m_regulateRoll;                 

      bool m_capMaxSpeed;                        
                                                         
                                                         
protected:
      bool _byte211;
      bool _byte212;
      bool _byte213;
};

}  
}  
}  

#endif  
