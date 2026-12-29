/* RECON: partial */ #line 1 "Game/Objects/Game/OverheadCamera.h"
 
 

#ifndef GAME_OBJECTS_GAME_OVERHEADCAMERA_H      
#define GAME_OBJECTS_GAME_OVERHEADCAMERA_H

#include <list>
#include <map>
#include <string>
#include <vector>

#include "../Base/Bundle.h"
#include "../OverheadCameraTemplate.h"
#include "../ICameraObject.h"                      
#include "../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
class OverheadCameraNetworkable;
namespace world {

 

 
struct CameraVector
{
    CameraVector() /* RECON: unverified */ { v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f; }

    float& operator[](int index) /* RECON: unverified */ { return v[index]; }
    const float& operator[](int index) const /* RECON: unverified */ { return v[index]; }

    float v[3];
};

struct CameraMatrix
{
    CameraMatrix() /* RECON: unverified */ { row[0].x = row[1].y = row[2].z = row[3].w = 1.0f; }

    Vec4 row[4];
};

class OverheadCamera : public Bundle, public ICameraObject
{
public:
    explicit OverheadCamera(const OverheadCameraTemplate* objectTemplate);   

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 
                                                      
                                                      

    virtual void init();                              
                                                      
                                                      
    virtual void destroy(bool force);                 
                                                      
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
                                                      
                                                      
    virtual void initNetworkableComp();               

     
    virtual const Mat4& getTransformation(float);     
    virtual void setInterpolatedMode(bool);           
    virtual bool setViewMode(CameraViewMode, IObject*, bool);    
                                                                 
                                                      
    virtual CameraViewMode getViewMode() const;       
    virtual bool isActive() const;                    
    virtual void setIsActive(bool);                   
    virtual void setCameraId(int);                    
    virtual int  getCameraId();                       
    virtual void resetCameraView(bool);               
    virtual void updateCameraView(bool);              
    virtual void prevViewMode();                      
    virtual std::map<int, ICameraObject*>* getCameras();      
    virtual std::map<int, ICameraObject*>* getOwnCameras();   
    virtual void nextCamera();                        
    virtual ICameraObject* getActiveCamera();         
    virtual void setActiveCamera(int);                
    virtual void setTraceObjectId(unsigned int);      
    virtual unsigned int getTraceObjectId();          
    virtual void setExternCameraTrans(Mat4);          
    virtual Mat4* getExternCameraTrans();             
    virtual void setTeam(int);                        
                                                      
    virtual int  getTeam();                           
    virtual void setDefaultTeam(int);                 
    virtual int  getDefaultTeam();                    
    virtual bool getToggleMouseLook();                
    virtual void setMenuVisibleForTeam(unsigned char);    
    virtual unsigned char getMenuVisibleForTeam();    
    virtual int  getPcoId();                          
    virtual void handleExplosion(float);              
    virtual float getShakeFactor() const;             
    virtual bool getIsUnderwater() const;             
    virtual float getNormalizedUnderwaterTime() const;    
    virtual float getActiveFOV() const;               
    virtual const Vec3& getStaticSunDirection() const;    
    virtual const Vec3& getStaticSunColor() const;        
    virtual const Vec3& getStaticSunDamageColor() const;  
    virtual const Vec3& getStaticSunAmbientColor() const; 
    virtual bool isOverheadCamera() const;            

     
    void pan(float dx, float dz, float dt);           
                                                      
                                                      
    float getMaxSpeed() const;                        
#if DEDICATED && !defined(_MSC_VER)
     
    float getMaxSpeedExtended() const;
#endif
    bool requestNewPosition(const Vec3&);             
                                                      
    bool forceSetPosition(const Vec3&);               
                                                      
    void handlePlayerInputDefault(IPlayer*, const io::PlayerInput&, float, unsigned int);
                                                      

    static bool m_enabled;                            
                                                      

private:
     
     
     
    friend class ::dice::hfe::OverheadCameraNetworkable;

     
     
      volatile int   m_refCount;                     
      std::vector<int> _vec144;             
      std::list<std::string> _list150;      
      std::list<std::string> _list154;      
      std::string _str158;                  
      int m_cameraId;                       
      unsigned char m_unaccessed160[4];     
      bool m_isActive;                      
      std::map<int, ICameraObject*> m_cameras;   
      std::vector<int> _vec174;             
      int   m_viewMode;                     
      float _float184;                      
      bool  _bool188;                       
      CameraVector _vec18C;
      int   _dword198;
      CameraMatrix m_transformation;
                                                      
      unsigned int m_traceObjectId;         
      bool  _bool1E0;                       
      CameraVector _vec1E4;
      float _float1F0;                      
      bool  _bool1F4;                       
      float m_speedScale;                   
      CameraVector m_panState;
                                                      
      std::string _str208;                  
      int   m_defaultTeam;                  
};

}  
}  
}  

#endif  
