#ifndef GAME_OBJECTS_ABILITYGLCOMPTEMPLATE_H
#define GAME_OBJECTS_ABILITYGLCOMPTEMPLATE_H

#include "../../Core/Ids.h"
#include <string>

#include "CompTemplateInterfaces.h"
#include "GameLogicComp/IAbilityGLComp.h"
#include "../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class AbilityGLComp;
class IObjectComponent;

class AbilityGLCompTemplate : public IAbilityGLCompTemplate, public io::IConsoleSaveable
{
public:
    AbilityGLCompTemplate();

    virtual void  addRef() { ++m_refCount; }
    virtual int   getRef() { return m_refCount; }
    virtual int   release() {
        int remaining = m_refCount;
        --remaining;
        m_refCount = remaining;
        if (!remaining)
            delete this;
        return remaining;
    }
    virtual void* queryInterface(unsigned int iid) const {
        if (iid == IID_IBase)
            return const_cast<AbilityGLCompTemplate*>(this);
        if (iid == IID_IObjectTemplateComponent)
            return const_cast<AbilityGLCompTemplate*>(this);
        if (iid == IID_IAbilityGLCompTemplate)
            return const_cast<AbilityGLCompTemplate*>(this);
        if (iid == io::IID_IConsoleSaveable)
            return static_cast<io::IConsoleSaveable*>(const_cast<AbilityGLCompTemplate*>(this));
        return 0;
    }
    virtual unsigned int getClassID() const { return CID_AbilityGLCompTemplate; }
    virtual unsigned int getInterfaceID() { return IID_IAbilityGLCompTemplate; }
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*) {}
    virtual void  objectDestroyed(IObject*) {}
    virtual void  setTemplate(IObjectTemplate*) {}
    virtual void* queryImplementation(unsigned int classId) {
        if (classId == getClassID())
            return this;
        return 0;
    }
    virtual void  setHasHealingAbility(bool v) { m_info.hasHealingAbility = v; }       virtual bool  getHasHealingAbility() { return m_info.hasHealingAbility; }
    virtual void  setHasRepairingAbility(bool v) { m_info.hasRepairingAbility = v; }     virtual bool  getHasRepairingAbility() { return m_info.hasRepairingAbility; }
    virtual void  setHasAmmoAbility(bool v) { m_info.hasAmmoAbility = v; }          virtual bool  getHasAmmoAbility() { return m_info.hasAmmoAbility; }
    virtual void  setRadarRadius(int v) { m_info.radarRadius = v; }              virtual int   getRadarRadius() { return m_info.radarRadius; }
    virtual ~AbilityGLCompTemplate();
    virtual bool  makeScript(io::IStream*);

    friend class AbilityGLComp;

protected:
      volatile int   m_refCount;

      bool  m_needsBuild;

      bool  _byteD;
      bool  _byteE;
      bool  _byteF;

      AbilityGLInfo m_info;
      std::string _string18;
      std::string _string1C;
};

}
}
}

#endif
