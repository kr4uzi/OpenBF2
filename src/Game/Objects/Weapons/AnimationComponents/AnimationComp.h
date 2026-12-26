/* RECON: partial */ #line 1 "Game/Objects/Weapons/AnimationComponents/AnimationComp.h"
 
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_ANIMATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_ANIMATIONCOMPONENTS_ANIMATIONCOMP_H

#include "../FireComponents/FireComp.h"
#include "../../CompTemplateInterfaces.h"
#include "../../WeaponComp.h"
#include "../../../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace anim { class IAnimationSystem; }
namespace hfe {
namespace io { class IStream; }
namespace world {

class IObject;
class IObjectTemplate;

class AnimationCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{
public:
    AnimationCompTemplate();

    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent() = 0;
    virtual void objectCreated(IObject*);
    virtual void objectDestroyed(IObject*);
    virtual void setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);
    virtual void setAnimateOnZoom(bool value);
    virtual bool getAnimateOnZoom();

private:
      friend class AnimationComp;
      bool m_animateOnZoom;
};

class IWeaponAnimationComp : public IWeaponComp
{
public:
    virtual ~IWeaponAnimationComp();                                   
    virtual void setActiveAnimationSystem(anim::IAnimationSystem*) = 0; 
    virtual void updateOnZooming(int zoom) = 0;                         
    virtual void updateOnFiring(FireState state) = 0;                   
    virtual void setAmmoLeft(int rounds) = 0;                           
    virtual bool getSignalDelayShiftStarted() const = 0;                
};

 
 
class AnimationComp : public WeaponComp, public IWeaponAnimationComp
{
public:
    explicit AnimationComp(AnimationCompTemplate* objectTemplate);
    virtual ~AnimationComp();

    virtual unsigned int getInterfaceID() const;
    virtual void initComponent(WeaponInitEvent&);
    virtual bool preUpdate();
    virtual void updateComponent(float, unsigned int);
    virtual bool isSelectable() const;
    virtual void fireStop(bool);
    virtual bool requestFire(bool, bool);
    virtual void postFire(WeaponFireEvent&);
    virtual void fireComplete(unsigned int);
    virtual void postSwitchFireRate(FireRate);
    virtual bool requestReload(bool);
    virtual void reload(ReloadState);
    virtual void postReload();
    virtual void outOfAmmo(bool);
    virtual void stoppedTracking();
    virtual void postChangeTarget(IObject*);
    virtual void projectileWasReset(IObject*);
    virtual void enable();
    virtual void disable();
    virtual void stop();
    virtual bool busy();
    virtual void exit();
    virtual void destroy();
    virtual void pickup();
    virtual void reset();

    virtual void setActiveAnimationSystem(anim::IAnimationSystem* system);
    virtual void updateOnZooming(int zoom);
    virtual void updateOnFiring(FireState state);

protected:
      anim::IAnimationSystem* m_activeAnimationSystem;
      AnimationCompTemplate* m_animationTemplate;

    GenericFireArm* firearm() const
    /* RECON: unverified */ {
        return reinterpret_cast<GenericFireArm*>(m_initObject);
    }
};

#if defined(_MSC_VER) && defined(_M_IX86)



#endif

}  
}  
}  

#endif  
