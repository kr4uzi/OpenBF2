/* RECON: partial */ #line 1 "Physics/HeightmapClusterEditable.h"
 
 
 
 
 

#ifndef PHYSICS_HEIGHTMAPCLUSTEREDITABLE_H
#define PHYSICS_HEIGHTMAPCLUSTEREDITABLE_H

#include <string>

#include "../Core/IBase.h"
#include "../Math/Vec3.h"
#include "HeightmapCluster.h"

namespace dice {
namespace hfe {
namespace world {

class IHeightmap;

 
 
 
 
class IHeightmapClusterEditable : public IBase
{
public:
    virtual ~IHeightmapClusterEditable() /* RECON: different 33:18898 33:50227 */ {}

    virtual bool  save(const std::string& path)                                    = 0;
    virtual void  disable(bool disabled)                                           = 0;
    virtual bool  isDisabled()                                                     = 0;
    virtual void  setSimulateWater(bool simulate)                                  = 0;
    virtual bool  getSimulateWater()                                               = 0;
    virtual void  setSimulatedWaterDepth(float depth)                              = 0;
    virtual float getSimulatedWaterDepth()                                         = 0;
    virtual TerrainContactHeight getHeightInWorldCoords(float x, float z) const = 0;
    virtual void  setHeightInWorldCoords(float x, float z, float height)           = 0;
    virtual void  addHeightInWorldCoords(float x, float z, float delta)            = 0;
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(float x, float z) const = 0;
    virtual void  setWorldScaledHeightInWorldCoords(float x, float z, float height, int flags) = 0;
    virtual void  addWorldScaledHeightInWorldCoords(float x, float z, float delta, int flags)  = 0;
    virtual bool  importSurroundingRawHeightMap(std::string fileName)              = 0;
    virtual void  modifyHeight(int x, int z, float radius, float strength, int flags)          = 0;
    virtual void  setHeight(int x, int z, float radius, float strength, float height, int flags) = 0;
    virtual void  smooth(int x, int z, float radius, float strength, int flags)                = 0;
    virtual void  random(int x, int z, float radius, float strength, int flags)                = 0;
    virtual void  smoothEdges(int width, float amplitude, float falloff)           = 0;
    virtual void  stitchEdges()                                                    = 0;
};

 
 
 
class HeightmapClusterEditable : public IHeightmapClusterEditable, public HeightmapCluster
{
public:
    HeightmapClusterEditable();
    virtual ~HeightmapClusterEditable();

    static IBase* create(unsigned int iid, IBase* outer);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual bool  save(const std::string& path);
    virtual void  disable(bool disabled);
    virtual bool  isDisabled();
    virtual void  setSimulateWater(bool simulate);
    virtual bool  getSimulateWater();
    virtual void  setSimulatedWaterDepth(float depth);
    virtual float getSimulatedWaterDepth();
    virtual TerrainContactHeight getHeightInWorldCoords(float x, float z) const;
    virtual void  setHeightInWorldCoords(float x, float z, float height);
    virtual void  addHeightInWorldCoords(float x, float z, float delta);
    virtual TerrainContactHeight getWorldScaledHeightInWorldCoords(float x, float z) const;
    virtual void  setWorldScaledHeightInWorldCoords(float x, float z, float height, int flags);

    virtual void  addWorldScaledHeightInWorldCoords(float x, float z, float delta, int flags);

    virtual bool  importSurroundingRawHeightMap(std::string fileName);
    virtual void  modifyHeight(int x, int z, float radius, float strength, int flags);

    virtual void  setHeight(int x, int z, float radius, float strength, float height, int flags);

    virtual void  smooth(int x, int z, float radius, float strength, int flags);
    virtual void  random(int x, int z, float radius, float strength, int flags);
    virtual void  smoothEdges(int width, float amplitude, float falloff);
    virtual void  stitchEdges();

     
    virtual IHeightmap* getHeightmapInSector(int sectorX, int sectorZ) const;
    virtual IHeightmap* getHeightmapInWorldCoords(float x, float z) const;
    virtual TerrainContactHeight getHeightAndNormalInWorldCoords(float x, float z, Vec3& normal,
                                                  unsigned char& material) const;
     
    virtual bool  intersectRayInWorldCoords(const Vec3& from, const Vec3& to, Vec3& hitPoint,
                                            float& hitFraction, Vec3& hitNormal,
                                            unsigned char& material) const;
    virtual float getWaterLevelInWorldCoords(float x, float z) const;
    virtual bool  isInsideHeightmapCluster(float x, float z) const;

     
    using HeightmapCluster::intersectRayInWorldCoords;
    using HeightmapCluster::getHeightInWorldCoords;
    using HeightmapCluster::getWorldScaledHeightInWorldCoords;
    using HeightmapCluster::getWaterLevelInWorldCoords;

     
    int  getUsedGridSize() const;
    void _setHeight(float x, float z, float height);

private:
    bool  m_disabled;
    bool  m_simulateWater;
    float m_simulatedWaterDepth;
};

class IHeightmapEditable;

 
 
 
IHeightmapClusterEditable* getHeightmapClusterEditable();
IHeightmapEditable*        getActiveHeightmapEditable();

}  
}  
}  

#endif  
