#line 1 "Game/Common/GameEventManager.h"
 
 
 
 

#ifndef GAME_COMMON_GAMEEVENTMANAGER_H         
#define GAME_COMMON_GAMEEVENTMANAGER_H

#include <deque>
#include <list>
#include <map>

#include "IStreamManager.h"


#include "../../Core/SmartPtr.h"

namespace dice {
namespace hfe {

class GameEvent;

 
struct EventSaveQueueEntry
{
      int                              blockIndex;
      std::list<SmartPtr<GameEvent> >  events;
};

class GameEventManager : public IStreamManager
{
public:
     
     
    explicit GameEventManager(bool isDemoPlayback);
    virtual ~GameEventManager();

     
    virtual void  addRef();                                       
    virtual int   getRef();                                       
    virtual int   release();                                      
    virtual void* queryInterface(unsigned int iid) const;         

     
    virtual int   getStreamManagerId() const;                     
    virtual void  setStreamManagerId(int id);                     
    virtual bool  processReceivedPacket(io::BitStream* stream);   
    virtual void  handlePacketStatus(PacketStatus& status, bool& delivered);
                                                                  
     
     
    virtual unsigned int transmit(io::BitStream* stream, PacketStatus& status,
                                  unsigned int budget);
                                                                  
    virtual void  setConnectionId(int connectionId);              
    virtual int   getConnectionId();                              
    virtual int   getError();                                     

     
    virtual void  reset();                                        
    virtual bool  addEvent(GameEvent* event);                     
    virtual SmartPtr<GameEvent> getNextRcvdEvent();               
    virtual bool  addEventToSendQueue(GameEvent* event);          

     
    int  getNumUnconfirmed();
    bool advanceLastConfirmedBlockIndex();

     
     
     
     
    bool writeGameEvent(io::BitStream* stream, const SmartPtr<GameEvent>& event);
    GameEvent* readGameEvent(io::BitStream* stream);
    bool insertEvents(std::list<SmartPtr<GameEvent> >* block);

public:
     
      volatile int  m_refCount;
      int  m_connectionId;
      int  m_error;
      std::list<SmartPtr<GameEvent> > m_sendQueue;
     
     
     
      std::deque<EventSaveQueueEntry> m_inFlightBlocks;    
      std::deque<EventSaveQueueEntry> m_resendBlocks;      
      std::map<int, std::list<SmartPtr<GameEvent> >*> m_pendingRecvBlocks;
      std::list<SmartPtr<GameEvent> > m_recvEvents;
      int  m_nextSendBlockIndex;
      int  m_nextRecvBlockIndex;
      int  m_lastConfirmedBlockIndex;    
      int  m_dword88;                    
      int  m_streamManagerId;
      int  m_sendSequence;
      int  m_dword94;                    
      int  m_recvEventCount;
     
     
      int  m_recvSequence;               
      bool m_byteA0;                     
      std::list<SmartPtr<GameEvent> >* m_sentBlocks[32];
      bool m_isDemoPlayback;
};

#if defined(_WIN64) || defined(__LP64__)
 
 



#else



#endif

}  
}  

#endif  
