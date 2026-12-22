#line 1 "Game/Objects/Game/ControlPoint.h"
 
 

#ifndef GAME_OBJECTS_GAME_CONTROLPOINT_H      
#define GAME_OBJECTS_GAME_CONTROLPOINT_H

#include <vector>

#include "../Base/Bundle.h"
#include "../ControlPointTemplate.h"          
#include "../IControlPoint.h"                 

namespace dice {
namespace hfe {

class ControlPointNetworkable;       

namespace world {

 
 
class ControlPoint : public Bundle, public IControlPoint      
{
public:
    explicit ControlPoint(const ControlPointTemplate* objectTemplate);    
    virtual ~ControlPoint();                                              

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const; 

     
    virtual void  init();
    virtual void  destroy(bool);
    virtual void  reset();                            
                                                      
                                                      
    virtual void  handleUpdate(float, unsigned int);  
                                                      
                                                      
                                                      
    virtual void  initNetworkableComp();

     
    virtual void  setTeam(unsigned int);              
                                                      
                                                      
                                                      
                                                      
                                                      
    virtual int   getTeam();                          
                                                      
    virtual void  setTakeOverChangePerSecond(float);  
                                                      
                                                      
    virtual float getTakeOverChangePerSecond() const; 
    virtual float getTimeUntilTakeOver();             
                                                      
    virtual float getTakeOverCounter();               
    virtual void  setCapturingState(int);             
    virtual int   getCapturingState() const;          
    virtual void  setPlayer(int);                     
    virtual int   getPlayer();                        

     
    virtual void  addFlags();
    virtual void  removeFlags();                      
    virtual void  refreshFlags();                     
    virtual void  setFlag(int, bool);
    virtual int   getFlag() const;                    
                                                      
                                                      
    virtual void  updateFlagPosition();

     
    virtual unsigned int getAreaValueTeam1();         
                                                      
    virtual unsigned int getAreaValueTeam2();         
    virtual int   getControlerId();                   
                                                      
                                                      
    virtual bool  getSupplyGroupsNeeded(int team, std::vector<SupplyGroup>& out);
                                                      
                                                      
                                                      
                                                      
                                                      
    virtual bool  getAllowCaptureByTeam(int);         
    virtual void  setAllowCaptureByTeam(int, bool);   
    virtual bool  getShowOnMinimap();                 
    std::string   getName();                          
                                                      

     
     
    friend class ::dice::hfe::ControlPointNetworkable;

protected:
      volatile int   m_refCount;                  
      const ControlPointTemplate* m_template;    

     
      int   m_team;                      

      float m_takeOverChangePerSecond;   
                                                   
      float m_takeOverChangeTime;        
                                                   
      float m_takeOverCounter;           
                                                   
                                                   
                                                   
                                                   
                                                   
      bool  m_isNeutral;                 
                                                   
      char  _pad159[3];
     
      IObject* m_flagObjects[3];
      int   m_currentFlagTeam;           
                                                   
                                                   
      int   m_capturingState;            
                                                   
                                                   
                                                   
      bool  m_allowCaptureByTeam[2];     
                                                   
                                                   
                                                   
      char  _pad172[2];
      float m_flagPoleHeight;            
                                                   
      int   m_player;                    
};

}  
}  
}  

#endif  
