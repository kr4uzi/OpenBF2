/* RECON: partial */ #line 1 "Game/Objects/Weapons/DeviationComponents/DeviationCompTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_DEVIATIONCOMPTEMPLATE_H      
#define GAME_OBJECTS_DEVIATIONCOMPTEMPLATE_H

#include "../../CompTemplateInterfaces.h"
#include "../../../../IO/Console/IConsoleSaveable.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

 
 
class DeviationCompTemplate : public IWeaponCompTemplate, public io::IConsoleSaveable
{
public:
    DeviationCompTemplate();

    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();       
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual ~DeviationCompTemplate();                  
    virtual bool  makeScript(io::IStream*);            

    void setFireDev(float max, float add, float sub);

     
     
    void setFireDevMax(float value) /* RECON: unverified */ { m_fireDevMax = value; }
    float getFireDevMax() const /* RECON: unverified */ { return m_fireDevMax; }
    void setFireDevAdd(float value) /* RECON: unverified */ { m_fireDevAdd = value; }
    float getFireDevAdd() const /* RECON: unverified */ { return m_fireDevAdd; }
    void setFireDevSub(float value) /* RECON: unverified */ { m_fireDevSub = value; }
    float getFireDevSub() const /* RECON: unverified */ { return m_fireDevSub; }
    void setMinDev(float value) /* RECON: unverified */ { m_minDev = value; }
    float getMinDev() const /* RECON: unverified */ { return m_minDev; }
    void setSubProjectileDev(float value) /* RECON: unverified */ { m_subProjectileDev = value; }
    float getSubProjectileDev() const /* RECON: unverified */ { return m_subProjectileDev; }

protected:
      float m_fireDevAdd;
      float m_fireDevSub;
      float m_fireDevMax;
      float m_minDev;             
                                            
      float m_subProjectileDev;   
                                            
};

#if defined(_MSC_VER) && defined(_M_IX86)


#endif

 
 
class SoldierDeviationCompTemplate : public DeviationCompTemplate
{
public:
    SoldierDeviationCompTemplate();

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual unsigned int getInterfaceID();
    virtual IObjectComponent* createComponent();
    virtual void  objectCreated(IObject*);
    virtual void  objectDestroyed(IObject*);
    virtual void  setTemplate(IObjectTemplate*);
    virtual void* queryImplementation(unsigned int);
    virtual ~SoldierDeviationCompTemplate();
    virtual bool  makeScript(io::IStream*);

    void setTurnDev(float max, float addPitch, float addYaw, float sub);
    void setSpeedDev(float max, float addForward, float addStrafe, float sub);
    void setMiscDev(float max, float addJump, float sub);

     
     
    void setTurnDevAddPitch(float value) /* RECON: unverified */ { m_turnDevAddPitch = value; }
    float getTurnDevAddPitch() const /* RECON: unverified */ { return m_turnDevAddPitch; }
    void setTurnDevAddYaw(float value) /* RECON: unverified */ { m_turnDevAddYaw = value; }
    float getTurnDevAddYaw() const /* RECON: unverified */ { return m_turnDevAddYaw; }
    void setTurnDevSub(float value) /* RECON: unverified */ { m_turnDevSub = value; }
    float getTurnDevSub() const /* RECON: unverified */ { return m_turnDevSub; }
    void setTurnDevMax(float value) /* RECON: unverified */ { m_turnDevMax = value; }
    float getTurnDevMax() const /* RECON: unverified */ { return m_turnDevMax; }

    void setSpeedDevAddForward(float value) /* RECON: unverified */ { m_speedDevAddForward = value; }
    float getSpeedDevAddForward() const /* RECON: unverified */ { return m_speedDevAddForward; }
    void setSpeedDevAddStrafe(float value) /* RECON: unverified */ { m_speedDevAddStrafe = value; }
    float getSpeedDevAddStrafe() const /* RECON: unverified */ { return m_speedDevAddStrafe; }
    void setSpeedDevSub(float value) /* RECON: unverified */ { m_speedDevSub = value; }
    float getSpeedDevSub() const /* RECON: unverified */ { return m_speedDevSub; }
    void setSpeedDevMax(float value) /* RECON: unverified */ { m_speedDevMax = value; }
    float getSpeedDevMax() const /* RECON: unverified */ { return m_speedDevMax; }

    void setMiscDevAddJump(float value) /* RECON: unverified */ { m_miscDevAddJump = value; }
    float getMiscDevAddJump() const /* RECON: unverified */ { return m_miscDevAddJump; }
    void setMiscDevSub(float value) /* RECON: unverified */ { m_miscDevSub = value; }
    float getMiscDevSub() const /* RECON: unverified */ { return m_miscDevSub; }
    void setMiscDevMax(float value) /* RECON: unverified */ { m_miscDevMax = value; }
    float getMiscDevMax() const /* RECON: unverified */ { return m_miscDevMax; }

    void setDevModStand(float value) /* RECON: unverified */ { m_devModStand = value; }
    float getDevModStand() const /* RECON: unverified */ { return m_devModStand; }
    void setDevModCrouch(float value) /* RECON: unverified */ { m_devModCrouch = value; }
    float getDevModCrouch() const /* RECON: unverified */ { return m_devModCrouch; }
    void setDevModLie(float value) /* RECON: unverified */ { m_devModLie = value; }
    float getDevModLie() const /* RECON: unverified */ { return m_devModLie; }
    void setDevModZoom(float value) /* RECON: unverified */ { m_devModZoom = value; }
    float getDevModZoom() const /* RECON: unverified */ { return m_devModZoom; }

protected:
      volatile int m_soldierRefCount;

      float m_turnDevAddPitch;
      float m_turnDevAddYaw;
      float m_turnDevSub;
      float m_turnDevMax;

      float m_speedDevAddForward;
      float m_speedDevAddStrafe;
      float m_speedDevSub;
      float m_speedDevMax;

      float m_miscDevAddJump;
      float m_miscDevSub;
      float m_miscDevMax;

      float m_devModStand;
      float m_devModCrouch;
      float m_devModLie;
      float m_devModZoom;

     
     
     
      unsigned int m_unresolved5C;  
};

#if defined(_M_IX86) || defined(__i386__)


#endif

}  
}  
}  

#endif
