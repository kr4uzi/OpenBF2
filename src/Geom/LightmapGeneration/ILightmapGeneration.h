#line 1 "Geom/LightmapGeneration/ILightmapGeneration.h"
 
 
 
 
 
 
 
 
 
 

#ifndef BF2_GEOM_LIGHTMAPGENERATION_ILIGHTMAPGENERATION_H
#define BF2_GEOM_LIGHTMAPGENERATION_ILIGHTMAPGENERATION_H

#include "../../Core/IBase.h"

#if defined(BF2_IMAGE_RENDDX9)
#include "../../../RendDX9Abi/PluginAbi.h"     
#else
#include <string>
#endif

namespace dice {
namespace hfe {
namespace geom {

#if defined(BF2_IMAGE_RENDDX9)
typedef ::renddx9abi::HostString LightmapGenerationString;
#else
typedef std::string LightmapGenerationString;
#endif

 
struct LightmapGenerationProgress
{
    float                    percentDone;    
    LightmapGenerationString status;         
};

 
 
typedef bool (__fastcall* LightmapProgressCallback)(LightmapGenerationProgress* progress,
                                                    void* user);

class ILightmapGeneration : public IBase
{
public:
     
    virtual bool traceAllObjects() = 0;                                                   
     
    virtual bool traceActiveObject() = 0;                                                 
     
    virtual bool traceObject(const LightmapGenerationString& name) = 0;                   
     
     
    virtual bool traceTerrain(int patch) = 0;                                             
     
    virtual void setProgressCallback(LightmapProgressCallback callback, void* user) = 0;  

};

}  
}  
}  

#endif  
