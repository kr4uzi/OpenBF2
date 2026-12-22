/* RECON: partial */ #line 1 "Game/Objects/Weapons/TargetComponents/MultiFireArmTargetComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_MULTIFIREARMTARGETCOMP_H
#define GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_MULTIFIREARMTARGETCOMP_H

#include "TargetComp.h"

namespace dice {
namespace hfe {
namespace world {

class MultiFireArmTargetCompTemplate : public TargetCompTemplate
{
public:
    MultiFireArmTargetCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

    void setLockDelay(float seconds);
    float getLockDelay() const /* RECON: unverified */ { return m_lockDelay; }
    int getLockDelayTicks() const /* RECON: unverified */ { return m_lockDelayTicks; }
    void setLoseLockDelay(float seconds);
    float getLoseLockDelay() const /* RECON: unverified */ { return m_loseLockDelay; }
    int getLoseLockDelayTicks() const /* RECON: unverified */ { return m_loseLockDelayTicks; }
    void setLockAngle(float degrees) /* RECON: unverified */ { m_lockAngle = degrees; }
    float getLockAngle() const /* RECON: unverified */ { return m_lockAngle; }

private:
      volatile int m_leafRefCount;
      float m_lockAngle;
      float m_lockDelay;
      int m_lockDelayTicks;
      float m_loseLockDelay;
      int m_loseLockDelayTicks;
};

class MultiFireArmTargetComp : public TargetComp
{
public:
    explicit MultiFireArmTargetComp(MultiFireArmTargetCompTemplate* objectTemplate);
    virtual ~MultiFireArmTargetComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;
    virtual bool busy();

    virtual void updateComponent(float dt, unsigned int tick);
    virtual void setTargetObject(IObject* target, bool locked, IObject* lockVehicle);
    virtual bool requestFire(bool released, bool alternate);
    virtual void postFire(WeaponFireEvent& event);
    virtual void disable();

private:
      volatile int m_leafRefCount;
      bool m_acquiredFeedbackPending;
      bool m_losingLock;
                  
      unsigned int m_transitionTick;
      int m_targetChangeTick;
      MultiFireArmTargetCompTemplate* m_multiTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)


#endif

}  
}  
}  

#endif  
