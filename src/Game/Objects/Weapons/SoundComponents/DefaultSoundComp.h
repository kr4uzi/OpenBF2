/* RECON: partial */ #line 1 "Game/Objects/Weapons/SoundComponents/DefaultSoundComp.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_SOUNDCOMPONENTS_DEFAULTSOUNDCOMP_H
#define GAME_OBJECTS_WEAPONS_SOUNDCOMPONENTS_DEFAULTSOUNDCOMP_H

#include <memory>

#include "../FireComponents/FireComp.h"
#include "../../CompTemplateInterfaces.h"
#include "../../../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {

class ISound;
class ObjectSoundNode;

namespace io { class IStream; }

namespace world {

class GenericFireArm;
class IObject;
class IObjectComponent;
class IObjectTemplate;
class SimpleObjectTemplate;

class DefaultSoundCompTemplate;

class DefaultSoundComp : public WeaponComp, public IWeaponSoundComp
{
public:
    explicit DefaultSoundComp(DefaultSoundCompTemplate* objectTemplate);
    virtual ~DefaultSoundComp();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void initComponent(WeaponInitEvent& event);
    virtual bool preUpdate();
    virtual void updateComponent(float seconds, unsigned int flags);
    virtual bool isSelectable() const;
    virtual void fireStop(bool alternate);
    virtual bool requestFire(bool primary, bool alternate);
    virtual void postFire(WeaponFireEvent& event);
    virtual void fireComplete(unsigned int);
    virtual void postSwitchFireRate(FireRate fireRate);
    virtual bool requestReload(bool);
    virtual void reload(ReloadState state);
    virtual void postReload();
    virtual void outOfAmmo(bool triggerClick);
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

    virtual void toggleCamera();
    virtual void setAlternateParent(GenericFireArm* firearm);
    virtual bool getNoisy() const;
    virtual int getMaxSoundsPerBurst() const;

     
    
#ifndef ENUMDEF_SoundIndex
#define ENUMDEF_SoundIndex
enum SoundIndex
    {
        Fire1P = 0,
        Fire1POutdoor,
        Fire3P,
        BoltClick,
        TriggerClick,
        SwitchFireRate,
        Reload1P,
        Reload3P,
        Deploy1P,
        Deploy3P,
        Zoom,
        SoundCount
    };
#endif


private:
    GenericFireArm* firearm() const;
    bool is1P();
    bool isBackstepping() const;

      volatile int m_refCount;
      DefaultSoundCompTemplate* m_template;
      GenericFireArm* m_alternateParent;
      ISound* m_sounds[SoundCount];
      std::auto_ptr<ObjectSoundNode> m_soundNode;
      int m_soundsUntilNextPlay;
      unsigned char m_reloadSampleState;
      bool m_playBoltClick;
      bool m_lowRoundsPerMinute;
      bool m_continuousFirePlaying;
      bool m_hadFourSampleStart;
      bool m_enabled;
      unsigned int m_lastEnableTick;
};

class DefaultSoundCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{
public:
    DefaultSoundCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void objectCreated(IObject*);
    virtual void objectDestroyed(IObject*);
    virtual void setTemplate(IObjectTemplate* objectTemplate);
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

    void initTemplates(SimpleObjectTemplate* objectTemplate, unsigned int flags);

    void setNoisy(bool value) /* RECON: unverified */ { m_noisy = value; }
    bool getNoisy() const /* RECON: unverified */ { return m_noisy; }
    void setMaxSoundsPerBurst(int value) /* RECON: unverified */ { m_maxSoundsPerBurst = value; }
    int getMaxSoundsPerBurst() const /* RECON: unverified */ { return m_maxSoundsPerBurst; }

private:
      volatile int m_refCount;
      bool m_noisy;
      int m_maxSoundsPerBurst;
};

#if defined(_M_IX86) || defined(__i386__)




#endif

}  
}  
}  

#endif  
