#line 1 "Game/Objects/Weapons/AnimationComponents/ThrownAnimationComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_THROWNANIMATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_THROWNANIMATIONCOMP_H

#include "AnimationComp.h"

namespace dice {
namespace hfe {
namespace world {

class ThrownAnimationComp;

class ThrownAnimationCompTemplate : public AnimationCompTemplate
{
public:
    ThrownAnimationCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

private:
      volatile int m_refCount;
};

class ThrownAnimationComp : public AnimationComp
{
public:
    explicit ThrownAnimationComp(ThrownAnimationCompTemplate* objectTemplate);
    virtual ~ThrownAnimationComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateOnFiring(FireState state);
    virtual void postFire(WeaponFireEvent& event);
    virtual void reload(ReloadState state);
    virtual void enable();
    virtual void disable();
    virtual void updateOnZooming(int zoom);
    virtual void setAmmoLeft(int rounds);
    virtual bool getSignalDelayShiftStarted() const;

private:
      volatile int m_thrownRefCount;
      bool m_throwStarted;
      ThrownAnimationCompTemplate* m_thrownTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)




#endif

}  
}  
}  

#endif  
