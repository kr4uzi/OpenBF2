/* RECON: partial */ #line 1 "Game/Objects/IPlayerControlObjectTemplate.h"
 
 
 
 
 

#ifndef GAME_OBJECTS_IPLAYERCONTROLOBJECTTEMPLATE_H
#define GAME_OBJECTS_IPLAYERCONTROLOBJECTTEMPLATE_H

#include <iosfwd>

#include "../../Core/IBase.h"
#include "../../Math/Mat4.h"
#include "../../Math/Vec3.h"

#include <string>

namespace dice {
namespace hfe {
namespace world {

 
 

#ifndef ENUMFWD_VehicleCategory
#define ENUMFWD_VehicleCategory
enum VehicleCategory {};
#endif


 
std::ostream& operator<<(std::ostream&, VehicleCategory);
std::istream& operator>>(std::istream&, VehicleCategory&);

#include "enumfwd/VehicleType.h"

 
 
 
std::istream& operator>>(std::istream&, VehicleType&);

#ifndef ENUMFWD_ToolTipType
#define ENUMFWD_ToolTipType
enum ToolTipType {};
#endif


#ifndef ENUMFWD_CameraShakeTriggers
#define ENUMFWD_CameraShakeTriggers
enum CameraShakeTriggers {};
#endif


class IPlayerControlObjectTemplate : public IBase
{
public:
    virtual void setPcoId(int) = 0;                                            
    virtual int getPcoId() = 0;                                                
    virtual void setPcoFlags(int) = 0;                                         
    virtual unsigned int getPcoFlags() const = 0;                              
    virtual void setVehicleCategory(VehicleCategory) = 0;                      
    virtual int getVehicleCategory() const = 0;                                
    virtual void setControlsCategory(VehicleCategory) = 0;                     
    virtual int getControlsCategory() const = 0;                               
    virtual void setVehicleType(VehicleType) = 0;                              
    virtual int getVehicleType() = 0;                                          
    virtual void setToolTipType(ToolTipType) = 0;                              
    virtual int getToolTipType() = 0;                                          

    virtual void setSoldierExitLocation(const Vec3&, const Vec3&) = 0;         
    virtual void setSoldierExitPosition(const Vec3&) = 0;                      
    virtual Vec3 getSoldierExitPosition() = 0;                                 
    virtual void setSoldierExitRotation(const Vec3&) = 0;                      
    virtual Vec3 getSoldierExitRotation() = 0;                                 
    virtual void setArtPos(bool) = 0;                                          
    virtual bool getArtPos() = 0;                                              

    virtual void setDirBarXScale(float) = 0;                                   
    virtual float getDirBarXScale() = 0;                                       
    virtual void setDirBarYScaleAbove(float) = 0;                              
    virtual float getDirBarYScaleAbove() = 0;                                  
    virtual void setDirBarYScaleBelow(float) = 0;                              
    virtual float getDirBarYScaleBelow() = 0;                                  
    virtual void setDirBarRotate(float) = 0;                                   
    virtual float getDirBarRotate() = 0;                                       
    virtual void setDirBarYScaleMin(float) = 0;                                
    virtual float getDirBarYScaleMin() = 0;                                    
    virtual void setDirBarYScaleMax(float) = 0;                                
    virtual float getDirBarYScaleMax() = 0;                                    

    virtual void setNameTagOffset(Vec3) = 0;                                   
    virtual const Vec3& getNameTagOffset() = 0;                                
    virtual void setRidingWithOffset(Vec3) = 0;                                
    virtual const Vec3& getRidingWithOffset() = 0;                             
    virtual void setRidingWithDistMod(float) = 0;                              
    virtual float getRidingWithDistMod() = 0;                                  
    virtual void setVehicleCameraShake(CameraShakeTriggers) = 0;               
    virtual int getVehicleCameraShake() = 0;                                   
    virtual void setVehicleFov(float) = 0;                                     
    virtual float getVehicleFov() = 0;                                         
    virtual void setSeatLeftRotationLimit(float) = 0;                          
    virtual float getSeatLeftRotationLimit() const = 0;                        
    virtual void setSeatRightRotationLimit(float) = 0;                         
    virtual float getSeatRightRotationLimit() const = 0;                       

    virtual void seatInformation(const std::string&, const Vec3&,
                                 const Vec3&) = 0;                             
    virtual void setSeatAnimationSystem(const std::string&) = 0;               
    virtual const std::string& getSeatAnimationSystem() = 0;                   
    virtual void setSeatParent(const std::string&) = 0;                        
    virtual const std::string& getSeatParent() const = 0;                      
    virtual void setSeatPosition(const Vec3&) = 0;                             
    virtual const Vec3& getSeatPosition() const = 0;                           
    virtual void setSeatRotation(const Vec3&) = 0;                             
    virtual const Vec3& getSeatRotation() const = 0;                           
    virtual const Mat4& getSeatTransformation() const = 0;                     
    virtual const std::string& getSoundFilter() const = 0;                     
    virtual void setSoundFilter(const std::string&) = 0;                       
    virtual float getListenerObstruction() const = 0;                          
    virtual void setListenerObstruction(float) = 0;                            
    virtual void setMaintainCameraOnExit(bool) = 0;                            
    virtual bool getMaintainCameraOnExit() = 0;                                
    virtual void setMaintainCameraOnEnter(bool) = 0;                           
    virtual bool getMaintainCameraOnEnter() = 0;                               
    virtual void setNeverDrawAs1p(bool) = 0;                                   
    virtual bool getNeverDrawAs1p() const = 0;                                 

protected:
    ~IPlayerControlObjectTemplate() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
