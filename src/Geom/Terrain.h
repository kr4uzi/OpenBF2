/* RECON: partial */ #line 1 "Geom/Terrain.h"
 
 
 
 
#ifndef GEOM_TERRAIN_H
#define GEOM_TERRAIN_H

#include <cstddef>
#include <map>
#include <vector>
#include "../Core/IBase.h"
#include "../Math/Vec3.h"
#include "../RendDX9/RendDX9Base.h"
#include "../RendDX9/Ra/RaParameterBlocks.h"    
#include "../../RendDX9Abi/HostFileAbi.h"
#include <string>
#include <sstream>

namespace dice {
namespace hfe {

class Frustum;                                                         
namespace world { class IHeightmap; class IHeightmapCluster; class LightSource; }    
namespace dx9rend { struct EngineTexture; namespace Ra { class RaShader; class RaStreamDataEditable; } }    

namespace geom {

 
 
const unsigned int kWaterObjectRingHeader =
    sizeof(void*) > sizeof(int) ? static_cast<unsigned int>(sizeof(void*))
                                : static_cast<unsigned int>(sizeof(int));

class QuadPatch;
class QuadPatchEditable;
class SurroundingPatch;
class TerrainCuller;
struct TerrainCullerNode;
struct LightShadowRecord;                                              

 
 
struct TerrainSurroundingVertex
{
    float x;             
    float z;             
    float u;             
    float v;             
};

 
 
struct TerrainShadowRange
{
    unsigned int             start;           
    unsigned int             count;           
    const unsigned char*     shadowRecord;    
    const TerrainCullerNode* node;            
    float                    cameraDistance;  
    int                      patchIndex;      
};

 
 
 
 
 
struct TerrainLodRecord
{
    unsigned int   starts[3][16];       
    unsigned int   counts[3][16];       
    unsigned char* children[4];         
};

const int kTerrainLodRecordSize = static_cast<int>(sizeof(TerrainLodRecord));

#if defined(_M_IX86)





#endif

 
 
typedef std::multimap<float, QuadPatchEditable*> TerrainPatchQueue;


 
 
 

class TerrainRawReader
{
public:
    TerrainRawReader() : m_stream(0) /* RECON: unverified */ {}
     
    ~TerrainRawReader() /* RECON: unverified */ { if (m_stream) m_stream->release(); }

     
     
     
    void open(const std::string& path, int mode, int access, int unusedFourth);
     
    void close();

     
     
     
    bool readU32(void* dst)  /* RECON: unverified */ { return read(dst, 4) == 4; }
     
     
    bool readU16(void* dst)  /* RECON: unverified */ { return read(dst, 2) == 2; }
     
     
     
    bool readByte(void* dst) /* RECON: unverified */ { return read(dst, 1) == 1; }
     
    bool readVec3(void* dst) /* RECON: unverified */ { return read(dst, 12) == 12; }
     
     
    bool readVec2(void* dst) /* RECON: unverified */ { return read(dst, 8) == 8; }
     
    bool readVec4(void* dst) /* RECON: unverified */ { return read(dst, 16) == 16; }
     
     
     

     
    bool writeU32(unsigned int value) /* RECON: unverified */ { return write(&value, 4) == 4; }
     
    bool writeI32(int value) /* RECON: unverified */ { return write(&value, 4) == 4; }
     
    bool writeF32(float value) /* RECON: unverified */ { return write(&value, 4) == 4; }
     
    bool writeString(const std::string& text)
    /* RECON: unverified */ {
        const unsigned int length = static_cast<unsigned int>(text.size());
        return write(text.c_str(), length) == length;
    }
     
     
    bool writeVec2(const void* src) /* RECON: unverified */ { return write(src, 8) != 0; }
     
     
     
     
     
     
     
     
    bool writeU16(unsigned short value) /* RECON: unverified */ { return write(&value, 2) == 2; }
     
    bool writeI16(short value) /* RECON: unverified */ { return write(&value, 2) == 2; }
     
    bool writeChar(char value) /* RECON: unverified */ { return write(&value, 1) == 1; }
     
    bool writeF64(double value) /* RECON: unverified */ { return write(&value, 8) == 8; }
     
     
    bool writeWideString(const std::u16string& text)
    /* RECON: unverified */ {
        const unsigned int bytes = static_cast<unsigned int>(text.size()) * 2u;
        return write(text.c_str(), bytes) == bytes;
    }
     
    bool isOpen() const /* RECON: unverified */ { return m_stream != 0; }
     
     
    bool writeByte(unsigned char value) /* RECON: unverified */ { return write(&value, 1) == 1; }
     
    bool writeVec3(const void* src) /* RECON: unverified */ { return write(src, 12) != 0; }
     
    bool writeVec4(const void* src) /* RECON: unverified */ { return write(src, 16) != 0; }
     
    unsigned int write(const void* src, unsigned int n) /* RECON: unverified */ { return m_stream->write(src, n); }
     
    unsigned int write(std::ostringstream& stream);
    unsigned int read(void* dst, unsigned int n);               
     
    bool readLine(std::string& out, char delimiter);
    int  tell();                                                
    void seek(int origin, int offset);                          

    ::renddx9abi::HostStream* m_stream;
};

 
 
 
 
 
class TerrainDetailTextureBase
{
public:
    virtual ~TerrainDetailTextureBase() /* RECON: unverified */ {}                            
    virtual void          setName(std::string name) = 0;              
    virtual std::string  getName() = 0;                               
    virtual void          setColorTextureName(std::string name) = 0;  
    virtual std::string  getColorTextureName() = 0;                   
    virtual void          setEditableInt68(int value) = 0;             
    virtual int           getEditableInt68() = 0;                      
    virtual void          setMaterialId(unsigned char id) = 0;         
    virtual unsigned char getMaterialId() = 0;                         
    virtual void          setPlaneMap(unsigned char planeMap) = 0;     
    virtual unsigned char getPlaneMap() = 0;                           
    virtual void          setTopTiling(float tiling) = 0;              
    virtual float         getTopTiling() = 0;                          
    virtual void          setSideTiling(Vec2 tiling) = 0;              
    virtual Vec2          getSideTiling() = 0;                         
    virtual void          setYOffset(float offset) = 0;                
    virtual float         getYOffset() = 0;                            
    virtual void          setColorTextureTiling(Vec2 tiling) = 0;      
    virtual Vec2          getColorTextureTiling() = 0;                 
    virtual void          setLowDetailType(int type) = 0;              
    virtual int           getLowDetailType() = 0;                      
    virtual void          setEnvMap(bool envMap) = 0;                  
    virtual bool          getEnvMap() = 0;                             
};

class TerrainDetailTexture : public TerrainDetailTextureBase
{
public:
     
     
     
    TerrainDetailTexture();
    virtual ~TerrainDetailTexture();                                   
    virtual void          setName(std::string name);                  
    virtual std::string  getName();                                   
    virtual void          setColorTextureName(std::string name);      
    virtual std::string  getColorTextureName();                       
    virtual void          setEditableInt68(int value);                 
    virtual int           getEditableInt68();                          
    virtual void          setMaterialId(unsigned char id);             
    virtual unsigned char getMaterialId();                             
    virtual void          setPlaneMap(unsigned char planeMap);         
    virtual unsigned char getPlaneMap();                               
    virtual void          setTopTiling(float tiling);                  
    virtual float         getTopTiling();                              
    virtual void          setSideTiling(Vec2 tiling);                  
    virtual Vec2          getSideTiling();                             
    virtual void          setYOffset(float offset);                    
    virtual float         getYOffset();                                
    virtual void          setColorTextureTiling(Vec2 tiling);          
    virtual Vec2          getColorTextureTiling();                     
    virtual void          setLowDetailType(int type);                  
    virtual int           getLowDetailType();                          
    virtual void          setEnvMap(bool envMap);                      
    virtual bool          getEnvMap();                                 

    void*         texture;             
    void*         normalTexture;       
    void*         sideTexture;         
    void*         sideNormalTexture;   
    unsigned char materialId;          
    unsigned char planeMap;            
    unsigned char pad16[2];
    float         topTiling;           
    Vec2          sideTiling;          
    float         yOffset;             
    unsigned char envMap;              
    unsigned char pad29[3];
};

 
 
struct TerrainEnvMapRecord
{
    int           unresolved00;        
    int           unresolved04;        
    int           unresolved08;        
    unsigned char isDefaultEnvMap;     
    unsigned char pad0D[3];
    void*         texture;             
};


 
 
 
 
struct TerrainWaterRecord
{
    TerrainWaterRecord();                                    
    void getColorBytes(float* out) const;                    
    void setColorBytes(float r, float g, float b);           

    float color[3];             
    float transparency;         
    float reflectivity;         
    float transparencyUnder;    
    float reflectivityUnder;    
};


 
 

struct TerrainWaterFrameList
{
    TerrainWaterFrameList();               

    dx9rend::EngineTexture* frames[16];    
    int                     frameCount;    
                                           
    float                   phase;         
                                           
                                           

     
     
    bool load(std::string path);
    dx9rend::EngineTexture* currentFrame() const;    
    dx9rend::EngineTexture* nextFrame() const;       
    float                   frameBlend() const;      
    void destroy();                        
};


 

class Terrain : public IBase, public dx9rend::DeviceLostResetListener, public dx9rend::RenderPathListener
{
public:
    Terrain();
     
     
     
    ~Terrain();

     
    virtual void  addRef();                                           
    virtual int   getRef();                                           
    virtual int   release();                                          
    virtual void* queryInterface(unsigned int iid) const;             

     
    virtual unsigned int getReflectionTypeId();                       
    virtual void  init();                                             
    virtual void  load(const std::string& path);                     
    virtual void  slot07_noop();                                      
    virtual void  setRenderStyle(int style);                          
    virtual int   getRenderStyle();                                   
    virtual void  update();                                           
    virtual void  slot11_noop();                                      
    virtual int   getPatchCount();                                    
    virtual int   getPatchSize();                                     
    virtual const Vec3* getPrimaryWorldScale();                       
     
     
     
     
     
     
    virtual float getPatchField9C(int index);                         
    virtual float getPatchField98(int index);                         
    virtual void* getPatchColormap(int index);                        
    virtual void* getPatchLightmap(int index);                        
    virtual bool  getPatchHasNoDetail(int index);                     
    virtual void  setFarSideTiling(float x, float y);                 
    virtual Vec2* getFarSideTiling(Vec2* out);                        
    virtual void  setFarTopTilingHi(float v);                         
    virtual float getFarTopTilingHi();                                
    virtual void  setFarTopTilingLow(float v);                        
    virtual float getFarTopTilingLow();                               
    virtual void  setFarYOffset(float v);                             
    virtual float getFarYOffset();                                    
    virtual void  setSunColor(float r, float g, float b);             
    virtual Vec3* getSunColor(Vec3* out);                             
    virtual Vec3* getSunColorRaw(Vec3* out);                          
    virtual void  setGIColor(float r, float g, float b);              
    virtual Vec3* getGIColorTimes2(Vec3* out);                        
    virtual Vec3* getGIColorRaw(Vec3* out);                           
    virtual Vec2* getWaterScroll(Vec2* out);                          
    virtual void  setWaterScroll(float x, float y);                   
    virtual float getWaterAnimSpeed();                                
    virtual void  setWaterAnimSpeed(float v);                         
    virtual std::string getWaterNormalMap();                         
    virtual void  setWaterNormalMap(std::string name);               
    virtual Vec4* getWaterSpecularColor(Vec4* out);                   
    virtual void  setWaterSpecularColor(float r, float g, float b, float a);  
    virtual float getWaterSpecularPower();                            
    virtual void  setWaterSpecularPower(float v);                     
    virtual void* deletingDestructor(int flags);                      
    virtual void  drawDepthComplexity(int);                           
    virtual void  renderWorldPassBegin();                             
    virtual void  renderWorldPassEnd();                               
     
     
    virtual void  drawTechniquePass(Frustum* frustum, int pass, int preserveColorMask);  
    virtual void  slot49_noop(int);                                   
    virtual const Vec3* getSecondaryWorldScale();                     
    virtual void  buildSurroundingGeometry();                         
    virtual void  buildLegacyBaseGridVertexTable();                   
    virtual void  setupWater();                                       
    virtual void  drawWater();                                        
     
     
     
    virtual void  releaseWater();
    virtual void  updateWaterConstants();                             

     
    virtual void onDeviceLost();                                      
    virtual void onDeviceReset();                                     
    virtual void onDeviceDestroy();                                   

     
    virtual void onRenderPathActivated(int path);                     
    virtual void onRenderPathDeactivated();                           
    virtual void onRenderPathChanged(int path);                       
    virtual void onRenderPathNotification(int path);                  
    virtual int  getCurrentRenderPath() const;                        
    virtual std::string getRenderPathListenerName() const;           

     
    void  loadLowDetailTexture();
    void  loadDetailTextures(TerrainRawReader& reader);
    void  loadLodTablesAndBaseGrid(TerrainRawReader& reader);
    void  loadPatches(TerrainRawReader& reader);
    void  loadSurroundingPatches(TerrainRawReader& reader);
     
    void  generateSurroundingGrid(int x0, int z0, int x1, int z1, int stepX, int stepZ,
                                  std::vector<int>& indices,
                                  std::vector<TerrainSurroundingVertex>& vertices);
     
    void  uploadSurroundingVertices(void* vertexBuffer,
                                    const std::vector<TerrainSurroundingVertex>& vertices);
    void  uploadSurroundingIndices(void* indexBuffer, const std::vector<int>& indices);
     
     
    void  freeLodTableTree(unsigned char* table);
     
    void  buildLodTableTree(unsigned char* table, int row, int depth);
     
     
    void  geometryStreamTick(const Frustum* scanFrustum);

     
     
     
     
    void  createLodIndexBuffer();
     
     
     
     
    void  createLodIndices(unsigned short*& cursor, int lod, int x, int z, int depth);
     
     
     
    void  optimizeLodIndices(std::vector<unsigned short>& indices);

     
    void  applyFrameConstants();                                      
    void  setMorphConstants(int lod);                                 
    void  lockDynamicIndexBuffer();                                   
     
    void  unlockDynamicIndexBuffer();                                 
    void  setFlag364(unsigned char value);                            
    void  setUnresolved464(int value);                                
    void  reportObsolete();                                           
    void  allocateIndexBuffer();                                      
    void  setIndexBufferCount(unsigned int count);                    
     
     
    LightShadowRecord* findOwnedShadowRecord();
    Vec3* getWaterColor255(Vec3* out);                                
    void  setWaterColor255(Vec3 colour);                              
    void  setWaterTransparencyBelow(float value);                     
    void  setWaterReflectivityBelow(float value);                     
     
     
    void  setDetailPlaneMap(int index, unsigned char value);          
    void  setDetailSideTiling(int index, Vec2 tiling);                
    void  setDetailTopTiling(int index, float tiling);                
    void  setDetailYOffset(int index, float offset);                  
    void  setDetailEnvMap(int index, bool envMap);                    
     
    void  setFlag3B8(unsigned char value);                            
    void  setFlag2AD(unsigned char value);                            
    void  setFlag2AC(unsigned char value);                            
    void  setLowQuality(unsigned char value);                         
    void  drawMain();                                                 
    void  drawDetailPass();                                           
    void  drawMaskLights();                                           
    void  reloadForLowQuality();                                      
    void  drawFinal();                                                
    void  drawSurrounding();                                          
    void  drawWaterRa(float seaLevel);                                
    void  drawWaterGrid(float seaLevel);                              
    void  drawWaterCell(float x0, float z0, float x1, float z1, void* lightmap);
    dx9rend::Ra::RaShader* pickWaterTechnique(const float* box, const float* cameraPosition);
    void  setWaterRecordConstants();                                  
     
     
    Vec3  getWaterColor() const;                                      
    void  setWaterColor(Vec3 colour);                                 
     
     
    float getWaterTransparency() const;                               
    float getWaterReflectivity() const;                               
    void  setWaterTransparency(float value);                          
    void  setWaterReflectivity(float value);                          
     
     
    Vec3* getAmbientColor(Vec3* out) const;                           
    void  setAmbientColor(float r, float g, float b);                 
     
    void  setGIColorHigh(const Vec3& colour);                         
    void  setGIColorLow(const Vec3& colour);                          

     
    int            m_renderPath;             
    int            m_refCount;               
    Vec3           m_primaryWorldScale;      
    Vec3           m_secondaryWorldScale;    
    int            m_fileWord2C;             
     
     
     
     
     
    float          m_maxHeight;              
    float          m_minHeight;              
    int            m_patchSize;              
    unsigned char  m_subdividePatches;       
    unsigned char  m_pad3D[3];
    int            m_patchCount;             
     
    int            m_patchDetailmapSize;     
    int            m_patchColormapSize;      
    int            m_lowDetailmapSize;       
    int            m_surroundingTextureSize; 
    std::string   m_colormapBaseName;       
    std::string   m_lightmapBaseName;       
    std::string   m_detailmapBaseName;      
    std::string   m_lowDetailmapBaseName;   
    Vec3           m_terrainWaterColor;      
    void*          m_baseGridVertexBuffer;   
     
     
     
    void*          m_legacyBaseGridTable;    
    void*          m_lodIndexBuffer;         
    unsigned int   m_lodIndexCount;          
     
     
    void*          m_sideVertexBuffer;       
    void*          m_cornerVertexBuffer;     
    void*          m_sideIndexBuffer;        
    void*          m_cornerIndexBuffer;      
    void*          m_sideVertexBuffer2;      
    unsigned int   m_sideIndexCount;         
    unsigned int   m_cornerIndexCount;       
    unsigned int   m_sideVertexCount;        
    unsigned int   m_cornerVertexCount;      
     
    int            m_lodRangeStart[3];          
    int            m_lodRangeIndexCount[3];     
    int            m_lodRangeTriangleCount[3];  
    unsigned char  m_gap128[0x1A8 - 0x128];  
    int            m_primitiveType;          
    unsigned char* m_lodTables;              
    void*          m_effect;                 
     
    void*          m_hScaleBaseUV;           
    void*          m_hScaleTransXZ;          
    void*          m_hScaleTransY;           
    void*          m_hStScaleTransY;         
    void*          m_hTexScale;              
    void*          m_hYPlaneTexScaleAndFarTile;  
    void*          m_hStTexScale;            
    void*          m_hMatViewProj;           
    void*          m_hMatView;               
    void*          m_hTexLayer[7];           
    void*          m_hShadowMap;             
    void*          m_hMultipleShadowMap;     
    void*          m_hComponentSelector;     
    void*          m_hTexProjOffset;         
    void*          m_hTexProjScale;          
    void*          m_hCameraPos;             
    void*          m_hSunColor;              
    void*          m_hGIColor;               
    void*          m_hAmbientColor;          
    void*          m_hSinglePointColor1X;    
    void*          m_hDynamicPointColor;     
    void*          m_hFogRange;              
    void*          m_unresolved224;          
    void*          m_hFogColor;              
    void*          m_hAmbientIlluminationRange;  
    void*          m_hAmbientIlluminationColor;  
    void*          m_hWaterFogRange;         
    void*          m_hWaterFogColor;         
    void*          m_hMorphDeltaSelector;    
    void*          m_hMorphDeltaAdder;       
    void*          m_hNearFarMorphLimits;    
    void*          m_hFarTexTiling;          
    void*          m_hStFarTexTiling;        
    void*          m_hNearTexTiling;         
    void*          m_hLightViewProj;         
    void*          m_hLightViewProjOrtho;    
    void*          m_hViewportMap;           
    void*          m_hStTransXZ;             
    void*          m_hPointLight;            
    void*          m_hSpotLight;             
    void*          m_hNightTimeMode;         
    void*          m_hNightOccludedSkyIntensity;  
    void*          m_hLightPos1;             
    void*          m_hLightAttSqrInv1;       
    void*          m_unresolved27C;          
    void*          m_hWaterHeight;           
    void*          m_hCameraToWater;         
    void*          m_hTerrainWaterColor;     
    void*          m_hColorLightTex;         
    void*          m_hCausticsMap;           
    void*          m_hCausticsMapFrame0;     
    void*          m_hCausticsMapFrame1;     
    void*          m_hWaterScroll;           
    void*          m_hWaterCycleTime;        
    void*          m_surroundingDeclaration;      
    void*          m_surroundingFullDeclaration;  
     
     
    unsigned char  m_flag2AC;                
    unsigned char  m_flag2AD;                
    unsigned char  m_pad2AE[2];
     
     
     
     
     
     
    TerrainPatchQueue m_map2B0;              
    TerrainPatchQueue m_map2BC;              
    TerrainPatchQueue m_map2C8;              
    void*          m_lowDetailTexture;       
    int            m_unresolved2D8;          
    ::dice::hfe::world::IHeightmapCluster* m_heightmapCluster;    
    float          m_cameraHeightAboveTerrain;  
    Vec3           m_sunColor;               
    Vec3           m_giColor;                
    Vec3           m_ambientColor;           
    Vec3           m_giColorHigh;            
    Vec3           m_giColorLow;             
    int            m_detailTextureCount;     
    Vec2           m_farSideTiling;          
    float          m_farTopTilingLow;        
    float          m_farTopTilingHi;         
    float          m_farYOffset;             
    std::vector<TerrainDetailTexture*> m_detailTextures;    
    int            m_currentPass;            
    ::dice::hfe::world::IHeightmap* m_primaryHeightmap;  
    int            m_heightmapSizeX;         
    int            m_heightmapSizeZ;         
    unsigned char  m_drawMain;               
    unsigned char  m_flag359;                
    unsigned char  m_flag35A;                
    unsigned char  m_flag35B;                
    unsigned char  m_surroundingBuilt;       
    unsigned char  m_flag35D;                
    unsigned char  m_lowQualityB;            
    unsigned char  m_lowQuality;             
    int            m_drawDebugFlags;         
    unsigned char  m_flag364;                
    unsigned char  m_pad365[3];
    void*          m_indexBuffer;            
     
    std::vector<TerrainShadowRange> m_shadowRanges;    
    int            m_unresolved37C;          
    QuadPatch**    m_patches;                
    SurroundingPatch* m_surrounding[8];      
    int            m_renderStyle;            
    unsigned char  m_halfFloatSurrounding;   
    unsigned char  m_pad3A9[3];
    unsigned short m_rawVersion;             
    unsigned short m_rawHasVersion;          
    void*          m_gridDeclaration;        
    void*          m_vertexDeclaration;      
    unsigned char  m_flag3B8;                
    unsigned char  m_pad3B9[3];
    TerrainCuller* m_culler;                 
    int            m_hiddenDetailLayer;      
    unsigned char  m_mergeDrawRanges;        
    unsigned char  m_pad3C5[3];
    float          m_viewProj[16];           
    float          m_cameraPosition[4];      
    unsigned int   m_streamedPatchCount;     
    unsigned char  m_lightingDirty;          
    unsigned char  m_pad41D[3];
    int            m_currentDetailLayer;     
    int            m_currentLod;             
    float          m_morphLimits[6];         
    float          m_unresolved440;          
    int            m_unresolved444;          
     
    std::vector<QuadPatch*> m_shadowPatches;  
    unsigned int   m_indexBufferCount;       
    float          m_shadowGatherThreshold;  
    float          m_shadowExtrusionScale;   
    int            m_unresolved464;          
    unsigned char  m_lodTablesFromFile;      
    unsigned char  m_pad469[3];
    int            m_unresolved46C;          
     
    std::vector<unsigned short> m_lodBlockIndices;   
    unsigned char  m_indexBufferLocked;      
    unsigned char  m_pad481[3];
    void*          m_indexBufferBits;        
    unsigned char  m_flag488;                
    unsigned char  m_flag489;                
    unsigned char  m_compactVertices;        
    unsigned char  m_pad48B;
    int            m_lowDetailTextureMode;   
    dx9rend::Ra::RaStreamDataEditable* m_waterGridGeometry;       
    dx9rend::Ra::RaStreamDataEditable* m_waterGridGeometryTemp;   
    void*          m_materialParameters;     
     
    alignas(dx9rend::Ra::RaObjectParameters)
    unsigned char  m_objectParameters[sizeof(dx9rend::Ra::RaObjectParameters)];
    TerrainEnvMapRecord* m_waterEnvMap;      
    float          m_waterAnimSpeed;         
    Vec2           m_waterScroll;            
    std::string   m_waterVolumeName;        
    int            m_unresolved6EC[4];       
    int            m_unresolved6FC;          
    float          m_unresolved700;          
    int            m_waterQuality;           
    int            m_waterQualityApplied;    
    float          m_waterTechniqueMargin;   
     
     
     
     
    float*         m_waterRecord;            
    dx9rend::Ra::RaShader* m_waterTechnique;             
    dx9rend::Ra::RaShader* m_waterDistantTechnique;      
    dx9rend::Ra::RaShader* m_waterDistantTechnique2;     
    dx9rend::Ra::RaShader* m_waterSurroundingTechnique;  
    TerrainWaterFrameList* m_waterTextureList;  
    unsigned char  m_water3D;                
    unsigned char  m_pad729[3];
    float          m_waterCullHeightOffset;  
    int            m_waterObjectRingCursor;  
    unsigned char* m_waterObjectRing;        
    float          m_waterAlphaHeightMul;    
    float          m_waterAlphaAdd;          
    std::string   m_levelPath;              
    int            m_fileOffsetDetail;       
    int            m_fileOffsetPatches;      
    int            m_unresolved764;          
};

#if defined(_M_IX86)






 
 
 
#if defined(_MSC_VER) && _MSC_VER == 1310

#endif



















#endif

 
 
extern IBase* g_Terrain;
inline Terrain* terrain()
/* RECON: unverified */ {
    return static_cast<Terrain*>(g_Terrain);
}

 
 
 
const Vec3* terrainOriginScratch(const Vec3& in);

 
 
 
void registerTerrainSingleton(const std::string& className);

 
IBase* __fastcall createTerrain(unsigned int iid, IBase* outer);

 
bool registerTerrainConsoleObjects();
bool unregisterTerrainConsoleObjects();

 
 
 
 
unsigned char& terrainWaterQualityLatched();
 
 
 
void terrainReleaseTexture(void* texture);
 
 
IBase* terrainEnvMapManager();

 

 
 
unsigned int& terrainRendererStat(unsigned int byteOffset);
 
 
 
void terrainViewClipPlane(float* out, const float* planes, int index);
 
 
struct LightShadowRecord;
std::vector<LightShadowRecord>& terrainShadowRecords();
unsigned int terrainShadowRecordCount();
 
 
bool terrainFrustumIntersectsBox(const Frustum* frustum, const float* minMax);
 
 
 
const float* terrainSkyLightDirection(world::LightSource* light);
const float* terrainSkyLightColor(world::LightSource* light);

}  
}  
}  

#endif  
