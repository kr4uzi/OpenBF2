#line 1 "RendMisc/IRenderer.h"
 
 

#ifndef RENDMISC_IRENDERER_H
#define RENDMISC_IRENDERER_H

#ifdef BF2_IMAGE_RENDDX9
#include "../../RendDX9Abi/HfeAbi.h"
#else
#include "../Core/IBase.h"
#endif

#include <string>

 
 
 
namespace renddx9abi { struct HostDisplayMode; }

namespace dice {
namespace hfe {

class IVideoOptions;
class DemoConfig;        

namespace dx9rend {

class IRenderView;
struct RenderFlags;

 
 
struct DisplayModeFilter
{
    bool aspect4by3;
    bool crossCheckDisplaySettings;
    bool minimumResolution;
};

class IRenderer : public IBase
{
public:
    virtual bool setDisplayMode(const renddx9abi::HostDisplayMode& mode) = 0;  
    virtual bool slot_0x14() = 0;                                             
    virtual bool slot_0x18() = 0;                                             
    virtual bool initialize() = 0;                                            
    virtual void beginFrame() = 0;                                            
    virtual void update(double time) = 0;                                     
     
    virtual bool renderFrame(double time, float deltaTime) = 0;                
     
     
    virtual bool renderScene(double time, const RenderFlags* flags,
                             void* drawObject) = 0;                            
     
    virtual bool slot_0x30() = 0;
     
     
    virtual bool slot_0x34(void* drawObject, const RenderFlags* flags) = 0;
     
    virtual void slot_0x38() = 0;
     
     
     
     
     
     
     
    virtual void* slot_0x3C(const DisplayModeFilter* filter) = 0;
     
     
    virtual bool slot_0x40(unsigned int index) = 0;
    virtual bool setRenderView(IBase* view) = 0;                               
    virtual IRenderView* getRenderView() = 0;                                  
    virtual bool setRenderViewDup(IBase* view) = 0;                            
    virtual IRenderView* getRenderViewDup() = 0;                               
    virtual unsigned int getFrameOrdinal() = 0;                                
    virtual void slot_0x58() = 0;
     
     
     
     
    virtual bool slot_0x5C(const std::string& name, void* bitmap, bool reupload,
                           bool alphaToGrey, unsigned int* width, unsigned int* height) = 0;
     
     
     
     
     
     
     
    virtual void slot_0x60(unsigned int size, void* target, float x, float y, float z,
                           float orthoExtent, bool drawObjects) = 0;
     
     
     
     
     
    virtual void slot_0x64(const DemoConfig* config) = 0;
     
    virtual void slot_0x68() = 0;
     
     
     
    virtual void* getRenderStats() = 0;
     
    virtual bool slot_0x70() = 0;
    virtual IVideoOptions* getVideoOptions() = 0;                              
     
    virtual void slot_0x78(float value) = 0;
    virtual float slot_0x7C() = 0;
     
     
    virtual void slot_0x80(float value) = 0;
    virtual float slot_0x84() = 0;
    virtual void slot_0x88(float value) = 0;
    virtual float slot_0x8C() = 0;
     
     
    virtual void slot_0x90(bool enabled) = 0;
    virtual bool slot_0x94() = 0;
     
     
    virtual void slot_0x98(bool value) = 0;
    virtual bool slot_0x9C() = 0;
    virtual double getFrameRate() = 0;                                         
    virtual void setRenderAheadLimit(unsigned int limit) = 0;                  
    virtual unsigned int getRenderAheadLimit() = 0;                            
    virtual bool isExpansionPack() = 0;                                        
     
     
     
    virtual unsigned int slot_0xB0() = 0;
     
     
     
     
    virtual void* destroy(unsigned int flags) = 0;
     
     
     
     
     
     
    virtual void slot_0xB8(bool includeEffectManager) = 0;
     
     
    virtual bool waitWhileAppInactive() = 0;                                   
    virtual bool isAppInactive() = 0;                                          
    virtual void refreshShaderDefines() = 0;                                   
    virtual bool beginScene(const unsigned int* rgb, char doClear) = 0;         
    virtual bool endScene() = 0;                                               
    virtual bool present(unsigned int mode) = 0;                               
    virtual IRenderView* getRenderView2() = 0;                                 
    virtual void shutdown() = 0;                                               
     
     
     
    virtual bool getDesktopMode(unsigned int& width, unsigned int& height,
                                unsigned int& refreshHz) = 0;
};

}  
}  
}  

#endif  
