/* RECON: partial 33:586 */ #line 1 "Game/Common/GameEvent.cpp"
 

#include "GameEvent.h"

#include "../../IO/BitStream.h"               

#include <cstring>                   

#include "../../Scene/Object/PlayerManager.h"
#include "../Objects/IPlayer.h"                  
#include "../../Core/Debug.h"                       
#include "../../Core/Ids.h"                         
#include "../../Core/EventManager.h"                

namespace dice {
namespace hfe {

namespace world { extern PlayerManager* playerManager; }     

const int GEPostRemote = 11;         

 
GameEvent::GameEvent()
{
    m_refCount = 1;
    m_sendSequence = -1;       
}

 
void GameEvent::executeClient()       /* RECON: different 33:57451 */ {}
bool GameEvent::executeServer(int)    { return true; }

void  GameEvent::addRef()                       /* RECON: different 33:29132 */ { ++m_refCount; }
int   GameEvent::getRef()                       { return m_refCount; }
int   GameEvent::release()
/* RECON: different 33:64553 */ {
    const int left = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = left;
    if (last)
        delete this;                                    
    return left;
}
void* GameEvent::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<GameEvent*>(this);
    return 0;
}
void  GameEvent::logInfo(bool, int)             {}
void  GameEvent::eventReceivedByRemote(void*)   {}

 
 
PostRemoteEvent::PostRemoteEvent(EventCategory category, unsigned int eventId, int playerId,
                                 void* payload, unsigned int payloadBitSize, float f)
/* RECON: different 33:31645 33:37177 */ {
    m_eventCategory  = (int)category;               
    m_field4C        = f;                           
    m_eventId        = eventId;                     
    m_payloadBitSize = (unsigned char)payloadBitSize;    
    m_unknown50      = 0;                           

    world::IPlayer* player = world::playerManager->getLocalHumanPlayer();    
    bool isLocal = false;
    if (player && player->getId() == playerId)   
        isLocal = true;
    ConstructorHelper(category, eventId, isLocal, payload, payloadBitSize);
}

 
PostRemoteEvent::PostRemoteEvent(EventCategory category, unsigned int eventId, bool isLocal,
                                 void* payload, unsigned int payloadBitSize, float f)
/* RECON: different 33:43561 33:44515 */ {
    m_eventCategory  = (int)category;               
    m_field4C        = f;                           
    m_eventId        = eventId;                     
    m_payloadBitSize = (unsigned char)payloadBitSize;    
    m_unknown50      = 0;                           
    ConstructorHelper(category, eventId, isLocal, payload, payloadBitSize);
}

 
 
void PostRemoteEvent::ConstructorHelper(EventCategory, unsigned int, bool isLocal,
                                        void* payload, unsigned int payloadBitSize)
/* RECON: unverified */ {
    if (payload)
        memcpy(m_payload, payload, payloadBitSize);
    if (isLocal)
        executeClient();                            
}

 
 
namespace {
StaticRemoteEvent* g_staticRemoteEvent = new StaticRemoteEvent();    

inline EventNode* remoteEventNodeFor(PostRemoteEvent* event, unsigned int eventId, void* payload,
                                     float delay, int connectionId)
/* RECON: unverified */ {
    RemoteEvent* node;
    if (delay > 0.0f)
        node = new RemoteEvent();                   
    else
        node = g_staticRemoteEvent;                 
    node->m_id           = eventId;                 
    node->m_data         = payload;                 
    node->m_connectionId = connectionId;            
    (void)event;
    return node;
}
}  

 
PostRemoteEvent::PostRemoteEvent()
    : m_eventCategory(0)
    , m_eventId(0)
    , m_payloadBitSize(0)
    , m_field4C(0.0f)
    , m_unknown50(0)                                
/* RECON: unverified */ {
    std::memset(m_payload, 0, sizeof(m_payload));
}

int  PostRemoteEvent::getType() const /* RECON: different 33:26782 */ { return GEPostRemote; }
void PostRemoteEvent::logInfo(bool, int) {}

void PostRemoteEvent::executeClient()
/* RECON: different 33:17554 */ {
    EventNode* node = remoteEventNodeFor(this, m_eventId, m_payload, m_field4C, -1);
    eventManager->postEvent(static_cast<EventCategory>(m_eventCategory), node, m_field4C);    
}

bool PostRemoteEvent::executeServer(int connectionId)
/* RECON: different 33:49497 */ {
    EventNode* node = remoteEventNodeFor(this, m_eventId, m_payload, m_field4C, connectionId);
    eventManager->postEvent(static_cast<EventCategory>(m_eventCategory), node, m_field4C);    
    return true;
}

void PostRemoteEvent::eventReceivedByRemote(void* arg)
/* RECON: different 33:37024 */ {
    const int connectionId = *static_cast<int*>(arg);
    if (m_eventCategory == 6 && m_eventId == 20)                                        
    {
        g_staticRemoteEvent->m_id           = 20;                                       
        g_staticRemoteEvent->m_connectionId = connectionId;                             
        g_staticRemoteEvent->m_data         = m_payload;                                
        eventManager->postEvent(static_cast<EventCategory>(m_eventCategory), g_staticRemoteEvent, 0.0f);
    }
}


namespace {
 
const std::string g_unknownEventName("Unknown event");
}  

 
GameEventRegistry* gameEventRegistry = new GameEventRegistry();

 
 
 
 
unsigned int gameEventTypeIdBitCount()
/* RECON: unverified */ {
    unsigned int bits = 0;
    const unsigned int highest = gameEventRegistry->getHighestEventId();    
    if (highest)
    {
        do
            ++bits;
        while (highest > (1u << bits) - 1u);
    }
    return bits;
}

 
 
 
GameEventRegistry::GameEventRegistry()
    : m_refCount(1)                                     
    , m_highestEventId(0)                               
{
     
     
     
}

 
 
GameEventRegistry::~GameEventRegistry()
/* RECON: different 33:25721 33:44592 33:49824 */ {
}

void GameEventRegistry::addRef()
/* RECON: different 33:51703 */ {
    ++m_refCount;
}

int GameEventRegistry::getRef()
{
    return m_refCount;
}

int GameEventRegistry::release()
{
    const int refs = --m_refCount;
    if (refs == 0)
        delete this;
    return refs;
}

 
void* GameEventRegistry::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<GameEventRegistry*>(this);
    return 0;
}

 
 
bool GameEventRegistry::registerEventMaker(unsigned int id, const std::string& name,
                                           IGameEventMaker* maker)
/* RECON: different 33:58708 */ {
    if (m_eventMakers.find(id) != m_eventMakers.end())
    {
        Debug(DEBUGTYPE_6, "Game/Common/GameEvent.cpp", 53, "")
            << "attempting to register an already registred type" << id;    
    }

    m_eventMakers.insert(std::make_pair(id, maker));     
    m_eventNames.insert(std::make_pair(id, name));

    if (id > m_highestEventId)
        m_highestEventId = id;

    return true;
}

 
 
IGameEventMaker* GameEventRegistry::getEventMaker(unsigned int id) const
{
    std::map<unsigned int, IGameEventMaker*>::const_iterator it = m_eventMakers.find(id);
    if (it == m_eventMakers.end())
        return 0;
    return it->second;
}

 
 
 
 
const std::string& GameEventRegistry::getEventName(unsigned int id) const
/* RECON: different 33:46453 */ {
    std::map<unsigned int, std::string>::const_iterator it = m_eventNames.find(id);
    if (it == m_eventNames.end())
        return g_unknownEventName;
    return it->second;
}


 
 
 
 
bool PostRemoteEvent::deSerialize(io::BitStream* stream)
/* RECON: different 33:19790 */ {
    int category = 0;
    stream->readBits(&category, 4);
    m_eventCategory = category;

    unsigned int eventId = 0;
    stream->readBits(&eventId, 32);
    m_eventId = eventId;

    stream->readBits(&m_field4C, 32);             

    int count = 0;
    stream->readBits(&count, 8);

    const unsigned int onTheWire = static_cast<unsigned int>(count) & 0xFFu;
    unsigned int stored = onTheWire;
    if (stored > sizeof(m_payload))
        stored = sizeof(m_payload);               

    m_payloadBitSize = static_cast<unsigned char>(stored);
    if (onTheWire)                                
    {
        stream->readBits(m_payload, stored * 8);
        if (onTheWire > stored)
            stream->skipBits((onTheWire - stored) * 8);    
    }

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

bool PostRemoteEvent::serialize(io::BitStream* stream)
/* RECON: different 33:61503 */ {
    int type = getType();
    stream->writeBits(&type, gameEventTypeIdBitCount());

    int category = m_eventCategory;
    stream->writeBits(&category, 4);

    unsigned int eventId = m_eventId;
    stream->writeBits(&eventId, 32);

    stream->writeBits(&m_field4C, 32);

    int count = m_payloadBitSize;
    stream->writeBits(&count, 8);

    if (m_payloadBitSize)
        stream->writeBits(m_payload, static_cast<unsigned int>(m_payloadBitSize) * 8);

    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;
}

}  
}  
