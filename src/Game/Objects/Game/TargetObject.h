#line 1 "Game/Objects/Game/TargetObject.h"
 
 

#ifndef GAME_OBJECTS_GAME_TARGETOBJECT_H      
#define GAME_OBJECTS_GAME_TARGETOBJECT_H

#include "../Base/Bundle.h"
#include "../TargetObjectTemplate.h"

namespace dice {
namespace hfe {
class TargetObjectNetworkable;
namespace world {

 
class TargetObject : public Bundle
{
public:
    explicit TargetObject(const TargetObjectTemplate* objectTemplate);   
                                                      
                                                      
    virtual ~TargetObject();                          

     
    virtual void init();                              
    virtual void destroy(bool force);                 
    virtual void handleUpdate(float, unsigned int);   
                                                      
    virtual void handleMessage(TemplateMessage, IPlayer*, bool);
                                                      
                                                      
    virtual void initNetworkableComp();               

     
    bool initTargetId();                              
                                                      
    bool getTargetActive();                           
    int  getTargetType() const;                       
    int  getTargetObjectId();
     
     
    int  getTargetPlayerId() const;
    void setTargetPlayerId(int playerId);

     
    void updateActiveStatus(TemplateMessage, IPlayer*);
    void setTargetActive(bool active, bool notify);        
                                                           
     
     
    void addToNametagManager();
    void removeFromNametagManager();

private:
     
     
     
    friend class ::dice::hfe::TargetObjectNetworkable;

     
      const TargetObjectTemplate* m_template;   
      int   m_targetObjectId;               
                                                      
      bool  m_registeredWithGameLogic;      
                                                      
                                                      
      bool  m_targetActive;                 
                                                      
      bool  m_notifyOnDeactivate;           
      char  _pad147;
      unsigned int m_activatedTick;         
                                                      
                                                      
      int   m_targetPlayerId;               
                                                      
      int   _dword150;                      
      int   m_emptySinceTick;               
      int   m_occupantTeam;                 
};

}  
}  
}  

#endif  
