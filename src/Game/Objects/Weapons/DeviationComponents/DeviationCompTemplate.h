#line 1 "Game/Objects/Weapons/DeviationComponents/DeviationCompTemplate.h"
 
 
 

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

     
     
    void setFireDevMax(float value) { m_fireDevMax = value; }
    float getFireDevMax() const { return m_fireDevMax; }
    void setFireDevAdd(float value) { m_fireDevAdd = value; }
    float getFireDevAdd() const { return m_fireDevAdd; }
    void setFireDevSub(float value) { m_fireDevSub = value; }
    float getFireDevSub() const { return m_fireDevSub; }
    void setMinDev(float value) { m_minDev = value; }
    float getMinDev() const { return m_minDev; }
    void setSubProjectileDev(float value) { m_subProjectileDev = value; }
    float getSubProjectileDev() const { return m_subProjectileDev; }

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

     
     
    void setTurnDevAddPitch(float value) { m_turnDevAddPitch = value; }
    float getTurnDevAddPitch() const { return m_turnDevAddPitch; }
    void setTurnDevAddYaw(float value) { m_turnDevAddYaw = value; }
    float getTurnDevAddYaw() const { return m_turnDevAddYaw; }
    void setTurnDevSub(float value) { m_turnDevSub = value; }
    float getTurnDevSub() const { return m_turnDevSub; }
    void setTurnDevMax(float value) { m_turnDevMax = value; }
    float getTurnDevMax() const { return m_turnDevMax; }

    void setSpeedDevAddForward(float value) { m_speedDevAddForward = value; }
    float getSpeedDevAddForward() const { return m_speedDevAddForward; }
    void setSpeedDevAddStrafe(float value) { m_speedDevAddStrafe = value; }
    float getSpeedDevAddStrafe() const { return m_speedDevAddStrafe; }
    void setSpeedDevSub(float value) { m_speedDevSub = value; }
    float getSpeedDevSub() const { return m_speedDevSub; }
    void setSpeedDevMax(float value) { m_speedDevMax = value; }
    float getSpeedDevMax() const { return m_speedDevMax; }

    void setMiscDevAddJump(float value) { m_miscDevAddJump = value; }
    float getMiscDevAddJump() const { return m_miscDevAddJump; }
    void setMiscDevSub(float value) { m_miscDevSub = value; }
    float getMiscDevSub() const { return m_miscDevSub; }
    void setMiscDevMax(float value) { m_miscDevMax = value; }
    float getMiscDevMax() const { return m_miscDevMax; }

    void setDevModStand(float value) { m_devModStand = value; }
    float getDevModStand() const { return m_devModStand; }
    void setDevModCrouch(float value) { m_devModCrouch = value; }
    float getDevModCrouch() const { return m_devModCrouch; }
    void setDevModLie(float value) { m_devModLie = value; }
    float getDevModLie() const { return m_devModLie; }
    void setDevModZoom(float value) { m_devModZoom = value; }
    float getDevModZoom() const { return m_devModZoom; }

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
