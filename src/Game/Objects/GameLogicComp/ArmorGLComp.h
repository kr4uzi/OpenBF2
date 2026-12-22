/* RECON: partial */ #line 1 "Game/Objects/GameLogicComp/ArmorGLComp.h"
 
 

#ifndef GAME_OBJECTS_GAMELOGICCOMP_ARMORGLCOMP_H      
#define GAME_OBJECTS_GAMELOGICCOMP_ARMORGLCOMP_H

#include <list>
#include <map>
#include <string>
#include <vector>

#include "IArmorGLComp.h"
#include "../../../Core/WeakPtr.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

class IPlayer;

namespace world {

class ArmorGLCompTemplate;
class DamageEffects;
class IObject;

class ArmorGLComp : public IArmorGLComp
{
public:
     
    struct HandledCollision
    {
        IObject* object;     
        float    timer;      
        int      first;      
    };

    explicit ArmorGLComp(ArmorGLCompTemplate* objectTemplate);
    virtual ~ArmorGLComp();                                                  

     
    virtual void  addRef();
    virtual int   getRef();                                                  
    virtual int   release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual unsigned int getInterfaceID() const;
    virtual void  init(IObject* object);
    virtual void  destroy();
    virtual void  setObject(IObject* object);
    virtual IObject* getObject() const;
    virtual bool  hasUpdate() const;                                         
    virtual void  handleUpdate(float deltaTime);                             
    virtual void  handleMessage(TemplateMessage message, IPlayer* player, bool flag);

     
    virtual void  setHitPoints(float hitPoints);
    virtual float getHitPoints();
    virtual void  damage(float amount, IPlayer* perpetrator);
    virtual void  heal(float amount);
    virtual void  revive(float amount);
    virtual void  setSoldierIsRevived();
    virtual bool  isSendingMessage();
    virtual bool  isDestroyed();
    virtual bool  isCriticalDamaged();
     
    virtual int   getStatus() const;
    virtual bool  collision();
    virtual bool  collision(int, int, IObject* other);                       
    virtual void      addColObject(IObject* object);
    virtual IObject** getColObjectList();
    virtual void      clearColObjectList();
    virtual bool      isInColList(IObject* object);
    virtual float getAngleMod();                                             
    virtual float getAttackDamage();                                         
    virtual bool  getDamageFromWater();
    virtual float getMaxHitPoints();
    virtual float getMaxWreckHitPoints();
    virtual float getSpeedMod();
    virtual float getExplosionForceMod();                                    
    virtual float getExplosionForceMax();                                    
    virtual bool  getCollisionWithWater();
    virtual int   getDefaultMaterial() const;
    virtual void  setLastCollisionHeight(float height);
    virtual float getLastCollisionHeight();
    virtual void  setLastHitMaterialIndex(int index);                        
    virtual int   getLastHitMaterialIndex();
    virtual int   getLastGroundHitMaterialIndex();
    virtual void  setLastHitBoneIndex(int index, bool force);
    virtual int   getLastHitBoneIndex() const;
    virtual void  setLastHitDirection(const Vec3& direction, bool force);
    virtual const Vec3& getLastHitDirection() const;
    virtual void  setLastHitPlace(Vec3 place);
    virtual const Vec3& getLastHitPlace();
    virtual void  setLastHitPlayer(IPlayer* player);                         
    virtual IPlayer* getLastHitPlayer();
    virtual void  setLastHitCanTK(bool canTK);
    virtual bool  getLastHitCanTK();
    virtual void  setLastHitWeapon(IObject* weapon);                         
    virtual IObject* getLastHitWeapon();
    virtual void  setLastHitVehicle(IObject* vehicle);                       
    virtual IObject* getLastHitVehicle();
    virtual void  setLastDamageType(int type);
    virtual int   getLastDamageType();
    virtual std::list<DamageFromPlayer>*  getDamageFromPlayers();
    virtual std::list<DamageFromPlayer>*  getVehicleDamageFromPlayers();
    virtual std::list<WeakPtr<IPlayer> >* getTeamDamagePlayers();
    virtual void  fullDestroy();
    virtual bool  isInsideRepairRadius(const Vec3& position);
    virtual bool  isInvunerable();                                           
    virtual bool  isSpectacularWreckArmorEffect(const std::string& name);
    virtual void  accumulateDamageNorm(float amount);
    virtual float getAccumulatedDamageNorm() const;
    virtual void  resetAccumulatedDamageNorm();
    virtual void  ClearEffects();                                            

     
     
     
     
    void  updateStatus(float hitPoints, bool notify);     
    void  damageCheckPerputrator(IPlayer*, float);        
    void  playEffect();                                   
    void  updateDestroy();
    void  onDestroyedObjectAI();
     
     
     
     
     
    void  updateStrategicObject(bool destroyed);
    bool  checkIfSpectacularHit(float amount);            
    void  updateWreckStatus();
     
     
    DamageEffects* getEffect(int state);
     
     
    DamageEffects* getWreckEffect(int state);
     
     
     
    void  reset();                                        
    void  setUseDestroyedCollision(IObject*, bool);       
    void  setUseDestroyedLodRecursive(IObject*, bool);    
    void  setUseDestroyedLod(bool, bool);                 
    void  UpdateWaterDamage(float);                       
    void  UpdateUpSideDownDamage(float);                  
    void  UpdateInWaterStatus();                          
    bool  isCloseToGround(Vec3& normal);                  
     
     
    void  ResetStrategicObject();
    void  destroyOrResetObject();                         
    void  StopAllEffects();                               
    void  _setHitPoints(float hitPoints);                 

     
     
     
    ArmorGLCompTemplate* getTemplateForSpawner() const /* RECON: unverified */ { return m_template; }

    friend class ArmorGLCompTemplate;
     
    friend class LightSource;

protected:
     
      volatile int                  m_refCount;              
      ArmorGLCompTemplate* m_template;
      IObject*             m_object;                
                                                              
                                                              
                                                              
      float m_hitPoints;                            
                                                              
      bool  m_sendingMessage;                       
      bool  m_destroyed;                            
      bool  m_criticallyDamaged;                    
      float m_lastCollisionHeight;                  
      int   m_lastHitMaterialIndex;                 
      int   m_lastGroundHitMaterialIndex;           
      WeakPtr<IPlayer> m_lastHitPlayer;             
      WeakPtr<IObject> m_lastHitWeapon;             
      WeakPtr<IObject> m_lastHitVehicle;            
      Vec3  m_lastHitPlace;                         
      float m_lastHitTimeout;                       
                                                              
                                                              
      bool  m_lastHitCanTK;                         
      int   m_lastHitBoneIndex;                     
      Vec3  m_lastHitDirection;                     
      bool  m_inDeepWater;                          
      bool  m_wasInWater;                           
      bool  m_collisionWithWater;                   
      bool  m_byte57;                               
                                                              
      bool  m_byte58;                               
      bool  m_byte59;                               
      bool  m_byte5A;                               
      int   m_status;                               
      float m_wreckTime;                            
      float m_destroyedTime;                        
      IObject* m_colObjects[16];                    
      float    m_colValues[16];                     
      int   m_colHead;                              
      int   m_colTail;                              
      float m_criticalDamageTimer;                  
                                                              
      float m_deepWaterDamageTimer;                 
      float m_waterDamageTimer;                     
     
     
     
     
      unsigned int m_effectIds[32];                 
                                                              
                                                              
                                                              
                                                              
      int  m_effectCount;                          
      std::map<int, DamageEffects*>* m_effects;    
      DamageEffects* m_lastDamageEffects;          
                                                              
                                                              
                                                              
                                                              
                                                              
      bool m_byte188;                              
                                                              
                                                              
                                                              
      unsigned int m_wreckEffectIds[32];           
      int  m_wreckEffectCount;                     
      std::map<int, DamageEffects*>* m_wreckEffects;    
      int  m_dword214;                             
      bool m_byte218;                              
      int  m_lastDamageType;                       
      std::list<DamageFromPlayer>  m_damageFromPlayers;
      std::list<DamageFromPlayer>  m_vehicleDamageFromPlayers;
      std::list<WeakPtr<IPlayer> > m_teamDamagePlayers;
      float m_dword22C;                            
                                                              
                                                              
      float m_dword230;                            
      unsigned int m_invulnerableUntilTick;        
      bool m_byte238;                              
                                                              
      bool m_pendingDestroy;                       
                                                              
                                                              
                                                              
      float m_previousHitPoints;                   
      float m_upSideDownTimer;                     
      bool  m_upSideDownLatch;                     
      float m_accumulatedDamageNorm;               
      float m_healAccumulated;                     
                                                              
                                                              
                                                              
                                                              
      std::map<int, std::vector<HandledCollision*>*> m_handledCollisions;    
      int   m_dword258;                            
      bool  m_byte25C;                             
                                                              
                                                              
                                                              
                                                              
                                                              
      float m_lastWaterCheckTime;                  
};

}  
}  
}  

#endif  
