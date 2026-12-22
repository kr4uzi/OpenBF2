/* RECON: partial */ #line 1 "AI/AIInterface/BFKnowledge/IAIObject.h"
 
 
 
 

#ifndef AI_AIINTERFACE_BFKNOWLEDGE_IAIOBJECT_H
#define AI_AIINTERFACE_BFKNOWLEDGE_IAIOBJECT_H

#include <string>

#include "AIAdapterTypes.h"
#include "InformationType.h"
#include "SoldierPose.h"
#include "../../../Game/Objects/IObjectComponent.h"

namespace dice {
namespace hfe {
namespace ai {

class IAIObjectPlugIn;
class IAIObjectArmament;
class IAIObjectControlInfo;
class IAIObjectCover;
class IAIObjectMobile;
class IAIObjectPhysical;
class IAIObjectUnit;

 
 
 
 
 

#ifndef ENUMDEF_IAIObjectFlags
#define ENUMDEF_IAIObjectFlags
enum IAIObjectFlags
{
    AIOFArmament    = 0,
    AIOFControlInfo = 1,
    AIOFCover       = 2,
    AIOFMobile      = 3,
    AIOFPhysical    = 4,
    AIOFUnit        = 5
};
#endif


class IAIObject : public world::IObjectComponent
{
public:
     
     
    virtual ~IAIObject() /* RECON: unverified */ {}                                                      

    virtual void lockInit() = 0;                                                 
    virtual void unlockInit() = 0;                                               
    virtual void init() = 0;                                                     
    virtual void update() = 0;                                                   
    virtual const std::string& getName() const = 0;                              
    virtual const std::string& getAIName() const = 0;                            
    virtual const std::string& getObjectTypeName() const = 0;                    
    virtual int getPlayerControlObjectId() = 0;                                  
    virtual void addPlugIn(IAIObjectPlugIn* plugIn) = 0;                         
    virtual bool isArmament() const = 0;                                         
    virtual bool isCover() const = 0;                                            
    virtual bool isPhysical() const = 0;                                         
    virtual bool isMobile() const = 0;                                           
    virtual bool isUnit() const = 0;                                             
    virtual IAIObjectPlugIn* getPlugIn(IAIObjectFlags which) const = 0;          
    virtual void borrowArmament(IAIObject* from) = 0;                            
    virtual void resetArmament() = 0;                                            
    virtual IAIObjectArmament* getArmament() const = 0;                          
    virtual IAIObjectControlInfo* getControlInfo() const = 0;                    
    virtual IAIObjectCover* getCover() const = 0;                                
    virtual IAIObjectMobile* getMobile() const = 0;                              
    virtual IAIObjectPhysical* getPhysical() const = 0;                          
    virtual IAIObjectUnit* getUnit() const = 0;                                  
    virtual void setIsAllowedByBots(bool allowed) = 0;                           
    virtual bool getIsAllowedByBots() = 0;                                       
    virtual bool isOfType(InformationType type) const = 0;                       
    virtual bool isSame(int flags) const = 0;                                    
    virtual unsigned int createInformation(int side, bool addToGrid) = 0;        
    virtual unsigned int createInformation(double time, int side, bool addToGrid) = 0;    
    virtual unsigned int forceGetInformation(int side, bool addToGrid) = 0;      
    virtual unsigned int getInformation(int side) = 0;                           
    virtual void deleteInformation(int side) = 0;                                
    virtual void deleteAllInformation() = 0;                                     
    virtual void addInformationToGrid(int side) = 0;                             
    virtual void removeFromGrid() = 0;                                           
    virtual void reInsertInGrid() = 0;                                           
    virtual unsigned int getHandle(int side) const = 0;                          
    virtual const Vec3& getPosition() const = 0;                                 
    virtual bool setPosition(const Vec3& position, int side) = 0;                
    virtual const Mat4& getTransformation() const = 0;                           
    virtual bool setTransformation(const Mat4& transformation, int side) = 0;    
    virtual unsigned int getObjectId() const = 0;                                
    virtual float getBoundingRadius() = 0;                                       
    virtual SoldierPose getSoldierPose() const = 0;                              
    virtual const Vec3& getSoldierPoseCameraPosition(SoldierPose pose) const = 0;    
    virtual int getKitType() const = 0;                                          
    virtual bool isPrimary() const = 0;                                          
    virtual IAIObject* getPrimaryObject() = 0;                                   
    virtual void setPrimaryObject(IAIObject* primary) = 0;                       
    virtual void positionChanged() = 0;                                          
    virtual bool hasSecondaryPosition() const = 0;                               
    virtual void registrateSecondaryPosition(IAIObject* secondary) = 0;          
    virtual void unregisterSecondaryPosition(IAIObject* secondary) = 0;          
    virtual IAIObject* getSecondaryObject(int& iterator) = 0;                    
    virtual const IAIObject* getSecondaryObject(int& iterator) const = 0;        
    virtual IAIObject* getFirstSecondaryObject(int& iterator) = 0;               
    virtual const IAIObject* getFirstSecondaryObject(int& iterator) const = 0;   
    virtual int getFirstSecondaryObjectIterator() const = 0;                     
    virtual void setSide(int side) = 0;                                          
    virtual int getSide() const = 0;                                             
    virtual bool hasSameParentObject(const IAIObject* other) const = 0;          
    virtual void releaseObjectFromSpawner() = 0;                                 
    virtual bool getObjectSpawnerHolding() const = 0;                            
    virtual IAIObject* getObjectSpawner() const = 0;                             
    virtual bool isRootObject() const = 0;                                       
    virtual void striveForRotationalSpeed(int axis, float target, float step) = 0;    
    virtual int getPlayerId() const = 0;                                         
    virtual IAIObject* getWreckObject(world::IObject* wreck) const = 0;          
};

}  
}  
}  

#endif  
