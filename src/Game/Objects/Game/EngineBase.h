#line 1 "Game/Objects/Game/EngineBase.h"
 
 

#ifndef GAME_OBJECTS_GAME_ENGINEBASE_H      
#define GAME_OBJECTS_GAME_ENGINEBASE_H

#include <memory>
#include "RotationalBundle.h"
#include "../../../Core/WeakPtr.h"
#include "../EngineValue.h"
#include "../../../Physics/LiveScalar.h"

namespace dice {
namespace hfe {
class EngineSound;
class EngineNetworkable;                     
namespace world {

class EngineTemplate;

class EngineBase : public RotationalBundle
{
public:
    explicit EngineBase(const EngineTemplate* objectTemplate);
    virtual ~EngineBase();

    virtual void init();
    virtual void disableCachedObject();
    virtual void enableCachedObject();
    virtual void handleFrameUpdate(float dt);
    virtual void handlePlayerInput(IPlayer*, const io::PlayerInput&, float, unsigned int);
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
    virtual void initNetworkableComp();

     
    virtual void  reset();
     
    virtual float getGearRatio(int gear) const;
    virtual float getCurrentTorque() const;
    virtual int   getEngineType();                                           
    virtual int   getGearChange() const;                                     
    virtual void  setGearChange(int);                                        
     
     

     
    void  initSound();
    void  updateEngineSound();
    float getEngineIntensity();
    float mapInputToWantedAngle(float, float, float);
    LiveScalar mapWantedAngleToAngle(float, float, float, float);
    void  accumulate(IPlayer*, Vec3&, float);
    float getCurrentDifferentialRPM(float relativeX) const;
    bool  hasConstantRpm() const;
    static void initSoundTemplates(EngineTemplate* objectTemplate);

     
     
     
    friend class PhysicsSpring;
    friend class ResponsePhysics;                
                                                 
    friend class ::dice::hfe::EngineNetworkable;    
     
    friend class Rotor;
    friend class EffectBundle;  
#if !DEDICATED
    friend class AirDraftEffectBundle;  
#endif
    friend class ::dice::hfe::EngineSound;  
    friend class ObjectSpawner;    

protected:
      const EngineTemplate* m_template;
      bool  m_engineRunning;
      bool  m_wrecked;
      float m_heat;                     
      float m_accumulatedInput;          
      float m_soundRpm;
      float m_input;
      float m_float1C8;
      float m_float1CC;
      float m_float1D0;
      float m_float1D4;
      float m_currentAngle;
      bool  m_byte1DC;
      int   m_dword1E0;
      float m_soundInput;
      int   m_gear;
      float m_dword1EC;                 
      int   m_dword1F0;                 
      float m_float1F4;
      std::auto_ptr<EngineSound> m_engineSound;
      IObject* m_lightSource;
      WeakPtr<IObject> m_driveWheel;
      float m_dword204;
      bool  m_byte208;
      float m_runningTimer;
};

}  
}  
}  

#endif  
