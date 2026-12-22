#line 1 "Game/Objects/Fx/EffectProperties.h"
 
 
 
 

#ifndef GAME_OBJECTS_FX_EFFECTPROPERTIES_H      
#define GAME_OBJECTS_FX_EFFECTPROPERTIES_H

#include "../../../Math/Vec3.h"       

namespace dice {
namespace hfe {

namespace io { class IStream; }

namespace world {

#if DEDICATED && !defined(_MSC_VER)
 
typedef float EffectPropertyScalar;
#else
typedef float EffectPropertyScalar;
#endif

 

#ifndef ENUMDEF_EffectProperty
#define ENUMDEF_EffectProperty
enum EffectProperty
{
    EP_AlphaIntensity  = 0,       
    EP_EmitScaleFactor = 1,       
    EP_EmitSpeedScale  = 2,       
    EP_AgeScaleFactor  = 3,       
    EP_StartAge        = 4,       
    EP_SoundIntensity  = 5        
};
#endif
                                


#ifndef ENUMDEF_EffectAffector
#define ENUMDEF_EffectAffector
enum EffectAffector
{
    EA_Speed           = 0,       
    EA_RotationalSpeed = 1,       
    EA_Acceleration    = 2,       
    EA_Altitude        = 3,       
    EA_Engine          = 4,       
    EA_SpeedInDof      = 5        
};
#endif


class EffectProperties
{
public:
    EffectProperties();                                       

    virtual ~EffectProperties();                              

     
     
    virtual bool makeScript(io::IStream*);                    

     
     
    virtual EffectPropertyScalar updateVar(float value, const Vec2& range);  

     
    virtual const char* getEffectPropertyName(EffectProperty p);    
    virtual const char* getEffectAffectorName(EffectAffector a);    

     
    virtual void setAlphaIntensityRange(Vec2 v);             virtual Vec2 getAlphaIntensityRange() const;
    virtual void setAlphaIntensityUsed(bool v);              virtual bool getAlphaIntensityUsed() const;
    virtual void setAlphaIntensityFromSpeed(Vec2 v);         virtual Vec2 getAlphaIntensityFromSpeed() const;
    virtual void setAlphaIntensityFromRotationalSpeed(Vec2 v); virtual Vec2 getAlphaIntensityFromRotationalSpeed() const;
    virtual void setAlphaIntensityFromAcceleration(Vec2 v);  virtual Vec2 getAlphaIntensityFromAcceleration() const;
    virtual void setAlphaIntensityFromAltitude(Vec2 v);      virtual Vec2 getAlphaIntensityFromAltitude() const;
    virtual void setAlphaIntensityFromEngine(Vec2 v);        virtual Vec2 getAlphaIntensityFromEngine() const;
    virtual void setAlphaIntensityFromSpeedInDof(Vec2 v);    virtual Vec2 getAlphaIntensityFromSpeedInDof() const;

    virtual void setEmitScaleFactorRange(Vec2 v);            virtual Vec2 getEmitScaleFactorRange() const;
    virtual void setEmitScaleFactorUsed(bool v);             virtual bool getEmitScaleFactorUsed() const;
    virtual void setEmitScaleFactorFromSpeed(Vec2 v);        virtual Vec2 getEmitScaleFactorFromSpeed() const;
    virtual void setEmitScaleFactorFromRotationalSpeed(Vec2 v); virtual Vec2 getEmitScaleFactorFromRotationalSpeed() const;
    virtual void setEmitScaleFactorFromAcceleration(Vec2 v); virtual Vec2 getEmitScaleFactorFromAcceleration() const;
    virtual void setEmitScaleFactorFromAltitude(Vec2 v);     virtual Vec2 getEmitScaleFactorFromAltitude() const;
    virtual void setEmitScaleFactorFromEngine(Vec2 v);       virtual Vec2 getEmitScaleFactorFromEngine() const;
    virtual void setEmitScaleFactorFromSpeedInDof(Vec2 v);   virtual Vec2 getEmitScaleFactorFromSpeedInDof() const;

    virtual void setEmitSpeedScaleRange(Vec2 v);             virtual Vec2 getEmitSpeedScaleRange() const;
    virtual void setEmitSpeedScaleUsed(bool v);              virtual bool getEmitSpeedScaleUsed() const;
    virtual void setEmitSpeedScaleFromSpeed(Vec2 v);         virtual Vec2 getEmitSpeedScaleFromSpeed() const;
    virtual void setEmitSpeedScaleFromRotationalSpeed(Vec2 v); virtual Vec2 getEmitSpeedScaleFromRotationalSpeed() const;
    virtual void setEmitSpeedScaleFromAcceleration(Vec2 v);  virtual Vec2 getEmitSpeedScaleFromAcceleration() const;
    virtual void setEmitSpeedScaleFromAltitude(Vec2 v);      virtual Vec2 getEmitSpeedScaleFromAltitude() const;
    virtual void setEmitSpeedScaleFromEngine(Vec2 v);        virtual Vec2 getEmitSpeedScaleFromEngine() const;
    virtual void setEmitSpeedScaleFromSpeedInDof(Vec2 v);    virtual Vec2 getEmitSpeedScaleFromSpeedInDof() const;

    virtual void setAgeScaleFactorRange(Vec2 v);             virtual Vec2 getAgeScaleFactorRange() const;
    virtual void setAgeScaleFactorUsed(bool v);              virtual bool getAgeScaleFactorUsed() const;
    virtual void setAgeScaleFactorFromSpeed(Vec2 v);         virtual Vec2 getAgeScaleFactorFromSpeed() const;
    virtual void setAgeScaleFactorFromRotationalSpeed(Vec2 v); virtual Vec2 getAgeScaleFactorFromRotationalSpeed() const;
    virtual void setAgeScaleFactorFromAcceleration(Vec2 v);  virtual Vec2 getAgeScaleFactorFromAcceleration() const;
    virtual void setAgeScaleFactorFromAltitude(Vec2 v);      virtual Vec2 getAgeScaleFactorFromAltitude() const;
    virtual void setAgeScaleFactorFromEngine(Vec2 v);        virtual Vec2 getAgeScaleFactorFromEngine() const;
    virtual void setAgeScaleFactorFromSpeedInDof(Vec2 v);    virtual Vec2 getAgeScaleFactorFromSpeedInDof() const;

    virtual void setStartAgeRange(Vec2 v);                   virtual Vec2 getStartAgeRange() const;
    virtual void setStartAgeUsed(bool v);                    virtual bool getStartAgeUsed() const;
    virtual void setStartAgeFromSpeed(Vec2 v);               virtual Vec2 getStartAgeFromSpeed() const;
    virtual void setStartAgeFromRotationalSpeed(Vec2 v);     virtual Vec2 getStartAgeFromRotationalSpeed() const;
    virtual void setStartAgeFromAcceleration(Vec2 v);        virtual Vec2 getStartAgeFromAcceleration() const;
    virtual void setStartAgeFromAltitude(Vec2 v);            virtual Vec2 getStartAgeFromAltitude() const;
    virtual void setStartAgeFromEngine(Vec2 v);              virtual Vec2 getStartAgeFromEngine() const;
    virtual void setStartAgeFromSpeedInDof(Vec2 v);          virtual Vec2 getStartAgeFromSpeedInDof() const;

    virtual void setSoundIntensityRange(Vec2 v);             virtual Vec2 getSoundIntensityRange() const;
    virtual void setSoundIntensityUsed(bool v);              virtual bool getSoundIntensityUsed() const;
    virtual void setSoundIntensityFromSpeed(Vec2 v);         virtual Vec2 getSoundIntensityFromSpeed() const;
    virtual void setSoundIntensityFromRotationalSpeed(Vec2 v); virtual Vec2 getSoundIntensityFromRotationalSpeed() const;
    virtual void setSoundIntensityFromAcceleration(Vec2 v);  virtual Vec2 getSoundIntensityFromAcceleration() const;
    virtual void setSoundIntensityFromAltitude(Vec2 v);      virtual Vec2 getSoundIntensityFromAltitude() const;
    virtual void setSoundIntensityFromEngine(Vec2 v);        virtual Vec2 getSoundIntensityFromEngine() const;
    virtual void setSoundIntensityFromSpeedInDof(Vec2 v);    virtual Vec2 getSoundIntensityFromSpeedInDof() const;

     
    virtual void setPropertyRange(EffectProperty p, Vec2 v);
    virtual Vec2 getPropertyRange(EffectProperty p) const;
    virtual void setPropertyUsed(EffectProperty p, bool used);
    virtual bool getPropertyUsed(EffectProperty p) const;
    virtual void setProperty(EffectProperty p, EffectAffector a, Vec2 v);
    virtual Vec2 getProperty(EffectProperty p, EffectAffector a) const;

    bool effectPropertiesUsed() const;  
     
    bool effectPropertiesForceUsed() const;

     
    Vec2          m_range[6];                   
    Vec2          m_property[6][6];             
    unsigned char m_used[6];                    
};

 
extern const char* const EffectPropertyNames[6];
extern const char* const EffectAffectorNames[6];

}  
}  
}  

#endif
