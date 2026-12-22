/* RECON: partial */ #line 1 "Geom/DecalSystem/IDecalTemplate.h"
 
 
 
#ifndef BF2_GEOM_DECALSYSTEM_IDECALTEMPLATE_H
#define BF2_GEOM_DECALSYSTEM_IDECALTEMPLATE_H

#include "../../Math/Vec3.h"

#if defined(BF2_IMAGE_RENDDX9)
#include "../../../RendDX9Abi/PluginAbi.h"
#else
#include <string>
#endif

namespace dice {
namespace hfe {
namespace geom {

#if defined(BF2_IMAGE_RENDDX9)
typedef ::renddx9abi::HostString DecalTemplateString;
#else
typedef std::string DecalTemplateString;
#endif

class IDecalTemplate
{
public:
    virtual const DecalTemplateString& getName() const = 0;                
     
     
     
    virtual void  refresh() = 0;                                           
    virtual void  setSize(float size) = 0;                                 
    virtual float getSize() const = 0;                                     
    virtual void  setRandomSize(float randomSize) = 0;                     
    virtual float getRandomSize() const = 0;                               
    virtual void  setRandomColorIntensity(float intensity) = 0;           
    virtual float getRandomColorIntensity() const = 0;                     
    virtual void  setColor(const Vec3& color) = 0;                         
    virtual Vec3  getColor() const = 0;                                    
    virtual void  setIsStatic(bool isStatic) = 0;                          
    virtual bool  getIsStatic() const = 0;                                 
    virtual void  setUsedOnTransparentMaterials(bool used) = 0;            
    virtual bool  getUsedOnTransparentMaterials() const = 0;               
     
     
     
    virtual void  setUvExtent(const Vec2& extent) = 0;                     
    virtual Vec2  getUvExtent() const = 0;                                 
    virtual void  setRandomRotation(float randomRotation) = 0;             
    virtual float getRandomRotation() const = 0;                           
    virtual void  setRotation(float rotation) = 0;                         
    virtual float getRotation() const = 0;                                 
    virtual void  setDecalTextureName(const DecalTemplateString& name) = 0;  
    virtual const DecalTemplateString& getDecalTextureName() const = 0;    
    virtual void  setAnimationEnable(bool enable) = 0;                     
    virtual bool  getAnimationEnable() const = 0;                          
    virtual void  setAnimationRandomizedStartFrame(bool randomized) = 0;   
    virtual bool  getAnimationRandomizedStartFrame() const = 0;            
    virtual void  setAnimationSpeed(float speed) = 0;                      
    virtual float getAnimationSpeed() const = 0;                           
     
     
    virtual void  setAnimationFrameWidth(unsigned int width) = 0;          
    virtual unsigned int getAnimationFrameWidth() const = 0;               
    virtual void  setAnimationFrameHeight(unsigned int height) = 0;        
    virtual unsigned int getAnimationFrameHeight() const = 0;              
    virtual void  setAnimationFrameWidthRelative(float width) = 0;         
    virtual float getAnimationFrameWidthRelative() const = 0;              
    virtual void  setAnimationFrameHeightRelative(float height) = 0;       
    virtual float getAnimationFrameHeightRelative() const = 0;             
    virtual void  setAnimationFrameCount(unsigned int count) = 0;          
    virtual unsigned int getAnimationFrameCount() const = 0;               
    virtual void  setAnimationFrameCountX(unsigned int count) = 0;         
    virtual unsigned int getAnimationFrameCountX() const = 0;              
     
    virtual ~IDecalTemplate() /* RECON: unverified */ {}
};

}  
}  
}  

#endif
