#line 1 "Game/Objects/ExplosivesFireCompTemplate.h"
 

#ifndef GAME_OBJECTS_EXPLOSIVESFIRECOMPTEMPLATE_H      
#define GAME_OBJECTS_EXPLOSIVESFIRECOMPTEMPLATE_H

#include <string>

#include "FireCompTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class ExplosivesFireCompTemplate : public FireCompTemplate
{
public:
    ExplosivesFireCompTemplate();

    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const;
    virtual IObjectComponent* createComponent();
    virtual void* queryImplementation(unsigned int);
    virtual ~ExplosivesFireCompTemplate();
    virtual bool  makeScript(io::IStream*);

    void setToggleWeaponTime(float value);
    void setTriggerChargesTime(float value);
    void setShowWeaponAfterReloadDelay(float value);

     
     
    void setDetonatorObject(const std::string& value) { m_detonatorObject = value; }

    float getToggleWeaponTime() const { return m_toggleWeaponTime; }
    int getToggleWeaponTimeInTicks() const { return m_toggleWeaponTimeTimes30; }
    float getTriggerChargesTime() const { return m_triggerChargesTime; }
    int getTriggerChargesTimeInTicks() const { return m_triggerChargesTimeTimes30; }
    float getShowWeaponAfterReloadDelay() const { return m_showWeaponAfterReloadDelay; }
    int getShowWeaponAfterReloadDelayInTicks() const
    {
        return m_showWeaponAfterReloadDelayTimes30;
    }
    const std::string& getDetonatorObject() const { return m_detonatorObject; }

protected:
     
     
      volatile int   m_refCount;

      float m_toggleWeaponTime;
      int   m_toggleWeaponTimeTimes30;              

      float m_triggerChargesTime;
      int   m_triggerChargesTimeTimes30;            

      float m_showWeaponAfterReloadDelay;
      int   m_showWeaponAfterReloadDelayTimes30;    

      std::string m_detonatorObject;
};

}  
}  
}  

#endif  
