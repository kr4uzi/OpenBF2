/* RECON: partial */ #line 1 "Game/Objects/IControlPointTemplate.h"
 
 
 
 
 
 
 

#ifndef GAME_OBJECTS_ICONTROLPOINTTEMPLATE_H
#define GAME_OBJECTS_ICONTROLPOINTTEMPLATE_H

#include <list>
#include <string>

#include "../../Core/IBase.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

class IControlPointTemplate : public IBase
{
public:
    virtual void  setStartTeam(int) = 0;                                       
    virtual int   getStartTeam() const = 0;                                    
    virtual void  setRadius(float) = 0;                                        
    virtual float getRadius() const = 0;                                       
    virtual void  setControlPointName(std::string) = 0;                        
    virtual const std::string& getControlPointName() = 0;                      
    virtual void  setControlPointId(int) = 0;                                  
    virtual int   getControlPointId() = 0;                                     
    virtual void  setDisableIfEnemyInsideRadius(bool) = 0;                     
    virtual bool  getDisableIfEnemyInsideRadius() = 0;                         
    virtual void  setDisableWhenLosingControl(bool) = 0;                       
    virtual bool  getDisableWhenLosingControl() = 0;                           
    virtual void  setLoseControlWhenEnemyClose(bool) = 0;                      
    virtual bool  getLoseControlWhenEnemyClose() = 0;                          
    virtual void  setLoseControlWhenNotClose(bool) = 0;                        
    virtual bool  getLoseControlWhenNotClose() = 0;                            
    virtual void  setTimeToGetControl(float) = 0;                              
    virtual float getTimeToGetControl() = 0;                                   
    virtual void  setTimeToLoseControl(float) = 0;                             
    virtual float getTimeToLoseControl() = 0;                                  
    virtual void  setUnableToChangeTeam(bool) = 0;                             
    virtual bool  getUnableToChangeTeam() const = 0;                           
    virtual void  setOnlyTakeableByTeam(unsigned int) = 0;                     
    virtual unsigned int getOnlyTakeableByTeam() = 0;                          
    virtual void  setMinNrToTakeControl(unsigned int) = 0;                     
    virtual unsigned int getMinNrToTakeControl() = 0;                          
    virtual void  setIsUnstrategicControlPoint(bool) = 0;                      
    virtual bool  getIsUnstrategicControlPoint() = 0;                          
    virtual void  setAreaValueTeam1(unsigned int) = 0;                         
    virtual unsigned int getAreaValueTeam1() = 0;                              
    virtual void  setAreaValueTeam2(unsigned int) = 0;                         
    virtual unsigned int getAreaValueTeam2() = 0;                              
    virtual void  setEnemyTicketLossWhenCaptured(int) = 0;                     
    virtual int   getEnemyTicketLossWhenCaptured() = 0;                        
    virtual void  setShowOnMinimap(bool) = 0;                                  
    virtual bool  getShowOnMinimap() = 0;                                      
    virtual int   getSupplyValueNeeded(int team) = 0;                          
    virtual int   getSupplyValue(int team) = 0;                                
    virtual void  setSignalTriggerId(int) = 0;                                 
    virtual int   getSignalTriggerId() const = 0;                              
    virtual void  setRadiusOffset(const Vec3&) = 0;                            
    virtual Vec3  getRadiusOffset() = 0;                                       
    virtual void  setGroupId(int) = 0;                                         
    virtual int   getGroupId() = 0;                                            
    virtual void  addSupplyGroupNeeded(int, int, bool) = 0;                    
    virtual std::list<int> getSupplyGroupNeeded(int) = 0;                      
    virtual void  removeSupplyGroupNeeded(int, int) = 0;                       
    virtual void  setHoistFlag(bool) = 0;                                      
    virtual bool  getHoistFlag() = 0;                                          
    virtual void  setFlagTemplateTeam0(std::string) = 0;                       
    virtual const std::string& getFlagTemplateTeam0() = 0;                     
    virtual void  setFlagTemplateTeam1(std::string) = 0;                       
    virtual const std::string& getFlagTemplateTeam1() = 0;                     
    virtual void  setFlagTemplateTeam2(std::string) = 0;                       
    virtual const std::string& getFlagTemplateTeam2() = 0;                     
    virtual void  setHoistMinMax(Vec2) = 0;                                    
    virtual Vec2  getHoistMinMax() = 0;                                        
    virtual void  setIsHemisphere(bool) = 0;                                   
    virtual bool  getIsHemisphere() = 0;                                       
    virtual void  setForSoldierOnly(bool) = 0;                                 
    virtual bool  getForSoldierOnly() = 0;                                     
    virtual void  setHasGreyCapturingState(bool) = 0;                          
    virtual bool  getHasGreyCapturingState() = 0;                              
    virtual void  setMinimapNameOffset(Vec2) = 0;                              
    virtual Vec2  getMinimapNameOffset() = 0;                                  

protected:
    ~IControlPointTemplate() /* RECON: unverified */ {}
};

}  
}  
}  

#endif  
