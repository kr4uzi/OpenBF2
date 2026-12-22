#line 1 "Game/Objects/Visual/LightSource.h"
 
 

#ifndef GAME_OBJECTS_VISUAL_LIGHTSOURCE_H      
#define GAME_OBJECTS_VISUAL_LIGHTSOURCE_H

#include "../Object.h"
#include "../../../Math/Frustum.h"

namespace dice {
namespace hfe {

namespace geom { class LightManager; }

namespace world {

class LightSourceTemplate;

class LightSource : public Object
{
public:
    explicit LightSource(const LightSourceTemplate* objectTemplate);
    virtual ~LightSource();                                             

    virtual unsigned int getClassID() const;                            
    virtual void  init();
    virtual void  destroy(bool force);
    virtual bool  makeScript(io::IStream* stream);                      
    virtual void  handleMessage(TemplateMessage message, IPlayer* player, bool);
    virtual void  handleVisualUpdate(float, float) {}
    virtual void  handleFrameUpdate(float deltaTime);
    virtual float getVisualBoundingRadius() const;
    virtual const Mat4& getAbsoluteTransformation() const;
    virtual void  setAbsoluteTransformation(const Mat4& m);
    virtual void  setRelativeTransformation(const Mat4& m);

     
    virtual void  setDirection(const Vec3& direction);                  
    virtual const Vec3& getDirection() const;
    virtual const Vec3& getAbsoluteDirection() const;                   
    virtual void  setAttenuationRange1(float range);                    
    virtual float getAttenuationRange1() const;
    virtual void  setAttenuationRange2(float range);                    
    virtual float getAttenuationRange2() const;
    virtual void  setColor(const Vec3& color);
    virtual const Vec3& getColor() const;
    virtual void  setSpecColor(const Vec3& color);
    virtual const Vec3& getSpecColor() const;
    virtual void  setHDRIntensity(float intensity);
    virtual float getHDRIntensity() const;
    virtual void  setConeAngle1(float degrees);                         
    virtual float getConeAngle1() const;
    virtual float getConeAngleRads1() const;                            
    virtual void  setConeAngle2(float degrees);                         
    virtual float getConeAngle2() const;
    virtual float getConeAngleRads2() const;                            
    virtual void  setEnabled(bool enabled);
    virtual bool  getEnabled() const;
    virtual void  setFov(float degrees);                                
    virtual float getFov() const;
    virtual const Vec3& getScale() const;
    virtual void  setScale(const Vec3& scale);
    virtual Frustum* getSpotlightFrustum();
    virtual Vec4 getProjectorMask();                                    
    virtual void  setAsSkyLight();
    virtual void  copySettings(const LightSource& other);               

     
    void  setAttenuationIntensity(float intensity);                     
    float getAttenuationIntensity() const;

protected:
      const LightSourceTemplate* m_template;
      Vec3    m_direction;
      Vec3    m_absoluteDirection;
      float   m_attenuationRange1;
      float   m_attenuationRange2;
      Vec3    m_color;
      Vec3    m_specColor;
      float   m_hdrIntensity;
      float   m_coneAngle1;
      float   m_coneAngleRads1;          
      float   m_coneAngle2;
      float   m_coneAngleRads2;
      bool    m_enabled;
      int     m_frameCounter;            
      float   m_fov;
      Vec3    m_scale;
      float   m_attenuationIntensity;    
      Frustum m_frustum;
      bool    m_lightDirty;              
      bool    m_transformDirty;          
      bool    m_absoluteDirectionDirty;  
      geom::LightManager* m_lightManager;  
};

}  
}  
}  

#endif  
