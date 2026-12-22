#line 1 "Game/Objects/Visual/LightSourceTemplate.h"
 
 
 
 

#ifndef GAME_OBJECTS_VISUAL_LIGHTSOURCETEMPLATE_H    
#define GAME_OBJECTS_VISUAL_LIGHTSOURCETEMPLATE_H

#include <string>
#include "../ObjectTemplate.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

namespace geom {
 
 
 
 
 
class ILightGeometry : public IBase
{
public:
    virtual void  setTexture(const std::string&) = 0;         
};
}  

namespace world {

 
extern const char* const LightSourceTypeNames[4];    

class LightSourceTemplate : public ObjectTemplate
{
public:
    LightSourceTemplate();                                     

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                                   
    virtual void* queryInterface(unsigned int iid) const;      
                                                               
    virtual unsigned int getClassID() const;                   
    virtual ~LightSourceTemplate();                            
                                                               
    virtual bool writeBinary(io::IStream*) const;              
    virtual bool readBinary(io::IStream*);                     
    virtual void* queryImplementation(unsigned int classId);   
                                                               
                                                               
    virtual IObject* createObject() const;                     
    virtual bool makeScript(io::IStream*);                     

     
    virtual void setLightType(const std::string&);             
    virtual const std::string& getLightType() const;
    virtual int  getLightTypeEnum() const;

    virtual void setIsDynamic(bool);                virtual bool getIsDynamic() const;
    virtual void setCastsStaticShadow(bool);        virtual bool getCastsStaticShadow() const;
    virtual void setCastsDynamicShadow(bool);       virtual bool getCastsDynamicShadow() const;
    virtual void setSelfLights(bool);               virtual bool getSelfLights() const;
    virtual void setSelfShadows(bool);              virtual bool getSelfShadows() const;
    virtual void setSupportsPerVertex(bool);        virtual bool getSupportsPerVertex() const;
    virtual void setSupportsPerPixel(bool);         virtual bool getSupportsPerPixel() const;
    virtual void setSupportsGlow(bool);             virtual bool getSupportsGlow();
    virtual void setSupportsEmitter(bool);          virtual bool getSupportsEmitter();
    virtual void setAffectLightmappedObjects(bool); virtual bool getAffectLightmappedObjects() const;
    virtual void setAffectingType(int);             virtual int  getAffectingType() const;

    virtual void setDirection(const Vec3&);                    
    virtual const Vec3& getDirection() const;
    virtual void setAttenuationRange1(float);                  
    virtual float getAttenuationRange1() const;
    virtual void setAttenuationRange2(float);                  
    virtual float getAttenuationRange2() const;
    virtual void setColor(const Vec3&);                        
    virtual const Vec3& getColor() const;
    virtual void setSpecColor(const Vec3&);
    virtual const Vec3& getSpecColor() const;
    virtual void setHDRIntensity(float);
    virtual float getHDRIntensity() const;
    virtual void setConeAngle1(float);                         
    virtual float getConeAngle1() const;                       
    virtual void setConeAngle2(float);                         
    virtual float getConeAngle2() const;                       
    virtual void setProjectorTexture(const std::string&);      
    virtual const std::string& getProjectorTexture() const;
    virtual void setProjectorFov(float);
    virtual float getProjectorFov() const;
    virtual void setProjectorAspect(float);
    virtual float getProjectorAspect() const;
    virtual void setProjectorNear(float);
    virtual float getProjectorNear() const;
    virtual void setProjectorFar(float);
    virtual float getProjectorFar() const;
    virtual void setProjectorApplyMask(bool);
    virtual bool getProjectorApplyMask() const;
    virtual void setProjectorExplicitMask(const Vec3&);        
    virtual const Vec3& getProjectorExplicitMask() const;
    virtual void setFov(float);                                
    virtual float getFov() const;
    virtual void setObjectShadows(bool);
    virtual bool getObjectShadows() const;
    virtual void setShadowIntensity(float);
    virtual float getShadowIntensity() const;
    virtual void setSoftness(float);
    virtual float getSoftness() const;
    virtual void setIntensity(float);
    virtual float getIntensity() const;
    virtual const Vec3& getScale() const;                      
    virtual void setScale(const Vec3&);                        
    virtual void setFlicker(float);                            
    virtual float getFlicker() const;
    virtual void setEnabled(bool);
    virtual bool getEnabled() const;
    virtual geom::ILightGeometry* getProjectorGeometry() const;    

     
    volatile int             m_refCount;                                
    unsigned char   m_isDynamic;                               
    unsigned char   m_castsStaticShadow;                       
    unsigned char   m_castsDynamicShadow;                      
    unsigned char   m_selfShadows;                             
    unsigned char   m_selfLights;                              
    unsigned char   m_supportsPerVertex;                       
    unsigned char   m_supportsPerPixel;                        
    unsigned char   m_supportsGlow;                            
    unsigned char   m_supportsEmitter;                         
    unsigned char   m_affectLightmappedObjects;                
    int             m_lightTypeEnum;                           
    std::string     m_lightType;                               
    int             m_affectingType;                           
    Vec3            m_direction;                               
    float           m_attenuationRange1;                       
    float           m_attenuationRange2;                       
    Vec3            m_color;                                   
    Vec3            m_specColor;                               
    Vec3            m_scale;                                   
    float           m_HDRIntensity;                            
    float           m_coneAngle1;                              
    float           m_coneAngle2;                              
    float           m_fov;                                     
    float           m_flicker;                                 
    unsigned char   m_enabled;                                 
    std::string     m_projectorTexture;                        
    float           m_projectorFov;                            
    float           m_projectorAspect;                         
    float           m_projectorNear;                           
    float           m_projectorFar;                            
    unsigned char   m_projectorApplyMask;                      
    Vec3            m_projectorExplicitMask;                   
    geom::ILightGeometry* m_projectorGeometry;                 
    unsigned char   m_objectShadows;                           
    float           m_shadowIntensity;                         
    float           m_softness;                                
    float           m_intensity;                               
    std::string     m_geometry;                                
};

}  
}  
}  

#endif
