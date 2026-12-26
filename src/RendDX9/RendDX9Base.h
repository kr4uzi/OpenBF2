/* RECON: partial */ #line 1 "RendDX9/RendDX9Base.h"
 
 
 


#ifndef BF2_RENDDX9_RENDDX9BASE_H
#define BF2_RENDDX9_RENDDX9BASE_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d9.h>

#include <list>
#include <string>
#include "../../RendDX9Abi/DisplayModeAbi.h"

#include <vector>

namespace dice {
namespace hfe {
class IVideoOptions;
struct Mat4;

namespace dx9rend {

struct EngineTexture;
class MovieRenderer;      

 
 
 
class DeviceLostResetListener
{
public:
    virtual void onDeviceLost() = 0;
    virtual void onDeviceReset() = 0;
    virtual void onDeviceDestroy() = 0;
};

class RenderPathListener
{
public:
    virtual void onRenderPathActivated(int path) = 0;
    virtual void onRenderPathDeactivated() = 0;
    virtual void onRenderPathChanged(int path) = 0;
    virtual void onRenderPathNotification(int path) = 0;
    virtual int  getCurrentRenderPath() const = 0;
     
     
    virtual std::string getRenderPathListenerName() const /* RECON: unverified */ { return "Unspecified client"; }
};

#if defined(_M_IX86)




#endif

 
 
 
struct DeviceLostResetEntry
{
    int                      priority;
    DeviceLostResetListener* listener;
};

struct DeviceLostResetList
{
    DeviceLostResetList() : deviceLost(0), dirty(0) /* RECON: unverified */ {}

    std::list<DeviceLostResetEntry> entries;
    unsigned char                   deviceLost;
    unsigned char                   dirty;
};

 
 
 
struct RenderPathList
{
    RenderPathList() : activeRenderPath(0), changed(0), constructed(1) /* RECON: unverified */ {}

    int                            activeRenderPath;
    std::list<RenderPathListener*> listeners;
    unsigned char                  changed;
    unsigned char                  constructed;
};

 
 
 
struct HemiRenderState
{
    unsigned char bytes[0x2C];
};


 


 
 
typedef renddx9abi::DisplayModeMultiSample MultiSample8;

 
 
 
typedef renddx9abi::DisplayModeRecord Mode40;




 
 

 
 

struct VideoOptions
{
      void*         vptr;               
      void*         vptrEventHandler;   
      int           rowA[8];            
      int           quality[8];         
      int           rowC[8];            
      int           rowD[8];            
      int           maxQuality[8];      
      unsigned char flags[8];           
     
     
      std::vector<std::string> aaList;     
      std::vector<std::string> resList;    
     
     
     
     

     
     
      int           minusOneD0;         
      int           minusOneD4;         
      int           minusOneD8;         
      int           minusOneDC;         
     
     
     
      std::vector<Mode40>       modeCache;
      std::vector<MultiSample8> aaDescriptors;
      float         dynFloat;           
      int           windowSizeX;        
      int           windowSizeY;        
      int           refreshHz;          
      int           skipMipLevels;      
     
     
      unsigned char dirty114;
      unsigned char dirty115;
      unsigned char dirty116;
      unsigned char dirty117;
      unsigned char dirty118;
      unsigned char gameLoaded;
      unsigned char opaque11A[0x11C - 0x11A];
};

struct RendDX9Base
{
      void*                  vptr;               
      int                    refCount;           
      IDirect3D9*            d3d9;               
      IDirect3DDevice9*      device;             
     
     
      unsigned int           debugTextRgb[3];
     
     
      unsigned int           debugTextColour;
     
     
      int                    renderMode;

     
     
     
      D3DPRESENT_PARAMETERS  pp;

      DeviceLostResetList    deviceLostList;
      RenderPathList         renderPathList;

      unsigned int           adapter;            
      unsigned int           deviceType;         
      unsigned int           behaviorFlags;      
     
      unsigned int           opaque08C;
     
     
      std::vector<Mode40>    modeList;

     
     
      unsigned char          fullscreen;
      unsigned char          padA1[3];
      unsigned short         modeWidth;
      unsigned short         modeHeight;
      unsigned short         modeRefresh;
      unsigned char          modeBpp;
      unsigned char          padAB;

     
      std::vector<unsigned int> depthFormats;

     
     
     
     
      std::vector<MultiSample8> multiSamples;

      unsigned char          vsync;
      unsigned char          padCD[3];

     
      std::vector<void*>     windows;

     
     
      std::vector<IDirect3DSwapChain9*> swapChains;
      unsigned int           currentSwapChain;   
     
     
      IDirect3DSurface9*     tempBackBuffer;
      void*                  renderView;         
     
     
     
      void*                  renderView2;
     
     
     
     
     
      unsigned char          inScene;
      unsigned char          framePresented;
     
     
      unsigned char          flag102;
      unsigned char          pad103;
     
      unsigned int           frameOrdinal;
     
     
     
      unsigned char          renderStats[0x39C - 0x108];

     
      std::vector<D3DADAPTER_IDENTIFIER9> adapterInfo;

     
     
     
      unsigned char          presentAsync;
      unsigned char          presentSpinIfBusy;
      unsigned char          opaque3AE[0x3B0 - 0x3AE];
     
     
     
      std::string            screenDumpPath;
      std::string            screenDumpName;
     
      unsigned char          screenDumpRequest;
      unsigned char          opaque3E9[3];
     
      int                    occlusionTerrainMaxFrames;
      int                    occlusionObjectsMaxFrames;
     
     
      MovieRenderer*         movieRenderer;

     
     
      VideoOptions           videoOptions;

    dice::hfe::IVideoOptions* embeddedVideoOptions()
    /* RECON: unverified */ {
        return reinterpret_cast<dice::hfe::IVideoOptions*>(&videoOptions);
    }

     
      unsigned char          forceMultisample;
      unsigned char          disableMultisample;
      unsigned char          hasAlphaToCoverage;
     
     
     
     
     
      unsigned char          appActive;
     
      unsigned int           performanceFlags;
     
     
      std::string            string51C;
};

 
 



 
 
 
#if defined(_M_IX86)










#endif


 

 
inline void clearMultiSampleList(RendDX9Base* b)
/* RECON: unverified */ {
    std::vector<MultiSample8>().swap(b->multiSamples);
}

inline void pushMultiSample(RendDX9Base* b, const MultiSample8& value)
/* RECON: unverified */ {
    b->multiSamples.push_back(value);
}

 
 
inline void assignMultiSampleList(RendDX9Base* b, const MultiSample8* first,
                                  const MultiSample8* last)
/* RECON: unverified */ {
    std::vector<MultiSample8>(first, last).swap(b->multiSamples);
}

 
 
inline bool multiSampleListActive(const RendDX9Base* b)
/* RECON: unverified */ {
    return !b->multiSamples.empty() && static_cast<int>(b->multiSamples[0].type) > 0;
}


void videoOptionsConstruct(void* base);   
void videoOptionsInitialize(void* base);


 
 

typedef renddx9abi::HostDisplayMode HWndBf2TempSlt;

 
void  constructD3DHalf(void* renderer);
 
 
 
 
void  destructD3DHalf(void* renderer);
 
 
 
bool  RendDX9_shutdownD3DSubsystems(void* renderer);
 
 
void  destroyMovieRenderer(RendDX9Base* base);
void  copyDisplayModeFrom(void* renderer, const HWndBf2TempSlt* src);
#if defined(__APPLE__) || defined(BF2_LINUX_CLIENT)
 
 
void  fitFullscreenStartMode(void* renderer);
#endif
void  clearDisplayModeCopies(void* renderer);
void  renderPathListCtor(void* list);
void  rendererStatsConstruct(unsigned char* stats);    
void  rendererStatsSetCategory(unsigned char* stats, unsigned int category);    
void  rendererSetStatsCategory(unsigned int category);                          
void  setActiveRenderPath(RenderPathList& list, int path);
void  registerDeviceLostResetListener(DeviceLostResetListener* listener, int priority);
void  unregisterDeviceLostResetListener(DeviceLostResetListener* listener);
 
 
void  registerDeviceLostResetListener(void* listener, int priority);
void  unregisterDeviceLostResetListener(void* listener);
void  notifyDeviceLostResetListenersLost();       
void  notifyDeviceLostResetListenersReset();
void  notifyDeviceLostResetListenersDestroy();    
 
bool  resetDevice(void* renderer);                
bool  handleLostDevice(void* renderer);           
 
void  rendererSetVSync(void* renderer, bool enabled);              
bool  rendererGetVSync(const void* renderer);
void  rendererSetPresentAsync(void* renderer, bool enabled);
bool  rendererGetPresentAsync(const void* renderer);
void  rendererSetPresentSpinIfBusy(void* renderer, bool enabled);
bool  rendererGetPresentSpinIfBusy(const void* renderer);
void  registerRenderPathListener(RenderPathListener* listener);
void  unregisterRenderPathListener(RenderPathListener* listener);
void  registerRenderPathListener(void* listener);
void  unregisterRenderPathListener(void* listener);
bool  rendererPerformanceFlag(unsigned int bit);
unsigned int rendererFrameOrdinal();
int   readIntSetting(const char* name, int defaultValue);
bool  readBoolSetting(const char* name, bool defaultValue);
 
 
void  readStringSetting(const char* name, std::string& out);
 
 
 
void  readStringSettingDefault(const char* name, const char* defaultValue, std::string& out);
 
int   deviceCapsPixelShaderMajor();
 
 
int   deviceCapsVertexShaderMajor();
bool  deviceCapsIsAti();
bool  deviceCapsIsNvidia();
bool  deviceCapsSupportsTextureFormat(unsigned int format);
bool  deviceCapsSupportsFullSizeRenderTargets();
 
 
unsigned int deviceCapsUnknown584();
unsigned int deviceCapsMaxPrimitiveCount();           
unsigned int deviceCapsMaxVertexIndex();              
unsigned int deviceCapsMaxTextureWidth();             
bool deviceCapsSupportsCubeTextureFormat(unsigned int format);    
long displayDriverStringCopy(char* destination, unsigned int capacity, const char* source);    
GUID         deviceCapsDeviceIdentifier();            
bool         deviceCapsSupportsDeclType(unsigned int declType);    


 
 

 
 
void* textureManagerGetTexture(const std::string& name);
 
 
 
int   textureManagerSwapDefaultMipClass(int value);
int   textureManagerSwapManaged(int value);
int   textureManagerSwapRecreateMode(int value);
 
 
 
void  textureManagerSetEnabledMipClassValues(int value);
void  textureManagerSetMipClassValue(int index, int value);
 
 
void* textureManagerCreateEmpty(unsigned int w, unsigned int h, unsigned int format,
                                unsigned int mips, unsigned int usage, void* existing);
void* textureManagerCreateCube(unsigned int side, unsigned int format,
                               unsigned int mips, unsigned int usage, void* existing);
void* createRaShaderConstants(IDirect3DDevice9* device);
void  destroyRaShaderConstants();
 
 
 
 
 
unsigned char* raShaderConstantsAt(unsigned int retailByteOffset);
float* raShaderConstantsWaterFogRange();                                   
void   raShaderConstantsAmbientIlluminationRange(float out[4]);            
void   raShaderConstantsSetRoadFade(float fadeStart, float fadeEnd);       
void  raShaderConstantsSetTexture(unsigned int holderOffset,
                                  IDirect3DBaseTexture9* texture);
void  raShaderConstantsSetEngineTexture(unsigned int holderOffset,
                                        EngineTexture* texture);
 
 
 
 
void  raShaderConstantsSetAccumulationMap(EngineTexture* texture);
void  raShaderConstantsSetAccumulationProjection(const float scale[4], const float offset[4]);
void  raShaderConstantsSetHemiMapTexture(EngineTexture* texture);
void  raShaderConstantsSetHemiMapInfo(const float constants[4]);
 
 
 
 
 
void  raShaderConstantsSetFogColor(const float rgbw[4]);
void  raShaderConstantsSetFogRange(const float range[4]);
void  raShaderConstantsSetWaterFogRange(const float range[4]);
void  raShaderConstantsSetWaterFogColor(const float rgb[3]);
 
 
void  raShaderConstantsSetUvLevel(float addX, float mulX, float addY, float mulY);
 
 
EngineTexture* raShaderConstantsGetEngineTexture(unsigned int holderOffset);
 
 
 
 
void  postProductionSetFogColor255(const float rgb[3]);
void  postProductionGetFogColor255(float rgb[3]);
void  postProductionSetWaterFogColor255(const float rgb[3]);
void  postProductionGetWaterFogColor255(float rgb[3]);
void  postProductionSetWaterFogStartEndAndBase(const float range[4]);
void  postProductionGetWaterFogStartEndAndBase(float range[4]);
void  postProductionUpdateFog(float underwaterDepth);
 
 
float underwaterDepth();
bool  cameraIsUnderWater();
 
 
void  textureManagerEvictFromCache(void* tex);
 
 
bool  textureManagerSaveTexture(EngineTexture* texture, const std::string& name);
 
 
 
bool  textureManagerCopyRenderTarget(EngineTexture* source, EngineTexture* destination,
                                     unsigned int level, unsigned int face);

 
bool  atlasCacheExists();                                   
void* atlasCacheEnsure();                                   
void  atlasCacheAddRef();                                   
bool  atlasCacheHasAtlases();                               
bool  atlasCacheLoadAtlases(const std::string& prefix);
 
struct TextureAtlasEntry;
TextureAtlasEntry* atlasCacheFind(const std::string& name);
 
 
int   atlasCacheRelease();

 
 
 
void pathToLower(std::string& s);                              
void pathReplaceSeparators(std::string& s, char with);         
void pathStripExtension(std::string& out, const std::string& in);

 
 
void setRotationYDegrees(Mat4& matrix, float degrees);

 
 
void pathAssignSubstring(std::string& out, const char* s, unsigned int len);

 
int  resourceManagerSwapDefaultPriority(int value);
int  resourceManagerDefaultPriority();
 
bool resourceManagerIsReady();
void resourceManagerSetReady(unsigned char value);    

 
struct ShaderManagerDefines
{
    std::string* first;
    unsigned int  count;       
    const char*   at(unsigned int i) const;
};
ShaderManagerDefines shaderManagerDefines(void* shaderManager);
void*         shaderManagerInclude(void* shaderManager);
unsigned long shaderManagerEffectFlags(void* shaderManager);
void*         renderDevice();
void*         compileEffectFromFile(const char* rawPath);    
void*         shaderManagerGetEffect(void* shaderManager, const char* rawPath);
class Effect;
class ShaderParameter;
void*         effectGetShaderParameter(Effect* effect, const std::string& name);
ShaderParameter* effectGetShaderParameterTyped(Effect* effect, const std::string& name);
ShaderParameter* effectGetShaderParameterBorrowedTyped(Effect* effect,
                                                       const std::string& name);
void          effectAddRef(Effect* effect);
int           effectRelease(Effect* effect);
 
bool          effectReload(Effect* effect, const std::string& path);
 
void          shaderManagerReloadAllEffects(void* shaderManager);
 
void          shaderManagerClearEffectTextureBindings(void* shaderManager);
void          effectClearTextureParameters(Effect* effect);
bool          effectSetTechniqueByName(void* effect, const std::string& name);
 
 
void*         vertexDeclarationCreate(const void* elements);
void          vertexDeclarationRelease(void* wrapper);
 
 
 
unsigned int  effectBegin(void* effect);
void          effectBeginPass(void* effect, unsigned int index);
void          effectEnd(void* effect);
 
bool          effectHasTechnique(void* effect, const std::string& name);
const std::string& effectCurrentTechniqueName(void* effect);    
 
int*          effectShaderVersion(void* effect);

 
 
 
 

void stateManagerPush();
void stateManagerPop();
void stateManagerSetRenderState(unsigned int state, unsigned int value);
 
void stateManagerSetSamplerState(unsigned int stage, unsigned int type, unsigned int value);
 
void stateManagerSetRenderStatePersistent(unsigned int state, unsigned int value);
 
 
void stateManagerPreDrawApply();
 
 
void shaderManagerSetActiveRaEffect(void* effect);
void stateManagerSetTransparencyAA(bool enabled);
void stateManagerSetRenderTarget(unsigned int index, IDirect3DSurface9* surface);
bool rendererSetRenderTarget(unsigned int index, IDirect3DSurface9* surface);    
 
 
IDirect3DSurface9* stateManagerGetRenderTarget(unsigned int index);
 
DeviceLostResetListener* stateManagerDeviceLostListener();
void stateManagerSetDepthStencilSurface(IDirect3DSurface9* surface);
void stateManagerSetIndices(IDirect3DIndexBuffer9* indices);
void stateManagerSetStreamSource(unsigned int stream, IDirect3DVertexBuffer9* vertexBuffer,
                                 unsigned int offset, unsigned int stride);
void stateManagerSetVertexDeclaration(IDirect3DVertexDeclaration9* declaration);
 
 
 
void stateManagerSetVertexShader(IDirect3DVertexShader9* shader);
void stateManagerSetPixelShader(IDirect3DPixelShader9* shader);
void stateManagerClear(unsigned int flags, unsigned int colour, float depth,
                       unsigned int stencil, unsigned int rectCount = 0, const D3DRECT* rects = 0);
void flushRenderTargetsSeam();
 
 
 
 
 
 
 
extern unsigned int  g_transparencyAAState;
extern unsigned char g_transparencyAAOn[4];
extern unsigned char g_transparencyAAOff[4];

 
class IRenderView;
IRenderView* rendererGetRenderView();
IRenderView* rendererGetRenderViewDup();
IVideoOptions* rendererGetVideoOptions();
 
 
 
 
 
 
 
 
 
unsigned char&     rendererRenderSwitch(unsigned int retailOffset);
 
 
 
unsigned char&     rendererTailByte(unsigned int retailOffset);
int&               rendererTailInt(unsigned int retailOffset);
float&             rendererTailFloat(unsigned int retailOffset);
double&            rendererTailDouble(unsigned int retailOffset);
unsigned int       rendererRaPath();                     
void*              rendererFrameTimer();                 
double             rendererPostTime();                   
IDirect3DSurface9* rendererBackBufferSurface();          
IDirect3DSurface9* rendererDepthStencilSurface();        
 
EngineTexture*     rendererPathTarget(unsigned int retailOffset);
 
RenderPathListener* rendererRenderPathListener();

 
IRenderView* rendererGetHemiPrimaryView();
IRenderView* rendererGetHemiSecondaryView();
void rendererInstallHemiView(IRenderView* view);
void rendererRestoreHemiViews(IRenderView* primary, IRenderView* secondary);
void rendererSetHemiTarget(EngineTexture* texture);
EngineTexture* rendererGetHemiScratchTexture();
void rendererSetHemiScratchTexture(EngineTexture* texture);
int rendererGetHemiRenderMode();
void rendererSetHemiRenderMode(int mode);
void rendererSetHemiRoadPass(bool enabled);
void rendererRenderHemiFrame();
void rendererPresentHemiResult();
float rendererSwapMinCullDistance(float value);
void rendererCaptureHemiState(HemiRenderState& state);
void rendererApplyHemiState();
void rendererRestoreHemiState(const HemiRenderState& state);
void postProductionGetHemiState(float outState[4]);
void postProductionSetHemiState(const float state[4]);

 
 
void effectManagerSetShowChannel(unsigned int channel);
 
void effectManagerRebuildShaderDefines();


 
 
bool  rendererApplyCurrentDisplayMode(void* renderer);
 
 
bool  rendererRenderProbe(void* renderer, const char* vertexShader, const char* pixelShader,
                          unsigned int colourLow, unsigned int colourHigh, const float* rect,
                          const char* dumpFile);
void  rendererProbeMultisample(void* renderer);
void  rendererProbeTransparencyAA(void* renderer);

 
 
 
 
namespace Ra { class MetaFx; }
Ra::MetaFx* effectManagerGetMetaFx(const std::string& name);

void renderQueuesResetEffects();
void renderQueuesFlushWorldPass();
bool  readBoolSetting(const char* name, bool defaultValue);
 
void  writeIntSetting(const char* name, int value);
bool  readBoolSetting(const char* name, bool defaultValue);
void  buildPresentParameters(void* renderer);
bool  createPrimaryD3DDevice(void* renderer);
bool  createD3DDeviceAndSwapChains(void* renderer);
bool  createDeviceCaps(void* renderer);
bool  createD3DDevice(void* renderer);
bool  initializeD3DSubsystems(void* renderer);

}  
}  
}  

#endif  
