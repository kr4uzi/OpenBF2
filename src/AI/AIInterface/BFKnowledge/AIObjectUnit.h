#line 1 "AI/AIInterface/BFKnowledge/AIObjectUnit.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTUNIT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_AIOBJECTUNIT_H

#include "IAIObjectPlugIn.h"

namespace dice {
namespace hfe {
namespace ai {

class AITemplateUnit;

class AIObjectUnit : public IAIObjectUnit
{
public:
    AIObjectUnit(IAIObject* object, AITemplateUnit* aiTemplate);
    virtual ~AIObjectUnit();

    virtual int getId() const;                                   
    virtual void createInformationPlugIn(unsigned int handle, bool real);    
    virtual void init();                                         
    virtual void update();                                       

    virtual int getAmmo() const;                                 
    virtual int getMaxAmmo() const;                              
    virtual const int* getBattleStrengths() const;               
    virtual const int* getStrategicStrengths() const;            
    virtual int getBattleStrength(int index) const;              
    virtual int getStrategicStrength(int index) const;           
    virtual void setBattleStrength(int index, int value);        
    virtual void setStrategicStrength(int index, int value);     
    virtual int getEquipmentType() const;                        
    virtual bool useNoPathfindingToGetToObject() const;          
    virtual bool hasExposedSoldier() const;                      
    virtual bool getAlwaysTargetSoldier() const;                 
    virtual bool isOccupied() const;                             
    virtual float getCullDistance() const;                       
    virtual float getCullDistanceSqr() const;                    
    virtual float getEntryRadius() const;                        
    virtual IAIObject* getOccupier() const;                      
    virtual IAIObject* getOccupiedObject() const;                
    virtual double getLastPlayerPossesionTime() const;           
    virtual void setLastPlayerPossesionTime(double time);        
    virtual int getTeamLock() const;                             
    virtual bool mustBorrowArmament(IAIObject* vehicle) const;   
    virtual int getOccupyingPlayerId() const;                    
    virtual io::PlayerInputMap getSelectKey() const;             
    virtual void setMissileLockStatus(int status);               
    virtual int getMissileLockStatus() const;                    
    virtual const Vec3& getEntryPositionOfNonMobile() const;     

private:
     
     
    friend class AITemplateUnit;

      AITemplateUnit* m_template;
      int* m_battleStrengths;
      int* m_strategicStrengths;
      double m_lastPlayerPossesionTime;
      int m_missileLockStatus;
      int m_maxAmmo;
      Vec3 m_entryPositionOfNonMobile;
};

}  
}  
}  

#endif  
