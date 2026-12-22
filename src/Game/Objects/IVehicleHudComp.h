/* RECON: partial */ #line 1 "Game/Objects/IVehicleHudComp.h"
 
 
#ifndef GAME_OBJECTS_IVEHICLEHUDCOMP_H         
#define GAME_OBJECTS_IVEHICLEHUDCOMP_H

#include <cstdint>
#include <string>
#include "IObjectComponent.h"
#include "VehicleHudCompTemplate.h"           

namespace dice {
namespace hfe {
namespace world {

class IPostProcessComp;

class IVehicleHudComp : public IObjectComponent
{
public:
    virtual int  getGuiIndex(bool) = 0;                      
     
     
    virtual IPostProcessComp* getEnablePostProcessing(int) = 0;  
    virtual std::string getVehicleIcon(int) = 0;            
     
    virtual intptr_t getVehicleIconPtr(int) = 0;       
    virtual std::string getAbilityIcon(int) = 0;            
    virtual intptr_t getAbilityIconPtr(int) = 0;       
    virtual bool getShowOnCamMode(int) = 0;                 
    virtual void playingPantingSound(bool) = 0;              
    virtual bool getIsPlayingPantingSound() = 0;             
    virtual void playInjurySound() = 0;                      
    virtual VehicleHudIcons* getHudIcons() = 0;              
    virtual VehicleHudInfo*  getHudInfo() = 0;               
    virtual ~IVehicleHudComp() /* RECON: unverified */ {}                            
};

}  
}  
}  

#endif  
