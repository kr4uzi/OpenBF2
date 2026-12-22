/* RECON: partial */ #line 1 "Game/Objects/GameLogicComp/IArmorGLComp.h"
 
 
 
 

#ifndef GAME_OBJECTS_GAMELOGICCOMP_IARMORGLCOMP_H      
#define GAME_OBJECTS_GAMELOGICCOMP_IARMORGLCOMP_H

#include <list>
#include <string>

#include "../IObjectComponent.h"
#include "../../../Core/WeakPtr.h"
#include "../../../Math/Vec3.h"

namespace dice {
namespace hfe {

class IPlayer;

namespace world {

class IObject;

 
 
 
 
 
struct DamageFromPlayer
{
     
     
    DamageFromPlayer(IPlayer* player, float amount, double worldTime);

    WeakPtr<IPlayer> player;     
    float            amount;     
    double           worldTime;  
};

class IArmorGLComp : public IObjectComponent            
{
public:
     
    virtual void  setHitPoints(float hitPoints) = 0;                         
    virtual float getHitPoints() = 0;                                        
    virtual void  damage(float amount, IPlayer* perpetrator) = 0;            
    virtual void  heal(float amount) = 0;                                    
    virtual void  revive(float amount) = 0;                                  
    virtual void  setSoldierIsRevived() = 0;                                 
    virtual bool  isSendingMessage() = 0;                                    
    virtual bool  isDestroyed() = 0;                                         
                                                                             
    virtual bool  isCriticalDamaged() = 0;                                   
    virtual int   getStatus() const = 0;                                     
    virtual bool  collision() = 0;                                           
                                                                             
    virtual bool  collision(int, int, IObject* other) = 0;                   
                                                                             

     
    virtual void      addColObject(IObject* object) = 0;                     
    virtual IObject** getColObjectList() = 0;                                
                                                                             
    virtual void      clearColObjectList() = 0;                              
    virtual bool      isInColList(IObject* object) = 0;                      

     
    virtual float getAngleMod() = 0;                                         
    virtual float getAttackDamage() = 0;                                     
    virtual bool  getDamageFromWater() = 0;                                  
    virtual float getMaxHitPoints() = 0;                                     
    virtual float getMaxWreckHitPoints() = 0;                                
    virtual float getSpeedMod() = 0;                                         
    virtual float getExplosionForceMod() = 0;                                
    virtual float getExplosionForceMax() = 0;                                
    virtual bool  getCollisionWithWater() = 0;                               
    virtual int   getDefaultMaterial() const = 0;                            

     
    virtual void  setLastCollisionHeight(float height) = 0;                  
    virtual float getLastCollisionHeight() = 0;                              
    virtual void  setLastHitMaterialIndex(int index) = 0;                    
    virtual int   getLastHitMaterialIndex() = 0;                             
    virtual int   getLastGroundHitMaterialIndex() = 0;                       
    virtual void  setLastHitBoneIndex(int index, bool force) = 0;            
    virtual int   getLastHitBoneIndex() const = 0;                           
    virtual void  setLastHitDirection(const Vec3& direction, bool force) = 0;    
    virtual const Vec3& getLastHitDirection() const = 0;                     
    virtual void  setLastHitPlace(Vec3 place) = 0;                           
                                                                             
    virtual const Vec3& getLastHitPlace() = 0;                               
    virtual void  setLastHitPlayer(IPlayer* player) = 0;                     
    virtual IPlayer* getLastHitPlayer() = 0;                                 
    virtual void  setLastHitCanTK(bool canTK) = 0;                           
    virtual bool  getLastHitCanTK() = 0;                                     
    virtual void  setLastHitWeapon(IObject* weapon) = 0;                     
    virtual IObject* getLastHitWeapon() = 0;                                 
    virtual void  setLastHitVehicle(IObject* vehicle) = 0;                   
    virtual IObject* getLastHitVehicle() = 0;                                
    virtual void  setLastDamageType(int type) = 0;                           
    virtual int   getLastDamageType() = 0;                                   

     
    virtual std::list<DamageFromPlayer>*  getDamageFromPlayers() = 0;         
    virtual std::list<DamageFromPlayer>*  getVehicleDamageFromPlayers() = 0;  
    virtual std::list<WeakPtr<IPlayer> >* getTeamDamagePlayers() = 0;         

     
    virtual void  fullDestroy() = 0;                                         
    virtual bool  isInsideRepairRadius(const Vec3& position) = 0;            
    virtual bool  isInvunerable() = 0;                                       
                                                                             
    virtual bool  isSpectacularWreckArmorEffect(const std::string& name) = 0;    
    virtual void  accumulateDamageNorm(float amount) = 0;                    
    virtual float getAccumulatedDamageNorm() const = 0;                      
    virtual void  resetAccumulatedDamageNorm() = 0;                          
    virtual void  ClearEffects() = 0;                                        
                                                                             

     
    virtual ~IArmorGLComp() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
