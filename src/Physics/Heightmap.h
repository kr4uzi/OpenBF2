#line 1 "Physics/Heightmap.h"
 
 
 
 

#ifndef PHYSICS_HEIGHTMAP_H      
#define PHYSICS_HEIGHTMAP_H

#include <string>
#include <vector>
#include <cstdint>

#include "../Core/IBase.h"
#include "../Math/Vec3.h"
#include "TerrainContactArithmetic.h"

namespace dice {
namespace hfe {
namespace world {

class IObject;       

 
 
class IHeightmap : public IBase
{
public:
     
    virtual ~IHeightmap();                                               

     
    virtual bool  loadHeightData(const std::string& name)          = 0;    
    virtual bool  saveHeightData(const std::string& name) const    = 0;    
    virtual bool  createEmpty(const std::string& name)             = 0;    

     
    virtual bool  getModified() const                              = 0;    
    virtual void  setModified(bool modified)                       = 0;

     
    virtual void  setSize(int x, int z)                            = 0;
    virtual void  getSize(int& x, int& z) const                    = 0;
    virtual void  setPos(int x, int z)                             = 0;    
    virtual void  getPos(int& x, int& z) const                     = 0;
    virtual TerrainContactHeight getLowBoundaryX() const           = 0;
    virtual TerrainContactHeight getHighBoundaryX() const          = 0;
    virtual TerrainContactHeight getLowBoundaryZ() const           = 0;
    virtual TerrainContactHeight getHighBoundaryZ() const          = 0;

     
    virtual void        setBitResolution(int bits)                 = 0;
    virtual int         getBitResolution() const                   = 0;    
    virtual void        setScale(const Vec3& scale)                = 0;
     
    virtual const Vec3& getScale() const                           = 0;

     
    virtual void  setUsePhongNormalInterpolation(bool on)          = 0;
    virtual bool  getUsePhongNormalInterpolation() const           = 0;
    virtual void  setSeaWaterLevel(float level)                    = 0;
     
    virtual float getSeaWaterLevel()                               = 0;

     
     
     
    virtual int   getMaterialScale() const                         = 0;    
    virtual void  setMaterialScale(int scale)                      = 0;
    virtual bool  loadMaterialData(const std::string& name)        = 0;    
    virtual bool  saveMaterialData(const std::string& name) const  = 0;    
     
    virtual unsigned char getMaterialFromGrid(int x, int z) const           = 0;
    virtual unsigned char getMaterialInWorldCoords(float x, float z) const  = 0;
    virtual void  setMaterialInGrid(int x, int z, unsigned char material)   = 0;

     
     
    virtual int   getHeightFromGrid(int x, int z) const                     = 0;
    virtual TerrainContactHeight getHeightInLocalCoords(float x, float z) const = 0;
    virtual TerrainContactHeight getHeightInWorldCoords(float x, float z) const = 0;
    virtual TerrainContactHeight getHeightInLocalCoords(const Vec3& p) const = 0;
    virtual TerrainContactHeight getHeightInWorldCoords(const Vec3& p) const = 0;

     
    virtual void  getNormalInLocalCoords(float x, float z, Vec3& normal) const     = 0;
    virtual void  getNormalInWorldCoords(float x, float z, Vec3& normal) const     = 0;
    virtual void  getNormalInLocalCoords(const Vec3& p, Vec3& normal) const        = 0;
    virtual void  getNormalInWorldCoords(const Vec3& p, Vec3& normal) const        = 0;

     
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(float x, float z) const = 0;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(const Vec3& p) const = 0;

     
    virtual TerrainContactHeight getHeightAndNormalInLocalCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const   = 0;
    virtual TerrainContactHeight getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const   = 0;
     
     
    virtual void  getTriangleAndNormalAndMaterialInWorldCoords(
                      float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
                      Vec3& v2, unsigned char& material) const                     = 0;
    virtual void  getTriangleAndNormalAndMaterialInLocalCoords(
                      float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
                      Vec3& v2, unsigned char& material) const                     = 0;
    virtual void  getSquareInWorldCoords(float x, float z, Vec3* corners,
                                         bool& flipped) const                      = 0;

     
    virtual bool  intersectRayInLocalCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material, bool twoSided) = 0;
    virtual bool  intersectRayInWorldCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material, bool twoSided) = 0;

     
    virtual void  getMinMaxHeightInLocalCoords(float x0, float z0, float x1, float z1,
                                               float& minY, float& maxY)           = 0;
    virtual void  getMinMaxHeightInWorldCoords(float x0, float z0, float x1, float z1,
                                               float& minY, float& maxY)           = 0;

     
    virtual float getWaterLevelInLocalCoords(float x, float z) const               = 0;
    virtual float getWaterLevelInWorldCoords(float x, float z) const               = 0;
    virtual float getWaterLevelInLocalCoords(const Vec3& p) const                  = 0;
    virtual float getWaterLevelInWorldCoords(const Vec3& p) const                  = 0;

     
    virtual void  compileWaterMeshesIntoHeightmap(std::vector<IObject*>& waterObjects) = 0;

     
    virtual bool  getUsingValidMaterials() const                   = 0;    
    virtual void  replaceNonMappedMaterials(int material)          = 0;    
};

 
 
 
class Heightmap : public IHeightmap
{
public:
    Heightmap();                                      
    virtual ~Heightmap();                             

    static IBase* create(unsigned int iid, IBase* outer);    

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

     
    virtual bool  loadHeightData(const std::string& name);    
    virtual bool  saveHeightData(const std::string& name) const;    
    virtual bool  createEmpty(const std::string& name);       

    virtual bool  getModified() const;                
    virtual void  setModified(bool modified);         

     
    virtual void  setSize(int x, int z);              
    virtual void  getSize(int& x, int& z) const;
    virtual void  setPos(int x, int z);               
    virtual void  getPos(int& x, int& z) const;
    virtual TerrainContactHeight getLowBoundaryX() const;
    virtual TerrainContactHeight getHighBoundaryX() const;
    virtual TerrainContactHeight getLowBoundaryZ() const;
    virtual TerrainContactHeight getHighBoundaryZ() const;

    virtual void  setBitResolution(int bits);         
    virtual int   getBitResolution() const;
    virtual void  setScale(const Vec3& scale);        
                                                      
    virtual const Vec3& getScale() const;

    virtual void  setUsePhongNormalInterpolation(bool on);    
    virtual bool  getUsePhongNormalInterpolation() const;     
    virtual void  setSeaWaterLevel(float level);      
    virtual float getSeaWaterLevel();                 

     
    virtual int   getMaterialScale() const;           
    virtual void  setMaterialScale(int scale);
    virtual bool  loadMaterialData(const std::string& name);
    virtual bool  saveMaterialData(const std::string& name) const;    
    virtual unsigned char getMaterialFromGrid(int x, int z) const;           
    virtual unsigned char getMaterialInWorldCoords(float x, float z) const;  
    virtual void  setMaterialInGrid(int x, int z, unsigned char material);   

     
    virtual int   getHeightFromGrid(int x, int z) const;      
    virtual TerrainContactHeight getHeightInLocalCoords(float x, float z) const;
    virtual TerrainContactHeight getHeightInWorldCoords(float x, float z) const;
    virtual TerrainContactHeight getHeightInLocalCoords(const Vec3& p) const;
    virtual TerrainContactHeight getHeightInWorldCoords(const Vec3& p) const;

    virtual void  getNormalInLocalCoords(float x, float z, Vec3& normal) const;    
    virtual void  getNormalInWorldCoords(float x, float z, Vec3& normal) const;    
    virtual void  getNormalInLocalCoords(const Vec3& p, Vec3& normal) const;       
    virtual void  getNormalInWorldCoords(const Vec3& p, Vec3& normal) const;       

    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(float x, float z) const;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(const Vec3& p) const;

    virtual TerrainContactHeight getHeightAndNormalInLocalCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const;  
    virtual TerrainContactHeight getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const;  
     
    void getPhongInterpolation(float x, float z, Vec3& normal) const;
    virtual void  getTriangleAndNormalAndMaterialInWorldCoords(
                      float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
                      Vec3& v2, unsigned char& material) const;
    virtual void  getTriangleAndNormalAndMaterialInLocalCoords(
                      float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
                      Vec3& v2, unsigned char& material) const;
    virtual void  getSquareInWorldCoords(float x, float z, Vec3* corners,
                                         bool& flipped) const;

    virtual bool  intersectRayInLocalCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material, bool twoSided);
    virtual bool  intersectRayInWorldCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material, bool twoSided);

    virtual void  getMinMaxHeightInLocalCoords(float x0, float z0, float x1, float z1,
                                               float& minY, float& maxY);          
    virtual void  getMinMaxHeightInWorldCoords(float x0, float z0, float x1, float z1,
                                               float& minY, float& maxY);          

     
    virtual float getWaterLevelInLocalCoords(float x, float z) const;    
                                                      
    virtual float getWaterLevelInWorldCoords(float x, float z) const;
    virtual float getWaterLevelInLocalCoords(const Vec3& p) const;
    virtual float getWaterLevelInWorldCoords(const Vec3& p) const;
    virtual void  compileWaterMeshesIntoHeightmap(std::vector<IObject*>& waterObjects);
     

    virtual bool  getUsingValidMaterials() const;
    virtual void  replaceNonMappedMaterials(int material);

     
    void createQuadTree(int size); // [CHOSEN, not recovered] void inferred from missing result setup
                                                      
    float getWaterLevelFromGrid(int x, int z) const;  
     
     
     
    void createWaterQuadTree(); // [CHOSEN, not recovered] void inferred from missing result setup
                                                      
    bool intersectRay(int level, int cellX, int cellZ,
                      float fromX, float fromY, float fromZ,
                      float toX, float toY, float toZ, bool twoSided);
    bool splitVerticalRay(float fromX, float fromY, float fromZ, float splitZ,
                          float& outX, float& outY, float& outZ) const;
    bool splitHorizontalRay(float fromX, float fromY, float fromZ, float splitX,
                            float& outX, float& outY, float& outZ) const;
    void internalPhongGetNormal(int x, int z, Vec3& normal) const;
    void getSquareInLocalCoords(float x, float z, Vec3* corners,
                                bool& flipped) const;

protected:
     
     
    friend class HeightmapClusterEditable;

     
      int   m_refCount;                      
      std::string m_name;                    
      void* m_heightData;                    
      int   m_posX;                          
      int   m_posZ;
      int   m_sizeX;
      int   m_sizeZ;
      int   m_bitResolution;                 
      int   m_halfSizeX;                     
      int   m_halfSizeZ;
      Vec3  m_scale;                         
      Vec3  m_invScale;                      
      bool  m_usePhongNormalInterpolation;   
      float m_seaWaterLevel;                 
      int   m_quadTreeLevels;                
      unsigned char** m_quadTree;            
      int   _unresolved54[7];                
      Vec3  m_rayHitPoint;                   
      Vec3  m_rayHitNormal;
      Vec3  m_rayWaterHitPoint;              
      Vec3  m_rayWaterHitNormal;
      float m_rayHitFraction;                
                                                      
      float m_rayDzOverDx;
      float m_rayDxOverDz;
      float m_rayDyOverDx;
      float m_rayDyOverDz;
      bool  m_rayZeroDeltaX;
      bool  m_rayZeroDeltaZ;
      int   m_materialScale;                 
      unsigned char* m_materialData;         
      unsigned char** m_waterQuadTree;       
                                                      
                                                      
                                                      
      float* m_waterData;                    
                                                      
      int   m_rayHitKind;                    
};

}  
}  
}  

#endif  
