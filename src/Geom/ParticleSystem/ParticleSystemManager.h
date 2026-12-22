/* RECON: partial */ #line 1 "Geom/ParticleSystem/ParticleSystemManager.h"
 
 

#ifndef GEOM_PARTICLESYSTEM_PARTICLESYSTEMMANAGER_H
#define GEOM_PARTICLESYSTEM_PARTICLESYSTEMMANAGER_H

#if defined(BF2_IMAGE_RENDDX9)
#include "../../../RendDX9Abi/HfeAbi.h"
#else
#include "../../Core/IBase.h"
#include <string>
#endif

#include "../../Core/Random.h"
#include "../../Math/Vec3.h"

#include <cstddef>
#include <stdint.h>
#include <vector>

namespace dice {
namespace hfe {
namespace world { class IEffectController; }
namespace geom {

#if defined(BF2_IMAGE_RENDDX9)
typedef ::renddx9abi::HostString ParticleSystemName;
#else
typedef std::string ParticleSystemName;
#endif


#ifndef ENUMFWD_GasCloudType
#define ENUMFWD_GasCloudType
enum GasCloudType {};
#endif


class IParticleSystemTemplate;

 
 
 
 
 
class IParticleSystemInstance
{
protected:
    virtual ~IParticleSystemInstance() /* RECON: unverified */ {}                                       

public:
    virtual int reserved01() const = 0;                                        
    virtual void reserved02() const = 0;                                       
    virtual void reserved03(bool firstPerson) = 0;                             
    virtual void reserved04() = 0;                                             
    virtual bool reserved05() const = 0;                                       
    virtual void setPaused(bool paused) = 0;                                   
    virtual bool reserved07() const = 0;                                       
    virtual void reserved08() = 0;                                             
    virtual void reserved09(bool value) = 0;                                   
    virtual bool reserved10() const = 0;                                       
     
     
    virtual void reserved11(intptr_t value) = 0;                               
    virtual intptr_t reserved12() const = 0;                                   
    virtual void reserved13(intptr_t value) = 0;                               
    virtual void* reserved14(const void* value) = 0;                           
    virtual const void* reserved15() const = 0;                                
    virtual void reserved16(const Vec3& value) = 0;                            
    virtual const Vec3& reserved17() const = 0;                                
    virtual void reserved18(const void* value) = 0;                            
    virtual void reserved19(float value) = 0;                                  
    virtual float reserved20() const = 0;                                      
    virtual void reserved21(int first, int second) = 0;                        
    virtual void reserved22(float value) = 0;                                  
    virtual float reserved23() const = 0;                                      
    virtual void reserved24(float value) = 0;                                  
    virtual float reserved25() const = 0;                                      
    virtual void reserved26(float value) = 0;                                  
    virtual float reserved27() const = 0;                                      
    virtual void reserved28(const Vec3& value) = 0;                            
    virtual const Vec3& reserved29() const = 0;                                
    virtual void reserved30(float value) = 0;                                  
    virtual float reserved31() const = 0;                                      
    virtual void reserved32(float value) = 0;                                  
    virtual float reserved33() const = 0;                                      
    virtual int reserved34() const = 0;                                        
    virtual IParticleSystemTemplate* getTemplate() const = 0;                  
    virtual void reserved36(const Vec3& value) = 0;                            
    virtual void reserved37() = 0;                                             
    virtual float reserved38() const = 0;                                      
    virtual int reserved39() const = 0;                                        
    virtual const Vec3& getPosition() const = 0;                               
    virtual void reserved41(float value) = 0;                                  
    virtual void reserved42(bool value) = 0;                                   
    virtual float getGasCloudRadius() const = 0;                               
    virtual void setPlayer(void* player) = 0;                                  
    virtual void* getPlayer() const = 0;                                       
    virtual void setMaterial(int material) = 0;                                
    virtual int getMaterial() const = 0;                                      
    virtual void setEffectController(world::IEffectController* controller) = 0; 
    virtual world::IEffectController* getEffectController() const = 0;          
    virtual bool getWaterSide() const = 0;                                    

     
     
    void destroy() /* RECON: unverified */ { delete this; }
    void setFovOverride(bool enabled) /* RECON: unverified */ { reinterpret_cast<unsigned char*>(this)[8] = enabled; }
};

 
 
 
 
class IParticleSystemTemplate
{
protected:
    virtual ~IParticleSystemTemplate() /* RECON: unverified */ {}                                       

public:
    virtual const ParticleSystemName& getName() const = 0;                     
    virtual void refreshDerivedState() = 0;                                    
    virtual int getSystemType() const = 0;                                     
    virtual void setEmitPrio(int value) = 0;                                   
    virtual int getEmitPrio() const = 0;                                       
    virtual void setLodDistance(int value) = 0;                                
    virtual int getLodDistance() const = 0;                                    
    virtual void setQualityLevel(int value) = 0;                               
    virtual int getQualityLevel() const = 0;                                   
    virtual void setEmitRadius(Vec3 value) = 0;                                
    virtual Vec3 getEmitRadius() const = 0;                                    
    virtual void setRadialDirection(float value) = 0;                          
    virtual float getRadialDirection() const = 0;                              
    virtual void setRandomRadialDirection(float value) = 0;                    
    virtual float getRandomRadialDirection() const = 0;                        
    virtual void setEmitterType(int value) = 0;                                
    virtual void setEmitRangeX(const RandomDistribution& value) = 0;           
    virtual const RandomDistribution& getEmitRangeX() const = 0;               
    virtual void setEmitRangeY(const RandomDistribution& value) = 0;           
    virtual const RandomDistribution& getEmitRangeY() const = 0;               
    virtual void setEmitRangeZ(const RandomDistribution& value) = 0;           
    virtual const RandomDistribution& getEmitRangeZ() const = 0;               
    virtual void setEmitFrequency(float value) = 0;                            
    virtual float getEmitFrequency() const = 0;                                
    virtual void setEmitSpeed(float value) = 0;                                
    virtual float getEmitSpeed() const = 0;                                    
    virtual void setPreWarmTime(float value) = 0;                              
    virtual float getPreWarmTime() const = 0;                                  
    virtual void setEmitTime(float value) = 0;                                 
    virtual float getEmitTime() const = 0;                                     
    virtual void setIsLooping(bool value) = 0;                                 
    virtual bool getIsLooping() const = 0;                                     
    virtual void setEmitDelay(float value) = 0;                                
    virtual float getEmitDelay() const = 0;                                    
    virtual void setRandomDirectionAngle(const Vec3& value) = 0;               
    virtual Vec3 getRandomDirectionAngle() const = 0;                          
    virtual void setEmitDirection(const Vec3& value) = 0;                      
    virtual Vec3 getEmitDirection() const = 0;                                 
    virtual void setRotationGraph(const Vec4& value) = 0;                      
    virtual const Vec4& getRotationGraph() const = 0;                          
    virtual void setAlignRotationToSpeed(bool value) = 0;                      
    virtual bool getAlignRotationToSpeed() const = 0;                          
    virtual void setRandomTimeToLive(float value) = 0;                         
    virtual float getRandomTimeToLive() const = 0;                             
    virtual void setTimeToLive(float value) = 0;                               
    virtual float getTimeToLive() const = 0;                                   
    virtual void setGravity(float value) = 0;                                  
    virtual float getGravity() const = 0;                                      
    virtual void setAirResistance(float value) = 0;                            
    virtual float getAirResistance() const = 0;                                
    virtual void setRandomSpeed(float value) = 0;                              
    virtual float getRandomSpeed() const = 0;                                  
    virtual void setGravityGraph(const Vec4& value) = 0;                       
    virtual const Vec4& getGravityGraph() const = 0;                           
    virtual void setAirResistanceGraph(const Vec4& value) = 0;                 
    virtual const Vec4& getAirResistanceGraph() const = 0;                     
    virtual void setEmitSpeedGraph(const Vec4& value) = 0;                     
    virtual const Vec4& getEmitSpeedGraph() const = 0;                         
    virtual void setTransparencyGraph(const Vec4& value) = 0;                  
    virtual const Vec4& getTransparencyGraph() const = 0;                      
    virtual void setWindAffectionFactor(float value) = 0;                      
    virtual float getWindAffectionFactor() const = 0;                          
    virtual void setCollisionEnable(bool value) = 0;                           
    virtual bool getCollisionEnable() const = 0;                               
    virtual void setCollisionSpeedAlongNormal(float value) = 0;                
    virtual float getCollisionSpeedAlongNormal() const = 0;                    
    virtual void setCollisionSpeedAlongPlane(float value) = 0;                 
    virtual float getCollisionSpeedAlongPlane() const = 0;                     
    virtual void setIsLocalSystem(bool value) = 0;                             
    virtual bool getIsLocalSystem() const = 0;                                 
    virtual void setForceToWaterSurface(bool value) = 0;                       
    virtual bool getForceToWaterSurface() const = 0;                           
    virtual void setWaterSurfaceOffset(float value) = 0;                       
    virtual float getWaterSurfaceOffset() const = 0;                           
    virtual void setGasCloudType(GasCloudType value) = 0;                      
    virtual GasCloudType getGasCloudType() const = 0;                          
    virtual void setBlurryVisionTime(float value) = 0;                         
    virtual float getBlurryVisionTime() const = 0;                             
    virtual void setBlurryVisionHoldTime(float value) = 0;                     
    virtual float getBlurryVisionHoldTime() const = 0;                         
    virtual void setMinGasCloudRadius(float value) = 0;                        
    virtual float getMinGasCloudRadius() const = 0;                            
    virtual void setMaxGasCloudRadius(float value) = 0;                        
    virtual float getMaxGasCloudRadius() const = 0;                            
    virtual void setGasCloudRadiusTime(float value) = 0;                       
    virtual float getGasCloudRadiusTime() const = 0;                           
    virtual void setGasCloudDamage(float value) = 0;                           
    virtual float getGasCloudDamage() const = 0;                               

     
    void destroy() /* RECON: unverified */ { delete this; }
};

 
 
 
class IParticleSpriteSystemTemplate : public IParticleSystemTemplate
{
public:
    virtual void setParticleMaxSize(float value) = 0;                          
    virtual float getParticleMaxSize() const = 0;                              
    virtual void setRandomSize(float value) = 0;                               
    virtual float getRandomSize() const = 0;                                   
    virtual void setRandomIntensity(float value) = 0;                          
    virtual float getRandomIntensity() const = 0;                              
    virtual void setSizeGraph(const Vec4& value) = 0;                          
    virtual const Vec4& getSizeGraph() const = 0;                              
    virtual void setAlphaCull(float value) = 0;                                
    virtual float getAlphaCull() const = 0;                                    
    virtual void setLightAffectionFactor(float value) = 0;                     
    virtual float getLightAffectionFactor() const = 0;                         
    virtual void setColor1(const Vec3& value) = 0;                             
    virtual Vec3 getColor1() const = 0;                                        
    virtual void setColor2(const Vec3& value) = 0;                             
    virtual Vec3 getColor2() const = 0;                                        
    virtual void reserved105(const Vec3& value) = 0;                           
    virtual void setColorBlendGraph(const Vec4& value) = 0;                    
    virtual const Vec4& getColorBlendGraph() const = 0;                        
    virtual void setLightMapIntensityOffset(float value) = 0;                  
    virtual float getLightMapIntensityOffset() const = 0;                      
    virtual void setDirectionalScale(float value) = 0;                         
    virtual float getDirectionalScale() const = 0;                             
    virtual void setIsStaticSystem(bool value) = 0;                            
    virtual bool getIsStaticSystem() const = 0;                                
};

class IParticleSystemTemplateType0 : public IParticleSpriteSystemTemplate
{
public:
    virtual void setParticleType(int value) = 0;                               
    virtual const int& getParticleTypeRef() const = 0;                         
    virtual void setDrawOrder(int value) = 0;                                  
     
    virtual int getDrawOrder() const = 0;                                      

     
     
    virtual void reserved118(const Vec2& value) = 0;  
    virtual Vec2 reserved119() const = 0;  
    virtual void setRandomRotationSpeed(float value) = 0;  
    virtual float getRandomRotationSpeed() const = 0;  
    virtual void setRotationSpeed(float value) = 0;  
    virtual float getRotationSpeed() const = 0;  
    virtual void setPivotOffset(const Vec2& value) = 0;  
    virtual Vec2 getPivotOffset() const = 0;  
    virtual void setSelfShadowIntensity(float value) = 0;  
    virtual float getSelfShadowIntensity() const = 0;  
    virtual void setRandomRotation(float value) = 0;  
    virtual float getRandomRotation() const = 0;  
    virtual void setTextureName(const ParticleSystemName& value) = 0;  
    virtual const ParticleSystemName& getTextureName() const = 0;  
    virtual void setAnimationPlayOnce(bool value) = 0;  
    virtual bool getAnimationPlayOnce() const = 0;  
    virtual void setAnimationEnable(bool value) = 0;  
    virtual bool getAnimationEnable() const = 0;  
    virtual void setAnimationRandomizedStartFrame(bool value) = 0;  
    virtual bool getAnimationRandomizedStartFrame() const = 0;  
    virtual void setAnimationSpeed(float value) = 0;  
    virtual float getAnimationSpeed() const = 0;  
    virtual void setAnimationFrameWidth(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameWidth() const = 0;  
    virtual void setAnimationFrameHeight(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameHeight() const = 0;  
    virtual void setAnimationFrameWidthRelative(float value) = 0;  
    virtual float getAnimationFrameWidthRelative() const = 0;  
    virtual void setAnimationFrameHeightRelative(float value) = 0;  
    virtual float getAnimationFrameHeightRelative() const = 0;  
    virtual void setAnimationFrameCount(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameCount() const = 0;  
    virtual void setAnimationFrameCountX(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameCountX() const = 0;  
     
     
    virtual void setWindSpeedAgeDistance(float value) = 0;  
    virtual float getWindSpeedAgeDistance() const = 0;  
    virtual void setWindAgingFactor(float value) = 0;  
    virtual float getWindAgingFactor() const = 0;  
    virtual void setNearCullingEnable(bool value) = 0;  
    virtual bool getNearCullingEnable() const = 0;  
};

 
 
class IParticleSystemTemplateType4 : public IParticleSpriteSystemTemplate
{
public:
    virtual void reserved114(const Vec2& value) = 0;  
    virtual Vec2 reserved115() const = 0;  
    virtual void setRandomRotationSpeed(float value) = 0;  
    virtual float getRandomRotationSpeed() const = 0;  
    virtual void setRotationSpeed(float value) = 0;  
    virtual float getRotationSpeed() const = 0;  
    virtual void setRandomRotation(float value) = 0;  
    virtual float getRandomRotation() const = 0;  
    virtual void setPivotOffset(const Vec2& value) = 0;  
    virtual Vec2 getPivotOffset() const = 0;  
    virtual void setSelfShadowIntensity(float value) = 0;  
    virtual float getSelfShadowIntensity() const = 0;  
    virtual void setTextureName(const ParticleSystemName& value) = 0;  
    virtual const ParticleSystemName& getTextureName() const = 0;  
    virtual void setAnimationPlayOnce(bool value) = 0;  
    virtual bool getAnimationPlayOnce() const = 0;  
    virtual void setAnimationEnable(bool value) = 0;  
    virtual bool getAnimationEnable() const = 0;  
    virtual void setAnimationRandomizedStartFrame(bool value) = 0;  
    virtual bool getAnimationRandomizedStartFrame() const = 0;  
    virtual void setAnimationSpeed(float value) = 0;  
    virtual float getAnimationSpeed() const = 0;  
    virtual void setAnimationFrameWidth(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameWidth() const = 0;  
    virtual void setAnimationFrameHeight(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameHeight() const = 0;  
    virtual void setAnimationFrameWidthRelative(float value) = 0;  
    virtual float getAnimationFrameWidthRelative() const = 0;  
    virtual void setAnimationFrameHeightRelative(float value) = 0;  
    virtual float getAnimationFrameHeightRelative() const = 0;  
    virtual void setAnimationFrameCount(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameCount() const = 0;  
    virtual void setAnimationFrameCountX(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameCountX() const = 0;  
};

 
 
class IParticleSystemTemplateType2 : public IParticleSpriteSystemTemplate
{
public:
    virtual void reserved114(const Vec2& value) = 0;  
    virtual Vec2 reserved115() const = 0;  
    virtual void setTextureName(const ParticleSystemName& value) = 0;  
    virtual const ParticleSystemName& getTextureName() const = 0;  
    virtual void setAnimationEnable(bool value) = 0;  
    virtual bool getAnimationEnable() const = 0;  
    virtual void setAnimationSpeed(float value) = 0;  
    virtual float getAnimationSpeed() const = 0;  
    virtual void setAnimationFrameWidth(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameWidth() const = 0;  
    virtual void setAnimationFrameHeight(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameHeight() const = 0;  
    virtual void setAnimationFrameWidthRelative(float value) = 0;  
    virtual float getAnimationFrameWidthRelative() const = 0;  
    virtual void setAnimationFrameHeightRelative(float value) = 0;  
    virtual float getAnimationFrameHeightRelative() const = 0;  
    virtual void setAnimationFrameCount(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameCount() const = 0;  
    virtual void setAnimationFrameCountX(unsigned int value) = 0;  
    virtual unsigned int getAnimationFrameCountX() const = 0;  
    virtual void setFadeInFactor(float value) = 0;  
    virtual float getFadeInFactor() const = 0;  
    virtual void setFadeOutFactor(float value) = 0;  
    virtual float getFadeOutFactor() const = 0;  
    virtual void setTextureTileFactor(float value) = 0;  
    virtual float getTextureTileFactor() const = 0;  
    virtual void setTextureOffsetVelocity(float value) = 0;  
    virtual float getTextureOffsetVelocity() const = 0;  
    virtual void setNumPlanes(unsigned int value) = 0;  
    virtual unsigned int getNumPlanes() const = 0;  
    virtual void setMinTrailVelocity(float value) = 0;  
    virtual float getMinTrailVelocity() const = 0;  
};

class IParticleSystemTemplateType1 : public IParticleSpriteSystemTemplate
{
public:
    virtual void setGeometry(const ParticleSystemName& value) = 0;              
    virtual const ParticleSystemName& getGeometry() const = 0;                  
    virtual void setDrawOrder(int value) = 0;                                  
    virtual int getDrawOrder() const = 0;                                      
    virtual void setWriteZ(bool value) = 0;                                    
    virtual bool getWriteZ() const = 0;                                        
    virtual void setBlendMode(int value) = 0;                                  
     
     
    virtual int getBlendMode() const = 0;                                      
    virtual void setRandomRotation(Vec3 value) = 0;                            
    virtual Vec3 getRandomRotation() const = 0;                                
    virtual void setRandomRotationSpeed(Vec3 value) = 0;                       
    virtual Vec3 getRandomRotationSpeed() const = 0;                           
    virtual void setRotationSpeed(Vec3 value) = 0;                             
    virtual Vec3 getRotationSpeed() const = 0;                                 
};

 
 
class IParticleSystemEmitterTemplate : public IParticleSystemTemplate
{
public:
    virtual void setParticleSystemTemplate(const ParticleSystemName& value) = 0;   
    virtual const ParticleSystemName& getParticleSystemTemplate() const = 0;       
    virtual void setRandomRotation(Vec3 value) = 0;                            
    virtual Vec3 getRandomRotation() const = 0;                                
    virtual void setRandomRotationSpeed(Vec3 value) = 0;                       
    virtual Vec3 getRandomRotationSpeed() const = 0;                           
    virtual void setRotationSpeed(Vec3 value) = 0;                             
    virtual Vec3 getRotationSpeed() const = 0;                                 
    virtual void setSpeedFromParticle(float value) = 0;                        
    virtual float getSpeedFromParticle() const = 0;                            
};

 
 
 
typedef std::vector<IParticleSystemInstance*> ParticleSystemInstanceList;

 
 
struct ParticleSystemSettings
{
      float distanceFactor;
      int   poolCount04;
      int   poolCount08;
      int   poolCount0C;
      float tierThresholds[3];
      float lodScales[3];
      float nearRatio;
      float farRatio;
      int   poolCount30;
      int   shaderQuality;
      int   qualityLevel;
};

















 
 
 

class IParticleSystemManager : public IBase
{
public:
     

     
     
     
     
    virtual void reserved_reacquireWindManager() = 0;

    virtual IParticleSystemInstance* createInstance(
        IParticleSystemTemplate* systemTemplate) = 0;                          
    virtual void removeInstance(IParticleSystemInstance* instance) = 0;        
    virtual IParticleSystemTemplate* createParticleSystem(
        int type, const ParticleSystemName& name) = 0;                         
    virtual void removeParticleSystem(IParticleSystemTemplate* system) = 0;    
     
     
    virtual void reserved_releaseAllInstances() = 0;                           
    virtual void update(float deltaTime) = 0;                                  
    virtual void onPathDraw(bool firstPerson, bool secondPass) = 0;            

     
     
    virtual void resetStats() = 0;

    virtual void togglePause() = 0;                                            
     
     
    virtual ParticleSystemInstanceList* getInstances() = 0;                    
     
     
    virtual void applySettings(const ParticleSystemSettings* settings) = 0;    

     
    virtual void reserved_clearInternalVector() = 0;

protected:
    virtual ~IParticleSystemManager() /* RECON: unverified */ {}                                       
};

inline IParticleSystemManager* asParticleSystemManager(IBase* base)
/* RECON: unverified */ {
    return static_cast<IParticleSystemManager*>(base);
}

 
 
 
 
void particleSystemManagerBeginFrame(IParticleSystemManager* manager);
void particleSystemManagerEndFrame(IParticleSystemManager* manager);

 
 
void particleSystemManagerPreLoadLevel(IParticleSystemManager* manager);
void particleSystemManagerPostLoadLevel(IParticleSystemManager* manager);
 
void particleSystemManagerUnloadLevel(IParticleSystemManager* manager);

 
 
IBase* particleSystemManagerHeightmapCluster(IBase* manager);

}  
}  
}  

#endif  
