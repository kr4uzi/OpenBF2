/* RECON: partial 33:416 */ #line 1 "Game/GameEvents/RadioMessageEvent.cpp"
#include <iostream>
#line 1
#include "RadioMessageEvent.h"

#include "../IGame.h"                             
#include "../IGameServer.h"                       
#include "../IGameClient.h"                       
#include "../../Core/EventManager.h"              
#include "../../Core/Ids.h"                       
#include "../../IO/BitStream.h"                   

namespace dice {
namespace hfe {

#if !DEDICATED
 
RadioMessageEvent::RadioMessageEvent(int channel, int type, unsigned char messageId,
                                   unsigned char senderId, unsigned char team, unsigned char flags)
    : m_messageId(messageId), m_senderId(senderId), m_team(team), m_field0F(flags),
      m_channel(channel), m_type(type)
/* RECON: unverified */ {
}
#endif

namespace {
 
const int GERadioMessage = 20;

 
 
 
const unsigned int RADIO_CHANNEL_HIGHEST = 0x13u;    
const unsigned int RADIO_TYPE_HIGHEST    = 4u;       

 
unsigned int bitsToHold(unsigned int highest)
/* RECON: unverified */ {
    unsigned int bits = 0;
    do
        ++bits;
    while (((1u << bits) - 1u) < highest);
    return bits;
}

}  

int RadioMessageEvent::getType() const
/* RECON: different 33:45681 */ {
    return GERadioMessage;
}

 
void RadioMessageEvent::executeClient()
/* RECON: different 33:48178 */ {
    void* client = game->queryInterface(IID_IGameClient);
    if (!client)
        return;
     
    if (!static_cast<IGameClient*>(client)->getConnection())                        
        return;

    EventNode* node = createRadioMessageReceivedEvent(
        -1,                                       
        m_messageId, m_senderId, m_team, m_field0F, m_channel, m_type);
    eventManager->postEvent(ECNetwork, node, 0.0f);                                 
}

 
bool RadioMessageEvent::executeServer(int connectionId)
/* RECON: different 33:60274 */ {
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return false;

    if (server->getConnection(connectionId))                                        
    {
        EventNode* node = createRadioMessageReceivedEvent(
            connectionId,                         
            m_messageId, m_senderId, m_team, m_field0F, m_channel, m_type);
        server->enqueueRadioMessage(node);                                          
    }
    return true;
}

 
bool RadioMessageEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:18982 */ {
    int messageId = 0;
    stream->readBits(&messageId, 8);
    m_messageId = static_cast<unsigned char>(messageId);

    int senderId = 0;
    stream->readBits(&senderId, 8);
    m_senderId = static_cast<unsigned char>(senderId);

    int team = 0;
    stream->readBits(&team, 2);
    m_team = static_cast<unsigned char>(team);

    int field0F = 0;
    stream->readBits(&field0F, 8);
    m_field0F = static_cast<unsigned char>(field0F);

    int channel = 0;
    stream->readBits(&channel, bitsToHold(RADIO_CHANNEL_HIGHEST));                  
    m_channel = channel;

    int type = 0;
    stream->readBits(&type, bitsToHold(RADIO_TYPE_HIGHEST));                        
    m_type = type;

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
 
 
bool RadioMessageEvent::serialize(io::BitStream* stream)
/* RECON: different 33:27326 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int messageId = m_messageId;
    stream->writeBits(&messageId, 8);

    int senderId = m_senderId;
    stream->writeBits(&senderId, 8);

    int team = m_team;
    stream->writeBits(&team, 2);

    int field0F = m_field0F;
    stream->writeBits(&field0F, 8);

    int channel = m_channel;
    stream->writeBits(&channel, bitsToHold(RADIO_CHANNEL_HIGHEST));

    int messageType = m_type;                     
    stream->writeBits(&messageType, bitsToHold(RADIO_TYPE_HIGHEST));

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

 
EventNode* createRadioMessageReceivedEvent(int connectionId,
                                           unsigned char messageId, unsigned char senderId,
                                           unsigned char team, unsigned char field0F,
                                           int channel, int type)
/* RECON: unverified */ {
    return new RadioMessageReceivedEvent(connectionId, messageId, senderId, team, field0F,
                                         channel, type);
}

}  
}  
