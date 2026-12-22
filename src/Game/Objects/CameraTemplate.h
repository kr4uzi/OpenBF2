/* RECON: partial */ #line 1 "Game/Objects/CameraTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_CAMERATEMPLATE_H      
#define GAME_OBJECTS_CAMERATEMPLATE_H

#include "RotationalBundleTemplate.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class CameraTemplate : public RotationalBundleTemplate
{
    friend struct BaseTemplateConsoleAccess;  
public:
     
    CameraTemplate();

     
    virtual unsigned int getClassID() const;               
    virtual IObject* createObject() const;                 
    virtual void* queryImplementation(unsigned int cid);   
    virtual bool makeScript(io::IStream* stream);

     
    int  getDefaultPcoId() const     /* RECON: unverified */ { return m_pcoId; }         
    int  getDefaultCameraId() const  /* RECON: unverified */ { return m_cameraId; }      
    void setHasTarget(bool value) /* RECON: unverified */ { m_hasTarget = value; }
    bool getHasTarget() const /* RECON: unverified */ { return m_hasTarget; }

    bool getToggleMouseLook() const  /* RECON: unverified */ { return m_toggleMouseLook; }    
     
     
    void setToggleMouseLook(bool value) /* RECON: unverified */ { m_toggleMouseLook = value; }

     
    bool getAllowInsideDynamicLights() const /* RECON: unverified */ { return m_allowInsideDynamicLights; }    
    bool getAllowInsideStaticSun() const     /* RECON: unverified */ { return m_allowInsideStaticSun; }        

     
    const Vec3& getInsideStaticSunDirection() const    /* RECON: unverified */ { return m_insideStaticSunDirection; }      
    const Vec3& getInsideStaticSunColor() const        /* RECON: unverified */ { return m_insideStaticSunColor; }          
#if !DEDICATED
    void setInsideStaticSunColor(const Vec3& value);
    void setInsideStaticSunDirection(const Vec3& value);
    void setInsideStaticSunDamageColor(const Vec3& value);
    void setInsideStaticSunAmbientColor(const Vec3& value);
    void setNosePos(Vec3 value);
    void setChaseOffset(Vec3 value);
    Vec3 getChaseOffsetValue() const;
#endif
    const Vec3& getInsideStaticSunDamageColor() const  /* RECON: unverified */ { return m_insideStaticSunDamageColor; }    
    float             getInsideDamageFrequency() const       /* RECON: unverified */ { return m_insideDamageFrequency; }         
    float             getInsideDamageThreshold() const       /* RECON: unverified */ { return m_insideDamageThreshold; }         
    const Vec3& getInsideStaticSunAmbientColor() const /* RECON: unverified */ { return m_insideStaticSunAmbientColor; }   

     
     
    bool getCVMInside() const        /* RECON: unverified */ { return m_CVMInside; }         
    bool getCVMChase() const         /* RECON: unverified */ { return m_CVMChase; }          
    bool getCVMFlyBy() const         /* RECON: unverified */ { return m_CVMFlyBy; }          
    bool getCVMTrace() const         /* RECON: unverified */ { return m_CVMTrace; }          
    bool getCVMExternTrace() const   /* RECON: unverified */ { return m_CVMExternTrace; }    
    bool getCVMFrontChase() const    /* RECON: unverified */ { return m_CVMFrontChase; }     
    bool getCVMNose() const          /* RECON: unverified */ { return m_CVMNose; }           

     
     
     
    const Vec3& getNosePos() const      /* RECON: unverified */ { return m_nosePos; }          
    float getFollowStiffness() const          /* RECON: unverified */ { return m_followStiffness; }  
    void setFollowStiffness(float value)      /* RECON: unverified */ { m_followStiffness = value; }
    float getChaseDistance() const            /* RECON: unverified */ { return m_chaseDistance; }   
    float getChaseAngle() const               /* RECON: unverified */ { return m_chaseAngle; }      
    const Vec3& getChaseOffset() const   /* RECON: unverified */ { return m_chaseOffset; }     

     
     
    int  getCockpitLod() const       /* RECON: unverified */ { return m_cockpitLod; }        
    int  getCockpitSubGeom() const   /* RECON: unverified */ { return m_cockpitSubGeom; }    

     
    float getWorldFOV() const        /* RECON: unverified */ { return m_worldFOV; }          
    float getInsideFOV() const       /* RECON: unverified */ { return m_insideFOV; }         

     
     
    float getCameraShakeSensitivity() const /* RECON: unverified */ { return m_cameraShakeSensitivity; }
     
    float getCameraShakeStartSpeed() const /* RECON: unverified */ { return m_cameraShakeStartSpeed; }
    float getCameraShakeMaxSpeed() const /* RECON: unverified */ { return m_cameraShakeMaxSpeed; }

protected:
     
      int   m_pcoId;                               
      bool  m_hasTarget;                           
      char  _pad219[3];
      int   m_cameraId;

     
      bool  m_CVMInside;
      bool  m_CVMChase;
      bool  m_CVMFlyBy;
      bool  m_CVMTrace;
      bool  m_CVMExternTrace;
      bool  m_CVMFrontChase;
      bool  m_CVMNose;                             
                                                           
      char  _pad227[1];

      Vec3 m_nosePos;                        
      bool  m_toggleMouseLook;
      char  _pad235[3];

     
      float m_followStiffness;
      float m_chaseDistance;
      float m_chaseAngle;
      Vec3 m_chaseOffset;                    

     
      float m_cameraSwayRodLength;
      float m_cameraSwaySensitivity;
      float m_cameraSwayDofMax;                    
      float m_cameraSwayDofMin;                    
      float m_cameraSwayRightMax;                  
      float m_cameraSwayRightMin;                  
      float m_cameraSwaySpringStrength;
      float m_cameraSwaySpringDamping;
     
     
      float m_unresolved270[20];

     
      float m_cameraShakeSensitivity;
      float m_cameraShakeStartSpeed;
      float m_cameraShakeMaxSpeed;
      float m_bounceLength;
      float m_bounceSensitivity;
      float m_bounceStrength;
      float m_bounceDamping;

public:
     
      float m_worldFOV;
      float m_insideFOV;

protected:
     
      bool  m_allowInsideDynamicLights;
      bool  m_allowInsideStaticSun;
      bool  _byte2E6;                              
      bool  _byte2E7;

      Vec3 m_insideStaticSunDirection;       
      Vec3 m_insideStaticSunColor;           
      Vec3 m_insideStaticSunDamageColor;     

      float m_insideDamageFrequency;
      float m_insideDamageThreshold;

      Vec3 m_insideStaticSunAmbientColor;    

      int   m_cockpitLod;
      int   m_cockpitSubGeom;
};

}  
}  
}  

#endif  
