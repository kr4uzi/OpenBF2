#line 1 "Game/DemoRecorder/DemoConfig.h"
 
 
 

#ifndef GAME_DEMORECORDER_DEMOCONFIG_H      
#define GAME_DEMORECORDER_DEMOCONFIG_H

#include <string>
#include <iosfwd>

namespace dice {
namespace hfe {

class DemoConfig
{
public:
     
     
    
#ifndef ENUMDEF_DemoMode
#define ENUMDEF_DemoMode
enum DemoMode
    {
        PLAYBACK    = 0,      
        RECORD      = 1,      
        RENDER      = 2,      
        RENDERSOUND = 3       
    };
#endif

    
#ifndef ENUMDEF_CameraMode
#define ENUMDEF_CameraMode
enum CameraMode           
    {
        USER            = 0,  
        CAMERA_RECORD   = 1,  
        CAMERA_PLAYBACK = 2   
    };
#endif


    DemoConfig();
    ~DemoConfig();                            
     

    bool  sanityCheck() const;                
    float getFOV() const;                     
    float getAspect() const;                  

private:
    bool  fail(const std::string& msg) const;    

public:
     
    DemoMode    demoMode;             
    CameraMode  cameraMode;           
    std::string demoFile;             
    std::string cameraFile;           
    std::string renderFile;           
    int         renderWidth;          
    int         renderHeight;         
    int         renderFps;            
    float       renderFieldOfView;    
    bool        renderCompressed;     
    bool        renderPanorama;       
    int         numPanoramaSlices;    
    bool        syncCameraAndDemo;    
    bool        timeDemo;             
    int         renderStats;          
    int         vtuneFrame;           
    bool        vtuneRendering;       
    int         vtuneRepeatCount;     
};

std::ostream& operator<<(std::ostream& os, const DemoConfig& cfg);     
std::istream& operator>>(std::istream& is, DemoConfig& cfg);           
bool loadDemoConfig(DemoConfig* config, const std::string& filename);

}  
}  

#endif  
