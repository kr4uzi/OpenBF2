/* RECON: partial */ #line 1 "Game/Objects/IAbilityHudComp.h"
 
 
 
#ifndef GAME_OBJECTS_IABILITYHUDCOMP_H
#define GAME_OBJECTS_IABILITYHUDCOMP_H
#include "IObjectComponent.h"
namespace dice { namespace hfe { namespace world {
struct AbilityHudInfo;  
class IAbilityHudComp : public IObjectComponent {
public:
    virtual AbilityHudInfo* getHudInfo() = 0;  
    virtual void setHealingActive(bool) = 0;  
    virtual void setRepairingActive(bool) = 0;  
    virtual void setAmmoActive(bool) = 0;  
    virtual void setGetHealActive(bool) = 0;  
    virtual void setGetRepairActive(bool) = 0;  
    virtual void setGetAmmoActive(bool) = 0;  
    virtual bool isPlayingHealSound() const = 0;  
    virtual bool isPlayingRepairSound() const = 0;  
    virtual bool isPlayingAmmoSound() const = 0;  
    virtual void forceStopAllSound() = 0;  
protected:
     
     
    ~IAbilityHudComp() /* RECON: unverified */ {}
};
} } }
#endif
