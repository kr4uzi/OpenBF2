/* RECON: partial */ #line 1 "Game/Objects/Base/Camera.h"
 
 
#ifndef GAME_OBJECTS_BASE_CAMERA_H
#define GAME_OBJECTS_BASE_CAMERA_H

#include "../Game/RotationalBundle.h"
#include "../ICameraObject.h"
#include "../../../IO/Input/PlayerInput.h"
#include "../CameraTemplate.h"
#include "../../../Math/Quat.h"
#include <list>
#include <vector>
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"    

namespace dice {
namespace hfe {
namespace world {

void implicitEulerSpring(float& position, float& velocity, float dt, float stiffness,
                         float damping, float initialPosition, float initialVelocity);

struct CameraRefCount // [CHOSEN, not recovered] invented type around the reference count
{
    explicit CameraRefCount(int count) : value(count) /* RECON: unverified */ {} // [CHOSEN, not recovered] belongs to the invented type
    volatile int value; // [CHOSEN, not recovered] belongs to the invented type
};

struct CameraMatrix : public Mat4 // [CHOSEN, not recovered] invented type, zeroes rows before copying
{
    explicit CameraMatrix(const Mat4& source); // [CHOSEN, not recovered] belongs to the invented type
};

class Camera : public RotationalBundle, public ICameraObject
{
public:

    explicit Camera(const CameraTemplate* templ);

     
     
    virtual void* queryInterface(unsigned int iid) const;
    virtual void  addRef();                                  
    virtual int   getRef();
    virtual int   release();

     
    virtual void setCameraId(int id);                        
    virtual int  getCameraId();                              
    virtual bool setViewMode(CameraViewMode mode, IObject* object, bool force);    
    virtual CameraViewMode getViewMode() const;              
    virtual int  getPcoId();                                 
    virtual bool isActive() const;                           
    virtual void setIsActive(bool active);                   
    virtual bool getToggleMouseLook();                       
    virtual void setInterpolatedMode(bool on);               
    virtual void setTraceObjectId(unsigned int id);          
    virtual unsigned int getTraceObjectId();                 


    virtual void init();

     
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);

     
    void resetChaseCamera();

     
     
    void addRecoilImpulse(float speed, float size);

     
    void changeSubGeometry(unsigned int viewMode, int subGeom);

     
    virtual void handleMessage(TemplateMessage message, IPlayer* player, bool flag);
     
    void setRecordingValid(bool valid);

     
     
    virtual void handleUpdate(float deltaTime, unsigned int flags);
    void updateCameraRecoil(float deltaTime);    
    void updateCameraShake(float deltaTime);     
    void updateCloseVehicleShake();              

     
     
     
    struct Frame
    {
        Vec3 position;
        float time;
    };

    Vec3 readFrame();
    void viewFrame();
    void writeFrame(const Vec3& position, float interval);

     
     
    virtual void disableCachedObject();                      
     
    virtual const Mat4& getTransformation(float);            
    virtual float getActiveFOV() const;                      
    virtual void prevViewMode();
    virtual void handleExplosion(float);                     
    virtual void setExternCameraTrans(Mat4 transform);
    virtual Mat4* getExternCameraTrans();                    
     
    virtual const Vec3& getStaticSunDirection() const;       
    virtual const Vec3& getStaticSunColor() const;           
    virtual const Vec3& getStaticSunDamageColor() const;     
    virtual const Vec3& getStaticSunAmbientColor() const;    
    virtual float getInsideDamageFrequency() const;          
    virtual float getInsideDamageThreshold() const;          
     
    virtual bool  getAllowDynamicLights() const;             
    virtual bool  getAllowDynamicSun() const;                
    virtual void resetCameraView(bool);                      
    virtual void updateCameraView(bool);                     

     
     
     
    const Mat4& getTransformationCVMInside(float);
    const Mat4& getTransformationCVMNose(float);
    const Mat4& getTransformationCVMChase(float, bool);
    const Mat4& getTransformationCVMTrace(float);
    const Mat4& getTransformationCVMFlyBy(float);

     
       
       
       
      CameraRefCount m_refCount; // [CHOSEN, not recovered] invented type, same place and size
      int  m_viewMode;                     
      float m_float1BC;                    
     
     
      Quat  m_chaseRotation;               
      float m_chaseDistance;               
      float m_frameTime;                   
      bool m_recordingValid;                
     
     
      std::list<Frame> m_traceBuffer;
      bool m_isActive;                     
      int  m_pcoId;                        
     
      Vec3 m_traceAhead;                   
      Vec3 m_traceOrigin;                  
      Vec3 m_vector200; // [CHOSEN, not recovered] name guessed, three floats were separate



      CameraMatrix m_externCameraTrans; // [CHOSEN, not recovered] invented type around Mat4
      int  m_previousViewMode;             
      int  m_savedViewMode;                
      unsigned int m_traceObjectId;        
      int  m_dword258;                     
      float m_float25C;                    
      Mat4 m_defaultTransformation;        
                                                      
      int  m_cameraId;                     
      bool m_interpolatedMode;             
      float  m_explosionShakePeak;       
      double m_explosionShakeStartTime;  
                                                                       
                                                                       
     
     
     
      Vec3 m_vector2B4; // [CHOSEN, not recovered] name guessed, was three words
      bool _byte2C0;
      float m_speedShakeTime;    
      float m_speedShakeRoll;
      int   m_unresolved2CC;     
     
      std::vector<IObject*> m_closeVehicles;   
     
     
     
     
      std::vector<unsigned int> _vector2DC;
     
     
     
      float m_float2E8; // [CHOSEN, not recovered] name guessed, was an integer word
      float m_float2EC; // [CHOSEN, not recovered] name guessed, was an integer word
      unsigned int _word2F0; // [CHOSEN, not recovered] type unknown, never initialised
     
     
     
      bool  m_updateCameraRecoil;
      float m_recoilImpulseSpeed;
      float m_recoilImpulseSize;
      float m_explosionShakeTimeRemaining;
      float m_explosionShakeMagnitude;
      float m_closeVehicleShakePhaseX;   
      float m_closeVehicleShakePhaseY;   
      float m_cameraRecoilX;
      float m_closeVehicleCheckTime;   
      float m_soldierShakeX;
      float m_soldierShakeY;
      float m_cameraRecoilY;
      float m_soldierShakeRoll;
      float m_soldierShakePitch;
      float m_explosionShakeRoll;
     
     
};

}  
}  
}  

#endif  
