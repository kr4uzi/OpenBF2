#line 1 "RendMisc/IRenderView.h"
 
 
 
 
 
 
 
#ifndef RENDMISC_IRENDERVIEW_H
#define RENDMISC_IRENDERVIEW_H

#ifdef BF2_IMAGE_RENDDX9
#include "../../RendDX9Abi/HfeAbi.h"
#else
#include "../Core/IBase.h"
#endif
#include "../Math/Mat4.h"

namespace dice { namespace hfe {
class Frustum;
namespace dx9rend {

class IRenderView : public IBase
{
public:
    virtual void setViewport(float x, float y, float width, float height) = 0;  
    virtual float* getViewport() = 0;                       
    virtual void setAdjustedFov(float radians) = 0;          
    virtual void setFov(float radians) = 0;                  
    virtual float getFov() = 0;                             
    virtual float getReferenceFov() = 0;                    
    virtual float getZoom() = 0;                            
    virtual float getInverseZoom() = 0;                     
    virtual void setNearPlane(float value) = 0;             
    virtual float getNearPlane() = 0;                       
    virtual void setFarPlane(float value) = 0;              
    virtual float getFarPlane() = 0;                        
    virtual void setAspect(float value) = 0;                
    virtual float getAspect() = 0;                          
    virtual void setProjectionMode(unsigned int mode) = 0;  
    virtual unsigned int getProjectionMode() = 0;           
    virtual void setOrthoWidth(float value) = 0;            
    virtual float getOrthoWidth() = 0;                      
    virtual void setOrthoHeight(float value) = 0;           
    virtual float getOrthoHeight() = 0;                     
    virtual void setViewMatrix(const float* matrix16) = 0;  
    virtual Mat4* getViewMatrixPtr() = 0;                   
    virtual Mat4* getInverseViewMatrixPtr() = 0;            
    virtual Mat4* getProjectionMatrixPtr() = 0;             
    virtual Mat4* getProjectionTransposePtr() = 0;          
    virtual Frustum* getFrustumPtr() = 0;                  
    virtual IRenderView* clone() = 0;                       
    virtual void setFlag42E(bool value) = 0;                
    virtual bool getFlag42E() = 0;                         
    virtual Mat4* getViewProjectionMatrixPtr() = 0;         
    virtual Mat4* getCameraMatrixPtr() = 0;                
    virtual Mat4* getLinearProjectionMatrixPtr() = 0;       
    virtual Mat4* getInverseProjectionMatrixPtr() = 0;      
    virtual void setFlag42F(bool value) = 0;                
    virtual bool getFlag42F() = 0;                         
};

 
 
 
const unsigned int kRenderViewObjectBytes = sizeof(void*) == 4 ? 1072u : 1080u;

} } }
#endif
