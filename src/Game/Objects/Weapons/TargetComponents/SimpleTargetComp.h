/* RECON: partial */ #line 1 "Game/Objects/Weapons/TargetComponents/SimpleTargetComp.h"
 
 

#ifndef GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_SIMPLETARGETCOMP_H
#define GAME_OBJECTS_WEAPONS_TARGETCOMPONENTS_SIMPLETARGETCOMP_H

#include "TargetComp.h"

namespace dice {
namespace hfe {
namespace world {

class SimpleTargetCompTemplate : public TargetCompTemplate
{
public:
    SimpleTargetCompTemplate();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int classId);
    virtual bool makeScript(io::IStream* stream);

    void setUseDynamicVelocity(bool value) /* RECON: unverified */ { m_useDynamicVelocity = value; }
    bool getUseDynamicVelocity() const /* RECON: unverified */ { return m_useDynamicVelocity; }
    void setMinVelocity(float value) /* RECON: unverified */ { m_minVelocity = value; }
    float getMinVelocity() const /* RECON: unverified */ { return m_minVelocity; }
    void setMaxVelocity(float value) /* RECON: unverified */ { m_maxVelocity = value; }
    float getMaxVelocity() const /* RECON: unverified */ { return m_maxVelocity; }
    void setVelocityModifier(float value) /* RECON: unverified */ { m_velocityModifier = value; }
    float getVelocityModifier() const /* RECON: unverified */ { return m_velocityModifier; }

private:
     
     
      volatile int m_leafRefCount;
      bool m_useDynamicVelocity;
                                       
      float m_minVelocity;
      float m_maxVelocity;
      float m_velocityModifier;
};

class SimpleTargetComp : public TargetComp
{
public:
    explicit SimpleTargetComp(SimpleTargetCompTemplate* objectTemplate);
    virtual ~SimpleTargetComp();

    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;
    virtual void postFire(WeaponFireEvent& event);
    virtual float getDynamicVelocity() const;
    virtual bool busy();

     
     
    virtual void setTargetObject(IObject* target);

private:
      volatile int m_leafRefCount;
      SimpleTargetCompTemplate* m_simpleTemplate;
};

#if defined(_MSC_VER) && defined(_M_IX86)

#endif

}  
}  
}  

#endif  
