/* RECON: partial */ #line 1 "RendDX9/Texture.h"
 
 

#ifndef BF2_RENDDX9_TEXTURE_H
#define BF2_RENDDX9_TEXTURE_H

#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>

namespace dice {
namespace hfe {
namespace dx9rend {

 
 
 
 
 
static const GUID kIID_VolumeTexture9 = { 0x2518526C, 0xE789, 0x4111, { 0xA7,0xB9,0x47,0xEF,0x32,0x8D,0x13,0xE6 } };
static const GUID kIID_CubeTexture9   = { 0xFFF32F81, 0xD953, 0x473A, { 0x92,0x23,0x93,0xD6,0x52,0xAB,0xA9,0x3F } };
static const GUID kIID_Texture9       = { 0x85C31227, 0x3DE5, 0x4F00, { 0x9B,0x3A,0xF1,0x1A,0xC3,0x8C,0x18,0xB5 } };
static const GUID kIID_BaseTexture9   = { 0x580CA87E, 0x1D3C, 0x4D54, { 0x99,0x1D,0xB7,0xD3,0xE3,0xC2,0x98,0xCE } };

struct EngineTexture
{
    void*                  vptr;           
    int                    refCount;       
    IDirect3DBaseTexture9* baseTexture;    
    unsigned int           fileInfo[7];    
    unsigned int           width;          
    unsigned int           height;         
    unsigned int           depth;          
    unsigned int           mipLevels;      
    unsigned int           format;         
    unsigned int           resourceType;   
    unsigned int           face;           
    int                    lockCount;      
    int                    mipClassIndex;  
    int                    pool;           
    unsigned char          recreateFromStored;  
    unsigned char          byte51;         
    unsigned char          pad52[2];       
    int                    priority;       
    std::string           name;           
    unsigned int           totalBytes;     
    unsigned char          usedSuffixedFile;  
    unsigned char          pad79[3];       
};

 
 
 

 
 
struct TextureLockRecord
{
    unsigned int       width;       
    unsigned int       height;      
    unsigned int       depth;       
    int                bpp;         
    unsigned int       mip;         
    unsigned int       face;        
    void*              pBits;       
    IDirect3DSurface9* staging;     
};

 
#if defined(_M_IX86)

#endif

 
EngineTexture*     textureCtor(void* storage);
void               textureDtor(EngineTexture* tex);
bool               textureAttach(EngineTexture* tex, IDirect3DBaseTexture9* d3d,
                                 const unsigned int desc[7]);
TextureLockRecord* textureLock(EngineTexture* tex, unsigned int mip,
                               unsigned int face);
bool               textureUnlock(EngineTexture* tex, TextureLockRecord* rec);
void               textureSetFileInfo(EngineTexture* tex, const void* info28);
IDirect3DSurface9* textureGetLevelSurface(EngineTexture* tex, unsigned int mip,
                                          unsigned int face);
 
inline const unsigned int* textureDims(const EngineTexture* tex) /* RECON: unverified */ { return &tex->width; }
 
void               textureAddRef(EngineTexture* tex);
void               textureReleaseRef(EngineTexture*& tex);    
int                textureReleaseD3DResource(EngineTexture* tex);   

 
 
 
bool textureManagerReupload(const std::string& name, EngineTexture* texture);

 
int bitsPerPixel(unsigned int d3dFormat);

}  
}  
}  

#endif  
