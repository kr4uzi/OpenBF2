#line 1 "Game/Common/StringManager.h"
 
 
 

#ifndef GAME_COMMON_STRINGMANAGER_H      
#define GAME_COMMON_STRINGMANAGER_H

#include <deque>
#include <string>

#include "../../Core/EventManager.h"        
#include "../IGame.h"                       

namespace dice {
namespace hfe {

class GameEventManager;

 
 
 
struct StringDataBlock
{
      unsigned char  m_size;
      unsigned char  m_position;
      unsigned char  m_pad[2];
      unsigned char* m_data;
      unsigned char* m_header;
};

 
 
struct StringDataHeader
{
      int           m_channel;
      int           m_type;
      unsigned char m_senderId;
      unsigned char m_unknown9;       
      unsigned char m_flags;
      unsigned char m_pad;
};

 
 
 
class StringReceivedEvent : public EventNode
{
public:
     
     
     
    StringReceivedEvent(int senderId, unsigned int targetId, unsigned int flags,
                        int channel, int type,
                        unsigned int messageLength, unsigned char* message);
    virtual ~StringReceivedEvent();
    virtual int getType() const;                              

      int            m_senderId;
      int            m_targetId;     
                                               
                                               
                                               
      int            m_flags;        
                                               
                                               
      int            m_channel;      
      int            m_type;         
      unsigned int   m_messageLength;
      unsigned char* m_message;      
};

 
 
class StringManager
{
public:
    StringManager(GameEventManager* gameEvents);

     
    virtual bool enqueueString(TargetChannel channel, ChannelMessageType type, int senderId,
                               const std::string& text,
                               int unknown9, int flags);                
    virtual void update();                                              
    virtual bool newStringDataBlock(unsigned int size);                 
    virtual bool addStringDataChunk(void* chunk, int length,
                                    bool trustSenderId);                

    virtual ~StringManager();

public:
      std::deque<StringDataBlock*> m_pending;
      StringDataBlock*             m_sending;
      StringDataBlock*             m_receiving;
      GameEventManager*            m_gameEvents;
};

}  
}  

#endif  
