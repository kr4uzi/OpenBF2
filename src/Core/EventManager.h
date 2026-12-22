/* RECON: partial */ #line 1 "Core/EventManager.h"
 
 
 
 
 
 
 

#ifndef CORE_EVENTMANAGER_H          
#define CORE_EVENTMANAGER_H

#include <map>
#include <string>

#include "../Game/IEventListener.h"      

namespace dice {
namespace hfe {

class IBase;

 
 
class EventNode
{
public:
    EventNode() : m_next(0) /* RECON: unverified */ {}                   

    virtual ~EventNode() {}                      
 
    virtual void release() { if (this) delete this; }    
                                                 
    virtual int  getType() const = 0;            

    EventCategory m_category;      
    double        m_time;          
                                   
    unsigned int  m_updateStamp;   
    unsigned int  m_eventId;       
    EventNode*    m_next;          
};

 
 
class NotificationEventNode : public EventNode
{
public:
    NotificationEventNode() /* RECON: unverified */ {}                                   
                                                                 
                                                                 
    NotificationEventNode(unsigned int id, void* data) : m_id(id), m_data(data) /* RECON: unverified */ {}

 
    virtual int getType() const { return -1; }

    unsigned int m_id;      
    void*        m_data;    
};

 
 
class SimpleEventNode : public EventNode
{
public:
    explicit SimpleEventNode(unsigned int type) : m_type(type) /* RECON: unverified */ {}

    virtual int getType() const /* RECON: unverified */ { return static_cast<int>(m_type); }

    unsigned int m_type;    
};

class EventManager
{
public:
    struct Handler;                                      

    EventManager();

     
    virtual void  addRef();                                                      
    virtual int   getRef();                                                      
    virtual int   release();                                                     
    virtual void* queryInterface(unsigned int) const;                            

     
     
     
    virtual unsigned int postEvent(EventCategory, EventNode*, float);            
    virtual unsigned int postEvent(EventCategory, unsigned int, void*, float);   
    virtual unsigned int postEventNextUpdate(EventCategory, EventNode*);         
    virtual unsigned int postEventNextUpdate(EventCategory, unsigned int, void*); 

     
     
    virtual bool  processEvents(float);                                          
    virtual void  removePendingEvents();                                         
    virtual bool  removeEvent(unsigned int);                                     

     
    virtual bool  registerEventHandler(EventCategory, IEventListener*, int priority);   
    virtual bool  unregisterEventHandler(EventCategory, IEventListener*);               

     
     
    virtual bool  registerEvent(EventCategory, unsigned int, const std::string&);       
    virtual bool  unregisterEvent(EventCategory, unsigned int);                         

    virtual ~EventManager();                                                     

     
    void dispatchEvent(EventNode*);
    void popEvent();
    unsigned int insertEvent(EventNode*, float);         
    void unregisterAllHandlers();                        

     
    static IBase* create(unsigned int, IBase*);

private:
     
     
    int                   m_refCount;          
    unsigned int          m_updateCount;       
                                               
                                               
    int                   m_dispatchDepth;     
                                               
    EventNode*            m_pendingEvents;     
    double                m_time;              
    Handler*              m_handlers[12];      
    NotificationEventNode m_notificationNode;  
                                               
    unsigned int          m_nextEventId;       
    std::map<unsigned int, std::string> m_eventNames[12];   
                                               

public:
     
    struct Handler
    {
        IEventListener* m_listener;    
        Handler*        m_next;        
        int             m_priority;    
    };
};

extern EventManager* eventManager;           
extern EventManager* frameEventManager;      

}  
}  

#endif  
