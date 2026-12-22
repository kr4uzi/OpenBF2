#line 1 "Game/Objects/EngineTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_ENGINETEMPLATE_H      
#define GAME_OBJECTS_ENGINETEMPLATE_H

#include "RotationalBundleTemplate.h"
#include "../../Core/OverTimeDistribution.h"
#include "../../Physics/LiveScalar.h"
#include "../../Sound/EngineSoundTemplate.h"
#include "EngineValue.h"
#include <string>
#include <iosfwd>

namespace dice {
namespace hfe {
class EngineSound;
class EngineNetworkable;                     
namespace world {


#ifndef ENUMDEF_EngineType
#define ENUMDEF_EngineType
enum EngineType {};
#endif

std::ostream& operator<<(std::ostream&, EngineType);

#ifndef ENUMDEF_heatBarType
#define ENUMDEF_heatBarType
enum heatBarType {};
#endif

std::ostream& operator<<(std::ostream&, heatBarType);
std::istream& operator>>(std::istream&, heatBarType&);

 
 
class IEngineTemplate : public IBase
{
public:
    virtual void setEngineType(int) = 0;
    virtual int getEngineType() const = 0;
    virtual void setPropRotAxis(int) = 0;
    virtual int getPropRotAxis() const = 0;
    virtual void setMaxAngleOfAttack(float) = 0;
    virtual float getMaxAngleOfAttack() const = 0;
    virtual void setDefaultAngleOfAttack(float) = 0;
    virtual float getDefaultAngleOfAttack() const = 0;
    virtual void setAccumulate(float) = 0;
    virtual float getAccumulate() const = 0;
    virtual void setPureRotational(bool) = 0;
    virtual bool getPureRotational() const = 0;
    virtual void setHorizontalSpeedMagnifier(float) = 0;
    virtual float getHorizontalSpeedMagnifier() const = 0;
};
struct VehicleTemplateConsoleAccess;

class EngineTemplate : public RotationalBundleTemplate, public IEngineTemplate
{
    friend class EngineBase;                       
    friend class Engine;
    friend class CarEngine;
    friend class hfe::EngineSound;                 
    friend class PhysicsSpring;                    
    friend class ResponsePhysics;                  
                                                   
    friend struct VehicleTemplateConsoleAccess;    
    friend class ::dice::hfe::EngineNetworkable;   
public:
     
     
     
    float getGearRatio(int gear) const;
    float getTorque(float rpm) const;
    void setGearRatios(float, float, float, float, float);
    EngineTemplate();                              

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                       
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;       
    virtual ~EngineTemplate();
    virtual void  templateInitialize();            
                                                   
    virtual void  setName(const std::string&);     
    virtual void* queryImplementation(unsigned int);     
    virtual IObject* createObject() const;         
                                                   
    virtual bool  makeScript(io::IStream*);        

     
    virtual void  setEngineType(int);              
    virtual int   getEngineType() const;
    virtual void  setPropRotAxis(int);
    virtual int   getPropRotAxis() const;
    virtual void  setMaxAngleOfAttack(float);
    virtual float getMaxAngleOfAttack() const;
    virtual void  setDefaultAngleOfAttack(float);
    virtual float getDefaultAngleOfAttack() const;
    virtual void  setAccumulate(float);            
    virtual float getAccumulate() const;           
    virtual void  setPureRotational(bool);
    virtual bool  getPureRotational() const;
    virtual void  setHorizontalSpeedMagnifier(float);
    virtual float getHorizontalSpeedMagnifier() const;

protected:
     
    static bool m_alwaysPlaySound;
      volatile int  m_refCount;                   
                                                   

     
      OverTimeDistribution m_distributionA;    
     
public:
      int   m_numberOfGears;                   
      float m_differential;                    
      float m_torque;                          
protected:
      float m_gearUp;                          
      float m_gearDown;                        
      float m_gearChangeTime;                  
      OverTimeDistribution m_distributionB;    
                                                         
                                                         
                                                         

     
      float m_noPropellerEffectAtSpeed;  
      int  m_engineType;                 
      float m_heatIncrement;             
      float m_coolingFactor;             
      int   m_heatBarType;                
      bool  m_inverseHeatBar;             
      int  m_propRotAxis;                
      bool m_accumulate;                 
      bool m_pureRotational;             
      float m_horizontalSpeedMagnifier;  
      float m_maxAngleOfAttack;
      float m_defaultAngleOfAttack;
      float m_attackSpeed;                
      io::PlayerInputMap m_remoteEngineInput;  
      bool  m_decreaseAngleToZero;        
      float m_spinWhenNoEngineInAir;      
      bool  m_constantRpm;                
      float m_horizontalDampAngle;        
      float m_horizontalDampAngleFactor; 
      float m_dampHorizontalVel;          
      float m_dampHorizontalVelFactor;    
      float m_decreaseAngleToZeroVerticalVel;  
      float m_decreaseAngleToZeroSpeed;   
      float m_airFlowAffect;              
      float m_noEffectAtPerpSpeed;        
      bool  m_canReverse;                 
      float m_trackTurnLowAmplitude;      
      float m_trackTurnLowOffset;         
      float m_trackTurnHighAmplitude;     
      float m_trackTurnHighOffset;        
      float m_trackTurnAcceleration;      
      float m_trackTurnSpeed;             
      float m_sprintGear1Dampen;          
      float m_sprintGear2Dampen;          
      float m_sprintGear3Dampen;          
      float m_sprintGear4Dampen;          
      float m_sprintGear5Dampen;          
      float m_dampenSprintRotationalForceInAirMod;  
     
      float m_newCar2MinRpm;                      
      float m_newCar2MaxRpm;                      
      unsigned char m_newCar2UseClutchedTorque;   
      float m_newCar2WheelInertia;
      float m_newCar2EngineFeedbackMod;           
      float m_newCar2BrakeTorque;                 
      float m_newCar2EngineBrakeTorque;           
      float m_newCar2FrictionTorque;              
      float m_newCar2FrictionMod;                 
      float m_newCar2SlopeTorqueMod;              
      float m_newCar2WheelLongFrictionMod;        
      float m_newCar2WheelLongDriveFrictionMod;   
      float m_newCar2WheelLongPeakAt;             
      float m_newCar2WheelLongMinDynamicFriction; 
      float m_newCar2WheelLongScale;              
      float m_newCar2WheelLatFrictionMod;         
      float m_newCar2WheelLatDriveFrictionMod;    
      float m_newCar2WheelLatPeakAt;              
      float m_newCar2WheelLatMinDynamicFriction;  
      float m_newCar2WheelLatScale;               

     
     
     

     
      EngineSoundTemplate m_engineSound;
};

}  
}  
}  

#endif  
