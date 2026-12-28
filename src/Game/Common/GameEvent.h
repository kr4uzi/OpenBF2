/* RECON: partial */ #line 1 "Game/Common/GameEvent.h"
 
 
 
 
 
 

#ifndef GAME_COMMON_GAMEEVENT_H      
#define GAME_COMMON_GAMEEVENT_H

#include <cstddef>                   
#include <map>                       
#include <string>

#include "../IEventListener.h"       
                                     
#include "../../Core/EventManager.h"  
#include "../../Core/IBase.h"         

namespace dice {
namespace hfe {

namespace io { class BitStream; }

 
 
unsigned int gameEventTypeIdBitCount();

class GameEvent
{
public:
    GameEvent();

     
     
     
    virtual void  addRef();                             
    virtual int   getRef();                             
    virtual int   release();                            
    virtual void* queryInterface(unsigned int) const;   
    virtual ~GameEvent();
                                                        
    virtual int  getType() const = 0;                   
    virtual void logInfo(bool, int);                    
    virtual void eventReceivedByRemote(void*);          
    virtual void executeClient();                       
                                                        
    virtual bool executeServer(int connectionId);       
    virtual bool deSerialize(io::BitStream* stream) = 0;    
    virtual bool serialize(io::BitStream* stream) = 0;      

    volatile int m_refCount;                            
     
     
    int m_sendSequence;                                 
};

class StaticRemoteEvent;

class PostRemoteEvent : public GameEvent
{
public:
    static StaticRemoteEvent* m_event;

     
    PostRemoteEvent();

    PostRemoteEvent(EventCategory category, unsigned int eventId, int playerId,
                    void* payload, unsigned int payloadBitSize, float f);
    PostRemoteEvent(EventCategory category, unsigned int eventId, bool isLocal,
                    void* payload, unsigned int payloadBitSize, float f);
    virtual int  getType() const;                       
    virtual void logInfo(bool, int);                    
    virtual void eventReceivedByRemote(void*);
    virtual void executeClient();
    virtual bool executeServer(int connectionId);       
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

    int           m_eventCategory;                      
    unsigned int  m_eventId;                            
    unsigned char m_payload[0x34];                      
                                                        
    unsigned char m_payloadBitSize;                     
    float         m_field4C;                            
                                                        
     
     
     
     
    unsigned int  m_unknown50;                          

private:
    void ConstructorHelper(EventCategory, unsigned int, bool isLocal,
                           void* payload, unsigned int payloadBitSize, float f);
};






 
 
 
class RemoteEvent : public NotificationEventNode
{
public:
    RemoteEvent() : m_connectionId(-1) /* RECON: unverified */ {}
    RemoteEvent(unsigned int id, void* data, int connectionId)
        : NotificationEventNode(id, data), m_connectionId(connectionId) /* RECON: unverified */ {}
    virtual ~RemoteEvent() {}                           
    int m_connectionId;                                 
};

class StaticRemoteEvent : public RemoteEvent
{
public:
    virtual ~StaticRemoteEvent() {}
    virtual void release() {}                           
};

 
class IGameEventMaker
{
public:
    virtual GameEvent* createEvent() = 0;               
};

 
 
 
template <class T>
class GameEventMakerMaker : public IGameEventMaker
{
public:
     
    virtual GameEvent* createEvent() /* RECON: different 33:12297 33:12443 33:13497 and 50 more */ { return new T; }  
};

 
 
 
class GameEventRegistry : public IBase
{
public:
    GameEventRegistry();
    virtual ~GameEventRegistry();                       

     
    virtual void  addRef();
    virtual int   getRef();
    virtual int   release();                            
    virtual void* queryInterface(unsigned int) const;   

     
     
     
     
    bool registerEventMaker(unsigned int id, const std::string& name, IGameEventMaker* maker);
    IGameEventMaker*   getEventMaker(unsigned int id) const;
    const std::string& getEventName(unsigned int id) const;

    unsigned int getHighestEventId() const /* RECON: unverified */ { return m_highestEventId; }
                                                        
                                                        

private:
      volatile int                                       m_refCount;
      std::map<unsigned int, IGameEventMaker*>  m_eventMakers;
      std::map<unsigned int, std::string>       m_eventNames;
      unsigned int                              m_highestEventId;
};

 
extern GameEventRegistry* gameEventRegistry;

}  
}  

#endif
