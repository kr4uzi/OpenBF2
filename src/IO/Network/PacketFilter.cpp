#line 1 "IO/Network/PacketFilter.cpp"
 

#include "PacketFilter.h"

#include <cstdlib>                            
#include <cstring>                            

namespace dice {
namespace hfe {
namespace io {

 
FilteringAgent::~FilteringAgent()
{
}

 
PacketFilter::PacketFilter()
    : m_agents(1, static_cast<AgentData*>(0))        
{
}

 
PacketFilter::~PacketFilter()
{
    AgentData* const data = m_agents[0];
    if (data)
        delete data;
}

 
 
void PacketFilter::registerAgent(FilteredPacketType type, FilteringAgent* agent)
{
    m_processMutex.lock();                               

    AgentData* data = new AgentData;                     
     
    data->m_agent = agent;                               

    m_agents[type] = data;                               

    m_processMutex.unlock();
}

 
PacketFilter::AgentData::~AgentData()
{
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
{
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
{
     
    static const unsigned char header[7] = { 0xFF, 0xFF, 0xFF, 0xFF, 'P', 'B', '_' };

    return size > 6 && std::memcmp(data, header, 7) == 0;
}

bool PacketFilter::processPacket(const unsigned char* data, unsigned int size)
{
    m_processMutex.lock();

    AgentData* const d = m_agents[0];                    
    const bool claimed = (d != 0) && d->m_agent->match(data, size);    

    m_processMutex.unlock();
    return !claimed;                                     
}

 
void PacketFilter::storePacket(const unsigned char* data, unsigned int size,
                               FilteredPacketType type, const char* name)
{
    m_processMutex.lock();

    AgentData* const d = m_agents[type];                 
    if (d)
        d->bufferPacket(data, size, name);

    m_processMutex.unlock();
}

 
 
void PacketFilter::getPackets(FilteredPacketType type, std::list<StoredPacket>* out)
{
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
