#line 1 "AI/AIInterface/BFKnowledge/AIObjectControlInfo.h"
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTCONTROLINFO_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTCONTROLINFO_H

#include "IAIObjectPlugIn.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplateControlInfo;

class AIObjectControlInfo : public IAIObjectControlInfo
{
public:
    AIObjectControlInfo(IAIObject* object, AITemplateControlInfo* aiTemplate);
    virtual ~AIObjectControlInfo();

    virtual int getId() const;                                   
    virtual void createInformationPlugIn(unsigned int handle, bool real);    
    virtual void init();                                         
    virtual void update();                                       

    virtual unsigned long long getDriveControls() const;         
    virtual io::PlayerInputMap getDriveThrottleControl() const;  
    virtual io::PlayerInputMap getDriveTurnControl() const;      
    virtual unsigned long long getAimControls() const;           
    virtual io::PlayerInputMap getAimVerticalControl() const;    
    virtual io::PlayerInputMap getAimHorizontalControl() const;  
    virtual unsigned long long getLookControls() const;          
    virtual io::PlayerInputMap getLookVerticalControl() const;   
    virtual io::PlayerInputMap getLookHorizontalControl() const;     
    virtual float getThrottleSensitivity() const;                
    virtual float getPitchSensitivity() const;                   
    virtual float getRollSensitivity() const;                    
    virtual float getYawSensitivity() const;                     
    virtual float getProportionalConstant() const;               
    virtual float getDerivativeConstant() const;                 
    virtual float getAngleSpeedConstant() const;                 
    virtual float getThrottleLookAhead() const;                  
    virtual float getPitchLookAhead() const;                     
    virtual float getRollLookAhead() const;                      
    virtual float getYawLookAhead() const;                       
    virtual float getThrottleScale() const;                      
    virtual float getPitchScale() const;                         
    virtual float getRollScale() const;                          
    virtual float getYawScale() const;                           
    virtual float getLookVerticalSensitivity() const;            
    virtual float getLookHorizontalSensitivity() const;          
    virtual float getLookVerticalLookAhead() const;              
    virtual float getLookHorizontalLookAhead() const;            
    virtual float getLookVerticalScale() const;                  
    virtual float getLookHorizontalScale() const;                
    virtual float getMaxSpeedBumpinessFallOff() const;           
    virtual float getCameraRelativeDofRotationOffset() const;    
    virtual const Vec3& getCameraRelativeMinRotation() const;    
    virtual const Vec3& getCameraRelativeMaxRotation() const;    
    virtual void getCameraRelativeRotation(Vec3& out) const;     
    virtual const Mat4& getCameraTransformation() const;         
    virtual void getCameraBaseTransformation(Mat4& out) const;   
    virtual void getCameraBaseRight(Vec3& out) const;            
    virtual void getCameraBaseUp(Vec3& out) const;               
    virtual void getCameraBaseDof(Vec3& out) const;              
    virtual void getCameraBasePos(Vec3& out) const;              
    virtual bool validateCameraDirection(const Vec3& direction) const;       
    virtual bool validateCameraDirectionYaw(const Vec3& direction) const;    
    virtual bool validateCameraDirectionPitch(const Vec3& direction) const;  
    virtual bool validateCameraDirectionByPos(const Vec3& position) const;   
    virtual float getMaxClimbAngle() const;                      
    virtual float getMaxRollAngle() const;                       
    virtual io::PlayerInputMap getDriveRollControl() const;      
    virtual io::PlayerInputMap getDrivePitchControl() const;     
    virtual io::PlayerInputMap getAimThrottleControl() const;    
    virtual io::PlayerInputMap getAimRollControl() const;        

private:
      AITemplateControlInfo* m_template;
};

}  
}  
}  

#endif  
