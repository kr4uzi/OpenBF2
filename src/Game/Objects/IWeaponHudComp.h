/* RECON: partial */ #line 1 "Game/Objects/IWeaponHudComp.h"
 
 
#ifndef GAME_OBJECTS_IWEAPONHUDCOMP_H
#define GAME_OBJECTS_IWEAPONHUDCOMP_H
#include "IObjectComponent.h"
#include <string>
namespace dice { namespace hfe { namespace world {

#ifndef ENUMFWD_WarningState
#define ENUMFWD_WarningState
enum WarningState {};
#endif
  
struct WeaponHudIcons;
struct WeaponHudInfo;  
class IWeaponHudComp : public IObjectComponent {
public:
    virtual int getGuiIndex(bool) = 0;                
    virtual std::string getCrossHairIcon() = 0;       
    virtual void setLockState(WarningState) = 0;      
    virtual void playOverheatSound() = 0;             
    virtual bool getShowOnCamMode(int) = 0;           
    virtual WeaponHudIcons* getHudIcons() = 0;        
    virtual WeaponHudInfo* getHudInfo() = 0;          
    virtual ~IWeaponHudComp() /* RECON: unverified */ {}                      
    virtual WarningState getLockState() = 0;          
};
} } }
#endif
