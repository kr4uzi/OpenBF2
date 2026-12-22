#ifndef GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_THROWNANIMATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_THROWNANIMATIONCOMP_H

#include "../../../../Core/Ids.h"
#include "AnimationComp.h"

namespace dice {
namespace hfe {
namespace world {

class ThrownAnimationComp;

class ThrownAnimationCompTemplate : public AnimationCompTemplate
{
public:
    ThrownAnimationCompTemplate();

    virtual void addRef() { ++m_refCount; }
    virtual int getRef() { return m_refCount; }
    virtual int release() {
        int remaining = m_refCount;
        --remaining;
        m_refCount = remaining;
        if (remaining == 0)
            operator delete(this);
        return remaining;
    }
    virtual void* queryInterface(unsigned int iid) const {
        if (iid == IID_IBase)
            return static_cast<IWeaponCompTemplate*>(const_cast<ThrownAnimationCompTemplate*>(this));
        if (iid == IID_IObjectTemplateComponent)
            return static_cast<IWeaponCompTemplate*>(const_cast<ThrownAnimationCompTemplate*>(this));
        if (iid == IID_IWeaponCompTemplate)
            return static_cast<IWeaponCompTemplate*>(const_cast<ThrownAnimationCompTemplate*>(this));
        if (iid == io::IID_IConsoleSaveable)
            return &static_cast<io::IConsoleSaveable&>(*const_cast<ThrownAnimationCompTemplate*>(this));
        return 0;
    }
    virtual unsigned int getClassID() const {
        return CID_ThrownAnimationCompTemplate;
    }
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId) {
        if (classId == CID_ThrownAnimationCompTemplate)
            return this;
        if (classId == CID_AnimationCompTemplate)
            return this;
        return 0;
    }
    virtual bool makeScript(io::IStream* stream);

private:
      volatile int m_refCount;
};

class ThrownAnimationComp : public AnimationComp
{
public:
    explicit ThrownAnimationComp(ThrownAnimationCompTemplate* objectTemplate);
    virtual ~ThrownAnimationComp();

    virtual void addRef() { ++m_thrownRefCount; }
    virtual int getRef() { return m_thrownRefCount; }
    virtual int release() {
        int remaining = m_thrownRefCount;
        --remaining;
        m_thrownRefCount = remaining;
        if (remaining == 0 && this)
            delete this;
        return remaining;
    }
    virtual void* queryInterface(unsigned int iid) const {
        if (iid == IID_IBase)
            return static_cast<IObjectComponent*>(const_cast<ThrownAnimationComp*>(this));
        if (iid == IID_IObjectComponent)
            return static_cast<IObjectComponent*>(const_cast<ThrownAnimationComp*>(this));
        if (iid == IID_IWeaponComp)
            return static_cast<IWeaponAnimationComp*>(const_cast<ThrownAnimationComp*>(this));
        if (iid == IID_IWeaponAnimationComp)
            return static_cast<IWeaponAnimationComp*>(const_cast<ThrownAnimationComp*>(this));
        return 0;
    }
    virtual unsigned int getInterfaceID() const {
        return IID_IWeaponAnimationComp;
    }

    virtual void updateOnFiring(FireState state);
    virtual void postFire(WeaponFireEvent& event);
    virtual void reload(ReloadState state);
    virtual void enable();
    virtual void disable();
    virtual void updateOnZooming(int) {
    }
    virtual void setAmmoLeft(int) {
    }
    virtual bool getSignalDelayShiftStarted() const;

private:
      volatile int m_thrownRefCount;
      bool m_throwStarted;
      ThrownAnimationCompTemplate* m_thrownTemplate;
};

}
}
}

#endif
