/* RECON: partial */ #line 1 "Game/Objects/Weapons/TargetComponents/LPTargetComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_LPTARGETCOMP_H
#define GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_LPTARGETCOMP_H

#include <string>

#include "TargetComp.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectTemplate;
class TargetObject;

class LPTargetCompTemplate : public TargetCompTemplate
{
public:
    LPTargetCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void objectCreated(IObject* object);
    virtual void objectDestroyed(IObject* object);
    virtual void setTemplate(IObjectTemplate* objectTemplate);
    virtual void* queryImplementation(unsigned int classId);
    virtual void preCache() const;
    virtual bool makeScript(io::IStream* stream);

    void setTargetObjectTemplate(const std::string& name)
    /* RECON: unverified */ {
        m_targetObjectTemplateName = name;
        m_targetObjectTemplate = 0;
    }
    const std::string& getTargetObjectTemplateName() const /* RECON: unverified */ { return m_targetObjectTemplateName; }
    IObjectTemplate* getTargetObjectTemplate() const;
    void setUpdateInterval(float seconds);
    float getUpdateInterval() const /* RECON: unverified */ { return m_updateInterval; }
    int getUpdateIntervalTicks() const /* RECON: unverified */ { return m_updateIntervalTicks; }
    void setDisableFireWhenActiveMissile(bool value) /* RECON: unverified */ { m_disableFireWhenActiveMissile = value; }
    bool getDisableFireWhenActiveMissile() const /* RECON: unverified */ { return m_disableFireWhenActiveMissile; }
    void setDisableGuidanceOnReload(bool value) /* RECON: unverified */ { m_disableGuidanceOnReload = value; }
    bool getDisableGuidanceOnReload() const /* RECON: unverified */ { return m_disableGuidanceOnReload; }

private:
      volatile int m_leafRefCount;
      std::string m_targetObjectTemplateName;
      mutable IObjectTemplate* m_targetObjectTemplate;
      float m_updateInterval;
      int m_updateIntervalTicks;
      bool m_disableFireWhenActiveMissile;
      bool m_disableGuidanceOnReload;
};

class LPTargetComp : public TargetComp
{
public:
    explicit LPTargetComp(LPTargetCompTemplate* objectTemplate);
    virtual ~LPTargetComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;

    virtual void initComponent(WeaponInitEvent& event);
    virtual void projectileWasReset(IObject* projectile);
    virtual void destroy();
    virtual void fireStop(bool primary);
    virtual void enable();
    virtual void disable();
    virtual void reload(ReloadState state);
    virtual void updateComponent(float dt, unsigned int tick);
    virtual void postFire(WeaponFireEvent& event);
    virtual void setCurrentProjectile(IObject* projectile);
    virtual IObject* getProjectile() const;
    virtual bool requestFire(bool released, bool alternate);
    virtual void setTargetObject(IObject* target, bool locked, IObject* lockVehicle);
    virtual void setTargetDirection(Vec3 start, Vec3 end);
    virtual bool getLaunched();
    virtual bool busy();
    virtual io::PlayerInputMap getTargetInput() const;

private:
    void enableTargetObject();
    void disableTargetObject();
    void updateTargetObject(Vec3 start, Vec3 end);

      volatile int m_leafRefCount;
      unsigned int m_lastUpdateTick;
      WeakPtr<IObject> m_currentProjectile;
      TargetObject* m_ownedTarget;
      LPTargetCompTemplate* m_lpTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
