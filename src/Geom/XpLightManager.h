/* RECON: partial */ #line 1 "Geom/XpLightManager.h"
 
 
 
 
 

#ifndef GEOM_XPLIGHTMANAGER_H
#define GEOM_XPLIGHTMANAGER_H

#if defined(BF2_IMAGE_RENDDX9)
#include "../../RendDX9Abi/HfeAbi.h"
#include "../../RendDX9Abi/ModuleCommon.h"
#include "../Math/Frustum.h"
#include "../Math/Mat4.h"
#include <set>
#else
#include "../Core/IBase.h"
#include <string>
#endif

#include "../Math/Vec3.h"
#include <map>
#include <vector>

 
 
#include <string>
struct IDirect3DSurface9;    

namespace dice {
namespace hfe {

namespace world { class IObject; class LightSource; }
namespace dx9rend {
class Effect; struct EngineTexture; struct RenderQueueEntry; struct RendDX9Base;
namespace Ra { struct RaLightRecord; }
}

namespace geom {

typedef std::multimap<float, world::LightSource*> LightDistanceMap;

 
 
 
#if defined(BF2_IMAGE_RENDDX9)
typedef ::renddx9abi::HostString LightManagerHostString;
#else
typedef std::string LightManagerHostString;
#endif

#define BF2_LIGHT_RESERVED(offset) virtual void reserved_##offset() = 0

 
 
 
class LightManager : public IBase
{
public:
    void addRef() ;                                                 
    int getRef() ;                                                  
    int release() ;                                                 
    void* queryInterface(unsigned int iid) const ;                  

    virtual void update(double time);                                       
     
     
     
    virtual void getLightsByMask(std::vector<world::LightSource*>& out, unsigned int required,
                                 unsigned int forbidden);                    
     
     
    virtual void getVisibleLightsByMask(std::vector<world::LightSource*>& out,
                                        unsigned int required,
                                        unsigned int forbidden);             
     
     
     
     
    virtual void gatherLights(const Vec3& position, float radius,
                              std::vector<world::LightSource*>& out,
                              unsigned int maxLights, unsigned int required,
                              unsigned int forbidden, bool occlusionTest);   
     
     
    virtual void gatherLightsForGeometry(void* geometry, std::vector<world::LightSource*>& out,
                                         unsigned int maxLights, unsigned int required,
                                         unsigned int forbidden, bool occlusionTest);  

    virtual void setSkyLight(world::LightSource* light);                    
    virtual world::LightSource* getSkyLight() const;                        
    virtual void setSkyColor(const Vec3& color);                            
    virtual const Vec3& getSkyColor() const;                                
    virtual void setAmbientColor(const Vec3& color);                        
    virtual const Vec3& getAmbientColor() const;                            
    virtual void setTreeAmbientColor(const Vec3& color);                    
    virtual const Vec3& getTreeAmbientColor() const;                        
     
     
     
    virtual void setGroundHemi(const LightManagerHostString& name);         
     
     
    virtual const std::string& getGroundHemi() const;                      

     
     
    virtual void setHemiLerpBias(float bias);                               
    virtual float getHemiLerpBias() const;                                  
    virtual void setLightCullDistance(float distance);                      
    virtual float getLightCullDistance() const;                             
    virtual void setMaxLightsPerBundledMesh(int quality);                   
    virtual int getMaxLightsPerBundledMesh() const;                         
    virtual void setMaxLightsPerStaticMesh(int quality);                    
    virtual int getMaxLightsPerStaticMesh() const;                          
    virtual void setMaxLightsPerSkinnedMesh(int quality);                   
    virtual int getMaxLightsPerSkinnedMesh() const;                         
    virtual void setMaxLightsPerTerrainPatch(int quality);                  
    virtual int getMaxLightsPerTerrainPatch() const;                        
     
     
     
    virtual void setSkinnedMeshShaderLodDistance(float distance);            
    virtual float getSkinnedMeshShaderLodDistance() const;                   
     
     
     
    virtual const Vec2& getLightMapAmbientAlphaCutoffRange() const;          
    virtual void setLightMapAmbientAlphaCutoffRange(const Vec2& range);      
    virtual void addLight(world::LightSource* light);                       
    virtual void removeLight(world::LightSource* light);                    
    virtual void enableLight(world::LightSource* light);                    
    virtual void disableLight(world::LightSource* light);                   
    virtual void setShadowMapSize(int size);                                
    virtual int getShadowMapSize() const;                                  
    virtual void setShadowMapObjectSize(int size);                          
    virtual int getShadowMapObjectSize() const;                            
    virtual void setShadowMapBitDepth(int depth);                           
    virtual int getShadowMapBitDepth() const;                              
    virtual void setShadowDistance(float distance);                        
    virtual float getShadowDistance() const;                               
     
     
     
     
    virtual void setUnusedFloat218(float value);                           
    virtual float getUnusedFloat218() const;                               
    virtual void setShadowStaticFeature(bool enabled);                      
    virtual bool getShadowStaticFeature() const;                            
    virtual void setShadowShowFrustums(bool enabled);                      
    virtual bool getShadowShowFrustums() const;                            
    virtual void setShadowIntensityBias(float value);                       
    virtual float getShadowIntensityBias() const;                           
    virtual void setLightMapIntensityBias(float value);                     
    virtual float getLightMapIntensityBias() const;                         
    virtual void setDropShadowClipHeightOffset(float offset);               
    virtual float getDropShadowClipHeightOffset() const;                    
    virtual void setDynamicShadowsEnabled(bool enabled);                    
    virtual bool getDynamicShadowsEnabled() const;                          
    virtual void setDynamicStaticMeshShadowsEnabled(bool enabled);         
    virtual bool getDynamicStaticMeshShadowsEnabled() const;               
    virtual void setDynamic1pShadowsEnabled(bool enabled);                 
    virtual bool getDynamic1pShadowsEnabled() const;                       
    virtual void setAllowAlphaShadows(bool enabled);                       
    virtual bool getAllowAlphaShadows() const;                             
    virtual void setAlphaShadowThreshold(float threshold);                 
    virtual float getAlphaShadowThreshold() const;                        
    virtual void setShadowUpdateFactor(float factor);                      
    virtual float getShadowUpdateFactor() const;                           
    virtual void setStencilCullerResetEnabled(bool enabled);               
    virtual bool getStencilCullerResetEnabled() const;                      
    virtual void setShadowUpdatesEnabled(bool enabled);                     
    virtual bool getShadowUpdatesEnabled() const;                           
    virtual void setShadowDepthBias(float bias);                           
    virtual float getShadowDepthBias() const;                              
    virtual void setShadowSlopeScaleDepthBias(float bias);                 
    virtual float getShadowSlopeScaleDepthBias() const;                    
    virtual float getShadowOccluderOversizeFactor() const;                 
    virtual void setShadowOccluderOversizeFactor(float factor);            
    virtual bool getUseLSSMOptimizations() const;                           
    virtual void setUseLSSMOptimizations(bool enabled);                     
    virtual bool getUsePSMOptimizations() const;                           
    virtual void setUsePSMOptimizations(bool enabled);                     
    virtual bool getShadowPSMUseSlideback() const;                         
    virtual void setShadowPSMUseSlideback(bool enabled);                   
    virtual bool getShadowPSMUseUnitCubeClipping() const;                  
    virtual void setShadowPSMUseUnitCubeClipping(bool enabled);            
    virtual float getShadowPSMZNearOffset() const;                         
    virtual void setShadowPSMZNearOffset(float offset);                    
    virtual float getShadowPSMZFarOffset() const;                          
    virtual void setShadowPSMZFarOffset(float offset);                     
    virtual float getShadowPSMZMinInfinityZ() const;                       
    virtual void setShadowPSMZMinInfinityZ(float z);                       
    virtual float getShadowPSMFovY() const;                               
    virtual void setShadowPSMFovY(float value);                            
    virtual float getShadowTSMFocus() const;                                
    virtual void setShadowTSMFocus(float value);                            
    virtual float getShadow80Line() const;                                
    virtual void setShadow80Line(float value);                             
    virtual void setShadowMergeDynamicShadowFrustums(bool enabled);        
    virtual bool getShadowMergeDynamicShadowFrustums() const;              
    virtual void renderShadowMaps();                                        

    virtual void setSunDirection(Vec3 direction);                           
    virtual Vec3 getSunDirection() const;                                   
    virtual void setSunColor(Vec3 color);                                   
    virtual Vec3 getSunColor() const;                                       
    virtual void setSunSpecColor(Vec3 color);                               
    virtual Vec3 getSunSpecColor() const;                                   
    virtual void setSunEnabled(bool enabled);                               
    virtual bool getSunEnabled() const;                                     
     
     
    virtual LightDistanceMap* getVisibleLightsByDistance(unsigned int required,
                                                        unsigned int forbidden);  
    virtual void setTreeSunColor(const Vec3& color);                        
    virtual const Vec3& getTreeSunColor() const;                            
    virtual void setTreeSkyColor(const Vec3& color);                        
    virtual const Vec3& getTreeSkyColor() const;                            
    virtual void setStaticSunColor(const Vec3& color);                      
    virtual const Vec3& getStaticSunColor() const;                          
    virtual void setStaticSpecularColor(const Vec3& color);                 
    virtual const Vec3& getStaticSpecularColor() const;                     
    virtual void setStaticSkyColor(const Vec3& color);                      
    virtual const Vec3& getStaticSkyColor() const;                          
    virtual void setSinglePointColor(const Vec3& color);                    
    virtual const Vec3& getSinglePointColor() const;                        
    virtual void setDynamicPointColor(const Vec3& color);                   
    virtual const Vec3& getDynamicPointColor() const;                       
    virtual void setSinglePointColorHigh(const Vec3& color);  
    virtual const Vec3& getSinglePointColorHigh() const;      
    virtual void setSinglePointColorLow(const Vec3& color);  
    virtual const Vec3& getSinglePointColorLow() const;      
    virtual void setDynamicPointColorHigh(const Vec3& color);  
    virtual const Vec3& getDynamicPointColorHigh() const;      
    virtual void setDynamicPointColorLow(const Vec3& color);  
    virtual const Vec3& getDynamicPointColorLow() const;      
    virtual void setSkyColorHigh(const Vec3& color);  
    virtual const Vec3& getSkyColorHigh() const;      
    virtual void setSkyColorLow(const Vec3& color);  
    virtual const Vec3& getSkyColorLow() const;      
    virtual void setStaticSkyColorHigh(const Vec3& color);  
    virtual const Vec3& getStaticSkyColorHigh() const;      
    virtual void setStaticSkyColorLow(const Vec3& color);  
    virtual const Vec3& getStaticSkyColorLow() const;      
    virtual void setSunColorHigh(const Vec3& color);  
    virtual const Vec3& getSunColorHigh() const;      
    virtual void setSunColorLow(const Vec3& color);  
    virtual const Vec3& getSunColorLow() const;      
    virtual void setSunSpecColorHigh(const Vec3& color);  
    virtual const Vec3& getSunSpecColorHigh() const;      
    virtual void setSunSpecColorLow(const Vec3& color);  
    virtual const Vec3& getSunSpecColorLow() const;      
    virtual void setEffectSunColor(const Vec3& color);                      
    virtual const Vec3& getEffectSunColor() const;                          
    virtual void setEffectShadowColor(const Vec3& color);                   
    virtual const Vec3& getEffectShadowColor() const;                       
    virtual void setDefaultEffectLightAffectionFactor(float factor);        
    virtual float getDefaultEffectLightAffectionFactor() const;             
    virtual void setTerrainShadowLod(int lod);                             
    virtual int getTerrainShadowLod() const;                              
    virtual void setStaticMeshShadowLod(int lod);                           
     
     
     
    virtual int getStaticMeshShadowLod() const;                             
    virtual void setBundledMeshShadowLod(int lod);                          
    virtual int getBundledMeshShadowLod() const;                           
     
     
    virtual void setSkinnedMeshShadowLod(int lod);                          
    virtual int getSkinnedMeshShadowLod() const;                            
    virtual void setShadowOverrideQuality(int quality);                     
    virtual int getShadowOverrideQuality() const;                           
     
    virtual void setShadowRoofRayLength(float length);                    
    virtual float getShadowRoofRayLength() const;                         
    virtual void setShadowSunScalePower(float power);                      
    virtual float getShadowSunScalePower() const;                          
    virtual void setShadowPullbackDistance(float distance);                 
    virtual float getShadowPullbackDistance() const;                        
    virtual void setShadowUseSweepTest(bool enabled);                       
    virtual bool getShadowUseSweepTest() const;                             
    virtual void setShadowSunHeightOverFade(const Vec2& range);             
    virtual const Vec2& getShadowSunHeightOverFade() const;                 
     
     
     
    virtual float sampleSimpleShadowMap(float x, float z) const;            
    virtual float sampleSimpleShadowMapIO(float x, float z) const;          
    virtual float sampleSimpleShadowMapIOTexel(int x, int z) const;         
    virtual float sampleSimpleShadowMapTexel(int x, int z) const;           
    virtual void setShadowMergeLodLimit(int lod);                            
     
     
     
    virtual int getShadowMergeLodLimit() const;                             
    virtual void setDynamicLightRangeScale(float scale);                    
    virtual float getDynamicLightRangeScale() const;                        
    virtual void setOccludedSkyNightIntensity(float intensity);             
    virtual float getOccludedSkyNightIntensity() const;                     
     
    virtual void loadSimpleShadowMaps();                                   
    virtual void registerShadowEffect(int reflectionTypeId,
                                      dx9rend::Effect* effect);             

     
    void setStaticLightBlendingTime(double duration);
    double getStaticLightBlendingTime() const;

     
     
     
    void updateExpansionLighting();

     
     
    struct HostAbi;
};

#undef BF2_LIGHT_RESERVED

inline LightManager* asLightManager(IBase* base)
/* RECON: unverified */ {
    return static_cast<LightManager*>(base);
}

#if defined(BF2_IMAGE_RENDDX9)

extern const unsigned int CID_LightManager;
extern const unsigned int IID_ILightManager;

 
 
 
 
struct LightShadowRecord
{
    LightShadowRecord();
     
     
    LightShadowRecord(const LightShadowRecord& other);
    ~LightShadowRecord();

    float                     atlasScaleOffset[4];   
    Frustum                   frustum;               
     
     
     
     
    Mat4                      matrices[9];
    float                     atlasBounds[4];        
    unsigned char             flags448[8];           
    void*                     geometry;              
    world::LightSource*       source;                
    unsigned char             pad458[0x30];          
    std::set<world::IObject*> casters;               
     
     
    unsigned char             tail494[4];

private:
    LightShadowRecord& operator=(const LightShadowRecord&);
};

 
 
 
std::vector<LightShadowRecord>& lightManagerShadowRecords(LightManager* manager);
 
std::vector<LightShadowRecord>& lightManagerPointShadowRecords(LightManager* manager);
 
void fitShadowFrustumNearPlaneToBounds(Frustum& frustum, const Vec3& boxMin, const Vec3& boxMax);
 
const Frustum& lightManagerShadowFrustum(const LightManager* manager);
 
float lightManagerShadowPullbackDistance(const LightManager* manager);
 
dx9rend::EngineTexture* lightManagerShadowMapTexture(const LightManager* manager);
 
dx9rend::EngineTexture* lightManagerPointShadowMapTexture(const LightManager* manager);
 
dx9rend::EngineTexture* lightManagerBlackCubeTexture(const LightManager* manager);
 
double lightManagerShadowFadeDuration(const LightManager* manager);

 
 
 
void prepareLightFrame(double time);

 
 
struct XpLight;
class TerrainCuller;
 
const std::vector<XpLight*>& xpStaticFrameLights();
const std::vector<XpLight*>& xpDynamicFrameLights();
world::LightSource* xpLightSource(const XpLight* light);
float xpLightRadius(const XpLight* light);
void xpLightGatherTerrain(const XpLight* light, TerrainCuller* query);
XpLight* xpLightForSource(world::LightSource* source);  
XpLight* xpNewLightWrapper(world::LightSource* source);
 
void appendXpLightsForGeometry(void* geometry, std::vector<XpLight*>& output);  
 
 
int xpLightCategory(const XpLight* light);  
const std::vector<LightShadowRecord>& xpLightShadowRecords(const XpLight* light);  
int xpLightType(const XpLight* light);  
void xpLightFillRecord(const XpLight* light, const Mat4& inverse,
                       dx9rend::Ra::RaLightRecord& output);  
 
void submitSourceLightRecord(world::LightSource* source, const Mat4& inverse,
                             dx9rend::RenderQueueEntry* entry, bool transparent);

 
 
bool createShadowResources(LightManager* manager);

 
 
void initializeLightManager(LightManager* manager);

IBase* __fastcall createLightManager(unsigned int iid, IBase* outer);

 
 
 
void lightManagerSetRenderTargetTexture(unsigned int index, dx9rend::EngineTexture* texture);
 
 
 
bool lightManagerSelectRenderTarget(dx9rend::RendDX9Base* base, unsigned int index,
                                    dx9rend::EngineTexture* texture, unsigned int level,
                                    unsigned int face);
void lightManagerRestoreRendererTarget0();
 
 
void lightManagerSetDepthStencil(IDirect3DSurface9* surface);

#endif  

}  
}  
}  

#endif  
