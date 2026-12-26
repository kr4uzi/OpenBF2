/* RECON: partial */ #line 1 "Game/GameEvents/RadioMessageEvent.h"
 
 
 
 

#ifndef GAME_GAMEEVENTS_RADIOMESSAGEEVENT_H      
#define GAME_GAMEEVENTS_RADIOMESSAGEEVENT_H

#include "../Common/GameEvent.h"

namespace dice {
namespace hfe {

class RadioMessageEvent : public GameEvent                    
{
public:
    RadioMessageEvent() /* RECON: unverified */ {}                                    
#if !DEDICATED
    RadioMessageEvent(int channel, int type, unsigned char messageId,
                      unsigned char senderId, unsigned char team, unsigned char flags);
#else
    RadioMessageEvent(int channel, int type, unsigned char messageId,
                      unsigned char senderId, unsigned char team, unsigned char flags)
        : m_messageId(messageId)
        , m_senderId(senderId)
        , m_team(team)
        , m_field0F(flags)
        , m_channel(channel)
        , m_type(type) /* RECON: unverified */ {}
#endif
    virtual ~RadioMessageEvent() /* RECON: different 33:40536 33:45949 */ {}

    virtual int  getType() const;                             
    virtual void executeClient();                             
    virtual bool executeServer(int connectionId);
    virtual bool deSerialize(io::BitStream* stream);
    virtual bool serialize(io::BitStream* stream);

     
      unsigned char m_messageId;
      unsigned char m_senderId;
      unsigned char m_team;
      unsigned char m_field0F;
      int           m_channel;
      int           m_type;
};

 
 
class RadioMessageReceivedEvent : public EventNode
{
public:
    RadioMessageReceivedEvent(int connectionId,
                              unsigned char messageId, unsigned char senderId,
                              unsigned char team, unsigned char field0F,
                              int channel, int type)
        : m_connectionId(static_cast<unsigned char>(connectionId))
        , m_messageId(messageId)
        , m_senderId(senderId)
        , m_team(team)
        , m_field0F(field0F)
        , m_channel(channel)
        , m_type(type) /* RECON: unverified */ {}

    virtual ~RadioMessageReceivedEvent() {}           
    virtual int getType() const { return 13; }

      unsigned char m_connectionId;         
      unsigned char m_messageId;
      unsigned char m_senderId;
      unsigned char m_team;
      unsigned char m_field0F;
      int           m_channel;
      int           m_type;
};

 
 
 
EventNode* createRadioMessageReceivedEvent(int connectionId,
                                           unsigned char messageId, unsigned char senderId,
                                           unsigned char team, unsigned char field0F,
                                           int channel, int type);

}  
}  

#endif  
