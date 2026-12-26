/* RECON: partial */ #line 1 "Game/Objects/Game/Trigger.h"
 
 

#ifndef GAME_OBJECTS_GAME_TRIGGER_H      
#define GAME_OBJECTS_GAME_TRIGGER_H

#include <vector>
#include <iosfwd>

#include "../Base/Bundle.h"
#include "../Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class IPlayer;
class Trigger;

 
 
 
 
 
enum TriggerType
{
    TriggerType_Weapon       = 2,
    TriggerType_Object       = 8,
    TriggerType_ControlPoint = 16
};

std::ostream& operator<<(std::ostream&, TriggerType);
std::istream& operator>>(std::istream&, TriggerType&);

 
 
class TriggerTemplate : public BundleTemplate
{
public:
    TriggerTemplate();                                        
    virtual unsigned int getClassID() const;
    virtual ~TriggerTemplate();                               
    virtual void* queryImplementation(unsigned int classId);  
    virtual IObject* createObject() const;                    
    virtual bool  makeScript(io::IStream*);

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

     
    void setChance(float chance);

     
    int   getEvents() const                          /* RECON: unverified */ { return m_events; }
    float getRadius() const                          /* RECON: unverified */ { return m_radius; }
    int   getTriggerId() const                       /* RECON: unverified */ { return m_triggerId; }
    float getChance() const                          /* RECON: unverified */ { return m_chance; }
    float getAverageTimeBetweenTests() const         /* RECON: unverified */ { return m_averageTimeBetweenTests; }
    float getMinimumTimeBetweenTriggering() const    /* RECON: unverified */ { return m_minimumTimeBetweenTriggering; }
    bool  getTriggerForEachActivatingPlayer() const  /* RECON: unverified */ { return m_triggerForEachActivatingPlayer; }

     
     
      volatile int   m_refCount;                     
      int   m_events;                       
                                                      
                                                      
      float m_radius;                       
      int   m_triggerId;                    
      float m_chance;                       
      float m_averageTimeBetweenTests;      
                                                      
      float m_minimumTimeBetweenTriggering; 
      bool  m_triggerForEachActivatingPlayer;    
                                                      
      char  _pad199[3];
};

 
class Trigger : public Bundle
{
public:
    explicit Trigger(const TriggerTemplate* objectTemplate);    
    virtual ~Trigger();                               

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();
    virtual void* queryInterface(unsigned int) const;

    virtual void  init();                             
    virtual void  destroy(bool force);                
    virtual void  handleMessage(TemplateMessage, IPlayer*, bool);    

     
    int   getTypes() const;                           
    float getRadius() const;                          
    bool  isInArea(dice::hfe::Vec3 const& point);          
    bool  isValid();                                  
    bool  tryRandomTrigger(float chance);             

     
    void  findEffectors();                            
    bool  checkTriggerArea();                         
    void  updateOnEvent(TriggerType type, IBase* source);
    void  updateOnTime();
     
    void  handleTrigger(IPlayer* player, const Vec3& position);
    void  executeTrigger(IBase* source, const Vec3& position, int effectorIndex);

protected:
     
      volatile int   m_refCount;                     
      const TriggerTemplate* m_template;    
      int   m_lastTestTick;                 
                                                      
                                                      
      int   m_lastTriggerTick;              
                                                      
                                                      
      std::vector<IObject*> m_effectors;    
                                                      
                                                      
      bool  _bool158;                       
                                                      
                                                      
                                                      
                                                      
                                                      
                                                      
      char  _pad159[3];
      std::vector<IObject*> m_objectsInArea;    
                                                      
      int   m_lastRandom;                   
                                                      
                                                      
                                                      
                                                      
};

}  
}  
}  

#endif  
