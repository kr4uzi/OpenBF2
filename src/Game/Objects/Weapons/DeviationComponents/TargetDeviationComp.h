/* RECON: partial */ #line 1 "Game/Objects/Weapons/DeviationComponents/TargetDeviationComp.h"
 
 
 

#ifndef GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_TARGETDEVIATIONCOMP_H
#define GAME_OBJECTS_WEAPONS_DEVIATIONCOMPONENTS_TARGETDEVIATIONCOMP_H

#include <map>

#include "DeviationComp.h"

namespace dice {
namespace hfe {
namespace world {

class TargetDeviationCompTemplate;

class TargetDeviationComp : public DeviationComp
{
public:
    explicit TargetDeviationComp(TargetDeviationCompTemplate* objectTemplate);
    virtual ~TargetDeviationComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getInterfaceID() const;

    virtual void updateComponent(float, unsigned int);
    virtual void updateDeviation(io::PlayerInput, bool, bool);
    virtual Vec3 deviatePosition(Vec3&, int);
    virtual void setProjectileDeviationFixed(Vec3&, int);
    virtual void postFire(WeaponFireEvent&);
    virtual float getMaxDeviation() const;
    virtual void setAIDeviation(float);

private:
      volatile int m_targetRefCount;
      Random m_targetRandom;
      float m_aiDeviation;
     
     
      std::map<int, Vec3> m_fixedDeviations;  
      TargetDeviationCompTemplate* m_targetTemplate;  
};

class TargetDeviationCompTemplate : public DeviationCompTemplate
{
public:
    TargetDeviationCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void objectCreated(IObject*);
    virtual void objectDestroyed(IObject*);
    virtual void setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual ~TargetDeviationCompTemplate();
    virtual bool makeScript(io::IStream*);

    void setRadius(float value) /* RECON: unverified */ { m_radius = value; }
    float getRadius() const /* RECON: unverified */ { return m_radius; }

private:
      volatile int m_targetRefCount;
      float m_radius;
};

#if defined(_MSC_VER) && defined(_M_IX86)


#endif

}  
}  
}  

#endif  
