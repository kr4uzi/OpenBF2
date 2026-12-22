/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/IAIObjectPlugIn.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_IAIOBJECTPLUGIN_H
#define AI_AIINTERFACE_BFKNOWLEDGE_IAIOBJECTPLUGIN_H

#include <vector>

#include "IAIObject.h"
#include "../../../IO/Input/Input.h"             

namespace dice {
namespace hfe {

class BoundingBox;            
struct LocalBoundingBox;      
class IPlanePolygon;        

namespace ai {

class IWeapon;

 
class IAIObjectPlugIn
{
public:
     
    virtual ~IAIObjectPlugIn() {}                                                 
     
    virtual int getId() const = 0;                                               
     
     
    virtual void createInformationPlugIn(unsigned int handle, bool real) = 0;    
    virtual void init() = 0;                                                     
    virtual void update() = 0;                                                   
};

 
class IAIObjectArmament : public IAIObjectPlugIn
{
public:
     
    explicit IAIObjectArmament(IAIObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual ~IAIObjectArmament() = 0;

    virtual int isAntiAircraft() const = 0;                                      
     
    virtual int getActiveWeapon() const = 0;                                     
    virtual void setActiveWeapon(unsigned int index, int side) = 0;              
    virtual IWeapon* getWeapon(unsigned int index) const = 0;                    
    virtual void setLastFiredWeapon() = 0;                                       
    virtual IWeapon* getLastFiredWeapon() const = 0;                             
    virtual const std::vector<IWeapon*>& getWeapons() const = 0;                 
    virtual int getWeaponIdFromActivationId(int activation, int fire) const = 0;     
    virtual bool rearm(IWeapon* weapon, float amount, int side) = 0;             
    virtual bool getProjectilePosition(Vec3& out) const = 0;                     
    virtual bool getProjectileSpeed(Vec3& out) const = 0;                        

protected:
      IAIObject* m_object;
};

inline IAIObjectArmament::~IAIObjectArmament() /* RECON: unverified */ {}

 
 
 
class IAIObjectControlInfo : public IAIObjectPlugIn
{
public:
    explicit IAIObjectControlInfo(IAIObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual ~IAIObjectControlInfo() /* RECON: unverified */ {}

    virtual unsigned long long getDriveControls() const = 0;                     
    virtual io::PlayerInputMap getDriveThrottleControl() const = 0;              
    virtual io::PlayerInputMap getDriveTurnControl() const = 0;                  
    virtual unsigned long long getAimControls() const = 0;                       
    virtual io::PlayerInputMap getAimVerticalControl() const = 0;                
    virtual io::PlayerInputMap getAimHorizontalControl() const = 0;              
    virtual unsigned long long getLookControls() const = 0;                      
    virtual io::PlayerInputMap getLookVerticalControl() const = 0;               
    virtual io::PlayerInputMap getLookHorizontalControl() const = 0;             
    virtual float getThrottleSensitivity() const = 0;                            
    virtual float getPitchSensitivity() const = 0;                               
    virtual float getRollSensitivity() const = 0;                                
    virtual float getYawSensitivity() const = 0;                                 
    virtual float getProportionalConstant() const = 0;                           
    virtual float getDerivativeConstant() const = 0;                             
    virtual float getAngleSpeedConstant() const = 0;                             
    virtual float getThrottleLookAhead() const = 0;                              
    virtual float getPitchLookAhead() const = 0;                                 
    virtual float getRollLookAhead() const = 0;                                  
    virtual float getYawLookAhead() const = 0;                                   
    virtual float getThrottleScale() const = 0;                                  
    virtual float getPitchScale() const = 0;                                     
    virtual float getRollScale() const = 0;                                      
    virtual float getYawScale() const = 0;                                       
    virtual float getLookVerticalSensitivity() const = 0;                        
    virtual float getLookHorizontalSensitivity() const = 0;                      
    virtual float getLookVerticalLookAhead() const = 0;                          
    virtual float getLookHorizontalLookAhead() const = 0;                        
    virtual float getLookVerticalScale() const = 0;                              
    virtual float getLookHorizontalScale() const = 0;                            
    virtual float getMaxSpeedBumpinessFallOff() const = 0;                       
    virtual float getCameraRelativeDofRotationOffset() const = 0;                
    virtual const Vec3& getCameraRelativeMinRotation() const = 0;                
    virtual const Vec3& getCameraRelativeMaxRotation() const = 0;                
    virtual void getCameraRelativeRotation(Vec3& out) const = 0;                 
    virtual const Mat4& getCameraTransformation() const = 0;                     
    virtual void getCameraBaseTransformation(Mat4& out) const = 0;               
    virtual void getCameraBaseRight(Vec3& out) const = 0;                        
    virtual void getCameraBaseUp(Vec3& out) const = 0;                           
    virtual void getCameraBaseDof(Vec3& out) const = 0;                          
    virtual void getCameraBasePos(Vec3& out) const = 0;                          
    virtual bool validateCameraDirection(const Vec3& direction) const = 0;       
    virtual bool validateCameraDirectionYaw(const Vec3& direction) const = 0;    
    virtual bool validateCameraDirectionPitch(const Vec3& direction) const = 0;  
    virtual bool validateCameraDirectionByPos(const Vec3& position) const = 0;   
    virtual float getMaxClimbAngle() const = 0;                                  
    virtual float getMaxRollAngle() const = 0;                                   
    virtual io::PlayerInputMap getDriveRollControl() const = 0;                  
    virtual io::PlayerInputMap getDrivePitchControl() const = 0;                 
    virtual io::PlayerInputMap getAimThrottleControl() const = 0;                
    virtual io::PlayerInputMap getAimRollControl() const = 0;                    

protected:
      IAIObject* m_object;
};

 
class IAIObjectCover : public IAIObjectPlugIn
{
public:
     
    explicit IAIObjectCover(IAIObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual ~IAIObjectCover() /* RECON: unverified */ {}

     
     
    virtual IPlanePolygon* getObjectOutline(Mat4& transformation) = 0;           
    virtual IPlanePolygon* getObjectOutline() = 0;                               
    virtual IPlanePolygon* getLocalObjectOutline() = 0;                          
    virtual float getCoverValue() const = 0;                                     
    virtual float getHeight() const = 0;                                         
    virtual float getTransparency() const = 0;                                   
    virtual unsigned int getPortalCount() const = 0;                             
    virtual unsigned int getPortalVertexCount(unsigned int portal) const = 0;    
    virtual const Vec3& getPortalVertex(unsigned int portal, unsigned int vertex) const = 0;   
    virtual void getPortal(unsigned int portal, std::vector<Vec3>& out) const = 0;   
    virtual const Vec3& getPortalCenter(unsigned int portal) const = 0;          
    virtual const Vec3& getPortalNormal(unsigned int portal) const = 0;          
    virtual float getPortalXZExtentR(unsigned int portal) const = 0;             
    virtual float getPortalXZExtentL(unsigned int portal) const = 0;             
    virtual int getPathfindingPlaneCount() const = 0;                            
    virtual const Vec3& getPathfindingPlaneCorner(int plane, int corner) const = 0;   

protected:
      IAIObject* m_object;
};

 
class IAIObjectMobile : public IAIObjectPlugIn
{
public:
    explicit IAIObjectMobile(IAIObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual ~IAIObjectMobile() /* RECON: unverified */ {}

    virtual const Vec3& getSpeed() = 0;                                          
    virtual const Vec3& getRotationalSpeed() = 0;                                
    virtual float getSpeedMagnitude() = 0;                                       
    virtual int getVehicleNumber() const = 0;                                    
    virtual float getMaxSpeed() const = 0;                                       
    virtual float getTurnRadius() const = 0;                                     
    virtual float getDrag() const = 0;                                           
    virtual float getCoverSearchRadius() const = 0;                              
    virtual float getLodHeight() const = 0;                                      
    virtual bool isTurnable() const = 0;                                         
    virtual float getSoundSphereRadius() const = 0;                              
    virtual float getSoundSphereRadiusMin() const = 0;                           
    virtual float getSoundSphereRadiusMax() const = 0;                           
    virtual float getHearingProbabilityMax() const = 0;                          
    virtual float getHearingProbabilityMin() const = 0;                          
    virtual float getAvoidCollisionLookAhead() const = 0;                        
    virtual IAIObject* getSector() const = 0;                                    
    virtual int getLastPassedPortal() const = 0;                                 
    virtual void positionChanged() = 0;                                          
    virtual float getSprintStamina() const = 0;                                  

protected:
      IAIObject* m_object;
};

 
class IAIObjectPhysical : public IAIObjectPlugIn
{
public:
     
    explicit IAIObjectPhysical(IAIObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual ~IAIObjectPhysical() /* RECON: unverified */ {}

    virtual float getHealth() = 0;                                               
    virtual float getMaxHealth() const = 0;                                      
    virtual float getMass() const = 0;                                           
    virtual float getVolume() const = 0;                                         
    virtual float getArmour(const Vec3& direction) const = 0;                    
    virtual float getBestArmour() const = 0;                                     
    virtual const LocalBoundingBox* getLocalBoundingBox() const = 0;             
     
    virtual BoundingBox* getCurrentBoundingBox() = 0;                            
    virtual BoundingBox* getBoundingBox(const Mat4& transformation) = 0;         
    virtual float getRadius() const = 0;                                         
    virtual Vec3 getSphereLocalOffset() const = 0;                               
    virtual float getSmallestRadius() const = 0;                                 
    virtual float getSubSpheres2d(std::vector<Vec2>& out) const = 0;             
    virtual int getStrType() const = 0;                                          
    virtual bool isTouchingTerrain(Vec3& out) const = 0;                         
    virtual bool isInAir() const = 0;                                            
    virtual bool isInWater() const = 0;                                          
    virtual int getMaterial() const = 0;                                         
    virtual float getManDownTimeLeft() const = 0;                                
    virtual float getMaxManDownTime() const = 0;                                 
    virtual bool getManDown() const = 0;                                         
    virtual bool doesAffectPathfinding() const = 0;                              
    virtual int getMapPosId() const = 0;                                         
    virtual bool enablePhysics(int side) = 0;                                    
    virtual bool disablePhysics(int side) = 0;                                   
    virtual bool hasPhysicsEnabled() = 0;                                        

protected:
      IAIObject* m_object;
};

 
class IAIObjectUnit : public IAIObjectPlugIn
{
public:
    explicit IAIObjectUnit(IAIObject* object) : m_object(object) /* RECON: unverified */ {}
    virtual ~IAIObjectUnit() /* RECON: unverified */ {}

    virtual int getAmmo() const = 0;                                             
    virtual int getMaxAmmo() const = 0;                                          
    virtual const int* getBattleStrengths() const = 0;                           
    virtual const int* getStrategicStrengths() const = 0;                        
    virtual int getBattleStrength(int index) const = 0;                          
    virtual int getStrategicStrength(int index) const = 0;                       
    virtual void setBattleStrength(int index, int value) = 0;                    
    virtual void setStrategicStrength(int index, int value) = 0;                 
    virtual int getEquipmentType() const = 0;                                    
    virtual bool useNoPathfindingToGetToObject() const = 0;                      
    virtual bool hasExposedSoldier() const = 0;                                  
    virtual bool getAlwaysTargetSoldier() const = 0;                             
    virtual bool isOccupied() const = 0;                                         
    virtual float getCullDistance() const = 0;                                   
    virtual float getCullDistanceSqr() const = 0;                                
    virtual float getEntryRadius() const = 0;                                    
    virtual IAIObject* getOccupier() const = 0;                                  
    virtual IAIObject* getOccupiedObject() const = 0;                            
    virtual double getLastPlayerPossesionTime() const = 0;                       
    virtual void setLastPlayerPossesionTime(double time) = 0;                    
    virtual int getTeamLock() const = 0;                                         
    virtual bool mustBorrowArmament(IAIObject* vehicle) const = 0;               
    virtual int getOccupyingPlayerId() const = 0;                                
    virtual io::PlayerInputMap getSelectKey() const = 0;                         
    virtual void setMissileLockStatus(int status) = 0;                           
    virtual int getMissileLockStatus() const = 0;                                
    virtual const Vec3& getEntryPositionOfNonMobile() const = 0;                 

protected:
      IAIObject* m_object;
};

}  
}  
}  

#endif  
