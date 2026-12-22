#line 1 "AI/AIDLL/AI/AIKnowledge/BFInformationCourier.h"
 
 

#ifndef AI_AIDLL_AI_AIKNOWLEDGE_BFINFORMATIONCOURIER_H
#define AI_AIDLL_AI_AIKNOWLEDGE_BFINFORMATIONCOURIER_H

#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>

#include "../Main/AIDllTypes.h"
#include "IPIMobile.h"

namespace dice {
namespace hfe {
namespace ai {

 
 
class IAIInformationCourier
{
public:
    IAIInformationCourier();
    virtual ~IAIInformationCourier();
    virtual Information* getInformation(unsigned int handle) const = 0;          
    virtual bool isRealInformation(unsigned int handle) const = 0;               
    virtual void freeInformation(unsigned int handle) = 0;                       
    virtual void setInformation(unsigned int handle, Information* information) = 0;    
    virtual unsigned int registrateInformation(Information* information) = 0;    
    virtual WeaponInfo* getWeaponInfo(unsigned int handle) const = 0;            
    virtual void freeWeaponInfo(unsigned int handle) = 0;                        
    virtual void setWeaponInfo(unsigned int handle, WeaponInfo* weaponInfo) = 0;       
    virtual unsigned int registrateWeaponInfo(WeaponInfo* weaponInfo) = 0;       
    virtual void borrowArmament(unsigned int lender, unsigned int borrower) = 0;       
    virtual void resetArmament(unsigned int handle) = 0;                         
    virtual void saveCurrentPolygon(IAIObject* object) = 0;                      
    virtual void updateCurrentPolygon(IAIObject* object) = 0;                    
};

 
 
class BFInformationCourier : public IAIInformationCourier
{
public:
    BFInformationCourier();
    virtual ~BFInformationCourier();

     
    virtual Information* getInformation(unsigned int handle) const;
    virtual bool isRealInformation(unsigned int handle) const;
    virtual void freeInformation(unsigned int handle);
    virtual void setInformation(unsigned int handle, Information* information);
    virtual unsigned int registrateInformation(Information* information);
    virtual WeaponInfo* getWeaponInfo(unsigned int handle) const;
    virtual void freeWeaponInfo(unsigned int handle);
    virtual void setWeaponInfo(unsigned int handle, WeaponInfo* weaponInfo);
    virtual unsigned int registrateWeaponInfo(WeaponInfo* weaponInfo);
    virtual void borrowArmament(unsigned int lender, unsigned int borrower);
    virtual void resetArmament(unsigned int handle);
    virtual void saveCurrentPolygon(IAIObject* object);
    virtual void updateCurrentPolygon(IAIObject* object);

private:
     
     
     
     
     
     
      IAIObject*          m_savedObject;
      IPIMobile::ValidPos m_saved[3];  
};

}  
}  
}  

#endif  
