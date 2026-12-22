#line 1 "Game/Objects/GenericFireArmTemplate.h"
 
 
 

#ifndef GAME_OBJECTS_GENERICFIREARMTEMPLATE_H      
#define GAME_OBJECTS_GENERICFIREARMTEMPLATE_H

#include <string>

#include "AnimatedBundleTemplate.h"
#include "IItemTemplate.h"

namespace dice {
namespace hfe {

class GameLogic;       
namespace hud { class HudMessages; }

namespace world {

class FireComp;

class GenericFireArmTemplate : public AnimatedBundleTemplate, public IItemTemplate
{
     
    friend class ::dice::hfe::GameLogic;
    friend class ::dice::hfe::hud::HudMessages;  
     
    friend class Soldier;
     
    friend class GenericFireArm;
     
    friend class FireComp;

public:
     
    GenericFireArmTemplate();

     
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int iid) const;

     
    virtual unsigned int getClassID() const;               
     
     
    virtual void* queryImplementation(unsigned int cid);   

     
     
    virtual IObject* createObject() const;                 

     
    virtual void preCache() const;                         
    virtual bool makeScript(io::IStream* stream);
    virtual void templateInitialize();

     
     
    virtual void setItemIndex(int itemIndex);
    virtual int getItemIndex() const;
    virtual void setItemType(int itemType);
    virtual int getItemType() const;

     
    IObjectTemplate* getProjectileTemplate();
     
    IObjectTemplate* getSecondaryProjectileTemplate();


     
     
    void setDelayToUse(float seconds);

     
     
    void setOverheatPenalty(float penalty);

protected:
     
     
      int   m_refCount4;

     
public:
      float m_delayToUse;                     
protected:
      int   m_delayToUseTimes30;              
      int   _dword1A4;                        

public:
     
     
      bool  m_setHideFirstPerson;
protected:
      bool  _byte1A9;                         
      bool  _byte1AA;
      bool  _byte1AB;
      bool  _byte1AC;
      bool  _byte1AD;
      bool  _byte1AE;
      bool  _byte1AF;

     
public:
      float m_heatAddWhenFire;
      float m_coolDownPerSec;
      float m_overheatPenalty;                
      bool  m_inheritHeatFromPrimary;         
protected:

      int   m_itemIndex;
      int   m_itemType;

public:
      float m_velocity;
      int   m_weaponType;
protected:
      int   m_weaponClass;
      bool  m_worksInWater;

     
public:
      std::string m_projectileTemplateName;
      std::string m_secondaryProjectileTemplateName;
      IObjectTemplate* m_projectileTemplate;
      IObjectTemplate* m_secondaryProjectileTemplate;

     
     
public:
      float m_keepProjectiles;

     
      bool  m_isSelectable;
     
     
     
     
     
      bool  m_canInternalHandleMessage;       
 
public:
      bool  m_isGasMask;                      
      bool  m_isNightVision;                  

      float m_deployAnimationTime;            
public:
      std::string m_blockInputOnRotBundle;
 
public:
      int   m_canFireGuiIndex;                
      int   m_cannotFireGuiIndex;             
     
      float m_cannotFireTimer;                
      float m_crosshairFireTime;              
};

}  
}  
}  

#endif  
