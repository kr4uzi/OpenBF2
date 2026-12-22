#line 1 "AI/AIInterface/BFKnowledge/AITemplateControlInfo.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATECONTROLINFO_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AITEMPLATECONTROLINFO_H

#include "AITemplatePlugIn.h"

#include "../../../IO/Input/Input.h"             

namespace dice {
namespace hfe {
namespace ai {

class AITemplateControlInfo : public AITemplatePlugIn
{
public:
    AITemplateControlInfo();
    virtual ~AITemplateControlInfo();

    virtual IAIObjectPlugIn* createPlugIn(IAIObject* object, AITemplate* aiTemplate);
    virtual int getId();                                 

     
    virtual void initFromObject(IAIObject* object);
    virtual unsigned long long getDriveControls();      
    virtual unsigned long long getAimControls();        
    virtual unsigned long long getLookControls();       

     
    void setCameraRelativeMinRotationDeg(const Vec3& degrees);
    void setCameraRelativeMaxRotationDeg(const Vec3& degrees);
#if !DEDICATED
     
    float getProportionalConstant() const;
    float getDerivativeConstant() const;
#endif

      float m_throttleSensitivity;             
      float m_pitchSensitivity;                
      float m_rollSensitivity;                 
      float m_yawSensitivity;                  
      float m_proportionalConstant;            
      float m_derivativeConstant;              
      float m_angleSpeedConstant;              
      float m_throttleLookAhead;               
      float m_pitchLookAhead;                  
      float m_rollLookAhead;                   
      float m_yawLookAhead;                    
      float m_throttleScale;                   
      float m_pitchScale;                      
      float m_rollScale;                       
      float m_yawScale;                        
      float m_lookVerticalSensitivity;         
      float m_lookHorizontalSensitivity;       
      float m_lookVerticalLookAhead;           
      float m_lookHorizontalLookAhead;         
      float m_lookVerticalScale;               
      float m_lookHorizontalScale;             
      float m_maxSpeedBumpinessFallOff;        
      io::PlayerInputMap m_driveThrottleControl;    
      io::PlayerInputMap m_driveTurnControl;        
      io::PlayerInputMap m_drivePitchControl;       
      io::PlayerInputMap m_driveRollControl;        
      unsigned long long m_driveControls;           
      io::PlayerInputMap m_aimThrottleControl;      
      io::PlayerInputMap m_aimVerticalControl;      
      io::PlayerInputMap m_aimHorizontalControl;    
      io::PlayerInputMap m_aimRollControl;          
      unsigned long long m_aimControls;             
      io::PlayerInputMap m_lookVerticalControl;     
      io::PlayerInputMap m_lookHorizontalControl;   
      unsigned long long m_lookControls;            
      float m_maxClimbAngle;                   
      float m_maxRollAngle;                    
      float m_cameraRelativeDofRotationOffset;      
      Vec3  m_cameraRelativeMinRotation;            
      Vec3  m_cameraRelativeMaxRotation;            
     
     
     
     
      Mat4  m_cameraBaseTransformation;        
      Mat4 m_unknown100;                      
      bool m_initialized;                     
                                                         
      bool m_hasCameraRelativeRotationLimits; 
};

}  
}  
}  

#endif  
