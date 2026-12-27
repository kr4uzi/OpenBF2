#line 1 "Game/Objects/Weapons/AnimationComponents/DefaultAnimationComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_DEFAULTANIMATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_DEFAULTANIMATIONCOMP_H

#include "AnimationComp.h"

namespace dice {
namespace hfe {
namespace world {

class DefaultAnimationComp;

class DefaultAnimationCompTemplate : public AnimationCompTemplate
{
public:
    DefaultAnimationCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

    virtual void setUseShiftAnimation(bool value);
    virtual bool getUseShiftAnimation();
    virtual void setLoopingFire(bool value);
    virtual bool getLoopingFire();
    virtual void setShiftDelay(float seconds);
    virtual float getShiftDelay() const;

    int getShiftDelayInTicks() const;

    friend class DefaultAnimationComp;

private:
      volatile int m_refCount;
      bool m_useShiftAnimation;
      float m_shiftDelay;
      int m_shiftDelayInTicks;
      bool m_loopingFire;
};

class DefaultAnimationComp : public AnimationComp
{
public:
    explicit DefaultAnimationComp(DefaultAnimationCompTemplate* objectTemplate);
    virtual ~DefaultAnimationComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual bool requestFire(bool, bool);
    virtual void updateComponent(float, unsigned int);
    virtual void postFire(WeaponFireEvent& event);
    virtual void fireStop(bool alternate);
    virtual void fireComplete(unsigned int atTick);
    virtual void reload(ReloadState state);
    virtual bool busy();
    virtual void disable();
    virtual void shift();
    virtual void setAmmoLeft(int rounds);
    virtual bool getSignalDelayShiftStarted() const;

private:
      volatile int m_defaultRefCount;
      DefaultAnimationCompTemplate* m_defaultTemplate;
      bool m_shiftPending;
      unsigned int m_shiftDelayStartedAtTick;
      mutable bool m_signalDelayShiftStarted;
      int m_ammoLeft;
};

#if defined(_MSC_VER) && defined(_M_IX86)




#endif

}  
}  
}  

#endif  
