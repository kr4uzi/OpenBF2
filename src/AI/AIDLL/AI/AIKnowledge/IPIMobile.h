/* RECON: partial */ #line 1 "AI/AIDLL/AI/AIKnowledge/IPIMobile.h"
 
 
#ifndef AI_AIDLL_AI_AIKNOWLEDGE_IPIMOBILE_H
#define AI_AIDLL_AI_AIKNOWLEDGE_IPIMOBILE_H

#include "../../../../Math/Vec3.h"
#include "InformationPlugIn.h"

namespace dice {
namespace hfe {
namespace ai {

class BFInformationCourier;
class IPIMobileKnown;

class IPIMobile : public InformationPlugIn
{
public:
     
     
    struct ValidPos
    {
        unsigned int polygon;
        unsigned int island;     
        Vec3 position;
    };

    explicit IPIMobile(Information* information);
    virtual ~IPIMobile();                                                

    virtual int getType();                                               
    virtual void setTime();                                              
    virtual void setTime(double time) = 0;                               
    virtual void setHasContact() = 0;                                    
    virtual void setLostContact() = 0;                                   
    virtual const Vec3& getSpeed() = 0;                                  
    virtual const Vec3& getRotationalSpeed() = 0;                        
    virtual CoordinateScalar getSpeedMagnitude() = 0;                    
    virtual float getSoundSphereRadius() const = 0;                      
    virtual void getPositionEstimate(Vec3& position) = 0;                
    virtual void getPositionEstimate(double time, Vec3& position) = 0;   
    virtual unsigned int getSector() const = 0;                          
    virtual int getLastPassedPortal() const = 0;                         
    virtual void setLastValidInfantryPos(const ValidPos& position) = 0;  
    virtual void setLastValidVehiclePos(const ValidPos& position) = 0;   

    int getVehicleNumber() const;
    float getMaxSpeed();
    float getTurnRadius();
    float getDrag();
    float getCoverSearchRadius();
    float getSoundSphereRadiusMax() const;
    float getSoundSphereRadiusMin() const;
    float getHearingProbabilityMax() const;
    float getHearingProbabilityMin() const;
    bool isTurnable() const;
    float getAvoidCollisionLookAhead() const;
    float getSprintStamina() const;

     
     
     
     
    const ValidPos& getLastValidInfantryPos() const /* RECON: unverified */ { return m_lastValidInfantryPos; }
    const ValidPos& getLastValidPosition() const;
    const ValidPos& getLastValidPosition(int vehicleNumber) const;
    void setLastValidInfantryPosInternal(const ValidPos& position);
    void setLastValidVehiclePosInternal(const ValidPos& position);
    void setLastValidVehiclePosInternal(const ValidPos& first, const ValidPos& second,
                                        bool useFirst);
    void setLastValidPositions(const ValidPos& infantry, const ValidPos& firstVehicle,
                               const ValidPos& secondVehicle);

protected:
      ValidPos m_lastValidInfantryPos;
      ValidPos m_lastValidVehiclePosA;
      ValidPos m_lastValidVehiclePosB;
     
      bool m_useFirstVehicleValidPos;

private:
    friend class BFInformationCourier;
    friend class IPIMobileKnown;
};

}  
}  
}  

#endif  
