/* RECON: partial */ #line 1 "RendDX9/Ra/RaParameterBlocks.h"
 
 
 
 
 

#ifndef BF2_RENDDX9_RA_RAPARAMETERBLOCKS_H
#define BF2_RENDDX9_RA_RAPARAMETERBLOCKS_H

#include <stddef.h>
#include <stdint.h>
#include <vector>

#include "../../Math/Vec3.h"      

namespace dice {
namespace hfe {
namespace dx9rend {
namespace Ra {

 
 
 
 

struct RaParamFloat  { void* vptr; float value; };                         
struct RaParamInt    { void* vptr; int   value; };
struct RaParamRef    { void* vptr; void* value; };
struct RaParamVec3   { void* vptr; float value[3]; };
struct RaParamVec4   { void* vptr; float value[4]; };
struct RaParamPair   { void* vptr; uintptr_t a; unsigned int b; };
struct RaParamMat4   { void* vptr; float value[16]; };
struct RaParamVector { void* vptr; std::vector<unsigned char> value; };

#if defined(_M_IX86)







#endif

 










 
 
 
 
template<class Holder>
inline void raParamVec4SetXyz(Holder& holder, const Vec3& v)
/* RECON: unverified */ {
    const float z = v.z;
    const float y = v.y;
    holder.value[1] = y;
    holder.value[0] = v.x;
    holder.value[2] = z;
}

 
 
 
 
template<class Holder>
inline void raParamVec4Set(Holder& holder, const Vec4& v)
/* RECON: unverified */ {
    const float w = v.w;
    const float z = v.z;
    const float y = v.y;
    holder.value[1] = y;
    holder.value[0] = v.x;
    holder.value[2] = z;
    holder.value[3] = w;
}


 
 
 
 
 
struct RaLightingParameters
{
    RaLightingParameters();
    ~RaLightingParameters();

    void*        vptr;                  
    const void*  registry;              
    RaParamVec4  unnamed008;            
    RaParamRef   terrainLightMap;       
    RaParamRef   lightMap;              
    RaParamVec4  lightMapOffset;        
    RaParamPair  matBones;              
    RaParamVec4  overGrowthAmbient;     
    RaParamMat4  shadowViewProj;        
    RaParamVector shadowViewProjArray;  
    RaParamVector clampViewProjArray;   
    RaParamVector shadowPosArray;       
    RaParamVector shadowSizeArray;      
    RaParamInt   shadowCount;           
     
    std::vector<unsigned char> tail0FC;
    unsigned int tail10C;               

private:
    RaLightingParameters(const RaLightingParameters&);
    RaLightingParameters& operator=(const RaLightingParameters&);
};

 
 
inline void raAssignParamBytes(std::vector<unsigned char>& destination,
                               const std::vector<unsigned char>& source)
/* RECON: unverified */ {
    if (&destination == &source)
        return;
    if (source.empty())
        std::vector<unsigned char>().swap(destination);
    else
        destination.assign(source.begin(), source.end());
}

 
 
 
 
 
 
 
 
struct RaObjectParameters
{
    RaObjectParameters();
    ~RaObjectParameters();

    void*        vptr;                  
    const void*  registry;              
    RaParamMat4  world;                 
    RaParamMat4  viewProjection;        
    RaParamMat4  worldViewProjection;   
    RaParamMat4  shadowProjMat;         
    RaParamMat4  shadowOccProjMat;      
    RaParamMat4  shadowTrapMat;         
    RaParamPair  geomBones;             
    RaParamFloat transparency;          
    RaParamVec4  objectSpaceCamPos;     
    RaParamFloat windSpeed;             
    RaParamVec3  windDir;               
    RaParamVector userData;             
    RaParamFloat heightOverTerrain;     
    RaParamVec4  hemiMapSkyColor;       
    RaParamVec3  objectSpaceWorldUp;    
     
     
     
    unsigned int tail220;               

private:
    RaObjectParameters(const RaObjectParameters&);
    RaObjectParameters& operator=(const RaObjectParameters&);
};

 
 
struct RaLightArrayParameters
{
    void*       vptr;         
    const void* registry;     
    RaParamRef  lights;       
    void*       lights1xVptr; 
    void*       lights1xSelf; 
    void*       lights1xFn;   
};

#if defined(_M_IX86)


#endif

}  
}  
}  
}  

#endif  
