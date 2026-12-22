#line 1 "Geom/IGeometryTemplate.h"
 
#ifndef BF2_GEOM_IGEOMETRYTEMPLATE_H
#define BF2_GEOM_IGEOMETRYTEMPLATE_H

#include "../Core/IBase.h"
#include "../Math/Vec3.h"

#include <string>

namespace dice { namespace hfe { namespace geom {

 
 

class IGeometryTemplate : public ::dice::hfe::IBase
{
public:
    virtual unsigned int getClassId() const = 0;                                     
    virtual void setName(const std::string& name) = 0;                              
    virtual const std::string& getName() const = 0;                                 
    virtual void setPath(const std::string& path) = 0;                              
    virtual const std::string& getPath() const = 0;                                 
    virtual void* createInstance() = 0;                                              
    virtual bool isLoaded() const = 0;                                               
    virtual bool load() = 0;                                                         
    virtual void setLodDistance(int geom, int lod, float distance) = 0;              
    virtual float getLodDistance(int geom, int lod) = 0;                             
    virtual void setMaterialValue(int geom, int lod, unsigned char material,
                                  float value) = 0;                                  
    virtual float getMaterialValue(int geom, int lod, unsigned char material) = 0;   
    virtual void slot_0x40(int a, int b, int c, int d) = 0;                          
    virtual float slot_0x44(int a, int b, int c) = 0;                                
    virtual void slot_0x48(int a) = 0;                                               
    virtual bool slot_0x4C() = 0;                                                    
    virtual bool isWater() const = 0;                                                
    virtual unsigned int getMemoryUsage(int mask) = 0;                               
    virtual int getPrimitiveCount(int geom, int lod, int material) = 0;              
    virtual int getVertexCount(int geom, int lod, int material) = 0;                 
    virtual void setDoNotGenerateLightmaps(bool value) = 0;                          
    virtual bool getDoNotGenerateLightmaps() const = 0;                              
    virtual void setLightmapOverride(bool value) = 0;                                
    virtual bool getLightmapOverride() const = 0;                                    
    virtual void setLightmapSize(int a, int b, int size) = 0;                        
    virtual int getLightmapSize(int a, int b) = 0;                                   
    virtual void setCompressVertexData(bool value) = 0;                              
    virtual bool getCompressVertexData() const = 0;                                  
    virtual void slot_0x80(int a) = 0;                                               
    virtual bool slot_0x84() = 0;                                                    
    virtual void setMaxTextureRepeat(int value) = 0;                                 
    virtual int getMaxTextureRepeat() const = 0;                                     
    virtual void slot_0x90(int a) = 0;                                               
    virtual bool slot_0x94() = 0;                                                    
    virtual void slot_0x98(int a) = 0;                                               
    virtual bool slot_0x9C() = 0;                                                    
    virtual int getMaterialCount(unsigned int lod) = 0;                              
    virtual int getLodPrimitiveCount(unsigned int lod) = 0;                          
    virtual Vec3* decompressPosition(Vec3* out, const Vec3* in) = 0;                 
     
    virtual void releaseDeviceResources() = 0;                                       
     
};

} } }  

#endif  
