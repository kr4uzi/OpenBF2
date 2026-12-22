/* RECON: partial */ #line 1 "IO/Network/NetworkStats.h"
 

#ifndef IO_NETWORK_NETWORKSTATS_H      
#define IO_NETWORK_NETWORKSTATS_H

#include <map>
#include <string>
#include <vector>

#include "../../Math/Vec3.h"
#include "ProtocolLayer/NetServer.h"              

namespace dice {
namespace hfe {
namespace io {

}  
class IClientConnection;                         
namespace io {

 
class BasicNetworkStats
{
public:
    BasicNetworkStats();
    virtual ~BasicNetworkStats();
    virtual void update();

    void sampleStreamManagerReadStats(::dice::hfe::IClientConnection* connection, bool accumulate);
    void sampleStreamManagerWriteStats(::dice::hfe::IClientConnection* connection, bool accumulate);
    void sampleNetworkableReadStats();
    void sampleNetworkableWriteStats();
    void updateClientStats();
    void updateServerStats();

     
    const float* getStreamManagerReadPercent() const /* RECON: unverified */ { return m_streamManagerReadPercent; }
    const float* getStreamManagerWritePercent() const /* RECON: unverified */ { return m_streamManagerWritePercent; }
    const ConnectionStatus& getConnectionStatus() const /* RECON: unverified */ { return m_connectionStatus; }

protected:
     
     
    std::vector<float> m_networkableReadBits;          
    std::vector<float> m_networkableWriteBits;         
    std::vector<float> m_streamManagerReadBits;        
    std::vector<float> m_streamManagerWriteBits;       
    float m_streamManagerReadPercent[3];              
    float m_streamManagerWritePercent[3];             
    ConnectionStatus m_connectionStatus;             
};

class NetworkLineGraph;
class NetworkBlockGraph;

 
 
class GraphicalNetworkStats : public BasicNetworkStats
{
public:
    GraphicalNetworkStats();
    virtual ~GraphicalNetworkStats();
    virtual void update();
    void initGraphs();
    void updateGraphs();

private:
    friend struct NetworkStatsTestAccess;
     
    NetworkLineGraph* m_sentGraph;        
    NetworkLineGraph* m_receivedGraph;    
    NetworkBlockGraph* m_streamGraph;     
    NetworkBlockGraph* m_ghostGraph;      
};

 
 
unsigned int getStatsSize();
bool getNetworkableColors(unsigned int* colors);

class RegistredNetworkStats
{
public:
    RegistredNetworkStats(const std::string& name, const Vec3& colour);    

    static RegistredNetworkStats* getNetWorkStats(const std::string& name);        
    static std::map<std::string, RegistredNetworkStats*>* getNetworkStatsMap();

      std::string  m_name;
      int          m_writeBits;       
      int          m_readBits;        
      Vec3         m_colour;          
};

 
std::map<std::string, RegistredNetworkStats*>* internal_getNetworkStatsMap();

}  
}  
}  

#endif  
