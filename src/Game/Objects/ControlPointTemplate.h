#line 1 "Game/Objects/ControlPointTemplate.h"
 
 

#ifndef GAME_OBJECTS_CONTROLPOINTTEMPLATE_H      
#define GAME_OBJECTS_CONTROLPOINTTEMPLATE_H

#include <string>
#include <vector>
#include <list>

#include "Base/BundleTemplate.h"
#include "IControlPointTemplate.h"
#include "../../Math/Vec3.h"

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
struct SupplyGroup
{
    int  group;       
    bool needed;      
};

 
class ControlPointTemplate : public BundleTemplate, public IControlPointTemplate
{
public:
    ControlPointTemplate();                                           

     
    virtual unsigned int getClassID() const;                          
    virtual ~ControlPointTemplate();                                  
    virtual void* queryImplementation(unsigned int classId);          
    virtual IObject* createObject() const;                            
    virtual bool  makeScript(io::IStream*);                           

     
     
     
    virtual void  addRef();                                           
    virtual int   getRef();                                           
    virtual int   release();                                          
    virtual void* queryInterface(unsigned int) const;                 

    virtual void  preCache() const;                                   
     
     
    virtual void  mapMaterial(unsigned int, const std::string&, unsigned int);    

     
     
    virtual void  setStartTeam(int);                                  
    virtual int   getStartTeam() const;                               
    virtual void  setRadius(float);                                   
    virtual float getRadius() const;                                  
    virtual void  setControlPointName(std::string);                   
    virtual const std::string& getControlPointName();                 
    virtual void  setControlPointId(int);                             
    virtual int   getControlPointId();                                

    virtual void  setDisableIfEnemyInsideRadius(bool);                
    virtual bool  getDisableIfEnemyInsideRadius();                    
    virtual void  setDisableWhenLosingControl(bool);                  
    virtual bool  getDisableWhenLosingControl();                      
    virtual void  setLoseControlWhenEnemyClose(bool);                 
    virtual bool  getLoseControlWhenEnemyClose();                     
    virtual void  setLoseControlWhenNotClose(bool);                   
    virtual bool  getLoseControlWhenNotClose();                       

    virtual void  setTimeToGetControl(float);                         
    virtual float getTimeToGetControl();                              
    virtual void  setTimeToLoseControl(float);                        
    virtual float getTimeToLoseControl();                             
    virtual void  setUnableToChangeTeam(bool);                        
    virtual bool  getUnableToChangeTeam() const;                      
    virtual void  setOnlyTakeableByTeam(unsigned int);                
    virtual unsigned int getOnlyTakeableByTeam();                     
    virtual void  setMinNrToTakeControl(unsigned int);                
    virtual unsigned int getMinNrToTakeControl();                     
    virtual void  setIsUnstrategicControlPoint(bool);                 
    virtual bool  getIsUnstrategicControlPoint();                     

     
    virtual void  setAreaValueTeam1(unsigned int);                    
    virtual unsigned int getAreaValueTeam1();                         
    virtual void  setAreaValueTeam2(unsigned int);                    
    virtual unsigned int getAreaValueTeam2();                         

    virtual void  setEnemyTicketLossWhenCaptured(int);                
    virtual int   getEnemyTicketLossWhenCaptured();                   
    virtual void  setShowOnMinimap(bool);                             
    virtual bool  getShowOnMinimap();                                 
    virtual void  setSignalTriggerId(int);                            
    virtual int   getSignalTriggerId() const;                         
    virtual void  setRadiusOffset(const Vec3&);                       
    virtual Vec3  getRadiusOffset();                                  
     
    virtual void  setGroupId(int);                                    
    virtual int   getGroupId();                                       

     
    virtual int   getSupplyValueNeeded(int team);                     
    virtual int   getSupplyValue(int team);                           
    virtual void  addSupplyGroupNeeded(int team, int group, bool needed);    
    virtual std::list<int> getSupplyGroupNeeded(int team);            
    virtual void  removeSupplyGroupNeeded(int team, int group);       

    virtual void  setHoistFlag(bool);                                 
    virtual bool  getHoistFlag();                                     
    virtual void  setFlagTemplateTeam0(std::string);                  
    virtual const std::string& getFlagTemplateTeam0();                
    virtual void  setFlagTemplateTeam1(std::string);                  
    virtual const std::string& getFlagTemplateTeam1();                
    virtual void  setFlagTemplateTeam2(std::string);                  
    virtual const std::string& getFlagTemplateTeam2();                
     
     
    virtual void  setHoistMinMax(Vec2);                               
    virtual Vec2  getHoistMinMax();                                   

    virtual void  setIsHemisphere(bool);                              
    virtual bool  getIsHemisphere();                                  
    virtual void  setForSoldierOnly(bool);                            
    virtual bool  getForSoldierOnly();                                
    virtual void  setHasGreyCapturingState(bool);                     
    virtual bool  getHasGreyCapturingState();                         
     
    virtual void  setMinimapNameOffset(Vec2);                         
    virtual Vec2  getMinimapNameOffset();                             
#if !DEDICATED
     
    void setMinimapNameOffsetValue(const Vec2& value);
#endif

protected:
     
     
     
     
     
     
    friend class ControlPoint;

     
     
     
      volatile int   m_refCount;                     
      float radius;                         
      int   startTeam;                      
      std::string controlPointName;         
      int   controlPointId;                 
      float timeToGetControl;               
      float timeToLoseControl;              

     
      bool  disableIfEnemyInsideRadius;     
      bool  disableWhenLosingControl;       
      bool  loseControlWhenEnemyClose;      
      bool  loseControlWhenNotClose;        
      bool  unableToChangeTeam;             
      char  _pad1A1[3];
      unsigned int minNrToTakeControl;      
      bool  isUnstrategicControlPoint;      
      bool  isHemisphere;                   
                                                      
                                                      
      char  _pad1AA[2];
      unsigned int onlyTakeableByTeam;      
      unsigned int areaValueTeam1;          
      unsigned int areaValueTeam2;          
      int   enemyTicketLossWhenCaptured;    
      bool  showOnMinimap;                  
      char  _pad1BD[3];
      int   groupId;                        

     
     
     
      std::vector<SupplyGroup> m_supplyGroupsNeeded[2];    
public:
      int   m_supplyValueNeeded[2];  
      int   m_supplyValue[2];               
                                                      
protected:

      bool  hoistFlag;                      
      char  _pad1ED[3];
     
     
      std::string m_flagTemplateTeam[3];    
      Vec2  hoistMinMax;                    
      int   signalTriggerId;                
      Vec3  radiusOffset;                   
      bool  forSoldierOnly;                 
      bool  hasGreyCapturingState;          
      char  _pad216[2];
      Vec2  minimapNameOffset;              
};


}  
}  
}  

#endif  
