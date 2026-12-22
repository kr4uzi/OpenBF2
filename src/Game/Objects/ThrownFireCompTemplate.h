#line 1 "Game/Objects/ThrownFireCompTemplate.h"
 

#ifndef GAME_OBJECTS_THROWNFIRECOMPTEMPLATE_H
#define GAME_OBJECTS_THROWNFIRECOMPTEMPLATE_H

#include "FireCompTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class ThrownFireCompTemplate : public FireCompTemplate
{
public:
    ThrownFireCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual ~ThrownFireCompTemplate();
    virtual bool  makeScript(io::IStream* stream);

    void setFireLaunchDelaySoft(float value);
    void setShowWeaponAfterReloadDelay(float value);
    void setPullbackTime(float value);
    void setTimeToReachMaxStrengthSlow(float value);

     
     
    void setRandomRotationSpeed(float value) { m_randomRotationSpeed = value; }
    float getRandomRotationSpeed() const { return m_randomRotationSpeed; }
#if !DEDICATED
    void setProjectileStartRotation(Vec3 value);
#else
    void setProjectileStartRotation(const Vec3& value) { m_projectileStartRotation = value; }
#endif
    const Vec3& getProjectileStartRotation() const { return m_projectileStartRotation; }

    float getTimeToReachMaxStrengthSlow() const { return m_timeToReachMaxStrengthSlow; }
    float getInverseStrengthPerTick() const { return m_inverseStrengthPerTick; }
    float getPullbackTime() const { return m_pullbackTime; }
    int getPullbackTimeInTicks() const { return m_pullbackTimeTimes30; }
    float getFireLaunchDelaySoft() const { return m_fireLaunchDelaySoft; }
    int getFireLaunchDelaySoftInTicks() const { return m_fireLaunchDelaySoftTimes30; }
    float getShowWeaponAfterReloadDelay() const { return m_showWeaponAfterReloadDelay; }
    int getShowWeaponAfterReloadDelayInTicks() const
    {
        return m_showWeaponAfterReloadDelayTimes30;
    }

protected:
     
     
     
      volatile int   m_refCount;
      float m_timeToReachMaxStrengthSlow;
      float m_inverseStrengthPerTick;
      float m_pullbackTime;
      int   m_pullbackTimeTimes30;
      float m_fireLaunchDelaySoft;
      int   m_fireLaunchDelaySoftTimes30;
      float m_showWeaponAfterReloadDelay;
      int   m_showWeaponAfterReloadDelayTimes30;
      float m_randomRotationSpeed;
      Vec3  m_projectileStartRotation;
};

}  
}  
}  

#endif  
