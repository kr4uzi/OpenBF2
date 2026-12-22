/* RECON: partial */ #line 1 "Game/Objects/ISoldier.h"
 
 
 

#ifndef GAME_OBJECTS_ISOLDIER_H      
#define GAME_OBJECTS_ISOLDIER_H

#include <string>

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {

struct Mat4;

namespace world {

class IObject;
class IPlayer;
class Kit;

 
enum SoldierPose
{
    SoldierPose_Stand  = 0,    
    SoldierPose_Crouch = 1,
    SoldierPose_Prone  = 2,    
    SoldierPose_Swim   = 3
};

class ISoldier : public IBase
{
public:
     
    virtual bool testIfValidTransformation(SoldierPose pose, const Mat4& transform, bool) = 0;   
    virtual IObject* getActiveWeapon(int index) const = 0;                    
    virtual int  getActiveItemIndex() = 0;                                    
#if defined(_MSC_VER)
     
     
    virtual int addItem(const std::string& templateName, int index) = 0;      
#endif
    virtual bool addItem(IObject* item, int index) = 0;                       
    virtual IObject* getItem(int index) = 0;                                  
     
    virtual IObject* removeItem(int index) = 0;                               
    virtual IObject* removeItem(IObject* item) = 0;                           
    virtual IObject* getUsedVehicle() const = 0;                              
    virtual IPlayer* getOccupingPlayer() const = 0;                           
    virtual SoldierPose getPose() const = 0;                                  
    virtual SoldierPose getRequestedPose() const = 0;                         
    virtual void executePoseChange() = 0;                                     
    virtual bool getIsNewPoseRequested() const = 0;                           
     
    virtual bool enableItem(char index) = 0;                                  
    virtual void disableItem(char index) = 0;                                 
     
     
#if defined(_MSC_VER)
     
     
    virtual bool isNotFireingOrHaveRecoil() = 0;                              
#else
     
    virtual bool isNotFireingOrHaveRecoil() = 0;                              
    virtual int addItem(const std::string& templateName, int index) = 0;      
#endif
    virtual Kit* getKit() = 0;                                                
    virtual int  getKitType() const = 0;                                      
    virtual int  getLastContactMaterial() const = 0;                          
    virtual void bulletFlyBy(IObject* projectile, const Vec3& a, const Vec3& b) = 0;   
    virtual void dropWeaponFx(bool, Vec3&, int) = 0;                          
    virtual float getSoldierRadius() const = 0;                               
    virtual float getStandingHeight() const = 0;                              
     
    virtual Vec3 getLowestVisiblePosition() const = 0;                        
    virtual bool getIsSkyDiving() const = 0;                                  
    virtual void setLadderId(unsigned int id) = 0;                            
    virtual unsigned int getLadderId() const = 0;                             
    virtual void setZiplineId(unsigned int id) = 0;                           
    virtual unsigned int getZiplineId() const = 0;                            
    virtual void setGrapplingHookId(unsigned int id) = 0;                     
    virtual unsigned int getGrapplingHookId() const = 0;                      
    virtual void setReadyToClimbTime(float t) = 0;                            
    virtual void increaseSoldierCameraTransformation(float dx, float dy) = 0; 
    virtual float getCurrentAbility() const = 0;                              
    virtual void setCurrentAbility(float a) = 0;                              
     
     
    virtual bool taxAbility(float amount) = 0;                                
    virtual const Vec3& getNameTagOffset() = 0;                               
    virtual float getFireDelayAfterJump() const = 0;                          
    virtual bool getCanFireWeapon() const = 0;                                
protected:
    ~ISoldier() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
