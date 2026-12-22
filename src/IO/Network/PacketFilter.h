/* RECON: partial */ #line 1 "IO/Network/PacketFilter.h"
 
 
 

#ifndef IO_NETWORK_PACKETFILTER_H                     
#define IO_NETWORK_PACKETFILTER_H

#include <list>
#include <vector>

#include "../../Core/Mutex.h"

namespace dice {
namespace hfe {
namespace io {

 

#ifndef ENUMDEF_FilteredPacketType
#define ENUMDEF_FilteredPacketType
enum FilteredPacketType { FILTEREDPACKETTYPE_0 = 0 };
#endif


 
struct StoredPacket
{
    void*        data;                                
    unsigned int size;                                
    char         name[32];                            
};

 
class FilteringAgent
{
public:
    virtual ~FilteringAgent() = 0;
     
     
    virtual bool match(const unsigned char* data, unsigned int size) = 0;    
};

 
class PunkBusterFilterAgent : public FilteringAgent
{
public:
    virtual bool match(const unsigned char* data, unsigned int size);
};

 
class PacketFilter
{
public:
    PacketFilter();
    ~PacketFilter();

     
     
     
    void registerAgent(FilteredPacketType, FilteringAgent*);
    void getPackets(FilteredPacketType, std::list<StoredPacket>*);
    bool processPacket(const unsigned char*, unsigned int);
    void storePacket(const unsigned char*, unsigned int,
                     FilteredPacketType, const char*);

     
     
    class AgentData
    {
    public:
        AgentData() : m_agent(0) /* RECON: unverified */ {}

         
         
        ~AgentData();

         
        void bufferPacket(const unsigned char* src, unsigned int size, const char* name);

          FilteringAgent*        m_agent;         
          std::list<StoredPacket> m_packetList;    
    };

     

public:
      std::vector<AgentData*> m_agents;       
      Mutex                   m_processMutex;
};

 
 

}  
}  
}  

#endif  
