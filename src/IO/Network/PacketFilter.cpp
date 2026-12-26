/* RECON: partial 33:4638 */ #line 1 "IO/Network/PacketFilter.cpp"
 

#include "PacketFilter.h"

#include <cstdlib>                            
#include <cstring>                            

namespace dice {
namespace hfe {
namespace io {

namespace {

class PacketFilterLock
{
public:
    explicit PacketFilterLock(Mutex& mutex) : m_mutex(&mutex) /* RECON: unverified */ { m_mutex->lock(); }
    ~PacketFilterLock() /* RECON: unverified */ { m_mutex->unlock(); }

private:
    Mutex* m_mutex;
};

}

 
FilteringAgent::~FilteringAgent()
{
}

 
PacketFilter::PacketFilter()
    : m_agents(1)
{
}

 
PacketFilter::~PacketFilter()
/* RECON: different 33:48214 33:51690 */ {
    AgentData* const data = m_agents[0];
    if (data)
        delete data;
}

 
 
void PacketFilter::registerAgent(FilteredPacketType type, FilteringAgent* agent)
/* RECON: different 33:19450 */ {
    m_processMutex.lock();                               

    AgentData* data = new AgentData;                     
     
    data->m_agent = agent;                               

    m_agents[type] = data;                               

    m_processMutex.unlock();
}

 
PacketFilter::AgentData::~AgentData()
/* RECON: different 33:29280 33:63788 */ {
    for (std::list<StoredPacket>::iterator i = m_packetList.begin();
         i != m_packetList.end(); ++i)
    {
        free(i->data);                                   
    }
    if (m_agent)
        delete m_agent;
    m_packetList.clear();                                
}

 
 
void PacketFilter::AgentData::bufferPacket(const unsigned char* src, unsigned int size,
                                           const char* name)
/* RECON: different 33:52414 */ {
    void* copy = malloc(size);
    if (!copy)
        return;                                          

    memcpy(copy, src, size);

    StoredPacket stored;
    stored.data = copy;                                  
    stored.size = size;                                  
    strncpy(stored.name, name, 32);                      
    stored.name[31] = 0;                                 

    m_packetList.insert(m_packetList.end(), stored);
}

 
 
 
 
 
bool PunkBusterFilterAgent::match(const unsigned char* data, unsigned int size)
/* RECON: different 33:50547 */ {
     
    static const unsigned char header[7] = { 0xFF, 0xFF, 0xFF, 0xFF, 'P', 'B', '_' };

    if (size <= 6)
        return false;
    return std::memcmp(data, header, 7) == 0;
}

bool PacketFilter::processPacket(const unsigned char* data, unsigned int size)
/* RECON: different 33:52871 */ {
    m_processMutex.lock();

    AgentData* const d = m_agents[0];                    
    const bool claimed = (d != 0) && d->m_agent->match(data, size);    

    m_processMutex.unlock();
    return !claimed;                                     
}

 
void PacketFilter::storePacket(const unsigned char* data, unsigned int size,
                               FilteredPacketType type, const char* name)
{
    PacketFilterLock lock(m_processMutex);

    AgentData* const d = m_agents[type];                 
    if (d)
        d->bufferPacket(data, size, name);
}

 
 
void PacketFilter::getPackets(FilteredPacketType type, std::list<StoredPacket>* out)
/* RECON: unverified */ {
    if (!out->empty())                                   
        out->clear();

    m_processMutex.lock();

    AgentData* const d = m_agents[type];
    if (d)
    {
        for (std::list<StoredPacket>::const_iterator i = d->m_packetList.begin();
             i != d->m_packetList.end(); ++i)
        {
            out->insert(out->end(), *i);                 
        }
         
        d->m_packetList.clear();                         
    }

    m_processMutex.unlock();
}

}  
}  
}  
