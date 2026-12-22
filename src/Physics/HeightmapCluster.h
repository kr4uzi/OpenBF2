/* RECON: partial */ #line 1 "Physics/HeightmapCluster.h"
 
 
 
 

#ifndef PHYSICS_HEIGHTMAPCLUSTER_H      
#define PHYSICS_HEIGHTMAPCLUSTER_H

#include <string>

#include "../Core/IBase.h"
#include "../Game/IEventListener.h"
#include "../Math/Vec3.h"
#include "Heightmap.h"                  

namespace dice {
namespace hfe {
namespace world {

 
class IHeightmapCluster : public IBase
{
public:
     
     
    virtual ~IHeightmapCluster() /* RECON: unverified */ {}

     
    virtual void  init()                                            = 0;
    virtual void  cleanup()                                         = 0;
    virtual void  reset()                                           = 0;

     
    virtual void  setClusterSize(int size)                          = 0;
    virtual int   getClusterSize() const                            = 0;
     
     
    virtual void  setHeightmapSize(int size)                        = 0;
    virtual int   getHeightmapSize() const                          = 0;
    virtual int   getWorldSize() const                              = 0;

     
    virtual void        addHeightmap(const std::string& name, int sectorX, int sectorZ) = 0;
    virtual void        setActiveHeightmap(IHeightmap* heightmap)   = 0;
    virtual IHeightmap* getActiveHeightmap() const                  = 0;
    virtual IHeightmap* getPrimaryHeightmap() const                 = 0;
    virtual IHeightmap* getHeightmapInSector(int sectorX, int sectorZ) const = 0;
    virtual bool        getSectorOfHeightmap(const IHeightmap* heightmap,
                                             int& sectorX, int& sectorZ) const = 0;
    virtual IHeightmap* getHeightmapInWorldCoords(float x, float z) const    = 0;
    virtual void        getSectorOfWorldCoords(float x, float z,
                                               int* sectorX, int* sectorZ) const = 0;

     
    virtual const Vec3& getPrimaryScale() const                     = 0;
    virtual const Vec3& getSecondaryScale() const                   = 0;

     
    virtual void  setSeaWaterLevel(float level)                     = 0;
    virtual float getSeaWaterLevel()                                = 0;    

     
    virtual int   getHeightFromGrid(int x, int z) const             = 0;    
    virtual TerrainContactHeight getHeightInWorldCoords(float x, float z) const = 0;
    virtual TerrainContactHeight getHeightInWorldCoords(const Vec3& p) const = 0;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(float x, float z) const = 0;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(const Vec3& p) const = 0;
    virtual void  getNormalInWorldCoords(float x, float z, Vec3& normal) const = 0;
    virtual void  getNormalInWorldCoords(const Vec3& p, Vec3& normal) const    = 0;
    virtual TerrainContactHeight getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const = 0;
    virtual bool  getTriangleAndNormalAndMaterialInWorldCoords(
                      float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
                      Vec3& v2, unsigned char& material) const       = 0;
    virtual bool  getSquareInWorldCoords(float x, float z, Vec3* corners,
                                         bool& flipped) const        = 0;
    virtual bool  intersectRayInWorldCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material, bool twoSided) const = 0;
    virtual unsigned char getMaterialInWorldCoords(float x, float z) const = 0;
    virtual float getWaterLevelInWorldCoords(float x, float z) const = 0;
    virtual float getWaterLevelInWorldCoords(const Vec3& p) const    = 0;
    virtual bool  isInsideHeightmapCluster(float x, float z) const   = 0;

     
    virtual void  intersectCameraRay()                               = 0;
    virtual void  compileWaterMeshesIntoHeightmap()                  = 0;
    virtual void  setUsePhongNormalInterpolation(bool on)            = 0;
    virtual bool  getUsePhongNormalInterpolation() const             = 0;
};

 
 
 
class HeightmapCluster : public IHeightmapCluster, public IEventListener
{
public:
    HeightmapCluster();
    virtual ~HeightmapCluster();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;             

     
    virtual void  init();
    virtual void  cleanup();
    virtual void  reset();
    virtual void  setClusterSize(int size);
    virtual int   getClusterSize() const;
    virtual void  setHeightmapSize(int size);
    virtual int   getHeightmapSize() const;
    virtual int   getWorldSize() const;
    virtual void        addHeightmap(const std::string& name, int sectorX, int sectorZ);
    virtual void        setActiveHeightmap(IHeightmap* heightmap);
    virtual IHeightmap* getActiveHeightmap() const;
    virtual IHeightmap* getPrimaryHeightmap() const;
    virtual IHeightmap* getHeightmapInSector(int sectorX, int sectorZ) const;
    virtual bool        getSectorOfHeightmap(const IHeightmap* heightmap,
                                             int& sectorX, int& sectorZ) const;
    virtual IHeightmap* getHeightmapInWorldCoords(float x, float z) const;
    virtual void        getSectorOfWorldCoords(float x, float z, int* sectorX, int* sectorZ) const;
    virtual const Vec3& getPrimaryScale() const;
    virtual const Vec3& getSecondaryScale() const;
    virtual void  setSeaWaterLevel(float level);
    virtual float getSeaWaterLevel();
    virtual int   getHeightFromGrid(int x, int z) const;
    virtual TerrainContactHeight getHeightInWorldCoords(float x, float z) const;
    virtual TerrainContactHeight getHeightInWorldCoords(const Vec3& p) const;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(float x, float z) const;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(const Vec3& p) const;
    virtual void  getNormalInWorldCoords(float x, float z, Vec3& normal) const;
    virtual void  getNormalInWorldCoords(const Vec3& p, Vec3& normal) const;
    virtual TerrainContactHeight getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const;
    virtual bool  getTriangleAndNormalAndMaterialInWorldCoords(
                      float x, float z, Vec3& normal, Vec3& v0, Vec3& v1,
                      Vec3& v2, unsigned char& material) const;
    virtual bool  getSquareInWorldCoords(float x, float z, Vec3* corners, bool& flipped) const;
    virtual bool  intersectRayInWorldCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material, bool twoSided) const;
    virtual unsigned char getMaterialInWorldCoords(float x, float z) const;
    virtual float getWaterLevelInWorldCoords(float x, float z) const;
    virtual float getWaterLevelInWorldCoords(const Vec3& p) const;
    virtual bool  isInsideHeightmapCluster(float x, float z) const;
    virtual void  intersectCameraRay();
    virtual void  compileWaterMeshesIntoHeightmap();
    virtual void  setUsePhongNormalInterpolation(bool on);
    virtual bool  getUsePhongNormalInterpolation() const;

     
    virtual void  handleEvent(EventCategory category, unsigned int id,
                              EventNode* node, void* userData);

     
    int  getGridIndex(int sectorX, int sectorZ) const;
    bool isSectorValid(int sectorX, int sectorZ) const;
     
     
    float* clipRay(const Vec3& from, Vec3& to, float plane, int axis) const;

     
     
    static IBase* create(unsigned int iid, IBase* outer);

protected:
     
     
     
      volatile int          m_refCount;
      IHeightmap*  m_activeHeightmap;
      IHeightmap*  m_primaryHeightmap;
      int          m_clusterSize;
      IHeightmap** m_heightmaps;
      float        m_heightmapSize;
      bool         m_usePhongNormalInterpolation;    
};

}  
}  
}  

#endif  
