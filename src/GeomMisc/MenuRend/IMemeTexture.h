#line 1 "GeomMisc/MenuRend/IMemeTexture.h"
 
 
 
#ifndef GEOM_MENUREND_IMEMETEXTURE_H
#define GEOM_MENUREND_IMEMETEXTURE_H
#include "../../Core/BuildConfig.h"
#if !DEDICATED
#include "../../Core/IBase.h"
#include <utility>
#include <vector>
namespace dice { namespace meme { struct Quad; } }
namespace dice { namespace hfe { namespace geom {
class IMemeTexture : public IBase
{
public:
    virtual void setTexture(const char* name, const char* prefix, int flags) = 0;  
     
     
     
     
     
    virtual void createTexture(unsigned int width, unsigned int height,
                               unsigned int unread) = 0;  
    virtual bool drawUV(meme::Quad*, float u0, float v0, float u1, float v1) = 0;  
    virtual bool drawOther(IMemeTexture*, meme::Quad*) = 0;  
    virtual const char* getName() const = 0;        
    virtual void setUserObject(void*) = 0;         
    virtual void* getUserObject() const = 0;       
    virtual float getUvWidthCopy() const = 0;      
    virtual float getUvHeightCopy() const = 0;     
    virtual int getPixelWidth() const = 0;        
    virtual int getPixelHeight() const = 0;       
    virtual int getPageWidth() const = 0;         
    virtual int getPageHeight() const = 0;        
    virtual unsigned char setByte66(unsigned char) = 0;  
    virtual unsigned char getByte66() const = 0;   
    virtual float getUOffset() const = 0;         
    virtual float getVOffset() const = 0;         
    virtual float getUvWidth() const = 0;         
    virtual float getUvHeight() const = 0;        
    virtual void releaseTexture() = 0;           
    virtual void unload() = 0;                   
     
     
    virtual void unsupportedOperation() = 0;     

     
     
    typedef std::pair<float, float> CanvasPoint;
    typedef std::vector<CanvasPoint> CanvasPointList;

    virtual void plotOutline(CanvasPointList points,
                             unsigned char color) = 0;  
    virtual void fillCanvas(unsigned char color) = 0;   
    virtual void plotAndFill(CanvasPointList points,
                             unsigned char color) = 0;  
    virtual void beginShape(unsigned char clearValue) = 0;  
    virtual void applyCanvas(short mode) = 0;                
};
} } }
#endif
#endif
