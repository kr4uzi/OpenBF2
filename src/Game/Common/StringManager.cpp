/* RECON: partial 33:665 */ #line 1 "Game/Common/StringManager.cpp"
#include <iostream>
#include "StringManager.h"

#include <cstdio>
#include <cstring>                               

#include "GameEventManager.h"                    
#include "../GameEvents/StringBlockEvent.h"      

namespace dice {
namespace hfe {

 
 
 
StringReceivedEvent::StringReceivedEvent(int senderId, unsigned int targetId, unsigned int flags,
                                         int channel, int type,
                                         unsigned int messageLength, unsigned char* message)
    : m_senderId(senderId)                       
    , m_targetId(targetId)                       
    , m_flags(flags)                             
    , m_channel(channel)                         
    , m_type(type)                               
    , m_messageLength(messageLength)             
    , m_message(message)                         
/* RECON: unverified */ {
     
}

 
StringReceivedEvent::~StringReceivedEvent()
{
    if (m_message)
        operator delete[](m_message);
}

int StringReceivedEvent::getType() const
{
    return 11;                                   
}

 
 
 
 
StringManager::StringManager(GameEventManager* gameEvents)
    : m_sending(0)                               
    , m_receiving(0)                             
    , m_gameEvents(gameEvents)                   
{
}

 
 
 
 
StringManager::~StringManager()
{
}

 
 
 
bool StringManager::enqueueString(TargetChannel channel, ChannelMessageType type, int senderId,
                                  const std::string& text,
                                  int unknown9, int flags)
{
    if (!text.length())
        return false;                            

    StringDataBlock* const block = new StringDataBlock();

    block->m_size     = static_cast<unsigned char>(text.length() + 12);
    block->m_data     = new unsigned char[block->m_size];
    block->m_position = 0;
    block->m_header   = block->m_data + text.length();

    reinterpret_cast<StringDataHeader*>(block->m_header)->m_channel = static_cast<int>(channel);
    reinterpret_cast<StringDataHeader*>(block->m_header)->m_type = static_cast<int>(type);
    if (senderId != -1)
        reinterpret_cast<StringDataHeader*>(block->m_header)->m_senderId = static_cast<unsigned char>(senderId);
    else
        reinterpret_cast<StringDataHeader*>(block->m_header)->m_senderId = 0;
    reinterpret_cast<StringDataHeader*>(block->m_header)->m_unknown9 = static_cast<unsigned char>(unknown9);
    reinterpret_cast<StringDataHeader*>(block->m_header)->m_flags = static_cast<unsigned char>(flags);

    std::memcpy(block->m_data, text.c_str(), text.length());

    m_pending.push(block);
    return true;
}

 
 
 
void StringManager::update()
/* RECON: different 33:36566 */ {
    if (!m_sending)
    {
        if (m_pending.empty())
            return;
        m_sending = m_pending.front();
        m_pending.pop();
    }
    if (!m_sending)
        return;

    if (m_sending->m_position == 0)
    {
        StringBlockEvent* const announce = new StringBlockEvent(m_sending->m_size);
        m_gameEvents->addEvent(announce);
    }

    int budget = 2;
    while (m_sending->m_position < m_sending->m_size)
    {
        unsigned int chunk = static_cast<unsigned int>(m_sending->m_size)
                           - static_cast<unsigned int>(m_sending->m_position);
        if (chunk >= 63)
            chunk = 63;

        StringBlockEvent* const payload =
            new StringBlockEvent(m_sending->m_data + m_sending->m_position,
                                 static_cast<unsigned char>(chunk));
        m_gameEvents->addEvent(payload);

        m_sending->m_position = static_cast<unsigned char>(m_sending->m_position + chunk);

        if (m_sending->m_position >= m_sending->m_size)
            break;
        if (--budget == -1)
            return;                              
    }

    if (m_sending->m_data)
        operator delete[](m_sending->m_data);
    delete m_sending;                            
    m_sending = 0;
}

 
 
bool StringManager::newStringDataBlock(unsigned int size)
{
    if (m_receiving)
        return false;                            

    StringDataBlock* const block = new StringDataBlock();

    block->m_size     = static_cast<unsigned char>(size);
    block->m_data     = new unsigned char[size];
    block->m_position = 0;
    block->m_header   = block->m_data + size - 12;

    const bool traceBlocks = false;
    if (traceBlocks)
    {
        char text[320];
        std::snprintf(text, sizeof(text), "string block %u: %p %p %d %d",
                      size, block->m_data, block->m_header, block->m_size, block->m_position);
    }

    m_receiving = block;
    return true;
}

 
 
 
bool StringManager::addStringDataChunk(void* chunk, int length, bool trustSenderId)
/* RECON: unverified */ {
    if (!m_receiving)
        return false;

    if (static_cast<unsigned int>(length) + m_receiving->m_position > m_receiving->m_size)
        return false;                            

    std::memcpy(m_receiving->m_data + m_receiving->m_position, chunk, length);
    m_receiving->m_position =
        static_cast<unsigned char>(m_receiving->m_position + static_cast<unsigned char>(length));

    if (m_receiving->m_position != m_receiving->m_size)
        return true;                             

    const StringDataHeader* const header =
        reinterpret_cast<const StringDataHeader*>(m_receiving->m_header);

    int  senderId = header->m_senderId;
    bool post     = true;

    if (!trustSenderId)                          
    {
        senderId = m_gameEvents->getConnectionId();
        if (header->m_type != 2 || header->m_channel == 12 || header->m_channel == 13)
            post = false;                        
    }

    if (post)
    {
        StringReceivedEvent* const received =
            new StringReceivedEvent(senderId,
                                    header->m_unknown9,
                                    header->m_flags,
                                    header->m_channel,
                                    header->m_type,
                                    static_cast<unsigned int>(m_receiving->m_size) - 12,
                                    m_receiving->m_data);
        eventManager->postEvent(ECNetwork, received, 0.0f);
    }

    delete m_receiving;                          
    m_receiving = 0;
    return true;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:671 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
