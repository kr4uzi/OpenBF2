/* RECON: partial */ #line 1 "Game/Objects/Weapons/DeviationComponents/DeviationComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_DEVIATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_DEVIATIONCOMP_H

#include <cstddef>

#include "../FireComponents/FireComp.h"
#include "DeviationCompTemplate.h"
#include "../../../../Core/Random.h"

namespace dice {
namespace hfe {
namespace world {

class GenericFireArm;

 
 
class DeviationComp : public WeaponComp, public IWeaponDeviationComp
{
public:
    explicit DeviationComp(DeviationCompTemplate* objectTemplate);
    virtual ~DeviationComp();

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

    virtual void updateDeviation(io::PlayerInput, bool, bool);
    virtual void setZoom(int);
    virtual Vec3 deviatePosition(Vec3&, int);
    virtual void setProjectileDeviationFixed(Vec3&, int);
    virtual float getMinDeviation() const;
    virtual float getMaxDeviation() const;
    virtual float getDeviation() const;
    virtual void setAIDeviation(float) = 0;

protected:
    GenericFireArm* firearm() const
    /* RECON: unverified */ {
        return reinterpret_cast<GenericFireArm*>(m_initObject);
    }

      float m_deviation;
      float m_fireDeviation;
      float m_cachedDeviationX;
      float m_cachedDeviationY;
      Random m_random;
      DeviationCompTemplate* m_template;
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
