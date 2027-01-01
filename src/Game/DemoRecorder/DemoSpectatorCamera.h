/* RECON: partial */ #line 1 "Game/DemoRecorder/DemoSpectatorCamera.h"
 
 
 
 
 
 

#ifndef GAME_DEMORECORDER_DEMOSPECTATORCAMERA_H      
#define GAME_DEMORECORDER_DEMOSPECTATORCAMERA_H

#include "../../Core/WeakPtr.h"
#include "../../Math/Mat4.h"
#include "../../Math/Quat.h"
#include "../../Math/Vec3.h"
#include "../../IO/Input/PlayerInput.h"      

namespace dice {
namespace hfe {

namespace io { class IStream; }
namespace world { class IObject; class IPlayer; class FreeCamera; }

class DemoRecorder;
struct CameraUpdate;

class DemoSpectatorCamera
{
public:
     
     
     
    
#ifndef ENUMDEF_Mode
#define ENUMDEF_Mode
enum Mode
    {
        Mode_FreeFlying   = 0,
        Mode_FollowPlayer = 1
    };
#endif


    explicit DemoSpectatorCamera(DemoRecorder* owner);    
    ~DemoSpectatorCamera();                               

     
    void setPlaybackMode(bool playback);                  
    void setPlaybackStream(io::IStream* stream);          
    bool getEOF() const;                                  
    void setRecordStream(io::IStream* stream);            
    void updateTicks(int ticks);                          
    void handlePlayerInput(const io::PlayerInput& input, float deltaTime);    
    void demoVisualUpdate(float time);                    
    void getPlaybackMatrixAndFOV(Mat4* matrix, float* fov, float time);       
    bool nextCamera();                                    
    bool nextPlayer();                                    
    bool previousPlayer();                                
    int  getCurrentDemoPlayerId();                        
    bool getIsFreeFlying();                               
    world::IPlayer* getCurrentPlayer();                   
     
     
     
    world::FreeCamera* getFreeCamera();                   
    void setMode(Mode mode);                              
    void nextMode();                                      

    static Mode intToMode(int value);                     

     
private:
     
    static bool checkSingleKey(const io::PlayerInput& input, io::PlayerInputMap key, bool& latch);
    void updateSpectateTarget(int direction);             
    bool ensureCamerasCreated();                          
    void handleFollowInput(const io::PlayerInput& input, float deltaTime);    
    void updateLookAtMatrix();                            
    void calcCameraFromUpdates(float time);               
    bool readCameraUpdates();                             

     
     
     
    struct KeyLatches
    {
        bool latched[12];
    };

     
      DemoRecorder*            m_owner;
      KeyLatches*              m_keyLatches;
      int                      m_currentPlayerId;    
      WeakPtr<world::IObject>  m_freeCamera;         
      Mode                     m_mode;
      bool                     m_playbackMode;       
      bool                     m_eof;                
      Mat4                     m_matrix;             
      float                    m_yaw;                
      float                    m_pitch;              
      int                      m_numUpdates;         
      int                      m_maxUpdates;         
      CameraUpdate*            m_updates;            
      io::IStream*             m_playbackStream;     
      io::IStream*             m_recordStream;       
      double                   m_double74;           
      CameraUpdate*            m_spareUpdate;        
      int                      m_ticks;              
      float                    m_float84;            
      float                    m_float88;            
      int                      m_unused8C;           
      float                    m_followDistance;     
      float                    m_heightOffset;       
      bool                     m_inputPrimed;        
      bool                     m_tickOffsetSet;
      int                      m_tickOffset;         
      float                    m_visualTime;         

    DemoSpectatorCamera(const DemoSpectatorCamera&);             
    DemoSpectatorCamera& operator=(const DemoSpectatorCamera&);
};

 
 
struct CameraUpdate
{
    CameraUpdate();                                       
    CameraUpdate& operator=(const CameraUpdate& other)
    /* RECON: unverified */ {
        mode           = other.mode;
        tick           = other.tick;
        playerId       = other.playerId;
        yaw            = other.yaw;
        pitch          = other.pitch;
        followDistance = other.followDistance;
        heightOffset   = other.heightOffset;
        copyRotation(rotation, other.rotation);
        copyVector(position, other.position);
        return *this;
    }
    static const float& component(const Vec3& v, int index)
    /* RECON: unverified */ {
        return (&v.x)[index];
    }
    static void copyVector(Vec3& to, const Vec3& from) // [CHOSEN, not recovered] invented helper function
    /* RECON: unverified */ {
        float* target = &to.x;
        const float x = component(from, 0);
        const float y = component(from, 1);
        const float z = component(from, 2);
        target[0] = x;
        target[1] = y;
        target[2] = z;
    }
    static void copyRotation(Quat& to, const Quat& from)
    /* RECON: unverified */ {
        copyVector(reinterpret_cast<Vec3&>(to), reinterpret_cast<const Vec3&>(from));
        to.w = from.w;
    }
    void writeToStream(io::IStream* stream) const;        
    void readFromStream(io::IStream* stream);             

      DemoSpectatorCamera::Mode mode;
      unsigned int tick;            
      int          playerId;        
      float        yaw;             
      float        pitch;
      float        followDistance;
      float        heightOffset;
      Quat         rotation;        
      Vec3         position;        
};

}  
}  

#endif  
