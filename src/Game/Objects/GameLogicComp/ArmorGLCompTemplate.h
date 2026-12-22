#line 1 "Game/Objects/GameLogicComp/ArmorGLCompTemplate.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_ARMORGLCOMPTEMPLATE_H      
#define GAME_OBJECTS_ARMORGLCOMPTEMPLATE_H

#include <map>
#include <string>
#include <vector>

#include "DamageEffects.h"

#include "../CompTemplateInterfaces.h"
#include "../../../IO/Console/IConsoleSaveable.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IObjectComponent;

 
 
 
struct RepairPoint
{
    Vec3  position;
    float radius;
};

 
 
class ArmorGLCompTemplate : public IArmorGLCompTemplate, public io::IConsoleSaveable
{
public:
     
     
    ArmorGLCompTemplate();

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
    virtual void  setWreckHitPoints(float);            virtual float getWreckHitPoints();
    virtual void  setHitPoints(float);                 virtual float getHitPoints();
    virtual void  setMaxHitPoints(float);              virtual float getMaxHitPoints();
    virtual void  setAttackDamage(float);              virtual float getAttackDamage();
    virtual void  setAngleMod(float);                  virtual float getAngleMod();
    virtual void  setSpeedMod(float);                  virtual float getSpeedMod();
    virtual void  setExplosionRadius(float);           virtual float getExplosionRadius();
    virtual void  setExplosionDamage(float);           virtual float getExplosionDamage();
    virtual void  setExplosionMaterial(int);           virtual int   getExplosionMaterial();
    virtual void  setExplosionForce(float);            virtual float getExplosionForce();
    virtual void  setExplosionForceMax(float);         virtual float getExplosionForceMax();
    virtual void  setExplosionForceMod(float);         virtual float getExplosionForceMod();
    virtual void  setWreckExplosionRadius(float);      virtual float getWreckExplosionRadius();
    virtual void  setWreckExplosionDamage(float);      virtual float getWreckExplosionDamage();
    virtual void  setWreckExplosionMaterial(int);      virtual int   getWreckExplosionMaterial();
    virtual void  setWreckExplosionForce(float);       virtual float getWreckExplosionForce();
    virtual void  setWreckExplosionForceMax(float);    virtual float getWreckExplosionForceMax();
    virtual void  setWreckExplosionForceMod(float);    virtual float getWreckExplosionForceMod();
    virtual void  setHpLostWhileCriticalDamage(float); virtual float getHpLostWhileCriticalDamage();
    virtual void  setHpLostWhileUpSideDown(float);     virtual float getHpLostWhileUpSideDown();
    virtual void  setHpLostWhileInWater(float);        virtual float getHpLostWhileInWater();
    virtual void  setHpLostWhileInDeepWater(float);    virtual float getHpLostWhileInDeepWater();
    virtual void  setWaterDamageDelay(float);          virtual float getWaterDamageDelay();
    virtual void  setDeepWaterDamageDelay(float);      virtual float getDeepWaterDamageDelay();
    virtual void  setWaterLevel(float);                virtual float getWaterLevel();
    virtual void  setDeepWaterLevel(float);            virtual float getDeepWaterLevel();
    virtual void  setCanBeRepairedWhenWreck(bool);     virtual bool  getCanBeRepairedWhenWreck();
    virtual void  setCriticalDamage(float);            virtual float getCriticalDamage();
    virtual void  setTimeToStayAsWreck(float);         virtual float getTimeToStayAsWreck();
    virtual void  setTimeToStayAfterDestroyed(float);  virtual float getTimeToStayAfterDestroyed();
    virtual void  setAlignLastEffectToHitDirection(bool);
    virtual bool  getAlignLastEffectToHitDirection();
    virtual void  addArmorEffect(int, const std::string&, const Vec3&, const Vec3&);
    virtual void  addArmorEffectSpectacular(int, const std::string&, const Vec3&, const Vec3&);
    virtual void  addWreckArmorEffect(int, const std::string&, const Vec3&, const Vec3&);
    virtual void  setDefaultMaterial(int);             virtual int   getDefaultMaterial() const;
    virtual void  setWreckDelay(float);                virtual float getWreckDelay();
    virtual void  setHideChildrenOnSpectacularDeath(bool);
    virtual bool  getHideChildrenOnSpectacularDeath();
    virtual void  setDestroyOnSpectacularDeath(bool);  virtual bool  getDestroyOnSpectacularDeath();
    virtual void  setCanBeDestroyed(bool);             virtual bool  getCanBeDestroyed();
    virtual void  setShowDamageAsDirt(float);          virtual float getShowDamageAsDirt() const;
    virtual void  setUseMMOnDeath(bool);               virtual bool  getUseMMOnDeath();
    virtual ~ArmorGLCompTemplate();
    virtual bool  makeScript(io::IStream*);

     
    void preCache();
    void addRepairPoint(const Vec3& position, float radius);

     
     
    void addEffect(std::string name, Vec3 position, Vec3 direction,
                   int damageState, bool spectacular);
    void addWreckEffect(std::string name, Vec3 vec, int damageState);


    friend class ArmorGLComp;    

protected:
      volatile int   m_refCount;

     
     
      bool  m_needsBuild;                     
      bool  m_alignLastEffectToHitDirection;
      bool  _byteE;
      bool  _byteF;

     
     
     
      std::map<int, DamageEffects*> m_damageEffects;         
       
      std::map<int, DamageEffects*> m_wreckDamageEffects;    
       

     
      std::vector<std::string> m_queuedEffectNames;    
      std::vector<bool>        m_queuedEffectFlags;    
     
      std::vector<Vec3> m_queuedEffectPos;        
      std::vector<Vec3> m_queuedEffectDir;        
      std::vector<int>  m_queuedEffectStates;     

      std::vector<std::string> m_queuedWreckNames;    
      std::vector<Vec3>        m_queuedWreckVecs;     
     
     
      std::vector<Vec3> m_queuedWreckDirs;
      std::vector<int>  m_queuedWreckValues;     

      float m_showDamageAsDirt;

     
      float m_wreckHitPoints;
      float m_hitPoints;
      float m_maxHitPoints;
      float m_maxWreckHitPoints;

      float m_attackDamage;
      float m_angleMod;
      float m_speedMod;
      int   m_defaultMaterial;

     
      float m_explosionRadius;
      float m_explosionDamage;
      int   m_explosionMaterial;
      float m_explosionForce;
      float m_explosionForceMod;
      float m_explosionForceMax;

     
      float m_wreckExplosionRadius;
      float m_wreckExplosionDamage;
      int   m_wreckExplosionMaterial;
      float m_wreckExplosionForce;
      float m_wreckExplosionForceMod;
      float m_wreckExplosionForceMax;

     
      float m_hpLostWhileCriticalDamage;
      float m_hpLostWhileUpSideDown;
      float m_hpLostWhileInWater;
      float m_hpLostWhileInDeepWater;
      float m_waterDamageDelay;
      float m_deepWaterDamageDelay;
      float m_waterLevel;
      float m_deepWaterLevel;

      bool  m_canBeRepairedWhenWreck;
      bool  _byte111;                         
      bool  _byte112;
      bool  _byte113;

      float m_criticalDamage;
      int   _dword118;                        

     
      float m_timeToStayAsWreck;
      float m_timeToStayAfterDestroyed;
      float m_wreckDelay;

      bool  m_hideChildrenOnSpectacularDeath;
      bool  m_destroyOnSpectacularDeath;
      bool  m_canBeDestroyed;
      bool  m_useMMOnDeath;

     
     
     
     
     
      std::vector<RepairPoint> m_repairPoints;    
};

}  
}  
}  

#endif  
