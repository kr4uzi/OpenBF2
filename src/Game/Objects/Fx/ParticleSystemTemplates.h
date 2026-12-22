/* RECON: partial */ #line 1 "Game/Objects/Fx/ParticleSystemTemplates.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_PARTICLESYSTEMTEMPLATES_H  
#define GAME_OBJECTS_PARTICLESYSTEMTEMPLATES_H

#include <iosfwd>
#include <string>

#include "../ObjectTemplate.h"
#include "../../../Core/Random.h"

namespace dice {
namespace hfe {

namespace geom { class IParticleSystemTemplate; 
#ifndef ENUMFWD_GasCloudType
#define ENUMFWD_GasCloudType
enum GasCloudType {};
#endif
 }

namespace world {

 
extern const char* const SpriteParticleEmitterTypeNames[4];
extern const char* const ParticleBlendModeNames[2];
extern const char* const ParticleDrawOrderNames[3];
extern const char* const ParticleEmitPrioNames[3];
extern const char* const SpriteParticleSystemTypeNames[3];

 
 
std::ostream& operator<<(std::ostream& stream, geom::GasCloudType type);
std::istream& operator>>(std::istream& stream, geom::GasCloudType& type);

 
 
 
 
class ParticleSystemTemplateBase : public ObjectTemplate
{
public:
    ParticleSystemTemplateBase();
    virtual ~ParticleSystemTemplateBase();
    virtual bool writeBinary(io::IStream*) const;
    virtual bool readBinary(io::IStream*);
    virtual bool makeScript(io::IStream* stream);

     
    bool hasParticleSystemDescriptor() const /* RECON: unverified */ { return m_impl != 0; }

     
    virtual void  setIsLocalSystem(bool);                             
    virtual bool  getIsLocalSystem() const;                           
    virtual void  setRadialDirection(float);                          
    virtual float getRadialDirection() const;                         
    virtual void  setRandomRadialDirection(float);                    
    virtual float getRandomRadialDirection() const;                   
    virtual void  setEmitterType(const std::string& name);            
    virtual const std::string& getEmitterType() const;                
    virtual int   getEmitterTypeEnum() const;                         
    virtual void  setEmitRangeX(const RandomDistribution&);           
    virtual const RandomDistribution& getEmitRangeX() const;          
    virtual void  setEmitRangeY(const RandomDistribution&);           
    virtual const RandomDistribution& getEmitRangeY() const;          
    virtual void  setEmitRangeZ(const RandomDistribution&);           
    virtual const RandomDistribution& getEmitRangeZ() const;          

     
     
    void setEmitPrio(const std::string& name);         
    void setLodDistance(const std::string& name);      
    void setQualityLevel(const std::string& name);     
    void setEmitRadius(Vec3 radius);                   

     
    std::string getEmitPrio() const;
    std::string getLodDistance() const;
    std::string getQualityLevel() const;
    Vec3 getEmitRadius() const;
    void setTimeToLive(float value);
    float getTimeToLive();
    void setRandomTimeToLive(float value);
    float getRandomTimeToLive();
    void setWindAffectionFactor(float value);
    float getWindAffectionFactor() const;
    void setRotationGraph(const Vec4& value);
    const Vec4& getRotationGraph() const;
    void setGravityGraph(const Vec4& value);
    const Vec4& getGravityGraph() const;
    void setAirResistanceGraph(const Vec4& value);
    const Vec4& getAirResistanceGraph() const;
    void setEmitSpeedGraph(const Vec4& value);
    const Vec4& getEmitSpeedGraph() const;
    void setGravity(float value);
    float getGravity() const;
    void setAirResistance(float value);
    float getAirResistance() const;
    void setRandomSpeed(float value);
    float getRandomSpeed() const;
    void setRandomDirectionAngle(const Vec3& value);
    Vec3 getRandomDirectionAngle() const;
    void setCollisionEnable(bool value);
    bool getCollisionEnable() const;
    void setForceToWaterSurface(bool value);
    bool getForceToWaterSurface() const;
    void setWaterSurfaceOffset(float value);
    float getWaterSurfaceOffset() const;
    void setCollisionSpeedAlongNormal(float value);
    float getCollisionSpeedAlongNormal() const;
    void setCollisionSpeedAlongPlane(float value);
    float getCollisionSpeedAlongPlane() const;
    void setEmitFrequency(float value);
    float getEmitFrequency() const;
    void setEmitSpeed(float value);
    float getEmitSpeed() const;
    void setEmitTime(float value);
    float getEmitTime() const;
    void setIsLooping(bool value);
    bool getIsLooping() const;
    void setEmitDelay(float value);
    float getEmitDelay() const;
    void setAlignRotationToSpeed(bool value);
    bool getAlignRotationToSpeed() const;
    void setEmitDirection(const Vec3& value);
    Vec3 getEmitDirection() const;
    void setPreWarmTime(float value);
    float getPreWarmTime() const;
    void setTransparencyGraph(const Vec4& value);
    const Vec4& getTransparencyGraph() const;

     
     
     
    void setGasCloudType(geom::GasCloudType value);
    geom::GasCloudType getGasCloudType() const;
    void setBlurryVisionTime(float value);
    float getBlurryVisionTime() const;
    void setBlurryVisionHoldTime(float value);
    float getBlurryVisionHoldTime() const;
    void setMinGasCloudRadius(float value);
    float getMinGasCloudRadius() const;
    void setMaxGasCloudRadius(float value);
    float getMaxGasCloudRadius() const;
    void setGasCloudRadiusTime(float value);
    float getGasCloudRadiusTime() const;
    void setGasCloudDamage(float value);
    float getGasCloudDamage() const;

protected:
     
     
     
     
      int         m_emitterType;             
      std::string m_emitterTypeName;         
      std::string m_string38;                
    friend class EffectBundleTemplate;  
    friend class MeshParticleSystem;
    friend class NonScreenAlignedParticleSystem;
    friend class ParticleSystemEmitter;
    friend class SpriteParticleSystem;
    friend class TrailSystem;
      geom::IParticleSystemTemplate* m_impl;  
public:
     
      bool        m_byte40;                  
      bool        m_byte41;                  
};

 
 
 
class SpriteParticleSystemTemplateBase : public ParticleSystemTemplateBase
{
public:
    SpriteParticleSystemTemplateBase();
    virtual ~SpriteParticleSystemTemplateBase();
    virtual bool writeBinary(io::IStream*) const;
    virtual bool readBinary(io::IStream*);
    virtual bool makeScript(io::IStream* stream);

    virtual void setIsStaticSystem(bool);              
    virtual bool getIsStaticSystem() const;            

     
    void setLightMapIntensityOffset(float value);
    float getLightMapIntensityOffset() const;
    void setParticleMaxSize(float value);
    float getParticleMaxSize();
    void setColor1(const Vec3& value);
    Vec3 getColor1() const;
    void setColor2(const Vec3& value);
    Vec3 getColor2() const;
    void setColorBlendGraph(const Vec4& value);
    const Vec4& getColorBlendGraph() const;
    void setSizeGraph(const Vec4& value);
    const Vec4& getSizeGraph() const;
    void setRandomSize(float value);
    float getRandomSize() const;
    void setRandomIntensity(float value);
    float getRandomIntensity() const;
    void setAlphaCull(float value);
    float getAlphaCull() const;
    void setLightAffectionFactor(float value);
    float getLightAffectionFactor() const;
     
     
     
     
    void setDirectionalScale(float value);
    float getDirectionalScale() const;

protected:
      int _dword44;                          
};

 
#define BF2_PARTICLE_TEMPLATE_LEAF(cls)                                                     \
    cls();                                                                                  \
    virtual ~cls();                                                                         \
    virtual bool writeBinary(io::IStream*) const;                                            \
    virtual bool readBinary(io::IStream*);                                                   \
    virtual void  addRef();                                                                 \
    virtual int   getRef();                                                                 \
    virtual int   release();                                                                \
    virtual void* queryInterface(unsigned int iid) const;                                   \
    virtual unsigned int getClassID() const;                                                \
    virtual void* queryImplementation(unsigned int classId);                                \
    virtual void  templateInitialize();                                                     \
    virtual bool  makeScript(io::IStream* stream);                                           \
    virtual IObject* createObject() const

 
class SpriteParticleSystemTemplate : public SpriteParticleSystemTemplateBase       
{
public:
    BF2_PARTICLE_TEMPLATE_LEAF(SpriteParticleSystemTemplate);       
    virtual void setParticleType(const std::string& name);          
    virtual std::string getParticleType() const;                    
    virtual int  getParticleTypeEnum() const;                       
    virtual void setDrawOrder(const std::string& name);             
    virtual std::string getDrawOrder() const;                       
    virtual int  getParticleDrawOrderEnum() const;                  
    void setNearCullingEnable(bool value);
    bool getNearCullingEnable() const;
    void setTextureName(const std::string& name);
    const std::string& getTextureName() const;
    void setRotationSpeed(float value);
    float getRotationSpeed() const;
    void setRandomRotationSpeed(float value);
    float getRandomRotationSpeed() const;
    void setRandomRotation(float value);
    float getRandomRotation() const;
    void setPivotOffset(const Vec2& value);
    Vec2 getPivotOffset() const;
    void setSelfShadowIntensity(float value);
    float getSelfShadowIntensity() const;
    void setAnimationEnable(bool value);
    bool getAnimationEnable() const;
    void setAnimationPlayOnce(bool value);
    bool getAnimationPlayOnce() const;
    void setAnimationRandomizedStartFrame(bool value);
    bool getAnimationRandomizedStartFrame() const;
    void setAnimationSpeed(float value);
    float getAnimationSpeed() const;
    void setAnimationFrameCount(unsigned int value);
    unsigned int getAnimationFrameCount() const;
    void setAnimationFrameCountX(unsigned int value);
    unsigned int getAnimationFrameCountX() const;
    void setAnimationFrameWidth(unsigned int value);
    unsigned int getAnimationFrameWidth() const;
    void setAnimationFrameHeight(unsigned int value);
    unsigned int getAnimationFrameHeight() const;
    void setAnimationFrameWidthRelative(float value);
    void setAnimationFrameHeightRelative(float value);
    void setWindSpeedAgeDistance(float value);
    float getWindSpeedAgeDistance() const;
    void setWindAgingFactor(float value);
    float getWindAgingFactor() const;
protected:
      int         m_refCount;
      std::string m_particleTypeName;        
};

class MeshParticleSystemTemplate : public SpriteParticleSystemTemplateBase         
{
public:
    BF2_PARTICLE_TEMPLATE_LEAF(MeshParticleSystemTemplate);         
    virtual void preCache() const;                                  
    virtual void setBlendMode(const std::string& name);             
    virtual std::string getBlendMode() const;                       
    virtual int  getParticleBlendModeEnum() const;                  
    virtual void setDrawOrder(const std::string& name);             
    virtual std::string getDrawOrder() const;                       
    virtual int  getParticleDrawOrderEnum() const;                  
    virtual void setGeometry(const std::string&);                   
    virtual const std::string& getGeometry() const;                 
     
     
     
     
     
     
     
    virtual void setRandomRotation(Vec3);                           
    virtual Vec3 getRandomRotation() const;                         
    virtual void setRandomRotationSpeed(Vec3);                      
    virtual Vec3 getRandomRotationSpeed() const;                    
    virtual void setRotationSpeed(Vec3);                            
    virtual Vec3 getRotationSpeed() const;                          
     
     
     
    void setWriteZ(bool value);
    bool getWriteZ() const;
protected:
      int         m_refCount;
      std::string m_blendModeName;           
};

 
class NonScreenAlignedParticleSystemTemplate : public SpriteParticleSystemTemplateBase    
{
public:
    BF2_PARTICLE_TEMPLATE_LEAF(NonScreenAlignedParticleSystemTemplate);    
    void setTextureName(const std::string& name);
    const std::string& getTextureName() const;
    void setRotationSpeed(float value);
    float getRotationSpeed() const;
    void setRandomRotationSpeed(float value);
    float getRandomRotationSpeed() const;
    void setRandomRotation(float value);
    float getRandomRotation() const;
    void setPivotOffset(const Vec2& value);
    Vec2 getPivotOffset() const;
    void setSelfShadowIntensity(float value);
    float getSelfShadowIntensity() const;
    void setAnimationEnable(bool value);
    bool getAnimationEnable() const;
    void setAnimationPlayOnce(bool value);
    bool getAnimationPlayOnce() const;
    void setAnimationRandomizedStartFrame(bool value);
    bool getAnimationRandomizedStartFrame() const;
    void setAnimationSpeed(float value);
    float getAnimationSpeed() const;
    void setAnimationFrameCount(unsigned int value);
    unsigned int getAnimationFrameCount() const;
    void setAnimationFrameCountX(unsigned int value);
    unsigned int getAnimationFrameCountX() const;
    void setAnimationFrameWidth(unsigned int value);
    unsigned int getAnimationFrameWidth() const;
    void setAnimationFrameHeight(unsigned int value);
    unsigned int getAnimationFrameHeight() const;
    void setAnimationFrameWidthRelative(float value);
    void setAnimationFrameHeightRelative(float value);
protected:
      int m_refCount;
};

 
class TrailSystemTemplate : public SpriteParticleSystemTemplateBase                
{
public:
    BF2_PARTICLE_TEMPLATE_LEAF(TrailSystemTemplate);                
    void setTextureName(const std::string& value);
    const std::string& getTextureName() const;
    void setAnimationEnable(bool value);
    bool getAnimationEnable() const;
    void setAnimationSpeed(float value);
    float getAnimationSpeed() const;
    void setAnimationFrameWidth(unsigned int value);
    unsigned int getAnimationFrameWidth() const;
    void setAnimationFrameHeight(unsigned int value);
    unsigned int getAnimationFrameHeight() const;
    void setAnimationFrameWidthRelative(float value);
    void setAnimationFrameHeightRelative(float value);
    void setAnimationFrameCount(unsigned int value);
    unsigned int getAnimationFrameCount() const;
    void setAnimationFrameCountX(unsigned int value);
    unsigned int getAnimationFrameCountX() const;
    void setFadeInFactor(float value);
    float getFadeInFactor() const;
    void setFadeOutFactor(float value);
    float getFadeOutFactor() const;
    void setTextureTileFactor(float value);
    float getTextureTileFactor() const;
    void setTextureOffsetVelocity(float value);
    float getTextureOffsetVelocity() const;
    void setNumPlanes(unsigned int value);
    unsigned int getNumPlanes() const;
    void setMinTrailVelocity(float value);
    float getMinTrailVelocity() const;
protected:
      int m_refCount;
};

 
class ParticleSystemEmitterTemplate : public ParticleSystemTemplateBase            
{
public:
    BF2_PARTICLE_TEMPLATE_LEAF(ParticleSystemEmitterTemplate);      
    virtual void setParticleSystemTemplate(const std::string&);     
    virtual const std::string& getParticleSystemTemplate();         
    virtual void setRandomRotation(Vec3);                           
    virtual Vec3 getRandomRotation() const;                         
    virtual void setRandomRotationSpeed(Vec3);                      
    virtual Vec3 getRandomRotationSpeed() const;                    
    virtual void setRotationSpeed(Vec3);                            
    virtual Vec3 getRotationSpeed() const;                          
    virtual void setSpeedFromParticle(float);                       
    virtual float getSpeedFromParticle() const;                     
protected:
      int m_refCount;
};

#undef BF2_PARTICLE_TEMPLATE_LEAF

}  
}  
}  

#endif  
